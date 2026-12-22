/**
 * @file Person.hpp
 * @brief Header file of the Person class with properties and methods for tracking individual persons.
 *
 * This class stores information about the contour, bounding box, keypoints and other properties of an object
 * that is being tracked. It provides methods for feature extraction and for managing these properties.
 */

#ifndef PERSON_HPP
#define PERSON_HPP

#include <vector>
#include <opencv2/opencv.hpp>

/**
 * @class Person
 * @brief Represents a person to be tracked, with its features and analysis methods.
 */
class Person {
private:
    int id;                                 ///< Unique ID of the track.
    std::vector<cv::Point> contour;         ///< Contour of the object.
    cv::Point centroid;                     ///< Centroid of the object.
    cv::Rect boundingBox;                   ///< Bounding box of the contour.
    double area;                            ///< Area of the contour.
    double aspectRatio;                     ///< Width-to-height ratio of the bounding box.
    double compactness;                     ///< Compactness of the contour as a shape parameter.
    std::vector<cv::KeyPoint> keypoints;    ///< Keypoints of the contour.
    cv::Mat hsvHistogram;                   ///< HSV histogram for colour features.
    std::vector<cv::Point2f> trackedPoints; ///< Tracked points for optical flow.

public:
    /**
     * @brief Creates an empty person with ID -1, centroid (0, 0) and all shape values 0.
     */
    Person();

    /**
     * @brief Creates a person from a contour and computes its shape properties.
     * @param id Unique ID of the track.
     * @param contour Contour of the object.
     */
    Person(int id, const std::vector<cv::Point>& contour);

    /**
     * @brief Destructor.
     */
    ~Person();

    // Getters and setters
    /**
     * @brief Returns the ID of the person.
     * @return ID of the person.
     */
    int getId() const;

    /**
     * @brief Sets the ID of the person.
     * @param id Unique ID of the track.
     */
    void setId(int id);

    /**
     * @brief Returns the contour of the object.
     * @return Vector of the points that define the contour.
     */
    const std::vector<cv::Point>& getContour() const;

    /**
     * @brief Sets the contour and updates the shape properties and the HSV histogram.
     * @param contour Vector of the points that define the contour.
     * @param frame The current video frame.
     */
    void setContour(const std::vector<cv::Point>& contour, const cv::Mat& frame);

    /**
     * @brief Returns the centroid of the object.
     * @return Centroid of the contour.
     */
    cv::Point getCentroid() const;

    /**
     * @brief Sets the centroid of the object.
     * @param centroid The centroid of the contour.
     */
    void setCentroid(const cv::Point& centroid);

    /**
     * @brief Returns the bounding box of the contour.
     * @return Rectangle enclosing the contour.
     */
    cv::Rect getBoundingBox() const;

    /**
     * @brief Returns the area of the contour.
     * @return Area of the contour.
     */
    double getArea() const;

    /**
     * @brief Returns the width-to-height ratio of the bounding box.
     * @return Aspect ratio of the bounding box.
     */
    double getAspectRatio() const;

    /**
     * @brief Returns the compactness of the contour.
     * @return Compactness value of the contour.
     */
    double getCompactness() const;

    /**
     * @brief Returns the keypoints of the contour.
     * @return Vector of the keypoints.
     */
    const std::vector<cv::KeyPoint>& getKeypoints() const;

    /**
     * @brief Sets the keypoints of the contour.
     * @param keypoints Vector of the keypoints.
     */
    void setKeypoints(const std::vector<cv::KeyPoint>& keypoints);

    /**
     * @brief Returns the tracked points.
     * @return Vector of the tracked points.
     */
    const std::vector<cv::Point2f>& getTrackedPoints() const;

    /**
     * @brief Sets the tracked points.
     * @param points Vector of the tracked points.
     */
    void setTrackedPoints(const std::vector<cv::Point2f>& points);

    /**
     * @brief Returns the HSV histogram.
     * @return HSV histogram of the contour.
     */
    cv::Mat getHsvHistogram() const;

    /**
     * @brief Sets the HSV histogram.
     * @param histogram The HSV histogram.
     */
    void setHsvHistogram(const cv::Mat& histogram);

    // Feature extraction methods
    /**
     * @brief Computes area, bounding box, centroid, aspect ratio and compactness (4π·area / perimeter²).
     */
    void calculateProperties();

    /**
     * @brief Extracts keypoints based on the contour.
     *        Fills only keypoints (for display), not trackedPoints (for optical flow).
     * @param contour Vector of the points that define the contour.
     */
    void extractKeypoints(const std::vector<cv::Point>& contour);

    /**
     * @brief Computes the HSV histogram of the contour.
     * @param frame The current video frame.
     */
    void computeHsvHistogram(const cv::Mat& frame);
};

#endif // PERSON_HPP
