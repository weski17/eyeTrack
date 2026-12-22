# Build und Troubleshooting

## Abhängigkeiten

| Paket | Wofür | Hinweis |
|---|---|---|
| C++17-Compiler, GNU make | Build | |
| `pkg-config` | findet OpenCV (`opencv4`) | |
| OpenCV 4 **mit contrib** | Bildverarbeitung | Der Code bindet `opencv2/bgsegm.hpp` und `opencv2/optflow.hpp` ein. |
| SFML **2.x** (graphics, window, system, audio) | Menü, Endbildschirm, Musik | SFML 3 hat eine andere API und passt nicht. |
| nlohmann/json | Header in `TrackingPipeline.hpp` | |
| TinyXML2 | Annotationen | liegt in `src/` und `include/` |

Es gibt kein CMake; gebaut wird mit dem `makefile`.

Die Installationsbefehle unten sind nicht in diesem Repository getestet.

```bash
# Ubuntu / Debian
sudo apt install g++ make pkg-config libopencv-dev libopencv-contrib-dev libsfml-dev nlohmann-json3-dev

# macOS (Homebrew)
brew install opencv sfml@2 nlohmann-json pkg-config
```

## Bauen und Starten

```bash
make                          # baut ./startmenu
mkdir -p data/output/video    # nötig für die Videos aus "BG Subtraction"
make run                      # oder ./startmenu, immer aus dem Projektordner
make clean                    # Objektdateien und Programm entfernen
```

Nach Änderungen an Headern einmal `make clean` ausführen: Das makefile verfolgt Header-Abhängigkeiten
nicht.

## Troubleshooting

### `ld: library 'stdc++fs' not found` (macOS)

Apple Clang braucht und kennt diese Bibliothek nicht. Die Linker-Flags lassen sich beim Aufruf
überschreiben:

```bash
make LDFLAGS="-lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio $(pkg-config --libs opencv4)"
```

### `'SFML/Graphics.hpp' file not found` (macOS, Homebrew)

Das makefile setzt keine Suchpfade für SFML. Beide Überschreibungen zusammen:

```bash
make CXX="g++ -I$(brew --prefix sfml@2)/include -I$(brew --prefix)/include -L$(brew --prefix sfml@2)/lib" \
     LDFLAGS="-lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio $(pkg-config --libs opencv4)"
```

### `opencv2/bgsegm.hpp: No such file or directory`

OpenCV wurde ohne die contrib-Module installiert.

### `Fehler beim Öffnen der Kamera!`

Es wird fest die Kamera `0` geöffnet. Prüfen, ob sie angeschlossen ist, nicht von einem anderen Programm
belegt ist und das Terminal die Kamera benutzen darf.

### Schrift, Bilder oder Musik fehlen

Alle Pfade sind relativ: aus dem Projektordner starten.

### Single Mode zeigt Bälle, aber Treffer zählen nie

- Der Ordner `data/output/` muss existieren. Lässt sich `data/output/video2.avi` nicht öffnen, findet
  kein Tracking statt. Die Datei ist deshalb versioniert.
- Die bewegte Fläche muss größer als 2000 px² sein; näher an die Kamera gehen.

### `git status` zeigt `data/output/video2.avi` als geändert

Der Single Mode öffnet diese Datei neu. Die Änderung nicht committen:

```bash
git restore data/output/video2.avi
```

### Keine Videos nach "BG Subtraction"

`data/output/video/` fehlt. Der Ordner wird nicht automatisch angelegt.

### "BG Subtraction" reagiert nicht auf `q`

In diesem Modus gibt es kein Fenster, das Tasten empfängt. Mit `Strg`+`C` im Terminal beenden; die
Videodateien sind dann möglicherweise unvollständig.
