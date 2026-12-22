/**
 * @file Video.hpp
 * @brief Draws the game balls into the camera image.
 */
#pragma once
#ifndef VIDEO_HPP
#define VIDEO_HPP

#include <opencv2/opencv.hpp>
#include <iostream>
#include "Ball.hpp"
#include "BallFunctions.hpp"

/**
 * @brief One animation step: add a ball, remove fallen balls, move and draw.
 * @param frame Current image. It is painted on directly (cv::Mat shares the pixel data).
 * @return The painted image
 */
cv::Mat addBallsToPicture(cv::Mat frame);

#endif // VIDEO_HPP
