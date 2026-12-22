/**
 * @file BallFunctions.hpp
 * @brief Management of the global ball list: refill and cleanup.
 */
#pragma once
#ifndef BALLFUNCTIONS_HPP
#define BALLFUNCTIONS_HPP

#include "Ball.hpp"

/**
 * @brief Adds a new ball as long as fewer than 10 balls are in play.
 * @param cols Image width in pixels
 * @param rows Image height in pixels
 */
void addBall(int cols, int rows);

/**
 * @brief Removes balls that have fallen completely below the bottom edge of the image.
 * @param rows Image height in pixels
 * @param cols Image width in pixels (currently unused)
 */
void removeFromList(int rows, int cols);

#endif // BALLFUNCTIONS_HPP
