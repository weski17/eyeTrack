/**
 * @file BallFunktions.hpp
 * @brief Verwaltung der globalen Ball-Liste: Nachschub und Aufräumen.
 */
#pragma once
#ifndef BALLFUNKTIONS_HPP
#define BALLFUNKTIONS_HPP

#include "Ball.hpp"

/**
 * @brief Fügt einen neuen Ball hinzu, solange weniger als 10 Bälle im Spiel sind.
 * @param cols Bildbreite in Pixeln
 * @param rows Bildhöhe in Pixeln
 */
void addBall(int cols, int rows);

/**
 * @brief Entfernt Bälle, die vollständig unter den unteren Bildrand gefallen sind.
 * @param rows Bildhöhe in Pixeln
 * @param cols Bildbreite in Pixeln (derzeit nicht benutzt)
 */
void removeFromList(int rows, int cols);

#endif // BALLFUNKTIONS_HPP
