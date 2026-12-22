/**
 * @file Ball.hpp
 * @brief Ein fallender Ball des Bewegungsspiels und die globale Liste aller Bälle.
 */
#pragma once
#ifndef BALL_HPP
#define BALL_HPP

#include <opencv2/opencv.hpp>
#include <list>
#include <random>

/**
 * @class Ball
 * @brief Kreis, der von oben ins Kamerabild fällt. Grün gibt einen Punkt, Pink zieht einen ab.
 */
class Ball {
public:
    int radius, x, y;         // Radius und Mittelpunkt in Pixeln
    float vx, vy;             // Geschwindigkeit in x- und y-Richtung (Pixel pro Frame)
    cv::Scalar color;         // Farbe des Balls (BGR); bestimmt auch die Punktewertung

    /**
     * @brief Erzeugt einen Ball am oberen Bildrand mit zufälligem Radius (20 bis 40),
     *        zufälliger x-Position, Geschwindigkeit und Farbe.
     * @param row Bildhöhe in Pixeln
     * @param col Bildbreite in Pixeln
     */
    Ball(int row, int col);

    /**
     * @brief Bewegt den Ball um einen Schritt und lässt ihn am linken/rechten Rand abprallen.
     * @param deltaTime Schrittweite; das Spiel übergibt 1.0 (ein Frame)
     * @param cols Bildbreite in Pixeln
     * @note Die Verschiebung wird auf int abgeschnitten: |vx| < 1 ergibt keine x-Bewegung.
     */
    void move(float deltaTime, int cols);

    // Getter-Funktionen
    int getX() const { return x; }
    int getY() const { return y; }
    cv::Scalar getColor() const { return color; }
};

// Globale Liste, um alle Bälle zu speichern (definiert in Ball.cpp)
extern std::list<Ball> ballList;

#endif // BALL_HPP
