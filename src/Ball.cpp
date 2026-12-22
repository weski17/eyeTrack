/**
 * @file Ball.cpp
 * @brief Random creation and movement of the game balls.
 */
#include "Ball.hpp"
#include <random>

// Global list of all balls
std::list<Ball> ballList;

// Constructor: creates a new ball with a random colour
Ball::Ball(int row, int col) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> distX(-0.5f, 0.5f);
    std::uniform_real_distribution<float> distY(1.0f, 3.0f);

    radius = std::uniform_int_distribution<int>(20, 40)(gen);
    x = std::uniform_int_distribution<int>(radius, col - radius)(gen);
    y = 0; // Start at the top edge of the screen
    vx = distX(gen);
    vy = distY(gen);

    // Random colour (BGR), 50 % each: green = +1 point, pink = -1 point
    color = (std::uniform_int_distribution<int>(0, 1)(gen) == 0) ? cv::Scalar(0, 255, 0)      // Green
                                                                 : cv::Scalar(255, 187, 255); // Pink
}

// Moves the ball according to its velocity
void Ball::move(float deltaTime, int cols) {
    // Note: truncating to int always turns |vx| <= 0.5 into 0 (balls fall straight down),
    // and vy between 1 and 3 into 1 or 2 pixels per frame.
    x += static_cast<int>(vx * deltaTime);
    y += static_cast<int>(vy * deltaTime);

    if (x - radius < 0) {
        x = radius;
        vx = -vx;
    } else if (x + radius > cols) {
        x = cols - radius;
        vx = -vx;
    }
}
