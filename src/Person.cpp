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

// Construction
Person::Person() : id(-1), centroid(cv::Point(0, 0)), area(0.0), aspectRatio(0.0), compactness(0.0) {}

Person::Person(int id, const std::vector<cv::Point>& contour) : id(id), contour(contour) {
    calculateProperties();
}

Person::~Person() {}

// Getters and setters

int Person::getId() const {
    return id;
}

void Person::setId(int id) {
    this->id = id;
}

const std::vector<cv::Point>& Person::getContour() const {
    return contour;
}

void Person::setContour(const std::vector<cv::Point>& contour, const cv::Mat& frame) {
    this->contour = contour;
    calculateProperties();
    computeHsvHistogram(frame);
}

cv::Point Person::getCentroid() const {
    return centroid;
}

void Person::setCentroid(const cv::Point& centroid) {
    this->centroid = centroid;
}

cv::Rect Person::getBoundingBox() const {
    return boundingBox;
}

double Person::getArea() const {
    return area;
}

double Person::getAspectRatio() const {
    return aspectRatio;
}

double Person::getCompactness() const {
    return compactness;
}

const std::vector<cv::KeyPoint>& Person::getKeypoints() const {
    return keypoints;
}

void Person::setKeypoints(const std::vector<cv::KeyPoint>& keypoints) {
    this->keypoints = keypoints;
}

const std::vector<cv::Point2f>& Person::getTrackedPoints() const {
    return trackedPoints;
}

void Person::setTrackedPoints(const std::vector<cv::Point2f>& points) {
    trackedPoints = points;
}

cv::Mat Person::getHsvHistogram() const {
    return hsvHistogram;
}

void Person::setHsvHistogram(const cv::Mat& histogram) {
    hsvHistogram = histogram;
}

// Feature extraction

// Derives area, bounding box, centroid and shape values from the contour.
void Person::calculateProperties() {
    if (contour.empty())
        return;

    area = cv::contourArea(contour);
    boundingBox = cv::boundingRect(contour);

    // Centroid from the image moments
    cv::Moments moments = cv::moments(contour);
    if (moments.m00 != 0) {
        centroid = cv::Point(static_cast<int>(moments.m10 / moments.m00), static_cast<int>(moments.m01 / moments.m00));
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

// Samples the contour at regular intervals. Fills keypoints (display) only, not trackedPoints (optical flow).
void Person::extractKeypoints(const std::vector<cv::Point>& contour) {
    std::vector<cv::KeyPoint> contourKeypoints;
    int step = std::max(1, static_cast<int>(contour.size() / 100));
    for (size_t i = 0; i < contour.size(); i += step) {
        cv::Point2f pt = contour[i];
        cv::KeyPoint keyPoint(pt, 2.0f);
        contourKeypoints.push_back(keyPoint);
    }
    keypoints = contourKeypoints;
}

// Normalized hue/saturation histogram of the bounding box region.
void Person::computeHsvHistogram(const cv::Mat& frame) {
    if (boundingBox.area() == 0 || frame.empty())
        return;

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
