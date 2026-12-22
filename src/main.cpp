/**
 * @file main.cpp
 * @brief Main program of the Eye Track project.
 *
 * Shows an SFML start menu from which background subtraction, the game (Single Mode)
 * or multi-object tracking (Multi Mode) is started; OpenCV does the image processing.
 * After a mode ends, the program terminates. All paths are relative, so it has to be
 * started from the project folder.
 */

#include <SFML/Graphics.hpp>
#include "startmenu.hpp"
#include "BackgroundSubtractionPipeline.hpp"
#include "TrackingPipeline.hpp"
#include "Person.hpp"
#include "MultiTracking.hpp"
#include "GameLogic.hpp"
#include <opencv2/opencv.hpp>

/**
 * @brief Creates the menu and the pipelines, opens camera 0 and runs the menu loop.
 *
 * @return `0` if the program terminates successfully. Otherwise `-1` if the
 *         initialization fails.
 */
int main() {
    const int windowWidth = 800;  // Menu window width
    const int windowHeight = 600; // Menu window height

    sf::RenderWindow window(sf::VideoMode(windowWidth, windowHeight), "Eye Track");

    StartMenu menu(windowWidth, windowHeight);
    BackgroundSubtractionPipeline pipeline;
    TrackingPipeline tracking;
    MultiTracking multiTracking;

    cv::VideoCapture cap(0); // Camera as video source
    cv::Mat groundTruthMask; // Stays empty in the menu flow

    if (!cap.isOpened()) {
        std::cerr << "Failed to open the camera! Please check the connection." << std::endl;
        return -1;
    }

    // Menu loop
    while (window.isOpen()) {
        menu.processEvents(window, pipeline, tracking, multiTracking, cap, groundTruthMask);

        window.clear();
        menu.draw(window);
        window.display();
    }

    cap.release();                  // Release the camera
    pipeline.releaseVideoWriters(); // Close the output videos
    cv::destroyAllWindows();        // Close all OpenCV windows

    return 0;
}
