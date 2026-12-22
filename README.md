<div align="center">

<img src="assets/banner.svg" alt="Eye Track: background subtraction, tracking and motion game" width="100%">

# 🎯 Eye Track

**How far can classical computer vision take you in tracking people in a camera image and turning them into the controller of a game?**

Course project in the *Computer Vision* module · Bielefeld University of Applied Sciences and Arts · Winter semester 2024/25

![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![OpenCV](https://img.shields.io/badge/OpenCV-4%20%2B%20contrib-5C3EE8?logo=opencv&logoColor=white)
![SFML](https://img.shields.io/badge/SFML-2.x-8CC445?logo=sfml&logoColor=white)
![Build](https://img.shields.io/badge/build-make-427819?logo=gnu&logoColor=white)
![License](https://img.shields.io/badge/license-MIT-blue)

[Idea](#-idea) · [Features](#-features) · [How it works](#-how-it-works) · [Quick start](#-quick-start) · [Controls](#-controls) · [Results](#-results) · [Structure](#-project-structure) · [Documentation](#-documentation) · [Team](#-team)

</div>

---

## 💡 Idea

A webcam delivers images, nothing more. **Where in them is the person, and where are they moving?**
Eye Track answers this without neural networks: first the moving foreground is separated from the
background, then contours are detected and tracked over time. On top of that sits a small motion game
in which your own silhouette collects falling balls.

<p align="center">
  <b>📷 Camera</b> &nbsp;→&nbsp; <b>🧩 Mask</b> &nbsp;→&nbsp; <b>✏️ Contour</b> &nbsp;→&nbsp; <b>📍 Tracking</b> &nbsp;→&nbsp; <b>🟢 Game</b>
</p>

---

## ✨ Features

<table>
<tr>
<td width="33%" valign="top">

### 1️⃣ BG Subtraction
Three methods on the same image: **KNN**, **MOG2** and a self-written
**min/max interval model** with shadow suppression. The masks are cleaned up with morphological
operations; KNN and MOG2 are saved as video.

*What is foreground?*

</td>
<td width="33%" valign="top">

### 2️⃣ Single Mode
The game: **60 seconds**, green balls give a point, pink ones take one away.
Hits are detected with the contour of the largest moving area in the image. **15 points** win.

*Your own silhouette is the controller.*

</td>
<td width="33%" valign="top">

### 3️⃣ Multi Mode
Several persons with **track IDs** and bounding boxes. The assignment uses distance, area,
aspect ratio and **HSV histogram**, modelled on the Hungarian method, plus a
**Kalman filter** per track.

*Who is who?*

</td>
</tr>
</table>

---

## 🧠 How it works

```mermaid
flowchart LR
    CAM([Webcam]) --> MENU{Start menu}
    MENU -->|BG Subtraction| BG[KNN · MOG2 · Interval] --> VID[(Mask videos)]
    MENU -->|Single Mode| KNN1[KNN mask] --> BIG[Largest contour] --> GAME[Balls and score]
    MENU -->|Multi Mode| KNN2[KNN mask] --> ALL[All large contours] --> ASSIGN[Assignment to track IDs] --> DRAW[Boxes and IDs]
```

| Building block | Method | Code |
|:--|:--|:--|
| Foreground | KNN (history 50) · MOG2 · min/max interval, followed by Otsu, median, morphology | [`BackgroundSubtractionPipeline`](src/BackgroundSubtractionPipeline.cpp) |
| Single object | largest contour above 2000 px², keypoints, Lucas-Kanade, Kalman (constant velocity) | [`TrackingPipeline`](src/TrackingPipeline.cpp) |
| Multi object | contours from 4500 px², cost matrix, assignment, Kalman (with acceleration) | [`MultiTracking`](src/MultiTracking.cpp) · [`Person`](src/Person.cpp) |
| Game | falling balls, collision with contour points, timer, end screen | [`GameLogic`](src/GameLogic.cpp) |
| User interface | start menu with SFML, output in OpenCV windows | [`startmenu`](src/startmenu.cpp) |

> **State of the code:** In the game, only the contour from the KNN mask counts. Optical flow and the
> Kalman filter are implemented but do not yet work as intended everywhere. The known limitations are
> documented openly: [`docs/ALGORITHMS.md`](docs/ALGORITHMS.md#known-limitations).

---

## 🚀 Quick start

Required: a C++17 compiler, GNU make, `pkg-config`, **OpenCV 4 with the contrib modules**, **SFML 2.x**,
**nlohmann/json** and a webcam. TinyXML2 is included in the repository.

```bash
git clone https://github.com/weski17/eyeTrack.git && cd eyeTrack

# Ubuntu / Debian (package names; see docs/BUILD.md if you run into problems)
sudo apt install g++ make pkg-config libopencv-dev libopencv-contrib-dev libsfml-dev nlohmann-json3-dev

make                          # builds ./startmenu
mkdir -p data/output/video    # destination of the videos from "BG Subtraction"
make run                      # starts the program (always from the project folder)
```

**macOS:** The linker does not know `-lstdc++fs`. A workaround and further notes are in
[`docs/BUILD.md`](docs/BUILD.md#troubleshooting).

---

## 🎮 Controls

| Where | Key | Effect |
|:--|:--|:--|
| Start menu | `↑` / `↓`, `Enter` | select and start a mode |
| BG Subtraction | `Ctrl`+`C` in the terminal | quit (without a display window, `q` has no effect) |
| Single Mode | `q` | end the round early, followed by the end screen |
| End screen | `↑` / `↓`, `Enter` | **New Game** or **Exit** |
| Multi Mode | `q` | quit |

The program exits when a mode ends.

**Tips:** Mount the camera firmly and keep the scene still for a moment at the start. Multi Mode only
evaluates contours after 30 frames.

---

## 📊 Results

Single-object tracking, mean IoU against annotated boxes, according to the
[milestone 3 presentation](docs/milestones/Meilenstein3_W.Eskeif_M.T.Dawalibi.pdf) (in German) of
13 December 2024:

| Scene | Mean IoU |
|:--|--:|
| Static environment | **0.85** |
| Occlusion | **0.80** |
| Dynamic environment (water, trees) | **0.58** |

These values come from the state of the code at that time. The test videos are not in the repository
and the current program does not call the evaluation, so they cannot be reproduced here.
Details: [`docs/EVALUATION.md`](docs/EVALUATION.md).

---

## 📁 Project structure

```
eyeTrack/
├── src/            🧩 Implementation (main · startmenu · tracking · game), plus tinyxml2.cpp
├── include/        📐 Headers with the class documentation, plus tinyxml2.h
├── assets/         🎨 Banner, images and audio of the user interface
├── font/           🔤 Font of the menus
├── rsrc/           🏷️ annotations.xml (CVAT export for the evaluation)
├── data/output/    💾 Output videos
├── docs/           📚 Architecture · algorithms · evaluation · build · milestones/
└── makefile        🛠️ make · make run · make clean · make help
```

[TinyXML2](https://github.com/leethomason/tinyxml2) by Lee Thomason is bundled third-party code
(zlib license, see the file header).

---

## 📚 Documentation

| Document | Contents |
|:--|:--|
| 🏗️ [**ARCHITECTURE.md**](docs/ARCHITECTURE.md) | Modules, classes, flow of the three modes, files read and written |
| 🧠 [**ALGORITHMS.md**](docs/ALGORITHMS.md) | Background subtraction, tracking and game mechanics with all parameters, known limitations |
| 📊 [**EVALUATION.md**](docs/EVALUATION.md) | Data, `rsrc/annotations.xml`, metrics, results from milestone 3 |
| 🛠️ [**BUILD.md**](docs/BUILD.md) | Dependencies, building, running, troubleshooting |
| 📝 [**milestones/**](docs/milestones) | Presentation for milestone 3 (single-object tracking, in German) |
| 🤝 [**CONTRIBUTING.md**](CONTRIBUTING.md) | Contribution rules |

---

## 👥 Team

<table>
<tr>
<td align="center" width="50%">
<b>Wael Eskeif</b><br>
<a href="https://github.com/weski17">@weski17</a>
</td>
<td align="center" width="50%">
<b>Tarek Dawalibi</b>
</td>
</tr>
</table>

License: [MIT](LICENSE) © 2024 Wael Eskeif, Tarek Dawalibi. It does not apply to third-party material
such as TinyXML2, the font and the audio files.

<div align="center">
<sub>Bielefeld University of Applied Sciences and Arts · Computer Vision · Prof. Dr.-Ing. Jan Rexilius</sub>
</div>
