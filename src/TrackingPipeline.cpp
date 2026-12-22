/**
 * @file TrackingPipeline.cpp
 * @brief Single-object tracking based on the largest contour of the KNN mask.
 */
#include "TrackingPipeline.hpp"
#include <queue>
#include <fstream>
#include <cmath>
#include <numeric>

// Global variables for ground truth generation
static cv::Mat prevFrame; // Previous frame
static std::vector<std::vector<cv::Point>> groundTruthContours;

// Constructor
TrackingPipeline::TrackingPipeline()
    : trackedPerson(-1, std::vector<cv::Point>()), isTracking(false)
{
    backgroundSubtraction = BackgroundSubtractionPipeline();
    initializeKalmanFilter(); // Initialize the Kalman filter
}

// Destructor
TrackingPipeline::~TrackingPipeline() {}

// Initialize the Kalman filter
void TrackingPipeline::initializeKalmanFilter()
{
    // State (x, y, vx, vy), measurement (x, y): constant velocity model with dt = 1 frame
    kalmanFilter = cv::KalmanFilter(4, 2, 0);
    kalmanFilter.transitionMatrix = (cv::Mat_<float>(4, 4) << 1, 0, 1, 0,
                                     0, 1, 0, 1,
                                     0, 0, 1, 0,
                                     0, 0, 0, 1);
    kalmanFilter.measurementMatrix = cv::Mat::eye(2, 4, CV_32F);
    kalmanFilter.processNoiseCov = cv::Mat::eye(4, 4, CV_32F) * 1e-2;
    kalmanFilter.measurementNoiseCov = cv::Mat::eye(2, 2, CV_32F) * 1e-1;
    kalmanFilter.errorCovPost = cv::Mat::eye(4, 4, CV_32F);
}

// Compute the position error
double TrackingPipeline::computePositionError(const cv::Point &predictedCentroid, const cv::Point &groundTruthCentroid)
{
    return cv::norm(predictedCentroid - groundTruthCentroid);
}

// Compute the F-score
double TrackingPipeline::calculateFScore(double precision, double recall)
{
    return (2 * precision * recall) / (precision + recall);
}

// Evaluate the tracking
void TrackingPipeline::evaluateTrackingResults()
{
    if (groundTruthContours.empty() || trackedPerson.getContour().empty())
    {
        return;
    }

    // The reference is always the first stored contour
    // Compute the bounding boxes
    cv::Rect predictedBox = cv::boundingRect(trackedPerson.getContour());
    cv::Rect groundTruthBox = cv::boundingRect(groundTruthContours[0]);

    // Compute the centres of the bounding boxes
    cv::Point predictedCentroid((predictedBox.tl() + predictedBox.br()) / 2);
    cv::Point groundTruthCentroid((groundTruthBox.tl() + groundTruthBox.br()) / 2);

    // Compute the position error
    double pe = computePositionError(predictedCentroid, groundTruthCentroid);
    peValues.push_back(pe);

    // Compute precision, recall and F-score
    double intersectionArea = (predictedBox & groundTruthBox).area();
    double precision = intersectionArea / predictedBox.area();
    double recall = intersectionArea / groundTruthBox.area();
    double fScore = calculateFScore(precision, recall);

    // Store the results
    fScores.push_back(fScore);
}

// Generate ground truth
void TrackingPipeline::generateGroundTruth(const cv::Mat &frame)
{
    cv::Mat fgMask = applyKnn(frame);

    // Find contours
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(fgMask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    if (contours.empty())
    {
        return;
    }

    // Determine the largest valid contour
    std::vector<cv::Point> largestContour;
    double maxArea = 2000.0; // Minimum area
    for (const auto &contour : contours)
    {
        double area = cv::contourArea(contour);
        if (area > maxArea)
        {
            maxArea = area;
            largestContour = contour;
        }
    }

    if (!largestContour.empty())
    {
        groundTruthContours.push_back(largestContour);
    }
}

// Background subtraction
cv::Mat TrackingPipeline::applyKnn(const cv::Mat &frame)
{
    cv::Mat preprocessed = backgroundSubtraction.applyPreprocessing(frame);
    cv::Mat knn = backgroundSubtraction.applyKNN(preprocessed);
    return backgroundSubtraction.improveMask(knn);
}

// Per frame: mask, largest contour, keypoints, optical flow, Kalman filter.
// The only result used by the game is the contour in trackedPerson.
void TrackingPipeline::detectAndTrackPersons(const cv::Mat& frame) {

    cv::Mat fgMask = applyKnn(frame);

    // Find contours
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(fgMask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    // Determine the largest valid contour
    std::vector<cv::Point> largestContour;
    double maxArea = 2000.0; // Minimum area in pixels²; smaller contours count as noise
    for (const auto &contour : contours)
    {
        double area = cv::contourArea(contour);
        if (area > maxArea)
        {
            maxArea = area;
            largestContour = contour;
        }
    }

    if (!largestContour.empty())
    {
        isTracking = true;

        // Extract keypoints from the largest contour
        extractKeypoints(largestContour);

        // Apply optical flow to refine the keypoints
        // Note: the points come from the current frame but are passed to Lucas-Kanade
        // as positions in the previous frame.
        applyOpticalFlow(frame);

        // Update the Kalman filter and estimate the new position
        if (!trackedPoints.empty()) {

            cv::Point2f meanPoint(0, 0);
            for (const auto &point : trackedPoints)
            {
                meanPoint += point;
            }
            meanPoint.x /= trackedPoints.size();
            meanPoint.y /= trackedPoints.size();

            // Update the Kalman filter
            updateKalmanFilter(cv::Point(static_cast<int>(meanPoint.x), static_cast<int>(meanPoint.y)));
        }

        // Store the contour after processing.
        // setContour() recomputes the centroid from the contour and thereby
        // overwrites the Kalman prediction from above.
        trackedPerson.setContour(largestContour,frame);
    } else {

        // No sufficiently large contour: clear the state so that no old contour stays in effect
        isTracking = false;
        trackedPoints.clear();
        trackedPerson.setContour(std::vector<cv::Point>(), frame);
    }
}

// Extract keypoints from the contour
void TrackingPipeline::extractKeypoints(const std::vector<cv::Point> &contour)
{
    std::vector<cv::Point2f> contourKeypoints;
    int step = std::max(1, static_cast<int>(contour.size() / 100));
    for (size_t i = 0; i < contour.size(); i += step)
    {
        contourKeypoints.push_back(contour[i]);
    }
    trackedPoints = contourKeypoints;
}

// Apply optical flow
void TrackingPipeline::applyOpticalFlow(const cv::Mat &frame)
{
    if (!prevGrayFrame.empty() && !trackedPoints.empty())
    {
        std::vector<uchar> status;
        std::vector<float> err;
        cv::Mat nextGray;
        cv::cvtColor(frame, nextGray, cv::COLOR_BGR2GRAY);

        std::vector<cv::Point2f> nextPoints;
        cv::calcOpticalFlowPyrLK(prevGrayFrame, nextGray, trackedPoints, nextPoints, status, err);

        std::vector<cv::Point2f> validPoints;
        for (size_t i = 0; i < trackedPoints.size(); ++i)
        {
            if (status[i])
            {
                validPoints.push_back(nextPoints[i]);
            }
        }

        trackedPoints = validPoints;
        prevGrayFrame = nextGray.clone();
    }
    else
    {
        // First call: only remember the grayscale image
        cv::cvtColor(frame, prevGrayFrame, cv::COLOR_BGR2GRAY);
    }
}

// Update the Kalman filter
void TrackingPipeline::updateKalmanFilter(const cv::Point &measuredPoint)
{
    cv::Mat measurement = (cv::Mat_<float>(2, 1) << measuredPoint.x, measuredPoint.y);
    // Correct with the measurement first, then predict the next step
    kalmanFilter.correct(measurement);
    cv::Mat prediction = kalmanFilter.predict();
    cv::Point predictedPoint(prediction.at<float>(0), prediction.at<float>(1));
    trackedPerson.setCentroid(predictedPoint);
}

// Process a frame
void TrackingPipeline::processFrame(cv::Mat& frame) {
    // The writer is opened once but never written to. It is still a
    // prerequisite: if the file cannot be opened, no tracking takes place.
    static cv::VideoWriter writer;
    static bool isWriterInitialized = false;
    const std::string outputPath = "data/output/video2.avi";

    // Initialize the VideoWriter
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

    // Tracking and visualization logic
    
    detectAndTrackPersons(frame);
    visualizeResults(frame);
}

// No visualization any more: the contour is only used internally (collisions)
void TrackingPipeline::visualizeResults(cv::Mat &frame)
{
    if (!isTracking)
    {
        return; // No visualization if tracking is not active
    }

    // The green contour is no longer drawn
    const std::vector<cv::Point> &contour = trackedPerson.getContour();
    if (!contour.empty())
    {
        // Removed: cv::drawContours(frame, {contour}, -1, cv::Scalar(0, 255, 0), 2);
        // The contour stays available internally for tracking
    }
}

// Evaluate a frame
void TrackingPipeline::evaluateFrame(cv::Mat &frame)
{
    if (!groundTruthContours.empty())
    {
        evaluateTrackingResults();
    }
}

// Get the contour of the tracked person
const std::vector<cv::Point> &TrackingPipeline::getTrackedContour() const
{
    return trackedPerson.getContour();
}
