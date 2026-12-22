/**
 * @file TrackingPipeline.hpp
 * @brief Single-Object-Tracking: KNN-Maske, größte Kontur, Keypoints, Optical Flow, Kalman-Filter.
 *
 * Der Single Mode (GameLogic) nutzt nur die Kontur aus getTrackedContour().
 * Details und bekannte Grenzen: docs/ALGORITHMEN.md.
 */
#ifndef TRACKING_PIPELINE_HPP
#define TRACKING_PIPELINE_HPP

#include <opencv2/opencv.hpp>
#include <vector>
#include <string>
#include <nlohmann/json.hpp>
#include "BackgroundSubtractionPipeline.hpp"
#include "Person.hpp"

/**
 * @class TrackingPipeline
 * @brief Verfolgt pro Frame die größte bewegte Kontur (eine Person).
 */
class TrackingPipeline {
public:
    /**
     * @brief Konstruktor der Klasse.
     */
    TrackingPipeline();

    /**
     * @brief Destruktor der Klasse.
     */
    ~TrackingPipeline();

    /**
     * @brief Verarbeitet einen einzelnen Frame: Person erkennen und Zustand aktualisieren.
     * @param frame Der zu verarbeitende Frame.
     * @note Beim ersten Aufruf wird data/output/video2.avi geöffnet. Schlägt das fehl
     *       (z. B. weil der Ordner fehlt), kehrt die Methode ohne Tracking zurück.
     *       Frames werden derzeit nicht in diese Datei geschrieben.
     */
    void processFrame(cv::Mat& frame);

    /**
     * @brief Merkt sich die größte KNN-Kontur eines Frames als Referenz für die Bewertung.
     * @param frame Eingabeframe zur Ground-Truth-Erstellung.
     * @note Wird derzeit nirgends aufgerufen; das ist keine manuell annotierte Ground Truth.
     */
    void generateGroundTruth(const cv::Mat& frame);

    /**
     * @brief Gibt den Kontur der aktuell verfolgten Person zurück.
     * @return Kontur der Person als Vektor von Punkten.
     */
    const std::vector<cv::Point>& getTrackedContour() const;


    /**
     * @brief Vorverarbeitung, KNN-Subtraktion und improveMask() in einem Schritt.
     * @param frame Eingabeframe.
     * @return Binäre Vordergrundmaske. Auch der Multi Mode benutzt diese Methode.
     */
    cv::Mat applyKnn(const cv::Mat& frame);

private:

    /**
     * @brief Erkennt und verfolgt Personen im Frame.
     * @param frame Eingabeframe.
     */
    void detectAndTrackPersons(const cv::Mat& frame);

    /**
     * @brief Initialisiert den Kalman-Filter.
     */
    void initializeKalmanFilter();

    /**
     * @brief Übernimmt jeden n-ten Konturpunkt (n = max(1, Punktzahl/100)) nach trackedPoints.
     * @param contour Eingabekontur.
     */
    void extractKeypoints(const std::vector<cv::Point>& contour);

    /**
     * @brief Verschiebt trackedPoints per Lucas-Kanade vom vorherigen zum aktuellen Graubild.
     * @param frame Eingabeframe.
     */
    void applyOpticalFlow(const cv::Mat& frame);

    /**
     * @brief Korrigiert den Kalman-Filter mit der Messung und setzt den Schwerpunkt auf die Vorhersage.
     * @param measuredPoint Gemessener Punkt.
     */
    void updateKalmanFilter(const cv::Point& measuredPoint);

    /**
     * @brief Vergleicht die Bounding Box der Person mit der ersten Referenzkontur (Positionsfehler, F-Score).
     *        Wird nur von evaluateFrame() aufgerufen, das selbst nirgends aufgerufen wird.
     */
    void evaluateTrackingResults();

    /**
     * @brief Berechnet die Positionsabweichung.
     * @param predictedCentroid Vorhergesagter Schwerpunkt.
     * @param groundTruthCentroid Ground-Truth-Schwerpunkt.
     * @return Positionsabweichung.
     */
    double computePositionError(const cv::Point& predictedCentroid, const cv::Point& groundTruthCentroid);

    /**
     * @brief Berechnet den F-Score.
     * @param precision Präzision.
     * @param recall Rückrufrate.
     * @return F-Score.
     */
    double calculateFScore(double precision, double recall);

    /**
     * @brief Platzhalter: Das Zeichnen der Kontur wurde entfernt, die Methode zeichnet nichts.
     * @param frame Der zu visualisierende Frame.
     */
    void visualizeResults(cv::Mat& frame);

    /**
     * @brief Bewertet den aktuellen Frame.
     * @param frame Eingabeframe.
     */
    void evaluateFrame(cv::Mat& frame);

    BackgroundSubtractionPipeline backgroundSubtraction; ///< Pipeline zur Hintergrundsubtraktion.
    Person trackedPerson; ///< Verfolgte Person.
    cv::KalmanFilter kalmanFilter; ///< Kalman-Filter für die Nachverfolgung.
    cv::Mat prevGrayFrame; ///< Vorheriger Graustufen-Frame.
    std::vector<cv::Point2f> groundingtruth; ///< Ground-Truth-Punkte.
    std::vector<cv::Point2f> trackedPoints; ///< Verfolgte Punkte.
    bool isTracking; ///< Status, ob Tracking aktiv ist.

    std::vector<double> fScores; ///< Liste der F-Scores.
    std::vector<double> peValues; ///< Liste der Positionsabweichungen.
};

#endif // TRACKING_PIPELINE_HPP
