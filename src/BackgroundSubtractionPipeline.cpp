/**
 * @file BackgroundSubtractionPipeline.cpp
 * @brief KNN, MOG2 and min/max interval, mask post-processing, metrics and video output.
 */
#include "BackgroundSubtractionPipeline.hpp"
#include <opencv2/opencv.hpp>
#include <opencv2/bgsegm.hpp>
#include <iomanip>
#include <filesystem>

// Anonymous namespace with a helper function for console output.
namespace {
void logMessage(const std::string& message) {
    std::cout << message << std::endl;
}
} // namespace
// Constructor: initializes the background subtractors and variables
BackgroundSubtractionPipeline::BackgroundSubtractionPipeline() {
    initializeBackgroundSubtractor();
}

// Method for initializing the background subtractors
void BackgroundSubtractionPipeline::initializeBackgroundSubtractor() {

    // MOG2: Gaussian mixture model per pixel; shadows are marked with the value 127
    mog2 = cv::createBackgroundSubtractorMOG2();
    mog2->setDetectShadows(true);
    mog2->setShadowValue(127); // Set the shadow pixel value to 127
    mog2->setShadowThreshold(0.5);
    mog2->setVarThreshold(25);

    // KNN: nearest neighbours model with a short history (50 frames), adapts quickly
    knn = cv::createBackgroundSubtractorKNN();

    knn->setDetectShadows(true);
    knn->setHistory(50);
    knn->setShadowThreshold(0.5);  // Shadow sensitivity
    knn->setDist2Threshold(400.0); // Threshold for distinguishing nearby objects
    // Reset the interval model (built up in IntervalBGSubtraction)
    frameCount = 0;
    minInterval = cv::Mat();
    maxInterval = cv::Mat();
}

// Method for image preprocessing
cv::Mat BackgroundSubtractionPipeline::applyPreprocessing(const cv::Mat& frame) {
    cv::Mat processedFrame = frame.clone();
    cv::Mat grayFrame;

    // Convert to grayscale (grayFrame is not used any further)
    cv::cvtColor(processedFrame, grayFrame, cv::COLOR_BGR2GRAY);
    // Blur to reduce noise; sigma 0.2 is so small that practically nothing is smoothed
    cv::GaussianBlur(processedFrame, processedFrame, cv::Size(3, 3), 0.2);
    return processedFrame;
}

// Apply MOG2 background subtraction
cv::Mat BackgroundSubtractionPipeline::applyMixtureOfGaussians(const cv::Mat& frame) {
    cv::Mat fgMask;
    mog2->apply(frame, fgMask); // Apply MOG2 to the frame
    // Remove shadows: keep only foreground pixels (255)
    cv::threshold(fgMask, fgMask, 127, 255, cv::THRESH_BINARY);
    return fgMask;
}

// Apply KNN background subtraction
cv::Mat BackgroundSubtractionPipeline::applyKNN(const cv::Mat& frame) {
    cv::Mat fgMask, fgMaskWithoutShadows, edges, combinedMask;

    // Apply KNN to the frame
    knn->apply(frame, fgMask);

    // Remove shadows (pixel values below 200 are ignored)
    cv::threshold(fgMask, fgMaskWithoutShadows, 200, 255, cv::THRESH_BINARY);

    // Edge extraction with Canny, limited to the FG mask
    cv::Mat gray;
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);       // Create the grayscale image
    cv::Canny(gray, edges, 50, 150);                     // Detect Canny edges
    cv::bitwise_and(edges, fgMaskWithoutShadows, edges); // Extract the edges inside the mask

    // Combine the FG mask with the edges.
    // Note: after the bitwise_and the edges lie completely inside the mask,
    // so combinedMask is identical to fgMaskWithoutShadows.
    cv::bitwise_or(fgMaskWithoutShadows, edges, combinedMask);

    return combinedMask;
}

// Method for improving the mask
cv::Mat BackgroundSubtractionPipeline::improveMask(const cv::Mat& inputMask) {
    cv::Mat grayMask, improvedMask;
    // Order: binarize, remove outliers, enlarge areas, close holes,
    // remove the remaining noise.
    // If the input mask has 3 channels, convert it to grayscale
    if (inputMask.channels() == 3) {
        cv::cvtColor(inputMask, grayMask, cv::COLOR_BGR2GRAY);
    } else {
        grayMask = inputMask.clone();
    }

    // Binarize the mask
    cv::threshold(grayMask, improvedMask, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);

    // Median filter for smoothing and noise reduction
    cv::medianBlur(improvedMask, improvedMask, 5);

    // Structuring element for the morphological operations
    cv::Mat element = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(5, 5));
    // Dilation to capture object edges
    cv::dilate(improvedMask, improvedMask, element, cv::Point(-1, -1), 1);
    // Close and open operations for further smoothing
    cv::morphologyEx(improvedMask, improvedMask, cv::MORPH_CLOSE, element);
    cv::morphologyEx(improvedMask, improvedMask, cv::MORPH_OPEN, element);

    return improvedMask;
}

// Method for creating a custom background subtraction mask
cv::Mat BackgroundSubtractionPipeline::IntervalBGSubtraction(const cv::Mat& frame) {
    if (frame.channels() != 3) {
        std::cerr << "Error: Expected a 3-channel frame." << std::endl;
        return cv::Mat();
    }

    // Initialize the background intervals if not done yet
    if (frameCount == 0 || minInterval.empty() || maxInterval.empty() || frame.size() != minInterval.size()) {
        minInterval = frame.clone();
        maxInterval = frame.clone();
        frameCount = 0;
    }

    // Learning phase: build up the intervals over the first 40 frames
    if (frameCount < 40) {
        for (int y = 0; y < frame.rows; y++) {
            for (int x = 0; x < frame.cols; x++) {
                cv::Vec3b currentPixel = frame.at<cv::Vec3b>(y, x);
                cv::Vec3b& minPixel = minInterval.at<cv::Vec3b>(y, x);
                cv::Vec3b& maxPixel = maxInterval.at<cv::Vec3b>(y, x);

                // Update the minimum and maximum pixel values
                for (int c = 0; c < 3; c++) {
                    minPixel[c] = std::min(minPixel[c], currentPixel[c]);
                    maxPixel[c] = std::max(maxPixel[c], currentPixel[c]);
                }
            }
        }
        frameCount++;
        return cv::Mat::zeros(frame.size(), CV_8UC1); // Return an empty mask until the setup is complete
    } else {
        cv::Mat fgMask = cv::Mat::zeros(frame.size(), CV_8UC1);
        cv::Mat shadowMask = cv::Mat::zeros(frame.size(), CV_8UC1);
        // Tolerance around the interval; frameCount stays at 40 after the learning phase, hence 4
        int tolerance = std::min(10, frameCount / 10); // Tolerance value for adjustment
        const float shadowThreshold = 0.5;

        for (int y = 0; y < frame.rows; y++) {
            for (int x = 0; x < frame.cols; x++) {
                cv::Vec3b currentPixel = frame.at<cv::Vec3b>(y, x);
                cv::Vec3b minPixel = minInterval.at<cv::Vec3b>(y, x);
                cv::Vec3b maxPixel = maxInterval.at<cv::Vec3b>(y, x);

                // Shadow: a channel is darker than the learned minimum, but still
                // at least half as bright
                bool isForeground = false;
                bool isShadow = false;
                for (int c = 0; c < 3; c++) {
                    if (currentPixel[c] < minPixel[c] - tolerance || currentPixel[c] > maxPixel[c] + tolerance) {
                        isForeground = true;
                    }
                    if (currentPixel[c] >= minPixel[c] * shadowThreshold && currentPixel[c] < minPixel[c]) {
                        isShadow = true;
                    }
                }

                // Set the pixel values in the mask according to the background or shadow category
                if (isForeground && !isShadow) {
                    fgMask.at<uchar>(y, x) = 255;
                } else if (isShadow) {
                    shadowMask.at<uchar>(y, x) = 127;
                }
            }
        }

        fgMask.setTo(0, shadowMask);
        return fgMask;
    }
}

// Loads the first frame of a video as ground truth mask
cv::Mat BackgroundSubtractionPipeline::loadFirstFrameAsGroundTruth(const std::string& videoPath) {
    cv::VideoCapture capture(videoPath);
    if (!capture.isOpened()) {
        std::cerr << "Error: could not load the video!" << std::endl;
        return cv::Mat();
    }

    cv::Mat firstFrame;
    capture >> firstFrame;
    if (firstFrame.empty()) {
        std::cerr << "Error: could not load the first frame!" << std::endl;
        return cv::Mat();
    }

    // Convert to grayscale and binarize for ground truth
    // (Otsu on the image itself, no manual annotation)
    if (firstFrame.channels() == 3) {
        cv::cvtColor(firstFrame, firstFrame, cv::COLOR_BGR2GRAY);
    }
    cv::Mat firstFrameBinary;
    cv::threshold(firstFrame, firstFrameBinary, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
    return firstFrameBinary;
}

// Saves the first frame of a video as a PNG image
void BackgroundSubtractionPipeline::saveFirstFrameAsPNG(const std::string& videoPath, const std::string& outputPath) {
    cv::VideoCapture cap(videoPath);
    if (!cap.isOpened()) {
        std::cerr << "Failed to open the video." << std::endl;
        return;
    }

    cv::Mat firstFrame;
    if (cap.read(firstFrame)) {
        std::filesystem::create_directories(outputPath); // Make sure the output folder exists
        std::string filename = outputPath + "/first_frame.png";
        if (cv::imwrite(filename, firstFrame)) {
            logMessage("The first frame was saved successfully.");
        } else {
            std::cerr << "Failed to save the frame." << std::endl;
        }
    } else {
        std::cerr << "Failed to read the first frame." << std::endl;
    }
    cap.release();
}

// Computes the metrics for evaluating the mask accuracy
Metrics BackgroundSubtractionPipeline::calculateMetrics(const cv::Mat& predictedMask, const cv::Mat& groundTruthMask) {
    cv::Mat binarizedPredictedMask, binarizedGroundTruthMask;
    // Binarize the masks if necessary
    cv::threshold(predictedMask, binarizedPredictedMask, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
    cv::threshold(groundTruthMask, binarizedGroundTruthMask, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);

    // Compute true positives, false positives, false negatives and true negatives
    double tp = cv::countNonZero(binarizedPredictedMask & binarizedGroundTruthMask);
    double fp = cv::countNonZero(binarizedPredictedMask & ~binarizedGroundTruthMask);
    double fn = cv::countNonZero(~binarizedPredictedMask & binarizedGroundTruthMask);
    double tn = cv::countNonZero(~binarizedPredictedMask & ~binarizedGroundTruthMask);

    // Compute the evaluation metrics
    double precision = tp / (tp + fp + 1e-6);
    double recall = tp / (tp + fn + 1e-6);
    double f1 = 2 * (precision * recall) / (precision + recall + 1e-6);
    double accuracy = (tp + tn) / (tp + tn + fp + fn + 1e-6);
    double iou = tp / (tp + fp + fn + 1e-6);

    return {precision, recall, f1, accuracy, iou};
}

// Prints the computed metrics for the different background subtraction methods
void BackgroundSubtractionPipeline::displayMetricsForMethods(const cv::Mat& frame, const cv::Mat& groundTruthMask) {

    cv::Mat knnMask = applyKNN(frame);
    cv::Mat mog2Mask = applyMixtureOfGaussians(frame);
    cv::Mat intervalMask = IntervalBGSubtraction(frame);

    cv::Mat improvedMogMask = improveMask(mog2Mask);
    cv::Mat improvedKnnMask = improveMask(knnMask);
    cv::Mat improvedintervalMask = improveMask(intervalMask);

    Metrics knnMetrics = calculateMetrics(improvedKnnMask, groundTruthMask);
    Metrics mog2Metrics = calculateMetrics(improvedMogMask, groundTruthMask);
    Metrics IntervalMetrics = calculateMetrics(improvedintervalMask, groundTruthMask);

    std::cout << std::fixed << std::setprecision(4);
    std::cout << "KNN - Precision: " << knnMetrics.precision << ", Recall: " << knnMetrics.recall
              << ", F1-Score: " << knnMetrics.f1 << ", Accuracy: " << knnMetrics.accuracy << ", IoU: " << knnMetrics.iou
              << std::endl;

    std::cout << "MOG2 - Precision: " << mog2Metrics.precision << ", Recall: " << mog2Metrics.recall
              << ", F1-Score: " << mog2Metrics.f1 << ", Accuracy: " << mog2Metrics.accuracy
              << ", IoU: " << mog2Metrics.iou << std::endl;

    std::cout << "Interval - Precision: " << IntervalMetrics.precision << ", Recall: " << IntervalMetrics.recall
              << ", F1-Score: " << IntervalMetrics.f1 << ", Accuracy: " << IntervalMetrics.accuracy
              << ", IoU: " << IntervalMetrics.iou << std::endl;
}

// Saves the background subtraction masks to videos and shows the metrics
void BackgroundSubtractionPipeline::saveBackgroundSubtractionResults(const cv::Mat& frame,
                                                                     const cv::Mat& groundTruthMask) {
    // All three methods run on the same preprocessed image.
    // groundTruthMask is not used here.
    cv::Mat pocessedFrame = applyPreprocessing(frame);

    cv::Mat knnMask = applyKNN(pocessedFrame);
    cv::Mat mog2Mask = applyMixtureOfGaussians(pocessedFrame);
    cv::Mat IntervalMask = IntervalBGSubtraction(pocessedFrame);

    cv::Mat improvedMogMask = improveMask(mog2Mask);
    cv::Mat improvedKnnMask = improveMask(knnMask);
    cv::Mat improvedIntervalMask = improveMask(IntervalMask);

    outputVideoMOG2.write(improvedMogMask); // Write to the MOG2 video
    outputVideoKNN.write(improvedKnnMask);  // Write to the KNN video
    // outputVideoCodebook.write(improvedIntervalMask); // Write to the Codebook video

    cv::waitKey(1); //Short delay for display
}

// Opens the output videos. The folder is not created; if it is missing, the writers stay closed.
void BackgroundSubtractionPipeline::initializeVideoWriters(const std::string& outputDirectory, cv::VideoCapture& cap) {
    int frameWidth = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_WIDTH));
    int frameHeight = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_HEIGHT));
    cv::Size frameSize(frameWidth, frameHeight);

    // Direct initialization of the VideoWriter objects
    outputVideoMOG2 = cv::VideoWriter(outputDirectory + "/MOG2IMPROVED.avi",
                                      cv::VideoWriter::fourcc('M', 'J', 'P', 'G'), 30, frameSize, false);
    outputVideoKNN = cv::VideoWriter(outputDirectory + "/KNNIMPROVED.avi", cv::VideoWriter::fourcc('M', 'J', 'P', 'G'),
                                     30, frameSize, false);
    outputVideoCodebook = cv::VideoWriter(outputDirectory + "/CodebookIMPROVED.avi",
                                          cv::VideoWriter::fourcc('M', 'J', 'P', 'G'), 30, frameSize, false);
    logMessage("Creating videos ...");
}

// Closes all output videos
void BackgroundSubtractionPipeline::releaseVideoWriters() {
    outputVideoMOG2.release();
    outputVideoKNN.release();
    outputVideoCodebook.release();
}
// Helper function for evaluation with video files (currently without callers)
bool BackgroundSubtractionPipeline::initializeVideoAndLoadGroundTruth(const std::string& videoPath,
                                                                      cv::VideoCapture& cap, cv::Mat& groundTruthMask,
                                                                      const std::string& outputPath) {
    // Open and check the video source
    cap.open(videoPath);
    if (!cap.isOpened()) {
        std::cerr << "Failed to open the video source!" << std::endl;
        return false;
    }

    // Load the ground truth mask
    groundTruthMask = loadFirstFrameAsGroundTruth(videoPath);
    if (groundTruthMask.empty()) {
        std::cerr << "Error: could not load the reference image!" << std::endl;
        return false;
    }

    // Save the ground truth mask as PNG if requested
    saveFirstFrameAsPNG(videoPath, outputPath);

    return true;
}
