# Architektur

Eye Track ist ein einzelnes C++17-Programm (`startmenu`). SFML stellt Menü, Endbildschirm und Musik,
OpenCV übernimmt Kamera, Bildverarbeitung, Videoausgabe und die Fenster der Modi.

## Module

| Datei (`src/`, `include/`) | Verantwortung |
|---|---|
| `main.cpp` | SFML-Fenster, Objekte anlegen, Kamera `0` öffnen, Ereignisschleife |
| `startmenu` | Menü zeichnen und bedienen, gewählten Modus ausführen |
| `BackgroundSubtractionPipeline` | KNN, MOG2, Intervallverfahren, Maskenbereinigung, Metriken, Videos |
| `TrackingPipeline` | Single-Object-Tracking; liefert Maske (`applyKnn`) und Kontur |
| `MultiTracking` | Multi-Object-Tracking, Zuordnung, Visualisierung, FPS, Tracking-Metriken |
| `Person` | Zustand eines Tracks: Kontur, Box, Schwerpunkt, Keypoints, HSV-Histogramm |
| `GameLogic` | Spielschleife, Kollisionen, Punkte, Timer, Endbildschirm |
| `Ball`, `BallFunktions`, `Video` | Bälle erzeugen, bewegen, entfernen und zeichnen |
| `tinyxml2` | Fremdcode zum Lesen der Annotationen |

## Überblick

```mermaid
flowchart TB
    subgraph UI [Oberfläche, SFML]
        MAIN[main.cpp] --> MENU[StartMenu]
        END[Endbildschirm]
    end
    subgraph CORE [Bildverarbeitung, OpenCV]
        BG[BackgroundSubtractionPipeline]
        TP[TrackingPipeline]
        MT[MultiTracking]
        P[Person]
    end
    subgraph GAME [Spiel]
        GL[GameLogic]
        BALLS[Ball · BallFunktions · Video]
    end

    MENU -->|BG Subtraction| BG
    MENU -->|Single Mode| GL
    MENU -->|Multi Mode| MT
    GL --> TP
    GL --> BALLS
    GL --> END
    TP --> BG
    TP --> P
    MT -->|applyKnn| TP
    MT --> P
    MT -.->|Ground Truth, derzeit aus| XML[(rsrc/annotations.xml)]
```

## Klassen

```mermaid
classDiagram
    class StartMenu {
        +processEvents()
        +draw()
        -handleMenuSelection()
    }
    class GameLogic {
        +runSingleMode()
        -handleCollisions()
        -displayEndScreen()
    }
    class TrackingPipeline {
        +processFrame()
        +applyKnn()
        +getTrackedContour()
    }
    class MultiTracking {
        +processFrame()
        +loadGroundTruth()
        +calculateMOTA()
    }
    class BackgroundSubtractionPipeline {
        +applyKNN()
        +applyMixtureOfGaussians()
        +IntervalBGSubtraction()
        +improveMask()
    }
    class Person {
        +setContour()
        +extractKeypoints()
    }
    GameLogic --> TrackingPipeline : Referenz
    TrackingPipeline *-- BackgroundSubtractionPipeline
    TrackingPipeline *-- Person
    MultiTracking *-- TrackingPipeline
    MultiTracking *-- "0..*" Person : tracks
```

## Ablauf eines Frames im Single Mode

```mermaid
sequenceDiagram
    participant G as GameLogic
    participant T as TrackingPipeline
    participant B as BackgroundSubtraction
    participant V as Video / Ball
    G->>G: Kamerabild lesen
    G->>T: processFrame(frame)
    T->>B: Vorverarbeitung, KNN, improveMask
    B-->>T: Maske
    T->>T: größte Kontur, Keypoints, Optical Flow, Kalman
    G->>T: getTrackedContour()
    T-->>G: Kontur
    G->>V: addBallsToPicture(frame)
    V-->>G: Bild mit Bällen
    G->>G: Kollisionen, Punkte, Zeit, anzeigen
```

Das Tracking sieht immer das unbemalte Kamerabild, die Bälle werden erst danach gezeichnet.

## Programmfluss

- Das SFML-Menü wird beim Start eines Modus **geschlossen**. Ist der Modus fertig, ist auch die
  Schleife in `main` zu Ende und das Programm beendet sich.
- Alle Modi laufen synchron im Hauptthread.
- "New Game" auf dem Endbildschirm ruft `runSingleMode` rekursiv mit neu geöffneter Kamera auf.
- Die Bälle liegen in einer globalen Liste (`ballList`).

## Gelesene und geschriebene Dateien

Alle Pfade sind relativ zum Arbeitsverzeichnis.

| Pfad | Richtung | Wer |
|---|---|---|
| `font/Game-Of-Squids.ttf` | lesen | Menü, Endbildschirm |
| `assets/fotos/hauptmenu.jpg`, `Symbol.png` | lesen | Menü (`Symbol.png` auch Endbildschirm) |
| `assets/fotos/results.jpg` | lesen | Endbildschirm |
| `assets/audio/Voicy_Squid-Game-OST-Pink-Soldiers.ogg` | lesen | Menümusik |
| `data/output/video/{MOG2,KNN,Codebook}IMPROVED.avi` | schreiben | BG Subtraction (Codebook-Datei bleibt ohne Frames) |
| `data/output/video2.avi` | öffnen | Single Mode (es werden keine Frames geschrieben) |
| `data/output/tracking_output.avi` | schreiben | Multi Mode |

Die übrigen Dateien in `assets/audio/` und `assets/fotos/startMenu.png` werden vom Programm nicht
geladen.
