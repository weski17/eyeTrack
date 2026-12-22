/**
 * @file MultiTracking.cpp
 * @brief Implementation of the MultiTracking class for multi-object tracking.
 *
 * This file contains the implementation of the MultiTracking class, which is responsible
 * for processing video frames, background subtraction, contour detection, assigning
 * contours to tracks, applying optical flow and updating Kalman filters.
 * It also computes various tracking metrics.
 *
 * Known limitations are marked with "Note:" at the affected places and summarized
 * in docs/ALGORITHMS.md.
 */

#include "MultiTracking.hpp"
#include <opencv2/features2d.hpp>
#include <opencv2/optflow.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/video/tracking.hpp>
#include <algorithm>
#include <limits>
#include <iostream>
#include <chrono>
#include <filesystem>

MultiTracking::MultiTracking() : nextId(0), trackingPipeline() {}

MultiTracking::~MultiTracking() {}

// Creates the filter of a new track and stores it under the track ID.
void MultiTracking::initializeKalmanFilter(Person& person) {
    cv::KalmanFilter kalman(6, 2, 0); // State: (x, y, dx, dy, ddx, ddy)
    cv::Point centroid = person.getCentroid();

    // Note: statePre is set. The first predict() computes statePre from
    // statePost (still 0) and overwrites these initial values.
    kalman.statePre.at<float>(0) = centroid.x;
    kalman.statePre.at<float>(1) = centroid.y;
    kalman.statePre.at<float>(2) = 0; // dx
    kalman.statePre.at<float>(3) = 0; // dy
    kalman.statePre.at<float>(4) = 0; // ddx
    kalman.statePre.at<float>(5) = 0; // ddy

    // Transition matrix (including acceleration)
    // clang-format off
    kalman.transitionMatrix = (cv::Mat_<float>(6, 6) <<
        1, 0, 1, 0, 0.5, 0,
        0, 1, 0, 1, 0, 0.5,
        0, 0, 1, 0, 1, 0,
        0, 0, 0, 1, 0, 1,
        0, 0, 0, 0, 1, 0,
        0, 0, 0, 0, 0, 1);
    // clang-format on

    // Measurement matrix
    // clang-format off
    kalman.measurementMatrix = (cv::Mat_<float>(2, 6) <<
        1, 0, 0, 0, 0, 0,
        0, 1, 0, 0, 0, 0);
    // clang-format on

    // Process and measurement noise
    setIdentity(kalman.processNoiseCov, cv::Scalar::all(1e-4));
    setIdentity(kalman.measurementNoiseCov, cv::Scalar::all(1e-2));
    setIdentity(kalman.errorCovPost, cv::Scalar::all(1));

    kalmanFilters[person.getId()] = kalman;
}

// Same mask as in single-object tracking.
cv::Mat MultiTracking::applyKnn(const cv::Mat& frame) {
    return trackingPipeline.applyKnn(frame);
}

// External contours with an area of at least MIN_AREA.
std::vector<std::vector<cv::Point>> MultiTracking::findContours(const cv::Mat& mask) {
    std::vector<std::vector<cv::Point>> allContours;
    std::vector<std::vector<cv::Point>> filteredContours;

    cv::findContours(mask, allContours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    for (const auto& contour : allContours) {
        if (cv::contourArea(contour) >= MIN_AREA) {
            filteredContours.push_back(contour);
        }
    }

    return filteredContours;
}

// Cost matrix, assignment, then update of the existing tracks and creation of new ones.
void MultiTracking::assignContoursToTracks(const std::vector<std::vector<cv::Point>>& contours, const cv::Mat& frame) {
    // Step 1: build the cost matrix
    std::vector<std::vector<double>> costMatrix(tracks.size(), std::vector<double>(contours.size(), 0));
    int i = 0;

    for (const auto& [trackId, person] : tracks) {
        int j = 0;
        for (const auto& contour : contours) {
            cv::Point trackCentroid = person.getCentroid();
            cv::Moments moments = cv::moments(contour);
            cv::Point contourCentroid(moments.m10 / moments.m00, moments.m01 / moments.m00);

            // Cost terms
            double distance = cv::norm(trackCentroid - contourCentroid);
            double contourArea = cv::contourArea(contour);
            double areaDifference = std::abs(person.getArea() - contourArea);

            cv::Rect boundingBox = cv::boundingRect(contour);
            double contourAspectRatio = static_cast<double>(boundingBox.width) / boundingBox.height;
            double aspectRatioDifference = std::abs(person.getAspectRatio() - contourAspectRatio);

            cv::Mat contourHistogram = MultiTracking::calculateHsvHistogram(frame, contour);
            double histogramSimilarity = compareHistograms(person.getHsvHistogram(), contourHistogram);

            // Weights: distance 0.4; area, aspect ratio and histogram 0.2 each.
            // The terms are not normalized, the area difference (pixels²) dominates.
            // Costs above 80 count as unsuitable (1e9).
            double totalCost =
                0.4 * distance + 0.2 * areaDifference + 0.2 * aspectRatioDifference + 0.2 * (1 - histogramSimilarity);
            if (totalCost > 80.0) {
                totalCost = 1e9;
            }

            costMatrix[i][j] = totalCost;

            j++;
        }
        i++;
    }

    // Debug output
    std::cout << "Cost matrix:" << std::endl;
    for (const auto& row : costMatrix) {
        for (double cost : row) {
            std::cout << cost << " ";
        }
        std::cout << std::endl;
    }

    // Step 2: assignment with the Hungarian method
    std::vector<int> assignment = hungarianAlgorithm(costMatrix);

    // Debug output
    std::cout << "Assignment:" << std::endl;
    for (size_t t = 0; t < assignment.size(); ++t) {
        std::cout << "Track " << t << " -> Contour " << assignment[t] << std::endl;
    }

    // Step 3: update the tracks
    // The row index t corresponds to the track ID because IDs are assigned consecutively and
    // tracks are never removed.
    for (size_t t = 0; t < assignment.size(); ++t) {
        if (assignment[t] != -1) {
            int contourIdx = assignment[t];
            auto& person = tracks[t];
            person.setContour(contours[contourIdx], frame);
            person.extractKeypoints(contours[contourIdx]);

            std::cout << "Track " << t << " updated with contour " << contourIdx << std::endl;
        }
    }

    // Step 4: add unassigned contours as new tracks
    std::vector<int> usedContours;
    for (size_t c = 0; c < contours.size(); ++c) {
        if (std::find(assignment.begin(), assignment.end(), c) == assignment.end()) {
            int newId = nextId++;
            Person newPerson(newId, contours[c]);
            newPerson.extractKeypoints(contours[c]);
            initializeKalmanFilter(newPerson);
            tracks[newId] = newPerson;

            usedContours.push_back(c);
        }
    }
}

// Lucas-Kanade per track; falls back to the Kalman prediction.
void MultiTracking::applyOpticalFlow(const cv::Mat& frame, std::vector<std::vector<cv::Point>>& contours) {
    if (prevGrayFrame.empty()) {
        cv::cvtColor(frame, prevGrayFrame, cv::COLOR_BGR2GRAY);
        return;
    }

    cv::Mat currGrayFrame;
    cv::cvtColor(frame, currGrayFrame, cv::COLOR_BGR2GRAY);

    for (auto& [trackId, person] : tracks) {
        std::vector<cv::Point2f> trackedPoints = person.getTrackedPoints();

        // If there are too few points, extract new keypoints
        if (trackedPoints.empty() || trackedPoints.size() < MIN_TRACKED_POINTS) {
            // Make sure that trackId lies within the contour list
            // Note: the track ID is used as a contour index here. In addition,
            // extractKeypoints() only fills keypoints, not trackedPoints. trackedPoints
            // therefore stays empty and the Lucas-Kanade branch below is never reached.
            if (trackId >= contours.size()) {
                std::cerr << "Track ID " << trackId << " is out of range of the contour list!" << std::endl;
                continue;
            }

            const auto& contour = contours[trackId];
            person.extractKeypoints(contour);
            trackedPoints = person.getTrackedPoints();

            if (trackedPoints.empty()) {
                // If no new points are found, predict with the Kalman filter
                if (kalmanFilters.find(trackId) != kalmanFilters.end()) {
                    cv::Mat prediction = kalmanFilters[trackId].predict();
                    cv::Point predictedCentroid(prediction.at<float>(0), prediction.at<float>(1));
                    // The prediction only advances the filter; the centroid stays unchanged.
                } else {
                    std::cerr << "Kalman filter for track ID " << trackId << " not found." << std::endl;
                }
                continue; // Skip the optical flow
            }
        }

        std::vector<cv::Point2f> nextPoints;
        std::vector<uchar> status;
        std::vector<float> err;

        cv::calcOpticalFlowPyrLK(prevGrayFrame, currGrayFrame, trackedPoints, nextPoints, status, err);

        // Filter out invalid points
        std::vector<cv::Point2f> validNextPoints;
        for (size_t i = 0; i < nextPoints.size(); ++i) {
            if (status[i]) {
                validNextPoints.push_back(nextPoints[i]);
            }
        }

        // If there are no valid points, predict with the Kalman filter
        if (validNextPoints.empty()) {
            if (kalmanFilters.find(trackId) != kalmanFilters.end()) {
                cv::Mat prediction = kalmanFilters[trackId].predict();
                cv::Point predictedCentroid(prediction.at<float>(0), prediction.at<float>(1));
                person.setCentroid(predictedCentroid);
            } else {
                std::cerr << "Kalman filter for track ID " << trackId << " not found." << std::endl;
            }
        } else {
            // Update the tracked points
            person.setTrackedPoints(validNextPoints);

            // Update the centroid based on the keypoints
            cv::Point2f newCentroid(0, 0);
            for (const auto& pt : validNextPoints) {
                newCentroid += pt;
            }
            newCentroid.x /= validNextPoints.size();
            newCentroid.y /= validNextPoints.size();
            person.setCentroid(cv::Point(static_cast<int>(newCentroid.x), static_cast<int>(newCentroid.y)));

            // Update the Kalman filter with the new measurement
            if (kalmanFilters.find(trackId) != kalmanFilters.end()) {
                cv::Mat measurement(2, 1, CV_32F);
                measurement.at<float>(0) = newCentroid.x;
                measurement.at<float>(1) = newCentroid.y;
                kalmanFilters[trackId].correct(measurement);
            } else {
                std::cerr << "Kalman filter for track ID " << trackId << " not found." << std::endl;
            }
        }
    }

    // Update the previous grayscale frame
    prevGrayFrame = currGrayFrame.clone();
}

// Predicts every filter, corrects it with the track centroid and takes over the result.
void MultiTracking::updateKalmanFilters() {
    for (auto& [trackId, person] : tracks) {
        cv::KalmanFilter& kalman = kalmanFilters[trackId];

        cv::Mat prediction = kalman.predict();

        // Dynamic noise based on speed
        float speed = std::sqrt(std::pow(kalman.statePost.at<float>(2), 2) + // dx^2
                                std::pow(kalman.statePost.at<float>(3), 2)   // dy^2
        );
        float noiseScale = (speed > 10.0f) ? 1e-3 : 1e-4;
        setIdentity(kalman.processNoiseCov, cv::Scalar::all(noiseScale));

        // Measurement (position of the person)
        cv::Mat measurement(2, 1, CV_32F);
        cv::Point actualCentroid = person.getCentroid();
        measurement.at<float>(0) = actualCentroid.x;
        measurement.at<float>(1) = actualCentroid.y;

        cv::Mat corrected = kalman.correct(measurement);

        cv::Point correctedCentroid(static_cast<int>(corrected.at<float>(0)), static_cast<int>(corrected.at<float>(1)));
        person.setCentroid(correctedCentroid);
    }
}

// Row and column reduction followed by a greedy choice of zeros (see header).
std::vector<int> MultiTracking::hungarianAlgorithm(const std::vector<std::vector<double>>& costMatrix) {
    if (costMatrix.empty() || costMatrix[0].empty()) {
        std::cerr << "Error: the cost matrix is empty." << std::endl;
        return {};
    }

    std::cout << "Cost matrix in HungarianAlgorithm:" << std::endl;
    for (size_t i = 0; i < costMatrix.size(); ++i) {
        for (size_t j = 0; j < costMatrix[i].size(); ++j) {
            std::cout << costMatrix[i][j] << " ";
            if (std::isnan(costMatrix[i][j]) || std::isinf(costMatrix[i][j])) {
                std::cerr << "Invalid value in matrix: row " << i << ", column " << j << " = " << costMatrix[i][j]
                          << std::endl;
            }
        }
        std::cout << std::endl;
    }

    int n = costMatrix.size();    // Number of tracks (rows)
    int m = costMatrix[0].size(); // Number of contours (columns)

    // Note: if a whole row is filled with 1e9, the reduction turns it into zeros.
    // The threshold from assignContoursToTracks() has no effect in this case.

    // Step 1: row reduction
    std::vector<std::vector<double>> reducedMatrix = costMatrix;
    for (int i = 0; i < n; ++i) {
        double rowMin = *std::min_element(reducedMatrix[i].begin(), reducedMatrix[i].end());
        for (int j = 0; j < m; ++j) {
            reducedMatrix[i][j] -= rowMin;
        }
    }

    // Step 2: column reduction
    for (int j = 0; j < m; ++j) {
        double colMin = std::numeric_limits<double>::max();
        for (int i = 0; i < n; ++i) {
            colMin = std::min(colMin, reducedMatrix[i][j]);
        }
        for (int i = 0; i < n; ++i) {
            reducedMatrix[i][j] -= colMin;
        }
    }

    // Find the assignment: greedily take the first free zero of each row
    std::vector<int> assignment(n, -1);
    std::vector<bool> rowCovered(n, false);
    std::vector<bool> colCovered(m, false);

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m; ++j) {
            if (reducedMatrix[i][j] == 0 && !rowCovered[i] && !colCovered[j]) {
                assignment[i] = j;
                rowCovered[i] = true;
                colCovered[j] = true;
                std::cout << "Assignment: Track " << i << " -> Contour " << j << std::endl;
            }
        }
    }

    return assignment;
}

// Placeholder: the simplified contours are not passed on yet.
void MultiTracking::passDataToGameLogic() {
    for (const auto& track : tracks) {
        const Person& person = track.second;
        std::vector<cv::Point> simplifiedContour;
        cv::approxPolyDP(person.getContour(), simplifiedContour, 3, true);
        // Further steps for passing the data to the game logic could follow here
    }
}

// Draws boxes, IDs, centroids and keypoints, then records and shows the frame.
void MultiTracking::visualize(const cv::Mat& frame) const {
    static cv::VideoWriter videoWriter; // Stays open across frames
    static bool isWriterInitialized = false;

    // Initialize the VideoWriter
    if (!isWriterInitialized) {
        std::filesystem::create_directories("data/output");
        std::string outputPath = "data/output/tracking_output.avi";

        int frameWidth = frame.cols;
        int frameHeight = frame.rows;
        double fps = 30.0; // Default FPS
        int codec = cv::VideoWriter::fourcc('M', 'J', 'P', 'G');

        videoWriter.open(outputPath, codec, fps, cv::Size(frameWidth, frameHeight), true);
        if (!videoWriter.isOpened()) {
            std::cerr << "Failed to initialize the VideoWriter!" << std::endl;
            return;
        }
        isWriterInitialized = true;
    }

    cv::Mat output = frame.clone();

    // Check whether there are tracks (without tracks no video frame is written either)
    if (tracks.empty()) {
        cv::imshow("Tracking", output); // Show only the original frame
        return;
    }

    for (const auto& track : tracks) {
        const Person& person = track.second;

        cv::Rect boundingBox = cv::boundingRect(person.getContour());

        cv::Scalar color = cv::Scalar(0, 255 - (person.getId() * 50) % 255, 255); // Different colours for different IDs

        cv::rectangle(output, boundingBox, color, 2);

        cv::Point textPosition(boundingBox.x, boundingBox.y - 10); // 10 pixels above the bounding box

        // Avoid negative text positions (if the bounding box is at the top edge)
        if (textPosition.y < 0) {
            textPosition.y = 10; // Move the ID into the visible area
        }

        std::string text = "ID: " + std::to_string(person.getId());
        cv::putText(output, text, textPosition, cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 255), 2);

        cv::circle(output, person.getCentroid(), 5, cv::Scalar(255, 0, 0), -1);

        const auto& keypoints = person.getKeypoints();
        for (const auto& kp : keypoints) {
            cv::Point point(cvRound(kp.pt.x), cvRound(kp.pt.y));

            // Filter: draw only keypoints inside the bounding box
            if (boundingBox.contains(point)) {
                cv::circle(output, point, 3, cv::Scalar(0, 255, 0), -1); // Green for keypoints
            }
        }
    }

    if (isWriterInitialized) {
        videoWriter.write(output);
    }

    cv::imshow("Tracking", output);
}

// Correlation of two histograms; 0 if one of them is empty.
double MultiTracking::compareHistograms(const cv::Mat& hist1, const cv::Mat& hist2) {
    if (hist1.empty() || hist2.empty()) {
        std::cout << "One of the histograms is empty!" << std::endl;
        return 0.0;
    }

    double similarity = cv::compareHist(hist1, hist2, cv::HISTCMP_CORREL);

    // Debug output
    std::cout << "Histogram comparison - similarity: " << similarity << std::endl;

    return similarity;
}

// Normalized hue/saturation histogram of the bounding box of a contour.
cv::Mat MultiTracking::calculateHsvHistogram(const cv::Mat& frame, const std::vector<cv::Point>& contour) {
    cv::Rect boundingBox = cv::boundingRect(contour);

    if (boundingBox.area() == 0 || frame.empty()) {
        std::cout << "Invalid bounding box or empty frame." << std::endl;
        return cv::Mat();
    }

    cv::Mat roi = frame(boundingBox);
    cv::Mat hsv;
    cv::cvtColor(roi, hsv, cv::COLOR_BGR2HSV);

    int hBins = 50, sBins = 60;
    int histSize[] = {hBins, sBins};
    float hRanges[] = {0, 180};
    float sRanges[] = {0, 256};
    const float* ranges[] = {hRanges, sRanges};
    int channels[] = {0, 1};
    cv::Mat hsvHistogram;

    cv::calcHist(&hsv, 1, channels, cv::Mat(), hsvHistogram, 2, histSize, ranges, true, false);
    cv::normalize(hsvHistogram, hsvHistogram, 0, 255, cv::NORM_MINMAX);

    // Debug output
    std::cout << "Histogram (first value): " << (hsvHistogram.empty() ? 0 : hsvHistogram.at<float>(0, 0)) << std::endl;
    std::cout << "Histogram size: " << hsvHistogram.rows << "x" << hsvHistogram.cols << std::endl;

    return hsvHistogram;
}

// Prints the frame rate once per second.
void MultiTracking::measureFPS(const cv::Mat& frame) {
    static auto lastTime = std::chrono::high_resolution_clock::now();
    static int frameCount = 0;
    static double fps = 0.0;

    frameCount++;

    // Compute the time difference to the last frame
    auto currentTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsedTime = currentTime - lastTime;

    if (elapsedTime.count() >= 1.0) { // Update every 1 second
        fps = frameCount / elapsedTime.count();
        frameCount = 0;
        lastTime = currentTime;

        std::cout << "FPS: " << fps << std::endl;
    }
}

// One pass of the multi-object pipeline.
void MultiTracking::processFrame(const cv::Mat& frame) {
    static int frameCounter = 0;

    static bool groundTruthLoaded = false;
    if (!groundTruthLoaded) {
        // Loading of the ground truth is disabled (see docs/EVALUATION.md).
        groundTruthLoaded = true;
    }

    frameCounter++;

    // Step 1: background subtraction
    cv::Mat mask = applyKnn(frame);
    cv::imshow("applyKnn", mask);

    // Tracking (steps 2 to 4) starts after 30 frames so that the background model can settle.
    if (frameCounter > 30) {
        // Step 2: contour detection
        std::vector<std::vector<cv::Point>> contours = findContours(mask);

        // Step 3: assign contours to tracks
        assignContoursToTracks(contours, frame);
        // Step 4: optical flow and Kalman update
        applyOpticalFlow(frame, contours);
        updateKalmanFilters();
    }

    // Step 5: pass on the data
    passDataToGameLogic();

    // Step 6: visualization
    visualize(frame);

    measureFPS(frame);
}

// Reads the bounding boxes of all tracks from a CVAT XML export.
void MultiTracking::loadGroundTruth(const std::string& xmlFilePath, int& frameCounter) {
    tinyxml2::XMLDocument doc;

    std::cout << "Loading ground truth data from: " << xmlFilePath << std::endl;

    if (doc.LoadFile(xmlFilePath.c_str()) != tinyxml2::XML_SUCCESS) {
        std::cerr << "Failed to load the XML file: " << xmlFilePath << ". Error: " << doc.ErrorName() << std::endl;
        return;
    }

    tinyxml2::XMLElement* root = doc.FirstChildElement("annotations");
    if (!root) {
        std::cerr << "No <annotations> element found. Check the XML structure!" << std::endl;
        return;
    }

    int trackCount = 0;

    for (tinyxml2::XMLElement* track = root->FirstChildElement("track"); track;
         track = track->NextSiblingElement("track")) {
        int id = track->IntAttribute("id");
        if (id < 0) {
            std::cerr << "Warning: track ID is negative (" << id << "). Skipping this track." << std::endl;
            continue;
        }

        trackCount++;
        std::cout << "Loading track with ID: " << id << std::endl;

        int boxCount = 0; // Only for the log

        // Note: the CVAT attribute outside="1" (object not visible) is not evaluated.
        for (tinyxml2::XMLElement* box = track->FirstChildElement("box"); box; box = box->NextSiblingElement("box")) {
            int frame = box->IntAttribute("frame");
            float xtl = box->FloatAttribute("xtl");
            float ytl = box->FloatAttribute("ytl");
            float xbr = box->FloatAttribute("xbr");
            float ybr = box->FloatAttribute("ybr");

            std::cout << "  - Box: Frame=" << frame << ", xtl=" << xtl << ", ytl=" << ytl << ", xbr=" << xbr
                      << ", ybr=" << ybr << std::endl;

            if (xtl < 0 || ytl < 0 || xbr <= xtl || ybr <= ytl) {
                std::cerr << "  Warning: invalid bounding box values for frame " << frame << ". Skipping box."
                          << std::endl;
                continue;
            }

            BoundingBox bbox(frame, id, xtl, ytl, xbr, ybr);
            groundTruthData[frame].push_back(bbox);
            boxCount++;
        }

        std::cout << "  -> " << boxCount << " bounding boxes for track ID " << id << " loaded." << std::endl;
    }

    std::cout << "Finished loading ground truth. Tracks loaded: " << trackCount << std::endl;

    for (const auto& [frame, boxes] : groundTruthData) {
        std::cout << "Frame " << frame << ": " << boxes.size() << " bounding boxes loaded." << std::endl;
    }
}

// Intersection over Union: 1.0 is a complete overlap, 0.0 none.
float MultiTracking::calculateIoU(const BoundingBox& box1, const BoundingBox& box2) const {
    float xIntersection = std::max(0.0f, std::min(box1.xbr, box2.xbr) - std::max(box1.xtl, box2.xtl));
    float yIntersection = std::max(0.0f, std::min(box1.ybr, box2.ybr) - std::max(box1.ytl, box2.ytl));
    float intersectionArea = xIntersection * yIntersection;

    float unionArea = box1.area() + box2.area() - intersectionArea;

    // Avoid division by zero
    if (unionArea == 0) {
        return 0.0f;
    }

    return intersectionArea / unionArea;
}

// Evaluation: best IoU for every ground truth box.
void MultiTracking::testIoU() {
    std::cout << "Starting IoU test between tracking data and ground truth data...\n";

    int frameCount = 0;
    float totalIoU = 0.0f;
    int matchedCount = 0;

    // Iterate over all frames in the ground truth data
    for (const auto& [frame, gtBoxes] : groundTruthData) {
        frameCount++;
        std::cout << "Frame " << frame << ":\n";

        // Collect all bounding boxes of the tracks
        std::vector<BoundingBox> trackedBoxes;
        for (const auto& [id, person] : tracks) {
            cv::Rect bbox = cv::boundingRect(person.getContour());
            trackedBoxes.emplace_back(frame, id, bbox.x, bbox.y, bbox.x + bbox.width, bbox.y + bbox.height);
        }

        // Compare every ground truth box with every tracked box
        for (const auto& gtBox : gtBoxes) {
            float bestIoU = 0.0f;
            int bestMatchId = -1;

            for (const auto& trackedBox : trackedBoxes) {
                float iou = calculateIoU(gtBox, trackedBox);

                if (iou > bestIoU) {
                    bestIoU = iou;
                    bestMatchId = trackedBox.id;
                }
            }

            std::cout << "  Ground truth box (ID=" << gtBox.id << ") best IoU with track ID " << bestMatchId << ": "
                      << bestIoU << "\n";

            if (bestIoU > 0.0f) {
                totalIoU += bestIoU;
                matchedCount++;
            }
        }
    }

    if (matchedCount > 0) {
        float avgIoU = totalIoU / matchedCount;
        std::cout << "Average IoU over all frames: " << avgIoU << "\n";
    } else {
        std::cout << "No matching bounding boxes found.\n";
    }

    std::cout << "IoU test finished.\n";
}

// MOTA = 1 - (FN + FP + ID switches) / ground truth boxes, IoU threshold 0.5.
float MultiTracking::calculateMOTA() {
    int totalFalseNegatives = 0;
    int totalFalsePositives = 0;
    int totalIDSwitches = 0;
    int totalGroundTruthObjects = 0;

    for (const auto& [frame, groundTruthBoxes] : groundTruthData) {
        totalGroundTruthObjects += groundTruthBoxes.size();

        std::vector<BoundingBox> trackedBoxes;
        for (const auto& [id, person] : tracks) {
            cv::Rect bbox = cv::boundingRect(person.getContour());
            trackedBoxes.emplace_back(frame, id, bbox.x, bbox.y, bbox.x + bbox.width, bbox.y + bbox.height);
        }

        int falseNegatives = 0;
        int falsePositives = 0;
        int idSwitches = 0;

        // Note: the map is recreated for every frame, so idSwitches stays 0.
        std::map<int, int> groundTruthToTrack;
        for (const auto& gtBox : groundTruthBoxes) {
            float bestIoU = 0.0f;
            int bestTrackId = -1;

            for (const auto& trackedBox : trackedBoxes) {
                float iou = calculateIoU(gtBox, trackedBox);
                if (iou > bestIoU) {
                    bestIoU = iou;
                    bestTrackId = trackedBox.id;
                }
            }

            if (bestIoU >= 0.5) {
                if (groundTruthToTrack.count(gtBox.id) > 0 && groundTruthToTrack[gtBox.id] != bestTrackId) {
                    idSwitches++;
                }
                groundTruthToTrack[gtBox.id] = bestTrackId;
            } else {
                falseNegatives++;
            }
        }

        for (const auto& trackedBox : trackedBoxes) {
            bool matched = false;
            for (const auto& [gtId, trackId] : groundTruthToTrack) {
                if (trackId == trackedBox.id) {
                    matched = true;
                    break;
                }
            }
            if (!matched) {
                falsePositives++;
            }
        }

        totalFalseNegatives += falseNegatives;
        totalFalsePositives += falsePositives;
        totalIDSwitches += idSwitches;
    }

    if (totalGroundTruthObjects == 0) {
        return 0.0f;
    }

    return 1.0f -
           static_cast<float>(totalFalseNegatives + totalFalsePositives + totalIDSwitches) / totalGroundTruthObjects;
}

// F1 score of the boxes, IoU threshold 0.5.
float MultiTracking::calculateF1Score() {
    int truePositives = 0;
    int falsePositives = 0;
    int falseNegatives = 0;

    for (const auto& [frame, groundTruthBoxes] : groundTruthData) {
        std::vector<BoundingBox> trackedBoxes;
        for (const auto& [id, person] : tracks) {
            cv::Rect bbox = cv::boundingRect(person.getContour());
            trackedBoxes.emplace_back(frame, id, bbox.x, bbox.y, bbox.x + bbox.width, bbox.y + bbox.height);
        }

        std::set<int> matchedGroundTruth;
        std::set<int> matchedTracked;

        for (size_t i = 0; i < groundTruthBoxes.size(); ++i) {
            const BoundingBox& gtBox = groundTruthBoxes[i];
            float bestIoU = 0.0f;
            int bestMatchIdx = -1;

            for (size_t j = 0; j < trackedBoxes.size(); ++j) {
                const BoundingBox& trackedBox = trackedBoxes[j];
                float iou = calculateIoU(gtBox, trackedBox);

                if (iou > bestIoU) {
                    bestIoU = iou;
                    bestMatchIdx = j;
                }
            }

            if (bestIoU >= 0.5) {
                matchedGroundTruth.insert(i);
                matchedTracked.insert(bestMatchIdx);
                truePositives++;
            }
        }

        falsePositives += trackedBoxes.size() - matchedTracked.size();
        falseNegatives += groundTruthBoxes.size() - matchedGroundTruth.size();
    }

    float precision = truePositives > 0 ? static_cast<float>(truePositives) / (truePositives + falsePositives) : 0.0f;
    float recall = truePositives > 0 ? static_cast<float>(truePositives) / (truePositives + falseNegatives) : 0.0f;

    if (precision + recall == 0.0f) {
        return 0.0f;
    }

    return 2.0f * (precision * recall) / (precision + recall);
}

// Average precision per frame, IoU threshold 0.5.
float MultiTracking::calculateMeanAveragePrecision() {
    int totalGroundTruths = 0;
    float sumAveragePrecision = 0.0f;

    // Iterate over all frames
    for (const auto& [frame, groundTruthBoxes] : groundTruthData) {
        std::vector<BoundingBox> trackedBoxes;
        for (const auto& [id, person] : tracks) {
            cv::Rect bbox = cv::boundingRect(person.getContour());
            trackedBoxes.emplace_back(frame, id, bbox.x, bbox.y, bbox.x + bbox.width, bbox.y + bbox.height);
        }

        // Precision and recall after every tracked box
        std::vector<float> precisions;
        std::vector<float> recalls;

        int truePositives = 0;
        int falsePositives = 0;

        std::set<int> matchedGroundTruth;

        for (const auto& trackedBox : trackedBoxes) {
            float bestIoU = 0.0f;
            int bestMatchIdx = -1;

            for (size_t i = 0; i < groundTruthBoxes.size(); ++i) {
                if (matchedGroundTruth.find(i) != matchedGroundTruth.end()) {
                    continue; // Skip ground truth boxes that are already matched
                }

                float iou = calculateIoU(trackedBox, groundTruthBoxes[i]);
                if (iou > bestIoU) {
                    bestIoU = iou;
                    bestMatchIdx = i;
                }
            }

            if (bestIoU >= 0.5) {
                truePositives++;
                matchedGroundTruth.insert(bestMatchIdx);
            } else {
                falsePositives++;
            }

            int falseNegatives = groundTruthBoxes.size() - matchedGroundTruth.size();
            float precision = truePositives / static_cast<float>(truePositives + falsePositives);
            float recall = truePositives / static_cast<float>(truePositives + falseNegatives);

            precisions.push_back(precision);
            recalls.push_back(recall);
        }

        // Note: the sum starts at i = 1, the first detection does not count.
        float averagePrecision = 0.0f;
        for (size_t i = 1; i < precisions.size(); ++i) {
            averagePrecision += precisions[i] * (recalls[i] - recalls[i - 1]);
        }

        sumAveragePrecision += averagePrecision;
        totalGroundTruths += groundTruthBoxes.size();
    }

    // Note: the division is by the number of ground truth boxes, not of frames.
    if (totalGroundTruths == 0) {
        return 0.0f; // No ground truth data
    }

    return sumAveragePrecision / totalGroundTruths;
}
