# Build and troubleshooting

## Dependencies

| Package | Purpose | Note |
|---|---|---|
| C++17 compiler, GNU make | build | |
| `pkg-config` | finds OpenCV (`opencv4`) | |
| OpenCV 4 **with contrib** | image processing | The code includes `opencv2/bgsegm.hpp` and `opencv2/optflow.hpp`. |
| SFML **2.x** (graphics, window, system, audio) | menu, end screen, music | SFML 3 has a different API and does not fit. |
| nlohmann/json | header in `TrackingPipeline.hpp` | |
| TinyXML2 | annotations | included in `src/` and `include/` |

There is no CMake; the project is built with the `makefile`.

The Ubuntu package list is the same as in the [CI workflow](../.github/workflows/ci.yml), which builds on
Ubuntu 24.04 but does not start the program. The macOS command has not been tested in this repository.

```bash
# Ubuntu / Debian
sudo apt install g++ make pkg-config libopencv-dev libopencv-contrib-dev libsfml-dev nlohmann-json3-dev

# macOS (Homebrew)
brew install opencv sfml@2 nlohmann-json pkg-config
```

## Building and running

```bash
make                          # builds ./startmenu
mkdir -p data/output/video    # required for the videos from "BG Subtraction"
make run                      # or ./startmenu, always from the project folder
make clean                    # remove object files and the program
```

After changing headers, run `make clean` once: the makefile does not track header dependencies.

## Troubleshooting

### `ld: library 'stdc++fs' not found` (macOS)

Apple Clang neither needs nor knows this library. The linker flags can be overridden on the command
line:

```bash
make LDFLAGS="-lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio $(pkg-config --libs opencv4)"
```

### `'SFML/Graphics.hpp' file not found` (macOS, Homebrew)

The makefile sets no search paths for SFML. Both overrides together:

```bash
make CXX="g++ -I$(brew --prefix sfml@2)/include -I$(brew --prefix)/include -L$(brew --prefix sfml@2)/lib" \
     LDFLAGS="-lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio $(pkg-config --libs opencv4)"
```

### `opencv2/bgsegm.hpp: No such file or directory`

OpenCV was installed without the contrib modules.

### `Failed to open the camera!`

Camera `0` is hard-coded. Check that it is connected, not in use by another program and that the
terminal is allowed to use the camera.

### Font, images or music are missing

All paths are relative: start the program from the project folder.

### Single Mode shows balls, but hits never count

- The folder `data/output/` must exist. If `data/output/video2.avi` cannot be opened, no tracking takes
  place. This is why the file is under version control.
- The moving area must be larger than 2000 px²; move closer to the camera.

### `git status` shows `data/output/video2.avi` as modified

Single Mode reopens this file. Do not commit the change:

```bash
git restore data/output/video2.avi
```

### No videos after "BG Subtraction"

`data/output/video/` is missing. The folder is not created automatically.

### "BG Subtraction" does not react to `q`

This mode has no window that receives key presses. Quit with `Ctrl`+`C` in the terminal; the video
files may then be incomplete.
