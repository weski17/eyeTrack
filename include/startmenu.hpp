/**
 * @file startmenu.hpp
 * @brief SFML start menu: navigation with arrow keys, selection with Enter, start of the modes.
 */
#ifndef STARTMENU_HPP
#define STARTMENU_HPP

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include "BackgroundSubtractionPipeline.hpp"
#include "TrackingPipeline.hpp"
#include "MultiTracking.hpp"
#include <opencv2/opencv.hpp>
#define MAX_NUMBER_OF_ITEMS 4 ///< Number of menu options

/// Menu options, in the order in which they are shown.
enum MenuOption { BackgroundSubtraction = 0, SingleMode, MultiMode, Exit };

/**
 * @class StartMenu
 * @brief Manages the graphical main menu of the application, including navigation, display and selection.
 */
class StartMenu {
public:
    /**
     * @brief Constructor, initializes the menu with fonts, texts, icons and music.
     * @param width Width of the window
     * @param height Height of the window
     */
    StartMenu(float width, float height);

    /// Destructor
    ~StartMenu();

    /**
     * @brief Draws the menu and the background graphics in the render window.
     * @param window Reference to the window the menu is drawn in
     */
    void draw(sf::RenderWindow& window);

    /// Moves the menu selection up by one position.
    void MoveUp();

    /// Moves the menu selection down by one position.
    void MoveDown();

    /// Returns the index of the currently selected menu option.
    int GetPressedItem() const { return selectedItemIndex; }

    /// Returns a reference to the icon sprite.
    sf::Sprite& getIconSprite();

    /**
     * @brief Updates the icon position based on the selected option.
     * @param windowWidth Width of the window for calculating the position
     */
    void updateIconPosition(float windowWidth);

    /// Starts the background music.
    void startMusic();

    /// Stops the background music.
    void stopMusic();

    /**
     * @brief Processes user events and triggers menu options.
     * @param window Reference to the window
     * @param pipeline Reference to the background subtraction pipeline
     * @param tracking Single-object tracking pipeline (Single Mode creates its own)
     * @param multiTracking Multi-object tracker used by Multi Mode
     * @param cap Video source to process
     * @param groundTruthMask Ground truth mask for background subtraction
     */
    void processEvents(sf::RenderWindow& window, BackgroundSubtractionPipeline& pipeline, TrackingPipeline& tracking,
                       MultiTracking& multiTracking, cv::VideoCapture& cap, const cv::Mat& groundTruthMask);

    // Helper methods for positioning the menu options and icons
    sf::Vector2f getPositionOfItem(int index); ///< Returns the position of the menu option
    float getTextWidth(int index);             ///< Returns the text width of the menu option
    float getTextHeight(int index);            ///< Returns the text height of the menu option

private:
    /**
     * @brief Processes the selection of a menu option and performs the corresponding actions.
     * @param selectedOption The chosen menu option
     * @param window Reference to the window
     * @param pipeline Reference to the background subtraction pipeline
     * @param tracking Single-object tracking pipeline (Single Mode creates its own)
     * @param multiTracking Multi-object tracker used by Multi Mode
     * @param cap Video source to process
     * @param groundTruthMask Ground truth mask for background subtraction
     */
    void handleMenuSelection(MenuOption selectedOption, sf::RenderWindow& window,
                             BackgroundSubtractionPipeline& pipeline, TrackingPipeline& tracking,
                             MultiTracking& multiTracking, cv::VideoCapture& cap, const cv::Mat& groundTruthMask);

    int selectedItemIndex;              ///< Currently selected menu option
    sf::Font font;                      ///< Font for the menu options
    sf::Text menu[MAX_NUMBER_OF_ITEMS]; ///< Array of menu texts
    sf::Texture backgroundTexture;      ///< Background image texture
    sf::Sprite backgroundSprite;        ///< Background sprite
    sf::Texture iconTexture;            ///< Icon texture for the selection
    sf::Sprite iconSprite;              ///< Icon sprite
    sf::Music backgroundMusic;          ///< Background music
};

#endif // STARTMENU_HPP
