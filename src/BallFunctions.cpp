/**
 * @file BallFunctions.cpp
 * @brief Refill and cleanup of the global ball list.
 */
#include "BallFunctions.hpp"

// Adds new balls if there is room
void addBall(int cols, int rows) {
    if (ballList.size() < 10) { // At most 10 balls
        ballList.emplace_back(rows, cols);
    }
}

// Removes balls that have left the frame
void removeFromList(int rows, int cols) {
    ballList.remove_if([rows, cols](const Ball& ball) {
        return ball.y > rows + ball.radius; // Remove balls that fall off the screen
    });
}
