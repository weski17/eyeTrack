/**
 * @file GameLogic.hpp
 * @brief Game loop of "Single Mode": collect balls with your own silhouette.
 */
#ifndef GAMELOGIC_HPP
#define GAMELOGIC_HPP

#include <opencv2/opencv.hpp>
#include "TrackingPipeline.hpp"
#include "Ball.hpp"
#include "BallFunctions.hpp"

/**
 * @class GameLogic
 * @brief Connects tracking with the game: collisions, score, time limit, end screen.
 */
class GameLogic {
public:
    /**
     * @brief Creates the game logic with a score of 0.
     * @param trackingPipeline Provides the contour of the person per frame; must outlive GameLogic.
     */
    GameLogic(TrackingPipeline& trackingPipeline);
    ~GameLogic();

    /**
     * @brief Plays one 60-second round on the camera image and then shows the end screen.
     *        The key 'q' ends the round immediately.
     * @param cap Opened video source
     */
    void runSingleMode(cv::VideoCapture& cap);

private:
    TrackingPipeline& tracking; // Reference to the tracking pipeline
    int score;                  // Score counter (not reset on "New Game")

    /**
     * @brief Removes every ball touched by a contour point and scores its colour.
     * @param contour Contour of the tracked person (may be empty)
     */
    void handleCollisions(const std::vector<cv::Point>& contour);

    /** @brief Writes the score and the target score into the image. */
    void drawScore(cv::Mat& frame);

    /** @brief SFML window with the result (won from 15 points) and the choice "New Game" / "Exit". */
    void displayEndScreen();
};

#endif // GAMELOGIC_HPP
