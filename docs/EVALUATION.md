# Daten und Evaluation

## Eingaben

Das Programm arbeitet ausschließlich auf dem Live-Bild der Kamera `0`. Ein Datensatz oder Testvideos
liegen nicht im Repository.

## `rsrc/annotations.xml`

Manuell erstellte Referenz-Boxen, exportiert aus [CVAT](https://www.cvat.ai/) (Format 1.1).

| Eigenschaft | Wert |
|---|---|
| Aufgabe | `Person_dataset`, Label `Person` |
| Video | 369 Frames, 960×544 (das Video selbst ist nicht enthalten) |
| Tracks | 2 |
| Boxen | 512, in den Frames 88 bis 368 |
| davon `outside="1"` (Objekt nicht sichtbar) | 55 |

Gelesen wird die Datei von `MultiTracking::loadGroundTruth`: je `<box>` die Attribute `frame`, `xtl`,
`ytl`, `xbr`, `ybr`, gruppiert nach Frame. Der Aufruf in `processFrame` ist **auskommentiert**, im
normalen Betrieb wird die Datei also nicht benutzt. `outside` wird beim Laden nicht ausgewertet.

## Implementierte Metriken

| Ebene | Metriken | Code | Wird aufgerufen? |
|---|---|---|---|
| Masken (pixelweise) | Precision, Recall, F1, Accuracy, IoU | `calculateMetrics`, `displayMetricsForMethods` | nein |
| Single Object | Positionsfehler, F-Score der Boxen | `evaluateTrackingResults` | nein |
| Multi Object | mittlere IoU, MOTA, F1, mAP (IoU-Schwelle 0.5) | `testIoU`, `calculateMOTA`, `calculateF1Score`, `calculateMeanAveragePrecision` | nein |

Vor einer neuen Auswertung sind diese Punkte zu beachten:

- Die Multi-Object-Metriken vergleichen jeden Ground-Truth-Frame mit dem Zustand der Tracks **zum
  Zeitpunkt des Aufrufs**. Es wird keine Vorhersage je Frame gespeichert.
- MOTA zählt keine ID-Switches, weil die Zuordnung je Frame neu aufgebaut wird.
- Bei der mAP fehlt der Beitrag der ersten Detektion, und geteilt wird durch die Zahl der Boxen statt
  durch die Zahl der Frames.
- `generateGroundTruth` und `loadFirstFrameAsGroundTruth` erzeugen Referenzen aus den eigenen Masken.
  Das ist keine unabhängige Ground Truth.

## Ergebnisse aus Meilenstein 3

Quelle: [Präsentation vom 13.12.2024](milestones/Meilenstein3_W.Eskeif_M.T.Dawalibi.pdf),
Single-Object-Tracking, mittlere IoU gegen Ground-Truth-Boxen.

| Szene | Ø IoU | Einordnung in der Präsentation |
|---|--:|---|
| Statische Umgebung | 0,85 | höchste Genauigkeit |
| Verdeckung | 0,80 | gute Leistung |
| Dynamische Umgebung | 0,58 | geringste Genauigkeit |

**Nicht aus dem Repository reproduzierbar:** Die Videos fehlen, die Auswertung ist nicht angeschlossen,
und `annotations.xml` ist jünger als die Präsentation (Januar 2025).

Die Präsentation beschreibt außerdem einen früheren Stand. Abweichungen zum aktuellen Code:

| Parameter | Präsentation | Code |
|---|---|---|
| Mindestfläche der Kontur | 4000 px² | 2000 px² (Single), 4500 px² (Multi) |
| Lucas-Kanade | `maxLevel` 2, eigene Abbruchkriterien | OpenCV-Standardparameter |
| Bounding Box im Bild | eingezeichnet | im Single Mode wird nichts mehr eingezeichnet |

## Ausgabevideos

Die Modi legen ihre Ausgaben unter `data/output/` ab, siehe
[Architektur](ARCHITEKTUR.md#gelesene-und-geschriebene-dateien). Neue Aufnahmen zeigen in der Regel
Personen und gehören nicht ins Repository; `.gitignore` schließt sie aus.
