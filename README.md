<div align="center">

<img src="docs/assets/banner.png" alt="Eye Track: person tracking with classical computer vision and a motion game" width="100%">

# 🎯 Eye Track

**Person tracking with classical computer vision, and a game you play with your silhouette**

Course project in the *Computer Vision* module · Bielefeld University of Applied Sciences and Arts (HSBI) · Winter semester 2024/25

[![CI](https://github.com/weski17/eyeTrack/actions/workflows/ci.yml/badge.svg)](https://github.com/weski17/eyeTrack/actions/workflows/ci.yml)
![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![OpenCV](https://img.shields.io/badge/OpenCV-4%20%2B%20contrib-5C3EE8?logo=opencv&logoColor=white)
![SFML](https://img.shields.io/badge/SFML-2.x-8CC445?logo=sfml&logoColor=white)
![Build](https://img.shields.io/badge/build-make-427819?logo=gnu&logoColor=white)
![Code style](https://img.shields.io/badge/code%20style-clang--format-262D3A?logo=llvm&logoColor=white)
![License](https://img.shields.io/badge/license-MIT-blue)

[Highlights](#-highlights) · [Results](#-results) · [Quickstart](#-quickstart) · [Structure](#-structure) · [Documentation](#-documentation) · [Team](#-team) · [Contributing](#-contributing) · [License](#-license) · [Citation](#-citation)

</div>

---

## 💡 What is it about?

A webcam delivers images, nothing more. **Where in them is the person, and where are they moving?**
Eye Track answers this without neural networks: first the moving foreground is separated from the
background, then contours are detected and followed over time. On top of that sits a small motion game
in which your own silhouette collects falling balls.

The start menu offers three modes:

<p align="center">
  <img src="docs/assets/eyetrack-overview.png" alt="From camera to game: the start menu leads to background subtraction, single mode and multi mode" width="100%">
</p>

<details>
<summary>Diagram source (Mermaid)</summary>

```mermaid
%%{init: {"flowchart": {"curve": "basis"}}}%%
flowchart TB
    CAM[("Webcam")] --> MENU["Start menu (SFML)"]
    MENU --> BG["<b>BG Subtraction</b><br/>KNN · MOG2 · min/max interval"]
    MENU --> SINGLE["<b>Single Mode</b><br/>KNN mask · largest contour"]
    MENU --> MULTI["<b>Multi Mode</b><br/>KNN mask · all large contours"]
    BG --> VID["Mask videos (KNN, MOG2)"]
    SINGLE --> GAME["Game: falling balls, score, 60 s"]
    MULTI --> IDS["Track IDs and bounding boxes"]
    classDef data fill:#4b5563,stroke:#374151,color:#ffffff
    classDef blue fill:#2a78d6,stroke:#1d5fb0,color:#ffffff
    classDef orange fill:#eb6834,stroke:#c4511f,color:#ffffff
    classDef green fill:#1baf7a,stroke:#138a5f,color:#ffffff
    classDef out fill:#1f2937,stroke:#111827,color:#ffffff
    class CAM,MENU data
    class BG blue
    class SINGLE orange
    class MULTI green
    class VID,GAME,IDS out
```

</details>

| Mode | Question | What happens |
|:--|:--|:--|
| **BG Subtraction** | What is foreground? | Three methods run on the same image; the masks are cleaned up with morphological operations, KNN and MOG2 are saved as video. |
| **Single Mode** | Can your body be the controller? | A 60-second game: green balls add a point, pink ones remove one, 15 points win. |
| **Multi Mode** | Who is who? | Several persons get track IDs and bounding boxes. |

The building blocks and where to find them:

| Building block | Method | Code |
|:--|:--|:--|
| Foreground | KNN (history 50) · MOG2 · min/max interval, mask cleanup with Otsu, median and morphology | [`BackgroundSubtractionPipeline`](src/BackgroundSubtractionPipeline.cpp) |
| Single object | largest contour above 2000 px², keypoints, Lucas-Kanade, Kalman filter (constant velocity) | [`TrackingPipeline`](src/TrackingPipeline.cpp) |
| Multi object | contours from 4500 px², cost matrix, assignment, Kalman filter (with acceleration) | [`MultiTracking`](src/MultiTracking.cpp) · [`Person`](src/Person.cpp) |
| Game | falling balls, collision with contour points, timer, end screen | [`GameLogic`](src/GameLogic.cpp) |
| User interface | start menu with SFML, output in OpenCV windows | [`startmenu`](src/startmenu.cpp) |

---

## ✨ Highlights

| | |
|:--|:--|
| 🧩 **Three background subtraction methods** | KNN and MOG2 from OpenCV next to a self-written min/max interval model with shadow suppression. |
| 🎮 **Your silhouette is the controller** | Hits are detected with the contour of the largest moving area in the camera image. |
| 🆔 **Several persons at once** | Assignment by distance, area, aspect ratio and HSV histogram, modelled on the Hungarian method, plus a Kalman filter per track. |
| 📷 **Classical computer vision** | No neural networks and no training data: a camera, OpenCV and SFML. |
| 🔍 **Limitations documented openly** | What the code really does, including what does not work as intended: [`docs/ALGORITHMS.md`](docs/ALGORITHMS.md#known-limitations). |
| 🛠️ **Plain build** | One `makefile`; a [GitHub Actions workflow](.github/workflows/ci.yml) builds the program on Ubuntu. |

---

## 📊 Results

Single-object tracking, mean IoU against annotated boxes, as reported in the
[milestone 3 presentation](docs/milestones/Meilenstein3_W.Eskeif_M.T.Dawalibi.pdf) (in German) of
13 December 2024:

| Scene | Mean IoU |
|:--|--:|
| Static environment | 0.85 |
| Occlusion | 0.80 |
| Dynamic environment (water, trees) | 0.58 |

**Key statements of the presentation**
- Tracking is most accurate in a static environment and least accurate in a dynamic one.
- It still performs well when the person is partly occluded.

> **These values cannot be reproduced from this repository.** They come from the state of the code at
> that time. The test videos are not included, the current program does not call the evaluation, and
> some parameters have changed since. Details: [`docs/EVALUATION.md`](docs/EVALUATION.md).

**State of the current code:** in the game, only the contour from the KNN mask counts. Optical flow and
the Kalman filter are implemented but do not yet work as intended everywhere, see the
[known limitations](docs/ALGORITHMS.md#known-limitations).

---

## 🚀 Quickstart

Required: a C++17 compiler, GNU make, `pkg-config`, **OpenCV 4 with the contrib modules**, **SFML 2.x**
(SFML 3 does not fit), **nlohmann/json** and a webcam. TinyXML2 is included in the repository.

```bash
git clone https://github.com/weski17/eyeTrack.git && cd eyeTrack

# Ubuntu / Debian
sudo apt install g++ make pkg-config libopencv-dev libopencv-contrib-dev libsfml-dev nlohmann-json3-dev

make                          # builds ./startmenu
mkdir -p data/output/video    # destination of the videos from "BG Subtraction"
make run                      # starts the program (always from the project folder)
```

| Goal | Command |
|:--|:--|
| build | `make` |
| build and start | `make run` |
| remove object files and the program | `make clean` |
| list the targets | `make help` |

**macOS:** the linker does not know `-lstdc++fs`. A workaround and further notes are in
[`docs/BUILD.md`](docs/BUILD.md#troubleshooting).

From the sources to the modes:

<p align="center">
  <img src="docs/assets/eyetrack-build-run.png" alt="Build and run: the sources are built with make into startmenu, which starts background subtraction, single mode or multi mode" width="100%">
</p>

<details>
<summary>Diagram source (Mermaid)</summary>

```mermaid
%%{init: {"flowchart": {"curve": "basis"}}}%%
flowchart LR
    SRC["src/ · include/"] -- "make" --> BIN["./startmenu"]
    BIN -- "BG Subtraction" --> V[("data/output/video/<br/>KNN · MOG2")]
    BIN -- "Single Mode" --> S["game window<br/>and end screen"]
    BIN -- "Multi Mode" --> T[("tracking window and<br/>data/output/tracking_output.avi")]
    classDef data fill:#4b5563,stroke:#374151,color:#ffffff
    classDef blue fill:#2a78d6,stroke:#1d5fb0,color:#ffffff
    classDef orange fill:#eb6834,stroke:#c4511f,color:#ffffff
    classDef green fill:#1baf7a,stroke:#138a5f,color:#ffffff
    class SRC,BIN data
    class V blue
    class S orange
    class T green
```

</details>

### Controls

| Where | Key | Effect |
|:--|:--|:--|
| Start menu | `↑` / `↓`, `Enter` | select and start a mode |
| BG Subtraction | `Ctrl`+`C` in the terminal | quit (without a display window, `q` has no effect) |
| Single Mode | `q` | end the round early, followed by the end screen |
| End screen | `↑` / `↓`, `Enter` | **New Game** or **Exit** |
| Multi Mode | `q` | quit |

The program exits when a mode ends. Mount the camera firmly and keep the scene still for a moment at
the start: Multi Mode only evaluates contours after 30 frames.

---

## 🐳 Docker

The image contains the built program and its libraries. It is published with each version from v1.1.0 on. Running it
needs Linux with a webcam and an X11 display; there is no sound in the container, and Docker Desktop on Windows or
macOS does not pass a webcam through.

```bash
xhost +local:docker
docker run --rm -it --device /dev/video0 -e DISPLAY -v /tmp/.X11-unix:/tmp/.X11-unix ghcr.io/weski17/eyetrack:latest
```

The CI builds the image and checks that all libraries resolve; the program itself is not started there.

---

## 📁 Structure

```
eyeTrack/
├── src/                Implementation: main, start menu, tracking, game (plus tinyxml2.cpp)
├── include/            Headers with the class documentation (plus tinyxml2.h)
├── assets/             Images and audio of the user interface
├── font/               Font of the menus
├── rsrc/               annotations.xml (CVAT export for the evaluation)
├── data/output/        Output videos
├── docs/               Architecture, algorithms, evaluation, build, milestones/, assets/
├── .github/workflows/  CI: build on Ubuntu
└── makefile            make · make run · make clean · make help
```

[TinyXML2](https://github.com/leethomason/tinyxml2) by Lee Thomason is bundled third-party code
(zlib license, see the file header).

---

## 📚 Documentation

| Document | Contents |
|:--|:--|
| [ARCHITECTURE.md](docs/ARCHITECTURE.md) | Modules, classes, flow of the three modes, files read and written |
| [ALGORITHMS.md](docs/ALGORITHMS.md) | Background subtraction, tracking and game mechanics with all parameters, known limitations |
| [EVALUATION.md](docs/EVALUATION.md) | Data, `rsrc/annotations.xml`, metrics, results from milestone 3 |
| [BUILD.md](docs/BUILD.md) | Dependencies, building, running, troubleshooting |
| [milestones/](docs/milestones) | Presentation for milestone 3 (single-object tracking, in German) |
| [CONTRIBUTING.md](CONTRIBUTING.md) | Commits, code rules, checklist before pushing |

---

## 👥 Team

<table align="center">
  <tr>
    <td align="center"><a href="https://github.com/weski17"><img src="https://github.com/weski17.png" width="90" alt=""><br><b>Wael Eskeif</b></a><br><sub>@weski17</sub></td>
    <td align="center"><a href="https://github.com/Tareq1337"><img src="https://github.com/Tareq1337.png" width="90" alt=""><br><b>Tarek Dawalibi</b></a><br><sub>@Tareq1337</sub></td>
  </tr>
</table>

---

## 🤝 Contributing

Contributions follow the rules in [`CONTRIBUTING.md`](CONTRIBUTING.md), in short:

- **Conventional Commits** (`feat:`, `fix:`, `docs:`, `refactor:` …), one commit per logical change.
- C++17, formatted with `clang-format`; Doxygen comments in English.
- Before pushing, `make clean && make` runs through and the affected modes have been tried with a camera.
- No recordings of people, no build output, no credentials, no third-party material without a clarified license.

---

## 📄 License

- **Code:** [MIT](LICENSE) © 2024 Wael Eskeif, Tarek Dawalibi
- **Third-party material:** the MIT license does not apply to third-party material such as TinyXML2
  (zlib license), the font and the audio files.

---

## 📖 Citation

Metadata in [`CITATION.cff`](CITATION.cff) (GitHub shows "Cite this repository" for it). BibTeX:

```bibtex
@software{eskeif_dawalibi_2024_eyetrack,
  author  = {Eskeif, Wael and Dawalibi, Tarek},
  title   = {Eye Track: person tracking with classical computer vision and a motion game},
  year    = {2024},
  url     = {https://github.com/weski17/eyeTrack},
  license = {MIT}
}
```

---

## 🙏 Acknowledgements

Prof. Dr.-Ing. Jan Rexilius for the *Computer Vision* module, and the projects behind **OpenCV**,
**SFML**, **nlohmann/json**, **TinyXML2** and **CVAT**.

<div align="center">
<sub>Bielefeld University of Applied Sciences and Arts · Computer Vision · Prof. Dr.-Ing. Jan Rexilius</sub>
</div>
