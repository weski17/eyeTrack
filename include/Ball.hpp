/**
 * @file Ball.hpp
 * @brief A falling ball of the motion game and the global list of all balls.
 */
#pragma once
#ifndef BALL_HPP
#define BALL_HPP

#include <opencv2/opencv.hpp>
#include <list>
#include <random>

/**
 * @class Ball
 * @brief Circle that falls into the camera image from the top. Green adds a point, pink removes one.
 */
class Ball {
public:
    int radius, x, y;         // Radius and centre in pixels
    float vx, vy;             // Velocity in x and y direction (pixels per frame)
    cv::Scalar color;         // Colour of the ball (BGR); also determines the scoring

    /**
     * @brief Creates a ball at the top edge of the image with a random radius (20 to 40),
     *        random x position, velocity and colour.
     * @param row Image height in pixels
     * @param col Image width in pixels
     */
    Ball(int row, int col);

    /**
     * @brief Moves the ball by one step and lets it bounce off the left/right edge.
     * @param deltaTime Step size; the game passes 1.0 (one frame)
     * @param cols Image width in pixels
     * @note The displacement is truncated to int: |vx| < 1 results in no x movement.
     */
    void move(float deltaTime, int cols);

    // Getter functions
    int getX() const { return x; }
    int getY() const { return y; }
    cv::Scalar getColor() const { return color; }
};

// Global list that stores all balls (defined in Ball.cpp)
extern std::list<Ball> ballList;

#endif // BALL_HPP
