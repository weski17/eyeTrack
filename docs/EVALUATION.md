# Data and evaluation

## Inputs

The program works exclusively on the live image of camera `0`. The repository contains no dataset and
no test videos.

## `rsrc/annotations.xml`

Manually created reference boxes, exported from [CVAT](https://www.cvat.ai/) (format 1.1).

| Property | Value |
|---|---|
| Task | `Person_dataset`, label `Person` |
| Video | 369 frames, 960×544 (the video itself is not included) |
| Tracks | 2 |
| Boxes | 512, in frames 88 to 368 |
| of which `outside="1"` (object not visible) | 55 |

The file is read by `MultiTracking::loadGroundTruth`: for each `<box>` the attributes `frame`, `xtl`,
`ytl`, `xbr`, `ybr`, grouped by frame. The call in `processFrame` is **commented out**, so the file is
not used in normal operation. `outside` is not evaluated when loading.

## Implemented metrics

| Level | Metrics | Code | Called? |
|---|---|---|---|
| Masks (pixel-wise) | precision, recall, F1, accuracy, IoU | `calculateMetrics`, `displayMetricsForMethods` | no |
| Single object | position error, F-score of the boxes | `evaluateTrackingResults` | no |
| Multi object | mean IoU, MOTA, F1, mAP (IoU threshold 0.5) | `testIoU`, `calculateMOTA`, `calculateF1Score`, `calculateMeanAveragePrecision` | no |

Keep the following points in mind before a new evaluation:

- The multi-object metrics compare every ground truth frame with the state of the tracks **at the time
  of the call**. No per-frame prediction is stored.
- MOTA counts no ID switches because the assignment is rebuilt for every frame.
- The mAP misses the contribution of the first detection, and it divides by the number of boxes instead
  of the number of frames.
- `generateGroundTruth` and `loadFirstFrameAsGroundTruth` create references from the program's own
  masks. This is not independent ground truth.

## Results from milestone 3

Source: [presentation of 13 December 2024](milestones/Meilenstein3_W.Eskeif_M.T.Dawalibi.pdf) (in
German), single-object tracking, mean IoU against ground truth boxes.

| Scene | Mean IoU | Assessment in the presentation |
|---|--:|---|
| Static environment | 0.85 | highest accuracy |
| Occlusion | 0.80 | good performance |
| Dynamic environment | 0.58 | lowest accuracy |

**Not reproducible from the repository:** the videos are missing, the evaluation is not wired up, and
`annotations.xml` is newer than the presentation (January 2025).

The presentation also describes an earlier state. Differences from the current code:

| Parameter | Presentation | Code |
|---|---|---|
| Minimum contour area | 4000 px² | 2000 px² (single), 4500 px² (multi) |
| Lucas-Kanade | `maxLevel` 2, own termination criteria | OpenCV default parameters |
| Bounding box in the image | drawn | nothing is drawn any more in Single Mode |

## Output videos

The modes store their outputs under `data/output/`, see
[Architecture](ARCHITECTURE.md#files-read-and-written). New recordings usually show people and do not
belong in the repository; `.gitignore` excludes them.
