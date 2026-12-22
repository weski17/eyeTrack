# Algorithms

This document describes what the code **actually does**. Differences between intention and behaviour
are listed under [Known limitations](#known-limitations).

## 1. Preprocessing

`applyPreprocessing`: 3×3 Gaussian blur with sigma 0.2 on the BGR image. With this sigma the neighbour
weights are so small that 8-bit images practically do not change.

## 2. Background subtraction

### 2.1 KNN

| Parameter | Value |
|---|---|
| History | 50 frames |
| `dist2Threshold` | 400 |
| Shadow detection | on, threshold 0.5 |

After `apply`, a threshold of 200 removes the pixels marked as shadow. Then Canny edges (50/150) are
intersected with the mask and merged with it again.

### 2.2 MOG2

| Parameter | Value |
|---|---|
| History | OpenCV default |
| `varThreshold` | 25 |
| Shadow detection | on, value 127, threshold 0.5 |

A threshold of 127 keeps only true foreground pixels (255).

### 2.3 Min/max interval (own development)

```text
Learning phase (frames 1 to 40):
    remember minimum and maximum per pixel and colour channel, mask = empty
Afterwards:
    Tolerance = 4
    Foreground  <=>  a channel < min - tolerance  or  > max + tolerance
    Shadow      <=>  a channel in [0.5 * min, min)
    Mask        =    foreground and not shadow
```

The model is no longer adapted after the learning phase. The scene should therefore be empty during
the learning phase.

### 2.4 Mask cleanup (`improveMask`)

<p align="center">
  <img src="assets/eyetrack-mask-cleanup.png" alt="Mask cleanup: Otsu threshold, median, dilation, closing and opening, each 5x5" width="100%">
</p>

<details>
<summary>Diagram source (Mermaid)</summary>

```mermaid
flowchart LR
    A[Mask] --> B[Otsu threshold] --> C[Median 5×5] --> D[Dilation 5×5] --> E[Closing 5×5] --> F[Opening 5×5]
```

</details>

## 3. Single-object tracking (`TrackingPipeline`)

For each frame:

1. **Mask:** preprocessing, KNN, `improveMask`.
2. **Contour:** `findContours` (`RETR_EXTERNAL`, `CHAIN_APPROX_SIMPLE`); the largest contour above
   2000 px² is chosen. If there is none, the state is cleared.
3. **Keypoints:** every n-th contour point with `n = max(1, number of points / 100)` (integer, so at
   most 199 points).
4. **Optical flow:** pyramidal Lucas-Kanade (`calcOpticalFlowPyrLK`, OpenCV default parameters);
   points without a match are dropped.
5. **Kalman filter:** state `(x, y, vx, vy)`, the measurement is the mean of the points, process noise
   1e-2, measurement noise 1e-1.
6. **Result:** `Person::setContour` stores the contour and computes box, centroid, area, aspect ratio,
   compactness and HSV histogram.

In Single Mode none of this is drawn; the contour is only used for the collision check.

## 4. Multi-object tracking (`MultiTracking`)

<p align="center">
  <img src="assets/eyetrack-multi-tracking.png" alt="Multi tracking per frame: KNN mask, contours, cost matrix, assignment, track update, optical flow, Kalman filter and visualization" width="100%">
</p>

<details>
<summary>Diagram source (Mermaid)</summary>

```mermaid
flowchart TB
    M[KNN mask] --> W{more than 30 frames?}
    W -->|no| V[Visualize]
    W -->|yes| C[Contours from 4500 px²] --> K[Cost matrix tracks × contours]
    K --> H[Assignment] --> U[Update tracks, create new tracks]
    U --> F[Optical flow] --> KF[Kalman: predict and correct per track] --> V
```

</details>

### 4.1 Assignment cost

```text
Cost = 0.4 · centroid distance
     + 0.2 · |area of track - area of contour|
     + 0.2 · |aspect ratio of track - aspect ratio of contour|
     + 0.2 · (1 - histogram correlation)
Cost > 80  ->  1e9 (blocked)
```

The HSV histogram has 50 hue and 60 saturation bins over the bounding box and is compared with
`HISTCMP_CORREL`.

### 4.2 Assignment

`hungarianAlgorithm` reduces rows and columns by their minimum and then greedily picks the first free
zero of each row. This is a simplification of the Hungarian method without augmenting paths. Contours
without an assignment become new tracks with consecutive IDs.

### 4.3 Kalman filter per track

State `(x, y, vx, vy, ax, ay)`, measurement `(x, y)`, measurement noise 1e-2. The process noise is set
depending on the velocity: 1e-3 above 10 pixels per frame, otherwise 1e-4.

## 5. Game mechanics

| Rule | Value |
|---|---|
| Round duration | 60 s |
| Balls at the same time | at most 10, one new ball per frame |
| Radius | 20 to 40 px |
| Start | top edge, random x position |
| Falling speed | 1 or 2 px per frame |
| Green / pink | +1 / -1 point (never below 0) |
| Hit | a contour point is at most one radius away from the ball centre |
| Win | from 15 points |

## Known limitations

Derived from reading the code, not fixed and not confirmed by test runs. The affected places are marked
with comments in the source code.

| Area | Behaviour |
|---|---|
| Single Mode | The Kalman centroid is overwritten right afterwards by `setContour`; optical flow and Kalman do not affect the game. |
| Single Mode | Lucas-Kanade receives points of the current frame as positions in the previous frame. |
| Multi Mode | Lucas-Kanade is never reached: `extractKeypoints` fills `keypoints`, the optical flow reads `trackedPoints`. |
| Multi Mode | The track ID is used as a contour index in `applyOpticalFlow`. |
| Multi Mode | Tracks are never deleted; persons who have disappeared keep their last box. |
| Multi Mode | The 1e9 block is lost during row reduction if a whole row is blocked. |
| Multi Mode | The costs are not normalized, the area difference in px² dominates. |
| Multi Mode | The initial values of the Kalman filter are overwritten by the first `predict`. |
| Game | The x velocity is truncated to 0, balls fall straight down. |
| Game | "New Game" resets neither the score nor the ball list. |
| Game | The score is blue-violet instead of pink because of the BGR order. |
| BG Subtraction | Without an OpenCV window the key `q` does not reach the program; the loop keeps running. |
| BG Subtraction | The interval mask is computed but not saved. |
| BG Subtraction | The Canny step in the KNN branch does not change the mask (the edges are a subset of the mask). |
