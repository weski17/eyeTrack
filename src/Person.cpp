/**
 * @file Person.cpp
 * @brief Implementation of the Person class for tracking individual persons.
 *
 * This file contains the implementation of the Person class, which manages properties such as
 * contour, bounding box, centroid, keypoints and HSV histogram. It provides
 * methods for computing properties, extracting keypoints and computing
 * HSV histograms.
 */

#include "Person.hpp"
#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/features2d.hpp>

// Default constructor
/**
 * @brief Default constructor of the Person class.
 *
 * Initializes a person with default values. The ID is set to -1 and all
 * numeric properties are set to 0. The centroid is set to the point (0,0).
 */
Person::Person() 
    : id(-1), 
      centroid(cv::Point(0, 0)), 
      area(0.0), 
      aspectRatio(0.0), 
      compactness(0.0) {}

// Constructor with ID and contour
/**
 * @brief Constructor of the Person class with ID and contour.
 *
 * Initializes a person with a unique ID and a given contour.
 * Then computes the dependent properties such as area, bounding box, centroid,
 * aspect ratio and compactness.
 *
 * @param id Unique ID of the person.
 * @param contour Contour of the person as a vector of points.
 */
Person::Person(int id, const std::vector<cv::Point>& contour) 
    : id(id), 
      contour(contour) {
    calculateProperties();
}

// Destructor
/**
 * @brief Destructor of the Person class.
 *
 * Releases all resources used by the Person class.
 */
Person::~Person() {}

// Getters and setters

/**
 * @brief Returns the ID of the person.
 * @return The unique ID of the person.
 */
int Person::getId() const {
    return id;
}

/**
 * @brief Sets the ID of the person.
 * @param id The unique ID to assign to the person.
 */
void Person::setId(int id) {
    this->id = id;
}

/**
 * @brief Returns the contour of the person.
 * @return A reference to the vector of points that define the contour.
 */
const std::vector<cv::Point>& Person::getContour() const {
    return contour;
}

/**
 * @brief Sets the contour of the person and computes dependent properties.
 *
 * Updates the contour of the person and then computes the
 * dependent properties such as area, bounding box, centroid, aspect ratio
 * and compactness. In addition, the HSV histogram is computed from the current
 * frame.
 *
 * @param contour New contour of the person as a vector of points.
 * @param frame Current video frame used for computing the histogram.
 */
void Person::setContour(const std::vector<cv::Point>& contour, const cv::Mat& frame) {
    this->contour = contour;
    calculateProperties();
    computeHsvHistogram(frame);
}

/**
 * @brief Returns the centroid of the person.
 * @return The centroid of the person as cv::Point.
 */
cv::Point Person::getCentroid() const {
    return centroid;
}

/**
 * @brief Sets the centroid of the person.
 * @param centroid The new centroid as cv::Point.
 */
void Person::setCentroid(const cv::Point& centroid) {
    this->centroid = centroid;
}

/**
 * @brief Returns the bounding box of the contour.
 * @return The bounding box as cv::Rect.
 */
cv::Rect Person::getBoundingBox() const {
    return boundingBox;
}

/**
 * @brief Returns the area of the contour.
 * @return The area of the contour as double.
 */
double Person::getArea() const {
    return area;
}

/**
 * @brief Returns the aspect ratio (width/height) of the bounding box.
 * @return The aspect ratio as double.
 */
double Person::getAspectRatio() const {
    return aspectRatio;
}

/**
 * @brief Returns the compactness of the contour.
 * @return The compactness as double.
 */
double Person::getCompactness() const {
    return compactness;
}

/**
 * @brief Returns the keypoints of the contour.
 * @return A reference to the vector of keypoints.
 */
const std::vector<cv::KeyPoint>& Person::getKeypoints() const {
    return keypoints;
}

/**
 * @brief Sets the keypoints of the contour.
 * @param keypoints The vector of keypoints to assign to the contour.
 */
void Person::setKeypoints(const std::vector<cv::KeyPoint>& keypoints) {
    this->keypoints = keypoints;
}

/**
 * @brief Returns the tracked points of the person.
 * @return A reference to the vector of tracked points as cv::Point2f.
 */
const std::vector<cv::Point2f>& Person::getTrackedPoints() const {
    return trackedPoints;
}

/**
 * @brief Sets the tracked points of the person.
 * @param points The vector of points to be tracked.
 */
void Person::setTrackedPoints(const std::vector<cv::Point2f>& points) {
    trackedPoints = points;
}

/**
 * @brief Returns the HSV histogram of the person.
 * @return The HSV histogram as cv::Mat.
 */
cv::Mat Person::getHsvHistogram() const {
    return hsvHistogram;
}

/**
 * @brief Sets the HSV histogram of the person.
 * @param histogram The HSV histogram to assign to the person.
 */
void Person::setHsvHistogram(const cv::Mat& histogram) {
    hsvHistogram = histogram;
}

// Compute properties

/**
 * @brief Computes the properties of the contour (area, bounding box, centroid, aspect ratio, compactness).
 *
 * This method computes the area of the contour, the bounding box, the centroid,
 * the aspect ratio (width/height) and the compactness (4π * area / perimeter²) of the contour.
 * It is called whenever the contour is set or updated.
 */
void Person::calculateProperties() {
    if (contour.empty()) return;

    // Compute the area
    area = cv::contourArea(contour);

    // Compute the bounding box
    boundingBox = cv::boundingRect(contour);

    // Compute the centroid
    cv::Moments moments = cv::moments(contour);
    if (moments.m00 != 0) {
        centroid = cv::Point(static_cast<int>(moments.m10 / moments.m00),
                             static_cast<int>(moments.m01 / moments.m00));
    } else {
        centroid = cv::Point(0, 0);
    }

    // Aspect ratio (width/height)
    if (boundingBox.height != 0) {
        aspectRatio = static_cast<double>(boundingBox.width) / boundingBox.height;
    } else {
        aspectRatio = 0.0;
    }

    // Compactness (4π * area / perimeter²)
    double perimeter = cv::arcLength(contour, true);
    if (perimeter != 0) {
        compactness = (4 * CV_PI * area) / (perimeter * perimeter);
    } else {
        compactness = 0.0;
    }
}

// Extract keypoints

/**
 * @brief Extracts keypoints based on the contour.
 *
 * This method extracts keypoints from the contour of the person. It picks points at regular
 * intervals along the contour to ensure an even distribution of the keypoints.
 * Only keypoints (for display) is filled, not trackedPoints (for optical flow).
 *
 * @param contour The contour of the person as a vector of points.
 */
void Person::extractKeypoints(const std::vector<cv::Point>& contour) {
    std::vector<cv::KeyPoint> contourKeypoints;
    int step = std::max(1, static_cast<int>(contour.size() / 100)); // Determine the step size
    for (size_t i = 0; i < contour.size(); i += step) {
        cv::Point2f pt = contour[i];
        cv::KeyPoint keyPoint(pt, 2.0f); // Create a KeyPoint with a size of 2.0
        contourKeypoints.push_back(keyPoint);
    }
    keypoints = contourKeypoints; // Store the extracted keypoints
}

/**
 * @brief Computes the HSV histogram of the contour within a frame.
 *
 * This method extracts the region of interest (ROI) based on the bounding box of the contour,
 * converts it to the HSV colour space and computes the 2D histogram of the hue and saturation channels.
 * Then the histogram is normalized.
 *
 * @param frame The current video frame used for computing the histogram.
 */
void Person::computeHsvHistogram(const cv::Mat& frame) {
    if (boundingBox.area() == 0 || frame.empty()) return;

    cv::Mat roi = frame(boundingBox);
    cv::Mat hsv;
    cv::cvtColor(roi, hsv, cv::COLOR_BGR2HSV);

    int hBins = 50, sBins = 60;
    int histSize[] = {hBins, sBins};

    float hRanges[] = {0, 180};
    float sRanges[] = {0, 256};
    const float* ranges[] = {hRanges, sRanges};

    int channels[] = {0, 1};

    cv::calcHist(&hsv, 1, channels, cv::Mat(), hsvHistogram, 2, histSize, ranges, true, false);
    cv::normalize(hsvHistogram, hsvHistogram, 0, 255, cv::NORM_MINMAX);
}
