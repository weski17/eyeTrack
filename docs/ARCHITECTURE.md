# Architecture

Eye Track is a single C++17 program (`startmenu`). SFML provides the menu, end screen and music;
OpenCV handles the camera, image processing, video output and the windows of the modes.

## Modules

| File (`src/`, `include/`) | Responsibility |
|---|---|
| `main.cpp` | SFML window, create objects, open camera `0`, event loop |
| `startmenu` | draw and operate the menu, run the selected mode |
| `BackgroundSubtractionPipeline` | KNN, MOG2, interval method, mask cleanup, metrics, videos |
| `TrackingPipeline` | single-object tracking; provides the mask (`applyKnn`) and the contour |
| `MultiTracking` | multi-object tracking, assignment, visualization, FPS, tracking metrics |
| `Person` | state of a track: contour, box, centroid, keypoints, HSV histogram |
| `GameLogic` | game loop, collisions, score, timer, end screen |
| `Ball`, `BallFunctions`, `Video` | create, move, remove and draw balls |
| `tinyxml2` | third-party code for reading the annotations |

## Overview

<p align="center">
  <img src="assets/eyetrack-architecture.png" alt="Architecture in three layers: user interface, game and image processing" width="100%">
</p>

<details>
<summary>Diagram source (Mermaid)</summary>

```mermaid
flowchart TB
    subgraph UI [User interface, SFML]
        MAIN[main.cpp] --> MENU[StartMenu]
        END[End screen]
    end
    subgraph CORE [Image processing, OpenCV]
        BG[BackgroundSubtractionPipeline]
        TP[TrackingPipeline]
        MT[MultiTracking]
        P[Person]
    end
    subgraph GAME [Game]
        GL[GameLogic]
        BALLS[Ball · BallFunctions · Video]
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
    MT -.->|Ground truth, currently off| XML[(rsrc/annotations.xml)]
```

</details>

## Classes

<p align="center">
  <img src="assets/eyetrack-classes.png" alt="Class diagram: StartMenu, GameLogic, TrackingPipeline, MultiTracking, BackgroundSubtractionPipeline and Person" width="100%">
</p>

<details>
<summary>Diagram source (Mermaid)</summary>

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
    GameLogic --> TrackingPipeline : reference
    TrackingPipeline *-- BackgroundSubtractionPipeline
    TrackingPipeline *-- Person
    MultiTracking *-- TrackingPipeline
    MultiTracking *-- "0..*" Person : tracks
```

</details>

## Processing of a frame in Single Mode

<p align="center">
  <img src="assets/eyetrack-sequence.png" alt="Sequence of one frame in single mode between GameLogic, TrackingPipeline, background subtraction and ball rendering" width="100%">
</p>

<details>
<summary>Diagram source (Mermaid)</summary>

```mermaid
sequenceDiagram
    participant G as GameLogic
    participant T as TrackingPipeline
    participant B as BackgroundSubtraction
    participant V as Video / Ball
    G->>G: read camera frame
    G->>T: processFrame(frame)
    T->>B: preprocessing, KNN, improveMask
    B-->>T: mask
    T->>T: largest contour, keypoints, optical flow, Kalman
    G->>T: getTrackedContour()
    T-->>G: contour
    G->>V: addBallsToPicture(frame)
    V-->>G: image with balls
    G->>G: collisions, score, time, display
```

</details>

The tracking always sees the unpainted camera image; the balls are only drawn afterwards.

## Program flow

- The SFML menu is **closed** when a mode starts. Once the mode is finished, the loop in `main` has
  ended as well and the program exits.
- All modes run synchronously in the main thread.
- "New Game" on the end screen calls `runSingleMode` recursively with a newly opened camera.
- The balls are kept in a global list (`ballList`).

## Files read and written

All paths are relative to the working directory.

| Path | Direction | Who |
|---|---|---|
| `font/Game-Of-Squids.ttf` | read | menu, end screen |
| `assets/fotos/hauptmenu.jpg`, `Symbol.png` | read | menu (`Symbol.png` also end screen) |
| `assets/fotos/results.jpg` | read | end screen |
| `assets/audio/Voicy_Squid-Game-OST-Pink-Soldiers.ogg` | read | menu music |
| `data/output/video/{MOG2,KNN,Codebook}IMPROVED.avi` | write | BG Subtraction (the Codebook file stays without frames) |
| `data/output/video2.avi` | open | Single Mode (no frames are written) |
| `data/output/tracking_output.avi` | write | Multi Mode |

The other files in `assets/audio/` and `assets/fotos/startMenu.png` are not loaded by the program.
