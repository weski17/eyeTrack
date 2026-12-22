<div align="center">

<img src="assets/banner.svg" alt="Eye Track: Hintergrundsubtraktion, Tracking und Bewegungsspiel" width="100%">

# 🎯 Eye Track

**Wie weit kommt man mit klassischer Computer Vision, um Menschen im Kamerabild zu verfolgen und zum Controller eines Spiels zu machen?**

Projektarbeit im Modul *Computer Vision* · Hochschule Bielefeld · WS 2024/25

![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![OpenCV](https://img.shields.io/badge/OpenCV-4%20%2B%20contrib-5C3EE8?logo=opencv&logoColor=white)
![SFML](https://img.shields.io/badge/SFML-2.x-8CC445?logo=sfml&logoColor=white)
![Build](https://img.shields.io/badge/build-make-427819?logo=gnu&logoColor=white)
![License](https://img.shields.io/badge/license-MIT-blue)

[Idee](#-idee) · [Features](#-features) · [Ablauf](#-so-funktioniert-es) · [Schnellstart](#-schnellstart) · [Steuerung](#-steuerung) · [Ergebnisse](#-ergebnisse) · [Struktur](#-projektstruktur) · [Dokumentation](#-dokumentation) · [Team](#-team)

</div>

---

## 💡 Idee

Eine Webcam liefert Bilder, mehr nicht. **Wo ist darin die Person, und wohin bewegt sie sich?**
Eye Track beantwortet das ohne neuronale Netze: Zuerst wird der bewegte Vordergrund vom Hintergrund
getrennt, dann werden Konturen gesucht und über die Zeit verfolgt. Darauf setzt ein kleines
Bewegungsspiel auf, bei dem die eigene Silhouette fallende Bälle einsammelt.

<p align="center">
  <b>📷 Kamera</b> &nbsp;→&nbsp; <b>🧩 Maske</b> &nbsp;→&nbsp; <b>✏️ Kontur</b> &nbsp;→&nbsp; <b>📍 Tracking</b> &nbsp;→&nbsp; <b>🟢 Spiel</b>
</p>

---

## ✨ Features

<table>
<tr>
<td width="33%" valign="top">

### 1️⃣ BG Subtraction
Drei Verfahren auf demselben Bild: **KNN**, **MOG2** und ein selbst geschriebenes
**Min/Max-Intervallmodell** mit Schattenunterdrückung. Die Masken werden morphologisch bereinigt,
KNN und MOG2 als Video gespeichert.

*Was ist Vordergrund?*

</td>
<td width="33%" valign="top">

### 2️⃣ Single Mode
Das Spiel: **60 Sekunden**, grüne Bälle geben einen Punkt, pinke ziehen einen ab.
Getroffen wird mit der Kontur der größten bewegten Fläche im Bild. Ab **15 Punkten** gewinnt man.

*Die eigene Silhouette ist der Controller.*

</td>
<td width="33%" valign="top">

### 3️⃣ Multi Mode
Mehrere Personen mit **Track-IDs** und Bounding Boxes. Die Zuordnung nutzt Distanz, Fläche,
Seitenverhältnis und **HSV-Histogramm**, angelehnt an die Ungarische Methode, dazu ein
**Kalman-Filter** je Track.

*Wer ist wer?*

</td>
</tr>
</table>

---

## 🧠 So funktioniert es

```mermaid
flowchart LR
    CAM([Webcam]) --> MENU{Startmenü}
    MENU -->|BG Subtraction| BG[KNN · MOG2 · Intervall] --> VID[(Masken-Videos)]
    MENU -->|Single Mode| KNN1[KNN-Maske] --> BIG[größte Kontur] --> GAME[Bälle und Punkte]
    MENU -->|Multi Mode| KNN2[KNN-Maske] --> ALL[alle großen Konturen] --> ASSIGN[Zuordnung zu Track-IDs] --> DRAW[Boxen und IDs]
```

| Baustein | Verfahren | Code |
|:--|:--|:--|
| Vordergrund | KNN (Historie 50) · MOG2 · Min/Max-Intervall, danach Otsu, Median, Morphologie | [`BackgroundSubtractionPipeline`](src/BackgroundSubtractionPipeline.cpp) |
| Single Object | größte Kontur über 2000 px², Keypoints, Lucas-Kanade, Kalman (konstante Geschwindigkeit) | [`TrackingPipeline`](src/TrackingPipeline.cpp) |
| Multi Object | Konturen ab 4500 px², Kostenmatrix, Zuordnung, Kalman (mit Beschleunigung) | [`MultiTracking`](src/MultiTracking.cpp) · [`Person`](src/Person.cpp) |
| Spiel | fallende Bälle, Kollision mit Konturpunkten, Timer, Endbildschirm | [`GameLogic`](src/GameLogic.cpp) |
| Oberfläche | Startmenü mit SFML, Ausgabe in OpenCV-Fenstern | [`startmenu`](src/startmenu.cpp) |

> **Stand des Codes:** Im Spiel entscheidet allein die Kontur aus der KNN-Maske. Optical Flow und
> Kalman-Filter sind implementiert, wirken aber noch nicht überall wie gedacht. Die bekannten Grenzen
> sind offen dokumentiert: [`docs/ALGORITHMEN.md`](docs/ALGORITHMEN.md#bekannte-grenzen).

---

## 🚀 Schnellstart

Benötigt: C++17-Compiler, GNU make, `pkg-config`, **OpenCV 4 mit contrib-Modulen**, **SFML 2.x**,
**nlohmann/json** und eine Webcam. TinyXML2 liegt im Repository.

```bash
git clone https://github.com/weski17/eyeTrack.git && cd eyeTrack

# Ubuntu / Debian (Paketnamen, bitte bei Problemen docs/BUILD.md lesen)
sudo apt install g++ make pkg-config libopencv-dev libopencv-contrib-dev libsfml-dev nlohmann-json3-dev

make                          # baut ./startmenu
mkdir -p data/output/video    # Ablage für die Videos aus "BG Subtraction"
make run                      # startet das Programm (immer aus dem Projektordner)
```

**macOS:** Der Linker kennt `-lstdc++fs` nicht. Workaround und weitere Hinweise in
[`docs/BUILD.md`](docs/BUILD.md#troubleshooting).

---

## 🎮 Steuerung

| Wo | Taste | Wirkung |
|:--|:--|:--|
| Startmenü | `↑` / `↓`, `Enter` | Modus wählen und starten |
| BG Subtraction | `Strg`+`C` im Terminal | beenden (ohne Anzeigefenster greift `q` nicht) |
| Single Mode | `q` | Runde vorzeitig beenden, danach Endbildschirm |
| Endbildschirm | `↑` / `↓`, `Enter` | **New Game** oder **Exit** |
| Multi Mode | `q` | beenden |

Nach dem Ende eines Modus beendet sich das Programm.

**Tipps:** Kamera fest aufstellen und das Bild zu Beginn kurz ruhig halten. Der Multi Mode wertet
Konturen erst nach 30 Frames aus.

---

## 📊 Ergebnisse

Single-Object-Tracking, mittlere IoU gegen annotierte Boxen, laut
[Meilenstein-3-Präsentation](docs/milestones/Meilenstein3_W.Eskeif_M.T.Dawalibi.pdf) vom 13.12.2024:

| Szene | Ø IoU |
|:--|--:|
| Statische Umgebung | **0,85** |
| Verdeckung | **0,80** |
| Dynamische Umgebung (Wasser, Bäume) | **0,58** |

Diese Werte stammen vom damaligen Stand. Die Testvideos liegen nicht im Repository und die Auswertung
wird vom aktuellen Programm nicht aufgerufen, deshalb lassen sie sich hier nicht nachrechnen.
Details: [`docs/EVALUATION.md`](docs/EVALUATION.md).

---

## 📁 Projektstruktur

```
eyeTrack/
├── src/            🧩 Implementierung (main · startmenu · Tracking · Spiel), dazu tinyxml2.cpp
├── include/        📐 Header mit Dokumentation der Klassen, dazu tinyxml2.h
├── assets/         🎨 Banner, Bilder und Audio der Oberfläche
├── font/           🔤 Schriftart der Menüs
├── rsrc/           🏷️ annotations.xml (CVAT-Export für die Auswertung)
├── data/output/    💾 Ausgabevideos
├── docs/           📚 Architektur · Algorithmen · Evaluation · Build · milestones/
└── makefile        🛠️ make · make run · make clean · make help
```

[TinyXML2](https://github.com/leethomason/tinyxml2) von Lee Thomason ist eingebundener Fremdcode
(zlib-Lizenz, siehe Dateikopf).

---

## 📚 Dokumentation

| Dokument | Inhalt |
|:--|:--|
| 🏗️ [**ARCHITEKTUR.md**](docs/ARCHITEKTUR.md) | Module, Klassen, Ablauf der drei Modi, Dateien, die gelesen und geschrieben werden |
| 🧠 [**ALGORITHMEN.md**](docs/ALGORITHMEN.md) | Hintergrundsubtraktion, Tracking und Spielmechanik mit allen Parametern, bekannte Grenzen |
| 📊 [**EVALUATION.md**](docs/EVALUATION.md) | Daten, `rsrc/annotations.xml`, Metriken, Ergebnisse aus Meilenstein 3 |
| 🛠️ [**BUILD.md**](docs/BUILD.md) | Abhängigkeiten, Bauen, Starten, Troubleshooting |
| 📝 [**milestones/**](docs/milestones) | Präsentation zu Meilenstein 3 (Single Object Tracking) |
| 🤝 [**CONTRIBUTING.md**](CONTRIBUTING.md) | Regeln für Beiträge |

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

Lizenz: [MIT](LICENSE) © 2024 Wael Eskeif, Tarek Dawalibi. Gilt nicht für Fremdmaterial wie
TinyXML2, Schriftart und Audiodateien.

<div align="center">
<sub>Hochschule Bielefeld · Computer Vision · Prof. Dr.-Ing. Jan Rexilius</sub>
</div>
