/**
 * @file Video.hpp
 * @brief Zeichnet die Spielbälle in das Kamerabild.
 */
#pragma once
#ifndef VIDEO_HPP
#define VIDEO_HPP

#include <opencv2/opencv.hpp>
#include <iostream>
#include "Ball.hpp"
#include "BallFunktions.hpp"

/**
 * @brief Ein Animationsschritt: Ball nachlegen, gefallene Bälle entfernen, bewegen und zeichnen.
 * @param frame Aktuelles Bild. Es wird direkt bemalt (cv::Mat teilt sich die Pixeldaten).
 * @return Das bemalte Bild
 */
cv::Mat addBallsToPicture(cv::Mat frame);

#endif // VIDEO_HPP
