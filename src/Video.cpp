/**
 * @file Video.cpp
 * @brief One animation step of the balls on the camera image.
 */
#include "Video.hpp"

cv::Mat addBallsToPicture(cv::Mat frame) {
    int cols = frame.cols; // Width of the image
    int rows = frame.rows; // Height of the image

    addBall(cols, rows);        // Refill
    removeFromList(rows, cols); // Remove balls that leave the image

    for (Ball& ball : ballList) {
        ball.move(1.0f, cols); // One frame
        if (ball.x >= 0 && ball.x < cols && ball.y >= 0 && ball.y < rows) {
            cv::circle(frame, cv::Point(static_cast<int>(ball.getX()), static_cast<int>(ball.getY())), ball.radius,
                       ball.getColor(), -1); // Filled circle
        }
    }
    return frame;
}
