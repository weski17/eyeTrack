/**
 * @file TrackingPipeline.hpp
 * @brief Single-object tracking: KNN mask, largest contour, keypoints, optical flow, Kalman filter.
 *
 * Single Mode (GameLogic) only uses the contour from getTrackedContour().
 * Details and known limitations: docs/ALGORITHMS.md.
 */
#ifndef TRACKING_PIPELINE_HPP
#define TRACKING_PIPELINE_HPP

#include <opencv2/opencv.hpp>
#include <vector>
#include <string>
#include <nlohmann/json.hpp>
#include "BackgroundSubtractionPipeline.hpp"
#include "Person.hpp"

/**
 * @class TrackingPipeline
 * @brief Tracks the largest moving contour (one person) in each frame.
 */
class TrackingPipeline {
public:
    /**
     * @brief Constructor of the class.
     */
    TrackingPipeline();

    /**
     * @brief Destructor of the class.
     */
    ~TrackingPipeline();

    /**
     * @brief Processes a single frame: detect the person and update the state.
     * @param frame The frame to process.
     * @note On the first call data/output/video2.avi is opened. If that fails
     *       (e.g. because the folder is missing), the method returns without tracking.
     *       Frames are currently not written to this file.
     */
    void processFrame(cv::Mat& frame);

    /**
     * @brief Remembers the largest KNN contour of a frame as a reference for the evaluation.
     * @param frame Input frame for creating the ground truth.
     * @note Currently not called anywhere; this is not manually annotated ground truth.
     */
    void generateGroundTruth(const cv::Mat& frame);

    /**
     * @brief Returns the contour of the currently tracked person.
     * @return Contour of the person as a vector of points.
     */
    const std::vector<cv::Point>& getTrackedContour() const;

    /**
     * @brief Preprocessing, KNN subtraction and improveMask() in one step.
     * @param frame Input frame.
     * @return Binary foreground mask. Multi Mode uses this method as well.
     */
    cv::Mat applyKnn(const cv::Mat& frame);

private:
    /**
     * @brief Detects and tracks persons in the frame.
     * @param frame Input frame.
     */
    void detectAndTrackPersons(const cv::Mat& frame);

    /**
     * @brief Initializes the Kalman filter.
     */
    void initializeKalmanFilter();

    /**
     * @brief Copies every n-th contour point (n = max(1, number of points/100)) into trackedPoints.
     * @param contour Input contour.
     */
    void extractKeypoints(const std::vector<cv::Point>& contour);

    /**
     * @brief Moves trackedPoints with Lucas-Kanade from the previous to the current grayscale image.
     * @param frame Input frame.
     */
    void applyOpticalFlow(const cv::Mat& frame);

    /**
     * @brief Corrects the Kalman filter with the measurement and sets the centroid to the prediction.
     * @param measuredPoint Measured point.
     */
    void updateKalmanFilter(const cv::Point& measuredPoint);

    /**
     * @brief Compares the bounding box of the person with the first reference contour (position error, F-score).
     *        Only called by evaluateFrame(), which itself is not called anywhere.
     */
    void evaluateTrackingResults();

    /**
     * @brief Computes the position deviation.
     * @param predictedCentroid Predicted centroid.
     * @param groundTruthCentroid Ground truth centroid.
     * @return Position deviation.
     */
    double computePositionError(const cv::Point& predictedCentroid, const cv::Point& groundTruthCentroid);

    /**
     * @brief Computes the F-score.
     * @param precision Precision.
     * @param recall Recall.
     * @return F-score.
     */
    double calculateFScore(double precision, double recall);

    /**
     * @brief Placeholder: drawing of the contour was removed, the method draws nothing.
     * @param frame The frame to visualize.
     */
    void visualizeResults(cv::Mat& frame);

    /**
     * @brief Evaluates the current frame.
     * @param frame Input frame.
     */
    void evaluateFrame(cv::Mat& frame);

    BackgroundSubtractionPipeline backgroundSubtraction; ///< Pipeline for background subtraction.
    Person trackedPerson;                                ///< Tracked person.
    cv::KalmanFilter kalmanFilter;                       ///< Kalman filter for tracking.
    cv::Mat prevGrayFrame;                               ///< Previous grayscale frame.
    std::vector<cv::Point2f> groundingtruth;             ///< Ground truth points.
    std::vector<cv::Point2f> trackedPoints;              ///< Tracked points.
    bool isTracking;                                     ///< Status whether tracking is active.

    std::vector<double> fScores;  ///< List of F-scores.
    std::vector<double> peValues; ///< List of position deviations.
};

#endif // TRACKING_PIPELINE_HPP
