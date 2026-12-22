# Algorithmen

Dieses Dokument beschreibt, was der Code **tatsächlich tut**. Abweichungen zwischen Absicht und
Verhalten stehen unter [Bekannte Grenzen](#bekannte-grenzen).

## 1. Vorverarbeitung

`applyPreprocessing`: Gauß-Weichzeichner 3×3 mit Sigma 0.2 auf dem BGR-Bild. Bei diesem Sigma sind die
Nachbargewichte so klein, dass sich 8-Bit-Bilder praktisch nicht ändern.

## 2. Hintergrundsubtraktion

### 2.1 KNN

| Parameter | Wert |
|---|---|
| Historie | 50 Frames |
| `dist2Threshold` | 400 |
| Schattenerkennung | an, Schwelle 0.5 |

Nach `apply` entfernt eine Schwelle von 200 die als Schatten markierten Pixel. Anschließend werden
Canny-Kanten (50/150) mit der Maske geschnitten und wieder vereinigt.

### 2.2 MOG2

| Parameter | Wert |
|---|---|
| Historie | OpenCV-Standard |
| `varThreshold` | 25 |
| Schattenerkennung | an, Wert 127, Schwelle 0.5 |

Eine Schwelle von 127 behält nur echte Vordergrundpixel (255).

### 2.3 Min/Max-Intervall (Eigenentwicklung)

```text
Lernphase (Frames 1 bis 40):
    je Pixel und Farbkanal Minimum und Maximum merken, Maske = leer
Danach:
    Toleranz = 4
    Vordergrund  <=>  ein Kanal < min - Toleranz  oder  > max + Toleranz
    Schatten     <=>  ein Kanal in [0.5 * min, min)
    Maske        =    Vordergrund und nicht Schatten
```

Das Modell wird nach der Lernphase nicht mehr angepasst. Während der Lernphase sollte die Szene daher
leer sein.

### 2.4 Maskenbereinigung (`improveMask`)

```mermaid
flowchart LR
    A[Maske] --> B[Otsu-Schwelle] --> C[Median 5×5] --> D[Dilatation 5×5] --> E[Closing 5×5] --> F[Opening 5×5]
```

## 3. Single-Object-Tracking (`TrackingPipeline`)

Je Frame:

1. **Maske:** Vorverarbeitung, KNN, `improveMask`.
2. **Kontur:** `findContours` (`RETR_EXTERNAL`, `CHAIN_APPROX_SIMPLE`); gewählt wird die größte Kontur
   über 2000 px². Gibt es keine, wird der Zustand geleert.
3. **Keypoints:** jeder n-te Konturpunkt mit `n = max(1, Punktzahl / 100)` (ganzzahlig, also höchstens
   199 Punkte).
4. **Optical Flow:** pyramidales Lucas-Kanade (`calcOpticalFlowPyrLK`, OpenCV-Standardparameter);
   Punkte ohne Treffer fallen weg.
5. **Kalman-Filter:** Zustand `(x, y, vx, vy)`, Messung ist der Mittelwert der Punkte,
   Prozessrauschen 1e-2, Messrauschen 1e-1.
6. **Ergebnis:** `Person::setContour` speichert die Kontur und berechnet Box, Schwerpunkt, Fläche,
   Seitenverhältnis, Kompaktheit und HSV-Histogramm.

Eingezeichnet wird im Single Mode nichts von alledem; die Kontur dient nur der Kollisionsprüfung.

## 4. Multi-Object-Tracking (`MultiTracking`)

```mermaid
flowchart TB
    M[KNN-Maske] --> W{mehr als 30 Frames?}
    W -->|nein| V[Visualisieren]
    W -->|ja| C[Konturen ab 4500 px²] --> K[Kostenmatrix Tracks × Konturen]
    K --> H[Zuordnung] --> U[Tracks aktualisieren, neue Tracks anlegen]
    U --> F[Optical Flow] --> KF[Kalman: predict und correct je Track] --> V
```

### 4.1 Zuordnungskosten

```text
Kosten = 0.4 · Schwerpunktabstand
       + 0.2 · |Fläche Track - Fläche Kontur|
       + 0.2 · |Seitenverhältnis Track - Seitenverhältnis Kontur|
       + 0.2 · (1 - Histogramm-Korrelation)
Kosten > 80  ->  1e9 (gesperrt)
```

Das HSV-Histogramm hat 50 Hue- und 60 Sättigungs-Klassen über der Bounding Box und wird mit
`HISTCMP_CORREL` verglichen.

### 4.2 Zuordnung

`hungarianAlgorithm` reduziert Zeilen und Spalten um ihr Minimum und wählt dann gierig die erste freie
Null je Zeile. Das ist eine Vereinfachung der Ungarischen Methode ohne augmentierende Pfade. Konturen
ohne Zuordnung werden zu neuen Tracks mit fortlaufender ID.

### 4.3 Kalman-Filter je Track

Zustand `(x, y, vx, vy, ax, ay)`, Messung `(x, y)`, Messrauschen 1e-2. Das Prozessrauschen wird von
der Geschwindigkeit abhängig gesetzt: 1e-3 ab mehr als 10 Pixel pro Frame, sonst 1e-4.

## 5. Spielmechanik

| Regel | Wert |
|---|---|
| Rundendauer | 60 s |
| Bälle gleichzeitig | höchstens 10, ein neuer pro Frame |
| Radius | 20 bis 40 px |
| Start | oberer Rand, zufällige x-Position |
| Fallgeschwindigkeit | 1 oder 2 px pro Frame |
| Grün / Pink | +1 / -1 Punkt (nie unter 0) |
| Treffer | ein Konturpunkt liegt höchstens einen Radius vom Ballmittelpunkt entfernt |
| Gewonnen | ab 15 Punkten |

## Bekannte Grenzen

Aus dem Lesen des Codes abgeleitet, nicht behoben und nicht durch Testläufe bestätigt. Die betroffenen
Stellen sind im Quelltext mit Kommentaren markiert.

| Bereich | Verhalten |
|---|---|
| Single Mode | Der Kalman-Schwerpunkt wird direkt danach von `setContour` überschrieben; Optical Flow und Kalman beeinflussen das Spiel nicht. |
| Single Mode | Lucas-Kanade erhält Punkte des aktuellen Frames als Positionen im vorherigen Frame. |
| Multi Mode | Lucas-Kanade wird nie erreicht: `extractKeypoints` füllt `keypoints`, der Optical Flow liest `trackedPoints`. |
| Multi Mode | Die Track-ID wird in `applyOpticalFlow` als Konturindex verwendet. |
| Multi Mode | Tracks werden nie gelöscht; verschwundene Personen behalten ihre letzte Box. |
| Multi Mode | Die Sperre 1e9 geht bei der Zeilenreduktion verloren, wenn eine ganze Zeile gesperrt ist. |
| Multi Mode | Die Kosten sind nicht normiert, die Flächendifferenz in px² dominiert. |
| Multi Mode | Die Startwerte des Kalman-Filters werden vom ersten `predict` überschrieben. |
| Spiel | Die x-Geschwindigkeit wird auf 0 abgeschnitten, Bälle fallen senkrecht. |
| Spiel | "New Game" setzt weder Punktestand noch Ball-Liste zurück. |
| Spiel | Der Punktestand ist wegen der BGR-Reihenfolge blauviolett statt pink. |
| BG Subtraction | Ohne OpenCV-Fenster erreicht die Taste `q` das Programm nicht; die Schleife läuft weiter. |
| BG Subtraction | Die Intervall-Maske wird berechnet, aber nicht gespeichert. |
| BG Subtraction | Der Canny-Schritt im KNN-Zweig ändert die Maske nicht (Kanten sind Teilmenge der Maske). |
