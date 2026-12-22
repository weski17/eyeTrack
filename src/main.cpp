/**
 * @file main.cpp
 * @brief Main program of the Eye Track project.
 *
 * After a selected mode ends, the menu window is closed and the program
 * terminates. All paths are relative, so it has to be started from the project folder.
 *
 * This program implements a start menu with SFML and performs background subtraction, multi-object tracking
 * and other image processing tasks. It uses OpenCV for image processing
 * and SFML for the user interface.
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
 * @brief The entry point of the program.
 *
 * This program shows a start menu and performs image processing on the camera feed.
 * It uses SFML for the user interface and OpenCV for the image processing functions.
 *
 * @return `0` if the program terminates successfully. Otherwise `-1` if the
 *         initialization fails.
 */
int main()
{
    const int windowWidth = 800;  ///< Width of the SFML window.
    const int windowHeight = 600; ///< Height of the SFML window.

    // Create the SFML window
    sf::RenderWindow window(sf::VideoMode(windowWidth, windowHeight), "Eye Track");

    // Initialize the components
    StartMenu menu(windowWidth, windowHeight); ///< Start menu object.
    BackgroundSubtractionPipeline pipeline;    ///< Background subtraction pipeline.
    TrackingPipeline tracking;                 ///< Tracking pipeline.
    MultiTracking multiTracking;               ///< Multi-object tracking object.

    cv::VideoCapture cap(0); ///< Camera as video source.
    cv::Mat groundTruthMask; ///< Ground truth mask for processing.

    // Check whether the camera can be opened
    if (!cap.isOpened())
    {
        std::cerr << "Failed to open the camera! Please check the connection." << std::endl;
        return -1; ///< Exit if the camera cannot be opened.
    }

    // Main loop of the SFML window
    while (window.isOpen())
    {
        // Event processing
        menu.processEvents(window, pipeline, tracking, multiTracking, cap, groundTruthMask);

        // Update the window
        window.clear();
        menu.draw(window);
        window.display();
    }

    // Release resources
    cap.release();                  ///< Release the video capture object.
    pipeline.releaseVideoWriters(); ///< Release the video output objects.
    cv::destroyAllWindows();        ///< Close all OpenCV windows.

    return 0;
}
