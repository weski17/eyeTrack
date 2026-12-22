/**
 * @file BackgroundSubtractionPipeline.hpp
 * @brief Background subtraction with three methods (KNN, MOG2, min/max interval),
 *        mask post-processing and metrics.
 *
 * The class is used in two places: in the menu item "BG Subtraction" (writes
 * the masks as videos) and in TrackingPipeline, which only uses preprocessing,
 * KNN and improveMask(). Details: docs/ALGORITHMS.md.
 */
#ifndef BACKGROUNDSUBTRACTIONPIPELINE_HPP
#define BACKGROUNDSUBTRACTIONPIPELINE_HPP

#include <opencv2/opencv.hpp>
#include <opencv2/bgsegm.hpp>
#include <iostream>

/**
 * @struct Metrics
 * @brief Pixel-wise quality measures of a foreground mask against a reference mask.
 */
struct Metrics {
    double precision; ///< Precision of the prediction
    double recall;    ///< Recall (hit rate)
    double f1;        ///< F1 score (harmonic mean of precision and recall)
    double accuracy;  ///< Accuracy
    double iou;       ///< Intersection over Union (IoU) for the overlap
};

/**
 * @class BackgroundSubtractionPipeline
 * @brief Separates moving foreground from the background and returns binary masks.
 */
class BackgroundSubtractionPipeline {
public:
    BackgroundSubtractionPipeline(); ///< Constructor: initializes the background subtractors and other variables

    /**
     * @brief Creates the MOG2 and KNN subtractors with their parameters and resets the interval model.
     */
    void initializeBackgroundSubtractor();

    /**
     * @brief Preprocessing: 3x3 Gaussian blur (sigma 0.2) on the BGR image.
     * @param frame Input image in BGR format
     * @return Preprocessed image in BGR format
     * @note With such a small sigma the filter practically does not change 8-bit images.
     */
    cv::Mat applyPreprocessing(const cv::Mat& frame);

    /**
     * @brief Applies the MOG2 algorithm (Mixture of Gaussians) to the input image.
     * @param frame Input image in BGR format
     * @return Binary mask representing the foreground (shadow pixels removed)
     */
    cv::Mat applyMixtureOfGaussians(const cv::Mat& frame);

    /**
     * @brief Applies the KNN algorithm to the input image.
     * @param frame Input image in BGR format
     * @return Binary mask representing the foreground (shadow pixels removed)
     */
    cv::Mat applyKNN(const cv::Mat& frame);

    /**
     * @brief Custom method: min/max interval per pixel and colour channel.
     *
     * The first 40 frames build up the interval (return value: empty mask). After that,
     * a pixel is foreground if one channel lies outside the interval widened by a tolerance
     * and the pixel is not classified as shadow.
     *
     * @param frame Input image in BGR format (3 channels)
     * @return Binary mask; empty cv::Mat if the image does not have 3 channels
     */
    cv::Mat IntervalBGSubtraction(const cv::Mat& frame);

    /**
     * @brief Smooths a mask: Otsu threshold, median, dilation, closing, opening.
     * @param inputMask Binary mask to be improved
     * @return Improved binary mask
     */
    cv::Mat improveMask(const cv::Mat& inputMask);

    /**
     * @brief Loads the first frame of a video and binarizes it with Otsu as a reference mask.
     * @param videoPath File path of the video
     * @return Binary mask; empty on errors
     */
    cv::Mat loadFirstFrameAsGroundTruth(const std::string& videoPath);

    /**
     * @brief Computes metrics for evaluating the accuracy of the masks.
     * @param predictedMask Mask computed by background subtraction
     * @param groundTruthMask Ground truth mask for the evaluation
     * @return Struct with the computed metrics
     */
    Metrics calculateMetrics(const cv::Mat& predictedMask, const cv::Mat& groundTruthMask);

    /**
     * @brief Computes metrics for KNN, MOG2 and the interval method and prints them to the console.
     * @param frame Input frame in BGR format
     * @param groundTruthMask The ground truth mask for the evaluation
     * @note Currently not called from anywhere in the program.
     */
    void displayMetricsForMethods(const cv::Mat& frame, const cv::Mat& groundTruthMask);

    /**
     * @brief Computes the three masks of a frame and writes KNN and MOG2 to the videos.
     * @param frame Input frame in BGR format
     * @param groundTruthMask Currently not evaluated (no metrics are computed)
     */
    void saveBackgroundSubtractionResults(const cv::Mat& frame, const cv::Mat& groundTruthMask);

    /**
     * @brief Saves the first frame of a video as a PNG image file.
     * @param videoPath Path to the video
     * @param outputPath Path to the directory for the image (created if necessary)
     */
    void saveFirstFrameAsPNG(const std::string& videoPath, const std::string& outputPath);

    /**
     * @brief Opens the three MJPG VideoWriters (MOG2, KNN, Codebook) at camera resolution with 30 FPS.
     * @param outputDirectory Directory for the video output; must already exist
     * @param cap VideoCapture object representing the input source
     */
    void initializeVideoWriters(const std::string& outputDirectory, cv::VideoCapture& cap);

    /**
     * @brief Releases the VideoWriter resources.
     */
    void releaseVideoWriters();

    /**
     * @brief Initializes the video source and loads the ground truth mask.
     * @param videoPath Path to the video
     * @param cap VideoCapture object
     * @param groundTruthMask Reference to the ground truth mask
     * @param outputPath Path for the output
     * @return Success (true) or failure (false) of the initialization
     */
    bool initializeVideoAndLoadGroundTruth(const std::string& videoPath, cv::VideoCapture& cap,
                                           cv::Mat& groundTruthMask, const std::string& outputPath);

private:
    cv::VideoWriter outputVideoMOG2;     ///< VideoWriter for MOG2 results
    cv::VideoWriter outputVideoKNN;      ///< VideoWriter for KNN results
    cv::VideoWriter outputVideoCodebook; ///< VideoWriter for the interval method (opened, but never written to)

    cv::Ptr<cv::BackgroundSubtractorMOG2> mog2; ///< MOG2 algorithm for background subtraction
    cv::Ptr<cv::BackgroundSubtractorKNN> knn;   ///< KNN algorithm for background subtraction

    cv::Mat minInterval; ///< Minimum of the interval for the background model
    cv::Mat maxInterval; ///< Maximum of the interval for the background model
    int frameCount;      ///< Counter of the learning frames of the interval model (stops at 40)
};

#endif // BACKGROUNDSUBTRACTIONPIPELINE_HPP
