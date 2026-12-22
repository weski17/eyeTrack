/**
 * @file BackgroundSubtractionPipeline.hpp
 * @brief Hintergrundsubtraktion mit drei Verfahren (KNN, MOG2, Min/Max-Intervall),
 *        Nachbearbeitung der Masken und Metriken.
 *
 * Die Klasse wird an zwei Stellen benutzt: im Menüpunkt "BG Subtraction" (schreibt
 * die Masken als Videos) und in der TrackingPipeline, die nur Vorverarbeitung,
 * KNN und improveMask() verwendet. Details: docs/ALGORITHMEN.md.
 */
#ifndef BACKGROUNDSUBTRACTIONPIPELINE_HPP
#define BACKGROUNDSUBTRACTIONPIPELINE_HPP

#include <opencv2/opencv.hpp>
#include <opencv2/bgsegm.hpp>
#include <iostream>

/**
 * @struct Metrics
 * @brief Pixelweise Gütemaße einer Vordergrundmaske gegenüber einer Referenzmaske.
 */
struct Metrics {
    double precision;  ///< Präzision der Vorhersage
    double recall;     ///< Trefferquote (Recall)
    double f1;         ///< F1-Score (harmonisches Mittel aus Präzision und Recall)
    double accuracy;   ///< Genauigkeit
    double iou;        ///< Intersection over Union (IoU) für die Überlappung
};

/**
 * @class BackgroundSubtractionPipeline
 * @brief Trennt bewegten Vordergrund vom Hintergrund und liefert binäre Masken.
 */
class BackgroundSubtractionPipeline {
public:
    BackgroundSubtractionPipeline();  ///< Konstruktor: Initialisiert die Hintergrundsubtraktoren und andere Variablen

    /**
     * @brief Legt MOG2- und KNN-Subtraktor mit ihren Parametern an und setzt das Intervallmodell zurück.
     */
    void initializeBackgroundSubtractor();

    /**
     * @brief Vorverarbeitung: 3x3-Gauß-Weichzeichner (Sigma 0.2) auf dem BGR-Bild.
     * @param frame Eingabebild im BGR-Format
     * @return Vorverarbeitetes Bild im BGR-Format
     * @note Bei diesem kleinen Sigma verändert der Filter 8-Bit-Bilder praktisch nicht.
     */
    cv::Mat applyPreprocessing(const cv::Mat& frame);

    /**
     * @brief Wendet den MOG2-Algorithmus (Mixture of Gaussians) auf das Eingabebild an.
     * @param frame Eingabebild im BGR-Format
     * @return Binäre Maske, die den Vordergrund darstellt (Schattenpixel entfernt)
     */
    cv::Mat applyMixtureOfGaussians(const cv::Mat& frame);

    /**
     * @brief Wendet den KNN-Algorithmus auf das Eingabebild an.
     * @param frame Eingabebild im BGR-Format
     * @return Binäre Maske, die den Vordergrund darstellt (Schattenpixel entfernt)
     */
    cv::Mat applyKNN(const cv::Mat& frame);

    /**
     * @brief Eigenes Verfahren: Min/Max-Intervall je Pixel und Farbkanal.
     *
     * Die ersten 40 Frames bauen das Intervall auf (Rückgabe: leere Maske). Danach ist
     * ein Pixel Vordergrund, wenn ein Kanal außerhalb des um eine Toleranz erweiterten
     * Intervalls liegt und es nicht als Schatten eingestuft wird.
     *
     * @param frame Eingabebild im BGR-Format (3 Kanäle)
     * @return Binäre Maske; leere cv::Mat, wenn das Bild keine 3 Kanäle hat
     */
    cv::Mat IntervalBGSubtraction(const cv::Mat& frame);

    /**
     * @brief Glättet eine Maske: Otsu-Schwelle, Median, Dilatation, Closing, Opening.
     * @param inputMask Binäre Maske, die verbessert werden soll
     * @return Verbesserte binäre Maske
     */
    cv::Mat improveMask(const cv::Mat& inputMask);

    /**
     * @brief Lädt den ersten Frame eines Videos und binarisiert ihn mit Otsu als Referenzmaske.
     * @param videoPath Dateipfad zum Video
     * @return Binäre Maske; leer bei Fehlern
     */
    cv::Mat loadFirstFrameAsGroundTruth(const std::string& videoPath);

    /**
     * @brief Berechnet Metriken zur Bewertung der Genauigkeit der Masken.
     * @param predictedMask Berechnete Maske der Hintergrundsubtraktion
     * @param groundTruthMask Ground-Truth-Maske zur Bewertung
     * @return Struktur mit berechneten Metriken
     */
    Metrics calculateMetrics(const cv::Mat& predictedMask, const cv::Mat& groundTruthMask);

    /**
     * @brief Berechnet und zeigt Metriken für KNN, MOG2 und Intervallverfahren auf der Konsole.
     * @param frame Eingabeframe im BGR-Format
     * @param groundTruthMask Die Ground-Truth-Maske zur Bewertung
     * @note Wird derzeit von keiner Stelle im Programm aufgerufen.
     */
    void displayMetricsForMethods(const cv::Mat& frame, const cv::Mat& groundTruthMask);

    /**
     * @brief Berechnet die drei Masken eines Frames und schreibt KNN und MOG2 in die Videos.
     * @param frame Eingabeframe im BGR-Format
     * @param groundTruthMask Wird derzeit nicht ausgewertet (es werden keine Metriken berechnet)
     */
    void saveBackgroundSubtractionResults(const cv::Mat& frame, const cv::Mat& groundTruthMask);

    /**
     * @brief Speichert den ersten Frame eines Videos als PNG-Bilddatei.
     * @param videoPath Pfad zum Video
     * @param outputPath Pfad zum Verzeichnis für das Bild (wird bei Bedarf angelegt)
     */
    void saveFirstFrameAsPNG(const std::string& videoPath, const std::string& outputPath);

    /**
     * @brief Öffnet die drei MJPG-VideoWriter (MOG2, KNN, Codebook) in Kameraauflösung mit 30 FPS.
     * @param outputDirectory Verzeichnis für die Videoausgabe; muss bereits existieren
     * @param cap VideoCapture-Objekt, das die Eingabequelle repräsentiert
     */
    void initializeVideoWriters(const std::string &outputDirectory, cv::VideoCapture &cap);

    /**
     * @brief Gibt VideoWriter-Ressourcen frei.
     */
    void releaseVideoWriters();

    /**
     * @brief Initialisiert Videoquelle und lädt die Ground-Truth-Maske.
     * @param videoPath Pfad zum Video
     * @param cap VideoCapture-Objekt
     * @param groundTruthMask Referenz zur Ground-Truth-Maske
     * @param outputPath Pfad für die Ausgabe
     * @return Erfolg (true) oder Fehler (false) bei der Initialisierung
     */
    bool initializeVideoAndLoadGroundTruth(const std::string& videoPath, cv::VideoCapture& cap, cv::Mat& groundTruthMask, const std::string& outputPath);

private:
    cv::VideoWriter outputVideoMOG2;      ///< VideoWriter für MOG2-Ergebnisse
    cv::VideoWriter outputVideoKNN;       ///< VideoWriter für KNN-Ergebnisse
    cv::VideoWriter outputVideoCodebook;  ///< VideoWriter für das Intervallverfahren (Schreiben ist auskommentiert)

    cv::Ptr<cv::BackgroundSubtractorMOG2> mog2; ///< MOG2-Algorithmus für Hintergrundsubtraktion
    cv::Ptr<cv::BackgroundSubtractorKNN> knn;   ///< KNN-Algorithmus für Hintergrundsubtraktion

    cv::Mat minInterval;  ///< Minimales Intervall für Hintergrundmodell
    cv::Mat maxInterval;  ///< Maximales Intervall für Hintergrundmodell
    int frameCount;       ///< Zähler der Lern-Frames des Intervallmodells (stoppt bei 40)
};

#endif // BACKGROUNDSUBTRACTIONPIPELINE_HPP
