/**
 * @file startmenu.cpp
 * @brief SFML start menu and start of the three modes (BG Subtraction, Single Mode, Multi Mode).
 */
#include "startmenu.hpp"
#include "GameLogic.hpp"
#include <iostream>

/**
 * @brief Constructor: initializes the menu, loads fonts, images and music, and positions the menu options.
 *
 * @param width Width of the window
 * @param height Height of the window
 */
StartMenu::StartMenu(float width, float height)
{
    const float verticalOffset = 35.0f;

    // Load the font
    if (!font.loadFromFile("font/Game-Of-Squids.ttf"))
    {
        std::cerr << "Failed to load the font!" << std::endl;
    }

    // Load and scale the background image
    if (!backgroundTexture.loadFromFile("assets/fotos/hauptmenu.jpg"))
    {
        std::cerr << "Failed to load the background image!" << std::endl;
    }
    backgroundSprite.setTexture(backgroundTexture);
    backgroundSprite.setScale(
        static_cast<float>(width) / backgroundTexture.getSize().x,
        static_cast<float>(height) / backgroundTexture.getSize().y);

    // Load and scale the icon
    if (!iconTexture.loadFromFile("assets/fotos/Symbol.png"))
    {
        std::cerr << "Failed to load the icon!" << std::endl;
    }
    iconSprite.setTexture(iconTexture);
    iconSprite.setScale(0.3f, 0.3f);

    // Load and start the background music
    if (!backgroundMusic.openFromFile("assets/audio/Voicy_Squid-Game-OST-Pink-Soldiers.ogg"))
    {
        std::cerr << "Failed to load the background music!" << std::endl;
    }
    backgroundMusic.setLoop(true);
    backgroundMusic.play();

    // Configure the menu options
    const std::vector<std::string> options = {"BG Subtraction", "Single Mode", "Multi Mode", "Exit"};
    for (int i = 0; i < MAX_NUMBER_OF_ITEMS; ++i)
    {
        menu[i].setFont(font);
        menu[i].setString(options[i]);
        menu[i].setFillColor(i == 0 ? sf::Color(238, 26, 118) : sf::Color::White); // Highlighted as the selected option
        menu[i].setCharacterSize(25);
        menu[i].setPosition((width - menu[i].getGlobalBounds().width) / 2,
                            height / (MAX_NUMBER_OF_ITEMS + 1) * (i + 1) + verticalOffset);
    }

    selectedItemIndex = 0;     // Select the first option by default
    updateIconPosition(width); // Position the icon next to the first menu option
}

StartMenu::~StartMenu() {}

/**
 * @brief Draws the background image, the menu options and the icon in the given render window.
 *
 * @param window Reference to the render window
 */
void StartMenu::draw(sf::RenderWindow &window)
{
    window.draw(backgroundSprite); // Draws the background
    for (int i = 0; i < MAX_NUMBER_OF_ITEMS; i++)
    {
        window.draw(menu[i]); // Draws the menu options
    }
    window.draw(iconSprite); // Draws the icon
}

/**
 * @brief Moves the menu selection up by one position and updates the icon.
 */
void StartMenu::MoveUp()
{
    if (selectedItemIndex - 1 >= 0)
    {
        menu[selectedItemIndex].setFillColor(sf::Color::White); // Reset the old selection colour
        selectedItemIndex--;
        menu[selectedItemIndex].setFillColor(sf::Color(238, 26, 118)); // Highlight the new selection
        updateIconPosition(backgroundSprite.getGlobalBounds().width); // Reposition the icon
    }
}

/**
 * @brief Moves the menu selection down by one position and updates the icon.
 */
void StartMenu::MoveDown()
{
    if (selectedItemIndex + 1 < MAX_NUMBER_OF_ITEMS)
    {
        menu[selectedItemIndex].setFillColor(sf::Color::White); // Reset the old selection colour
        selectedItemIndex++;
        menu[selectedItemIndex].setFillColor(sf::Color(238, 26, 118)); // Highlight the new selection
        updateIconPosition(backgroundSprite.getGlobalBounds().width); // Reposition the icon
    }
}

/**
 * @brief Updates the position of the menu icon based on the currently selected menu option.
 *
 * @param windowWidth Width of the window for calculating the icon position.
 */
void StartMenu::updateIconPosition(float windowWidth)
{
    sf::Vector2f menuItemPosition = getPositionOfItem(selectedItemIndex);
    float textWidth = getTextWidth(selectedItemIndex);
    float textHeight = getTextHeight(selectedItemIndex);
    float textMiddleY = menuItemPosition.y + textHeight / 2;
    float symbolMiddleY = textMiddleY - iconSprite.getGlobalBounds().height / 2;

    iconSprite.setPosition(
        (windowWidth - textWidth) / 2 - iconSprite.getGlobalBounds().width - 10,
        symbolMiddleY);
}

/**
 * @brief Starts the background music.
 */
void StartMenu::startMusic()
{
    if (backgroundMusic.getStatus() != sf::Music::Playing)
    {
        backgroundMusic.play();
    }
}

/**
 * @brief Stops the background music.
 */
void StartMenu::stopMusic()
{
    if (backgroundMusic.getStatus() == sf::Music::Playing)
    {
        backgroundMusic.stop();
    }
}

/**
 * @brief Returns the position of the menu option with the given index.
 */
sf::Vector2f StartMenu::getPositionOfItem(int index)
{
    return index >= 0 && index < MAX_NUMBER_OF_ITEMS ? menu[index].getPosition() : sf::Vector2f(0, 0);
}

/**
 * @brief Returns the text width of the menu option.
 */
float StartMenu::getTextWidth(int index)
{
    return index >= 0 && index < MAX_NUMBER_OF_ITEMS ? menu[index].getGlobalBounds().width : 0;
}

/**
 * @brief Returns the text height of the menu option.
 */
float StartMenu::getTextHeight(int index)
{
    return index >= 0 && index < MAX_NUMBER_OF_ITEMS ? menu[index].getGlobalBounds().height : 0;
}

/**
 * @brief Returns a reference to the icon sprite.
 */
sf::Sprite &StartMenu::getIconSprite()
{
    return iconSprite;
}

/**
 * @brief Processes the selected menu option and performs the corresponding action.
 *
 * @param selectedOption The selected menu option
 * @param window Reference to the render window
 * @param pipeline Reference to the background subtraction pipeline
 * @param cap The video source
 * @param groundTruthMask The ground truth mask
 */
void StartMenu::handleMenuSelection(MenuOption selectedOption, sf::RenderWindow &window,
                                    BackgroundSubtractionPipeline &pipeline, TrackingPipeline &tracking, MultiTracking &multiTracking,
                                    cv::VideoCapture &cap,
                                    const cv::Mat &groundTruthMask){
    switch (selectedOption)
    {
    case BackgroundSubtraction:
    {
        std::cout << "Background Subtraction selected." << std::endl;
        window.close();

        cv::Mat frame;

        // Initialize the VideoWriters in the pipeline (data/output/video/ must exist)
        // Note: no OpenCV window is opened in this mode, so the check for the
        // key 'q' via waitKey() receives no input.
        pipeline.initializeVideoWriters("data/output/video", cap);

        while (true)
        {
            cap >> frame;
            if (frame.empty())
            {
                std::cout << "Video finished, processing stopped." << std::endl;
                break;
            }

            try
            {
                pipeline.saveBackgroundSubtractionResults(frame, groundTruthMask);
            }
            catch (const std::exception &e)
            {
                std::cerr << "Background Subtraction error: " << e.what() << std::endl;
                break; // Stop processing on errors
            }

            if (cv::waitKey(30) == 'q')
            {
                std::cout << "Background Subtraction stopped manually." << std::endl;
                break;
            }
        }
        pipeline.releaseVideoWriters();
        cv::destroyAllWindows(); // Close windows
        break;
    }
    case SingleMode:{
        std::cout << "Single Mode started." << std::endl;
        window.close();

        // Create a TrackingPipeline object
        TrackingPipeline tracking;

        // Create the game logic
        GameLogic gameLogic(tracking);

        // Start Single Mode
        gameLogic.runSingleMode(cap);
        break;
    }

        case MultiMode: {
            std::cout << "Multi Mode started." << std::endl;
            window.close();

            cv::Mat frame;

            // Initialize and process the camera data for MOT
            while (true)
            {
                cap >> frame; // Grab a camera frame
                if (frame.empty())
                {
                    std::cout << "No camera frame available, processing stopped." << std::endl;
                    break;
                }

                try
                {
                    // Run multi-object tracking
                    multiTracking.processFrame(frame);
                }
                catch (const std::exception &e)
                {
                    std::cerr << "Multi-object tracking error: " << e.what() << std::endl;
                    break;
                }

                // Stop processing when the 'q' key is pressed
                if (cv::waitKey(30) == 'q')
                {
                    std::cout << "Multi Mode stopped manually." << std::endl;
                    break;
                }
            }

            cv::destroyAllWindows(); // Close all windows
            break;
        }

        case Exit:
            std::cout << "Exiting the program." << std::endl;
            window.close();
            cv::destroyAllWindows(); // Close all windows
            break;

    }
}

/**
 * @brief Processes the user events in the menu and triggers actions.
 *
 * @param window Reference to the render window
 * @param pipeline Reference to the background subtraction pipeline
 * @param cap The video source
 * @param groundTruthMask The ground truth mask
 */
 
void StartMenu::processEvents(sf::RenderWindow &window, BackgroundSubtractionPipeline &pipeline, TrackingPipeline &tracking, MultiTracking &multiTracking,
                              cv::VideoCapture &cap, const cv::Mat &groundTruthMask)
{
    sf::Event event;
    while (window.pollEvent(event))
    {
        if (event.type == sf::Event::Closed)
        {
            window.close();
        }
        if (event.type == sf::Event::KeyPressed)
        {
            if (event.key.code == sf::Keyboard::Up)
            {
                MoveUp();
            }
            else if (event.key.code == sf::Keyboard::Down)
            {
                MoveDown();
            }
            else if (event.key.code == sf::Keyboard::Return)
            {
                stopMusic();
                MenuOption selectedOption = static_cast<MenuOption>(GetPressedItem());
                handleMenuSelection(selectedOption, window, pipeline, tracking, multiTracking, cap, groundTruthMask);
            }
        }
    }
}
