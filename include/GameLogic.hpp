/**
 * @file GameLogic.hpp
 * @brief Spielschleife des "Single Mode": Mit der eigenen Silhouette Bälle einsammeln.
 */
#ifndef GAMELOGIC_HPP
#define GAMELOGIC_HPP

#include <opencv2/opencv.hpp>
#include "TrackingPipeline.hpp"
#include "Ball.hpp"
#include "BallFunktions.hpp"

/**
 * @class GameLogic
 * @brief Verbindet das Tracking mit dem Spiel: Kollisionen, Punktestand, Zeitlimit, Endbildschirm.
 */
class GameLogic
{
public:
    /**
     * @brief Erzeugt die Spiellogik mit Punktestand 0.
     * @param trackingPipeline Liefert je Frame die Kontur der Person; muss länger leben als GameLogic.
     */
    GameLogic(TrackingPipeline &trackingPipeline);
    ~GameLogic();

    /**
     * @brief Spielt eine Runde von 60 Sekunden auf dem Kamerabild und zeigt danach den Endbildschirm.
     *        Mit der Taste 'q' endet die Runde sofort.
     * @param cap Geöffnete Videoquelle
     */
    void runSingleMode(cv::VideoCapture &cap);

private:
    TrackingPipeline &tracking; // Referenz auf die Tracking-Pipeline
    int score;                  // Punktzähler (wird bei "New Game" nicht zurückgesetzt)

    /**
     * @brief Entfernt jeden Ball, den ein Konturpunkt berührt, und wertet seine Farbe.
     * @param contour Kontur der verfolgten Person (darf leer sein)
     */
    void handleCollisions(const std::vector<cv::Point> &contour);

    /** @brief Schreibt Punktestand und Zielpunktzahl ins Bild. */
    void drawScore(cv::Mat &frame);

    /** @brief SFML-Fenster mit Ergebnis (ab 15 Punkten gewonnen) und Auswahl "New Game" / "Exit". */
    void displayEndScreen();
};

#endif // GAMELOGIC_HPP
