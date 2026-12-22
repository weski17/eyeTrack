/**
 * @file TrackingPipeline.cpp
 * @brief Single-object tracking based on the largest contour of the KNN mask.
 */
#include "TrackingPipeline.hpp"
#include <queue>
#include <fstream>
#include <cmath>
#include <numeric>

// State of the ground truth generation
static cv::Mat prevFrame; // Unused
static std::vector<std::vector<cv::Point>> groundTruthContours;

TrackingPipeline::TrackingPipeline() : trackedPerson(-1, std::vector<cv::Point>()), isTracking(false) {
    backgroundSubtraction = BackgroundSubtractionPipeline();
    initializeKalmanFilter();
}

TrackingPipeline::~TrackingPipeline() {}

// Initialize the Kalman filter
void TrackingPipeline::initializeKalmanFilter() {
    // State (x, y, vx, vy), measurement (x, y): constant velocity model with dt = 1 frame
    kalmanFilter = cv::KalmanFilter(4, 2, 0);
    // clang-format off
    kalmanFilter.transitionMatrix = (cv::Mat_<float>(4, 4) <<
        1, 0, 1, 0,
        0, 1, 0, 1,
        0, 0, 1, 0,
        0, 0, 0, 1);
    // clang-format on
    kalmanFilter.measurementMatrix = cv::Mat::eye(2, 4, CV_32F);
    kalmanFilter.processNoiseCov = cv::Mat::eye(4, 4, CV_32F) * 1e-2;
    kalmanFilter.measurementNoiseCov = cv::Mat::eye(2, 2, CV_32F) * 1e-1;
    kalmanFilter.errorCovPost = cv::Mat::eye(4, 4, CV_32F);
}

// Euclidean distance between the two centroids
double TrackingPipeline::computePositionError(const cv::Point& predictedCentroid,
                                              const cv::Point& groundTruthCentroid) {
    return cv::norm(predictedCentroid - groundTruthCentroid);
}

// Harmonic mean of precision and recall
double TrackingPipeline::calculateFScore(double precision, double recall) {
    return (2 * precision * recall) / (precision + recall);
}

// Compares the tracked box with the reference box
void TrackingPipeline::evaluateTrackingResults() {
    if (groundTruthContours.empty() || trackedPerson.getContour().empty()) {
        return;
    }

    // The reference is always the first stored contour
    cv::Rect predictedBox = cv::boundingRect(trackedPerson.getContour());
    cv::Rect groundTruthBox = cv::boundingRect(groundTruthContours[0]);

    cv::Point predictedCentroid((predictedBox.tl() + predictedBox.br()) / 2);
    cv::Point groundTruthCentroid((groundTruthBox.tl() + groundTruthBox.br()) / 2);

    double pe = computePositionError(predictedCentroid, groundTruthCentroid);
    peValues.push_back(pe);

    double intersectionArea = (predictedBox & groundTruthBox).area();
    double precision = intersectionArea / predictedBox.area();
    double recall = intersectionArea / groundTruthBox.area();
    double fScore = calculateFScore(precision, recall);

    fScores.push_back(fScore);
}

// Stores the largest contour of the frame as a reference
void TrackingPipeline::generateGroundTruth(const cv::Mat& frame) {
    cv::Mat fgMask = applyKnn(frame);

    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(fgMask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    if (contours.empty()) {
        return;
    }

    // Determine the largest valid contour
    std::vector<cv::Point> largestContour;
    double maxArea = 2000.0; // Minimum area
    for (const auto& contour : contours) {
        double area = cv::contourArea(contour);
        if (area > maxArea) {
            maxArea = area;
            largestContour = contour;
        }
    }

    if (!largestContour.empty()) {
        groundTruthContours.push_back(largestContour);
    }
}

// Foreground mask: preprocessing, KNN, cleanup
cv::Mat TrackingPipeline::applyKnn(const cv::Mat& frame) {
    cv::Mat preprocessed = backgroundSubtraction.applyPreprocessing(frame);
    cv::Mat knn = backgroundSubtraction.applyKNN(preprocessed);
    return backgroundSubtraction.improveMask(knn);
}

// Per frame: mask, largest contour, keypoints, optical flow, Kalman filter.
// The only result used by the game is the contour in trackedPerson.
void TrackingPipeline::detectAndTrackPersons(const cv::Mat& frame) {

    cv::Mat fgMask = applyKnn(frame);

    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(fgMask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    // Determine the largest valid contour
    std::vector<cv::Point> largestContour;
    double maxArea = 2000.0; // Minimum area in pixels²; smaller contours count as noise
    for (const auto& contour : contours) {
        double area = cv::contourArea(contour);
        if (area > maxArea) {
            maxArea = area;
            largestContour = contour;
        }
    }

    if (!largestContour.empty()) {
        isTracking = true;

        extractKeypoints(largestContour);

        // Refine the keypoints with optical flow
        // Note: the points come from the current frame but are passed to Lucas-Kanade
        // as positions in the previous frame.
        applyOpticalFlow(frame);

        // Update the Kalman filter and estimate the new position
        if (!trackedPoints.empty()) {

            cv::Point2f meanPoint(0, 0);
            for (const auto& point : trackedPoints) {
                meanPoint += point;
            }
            meanPoint.x /= trackedPoints.size();
            meanPoint.y /= trackedPoints.size();

            updateKalmanFilter(cv::Point(static_cast<int>(meanPoint.x), static_cast<int>(meanPoint.y)));
        }

        // Store the contour after processing.
        // setContour() recomputes the centroid from the contour and thereby
        // overwrites the Kalman prediction from above.
        trackedPerson.setContour(largestContour, frame);
    } else {

        // No sufficiently large contour: clear the state so that no old contour stays in effect
        isTracking = false;
        trackedPoints.clear();
        trackedPerson.setContour(std::vector<cv::Point>(), frame);
    }
}

// Samples every n-th contour point
void TrackingPipeline::extractKeypoints(const std::vector<cv::Point>& contour) {
    std::vector<cv::Point2f> contourKeypoints;
    int step = std::max(1, static_cast<int>(contour.size() / 100));
    for (size_t i = 0; i < contour.size(); i += step) {
        contourKeypoints.push_back(contour[i]);
    }
    trackedPoints = contourKeypoints;
}

// Lucas-Kanade from the previous to the current grayscale image
void TrackingPipeline::applyOpticalFlow(const cv::Mat& frame) {
    if (!prevGrayFrame.empty() && !trackedPoints.empty()) {
        std::vector<uchar> status;
        std::vector<float> err;
        cv::Mat nextGray;
        cv::cvtColor(frame, nextGray, cv::COLOR_BGR2GRAY);

        std::vector<cv::Point2f> nextPoints;
        cv::calcOpticalFlowPyrLK(prevGrayFrame, nextGray, trackedPoints, nextPoints, status, err);

        std::vector<cv::Point2f> validPoints;
        for (size_t i = 0; i < trackedPoints.size(); ++i) {
            if (status[i]) {
                validPoints.push_back(nextPoints[i]);
            }
        }

        trackedPoints = validPoints;
        prevGrayFrame = nextGray.clone();
    } else {
        // First call: only remember the grayscale image
        cv::cvtColor(frame, prevGrayFrame, cv::COLOR_BGR2GRAY);
    }
}

// Kalman step: the prediction becomes the new centroid
void TrackingPipeline::updateKalmanFilter(const cv::Point& measuredPoint) {
    cv::Mat measurement = (cv::Mat_<float>(2, 1) << measuredPoint.x, measuredPoint.y);
    // Correct with the measurement first, then predict the next step
    kalmanFilter.correct(measurement);
    cv::Mat prediction = kalmanFilter.predict();
    cv::Point predictedPoint(prediction.at<float>(0), prediction.at<float>(1));
    trackedPerson.setCentroid(predictedPoint);
}

// Entry point per frame
void TrackingPipeline::processFrame(cv::Mat& frame) {
    // The writer is opened once but never written to. It is still a
    // prerequisite: if the file cannot be opened, no tracking takes place.
    static cv::VideoWriter writer;
    static bool isWriterInitialized = false;
    const std::string outputPath = "data/output/video2.avi";

    if (!isWriterInitialized) {
        int codec = cv::VideoWriter::fourcc('M', 'J', 'P', 'G');
        double fps = 30;
        cv::Size frameSize(frame.cols, frame.rows);

        writer.open(outputPath, codec, fps, frameSize, true);
        if (!writer.isOpened()) {
            return;
        }
        isWriterInitialized = true;
    }

    detectAndTrackPersons(frame);
    visualizeResults(frame);
}

// Draws nothing: the contour is only used internally (collisions)
void TrackingPipeline::visualizeResults(cv::Mat& frame) {
    if (!isTracking) {
        return;
    }

    const std::vector<cv::Point>& contour = trackedPerson.getContour();
    if (!contour.empty()) {
        // Intentionally empty
    }
}

// Evaluation hook (currently without callers)
void TrackingPipeline::evaluateFrame(cv::Mat& frame) {
    if (!groundTruthContours.empty()) {
        evaluateTrackingResults();
    }
}

const std::vector<cv::Point>& TrackingPipeline::getTrackedContour() const {
    return trackedPerson.getContour();
}
