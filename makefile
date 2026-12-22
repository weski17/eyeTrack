# Eye Track: Build mit GNU make. Aus dem Projektordner aufrufen.
#
#   make          baut ./startmenu
#   make run      baut und startet das Programm
#   make clean    entfernt Objektdateien und das Programm
#   make help     listet die Ziele
#
# Voraussetzungen und bekannte Probleme (z. B. -lstdc++fs unter macOS): docs/BUILD.md

# Compiler
CXX = g++

# Compiler-Flags
CXXFLAGS = -Wall -std=c++17 `pkg-config --cflags opencv4`

# SFML- und OpenCV-Bibliotheken
LDFLAGS = -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio `pkg-config --libs opencv4` -lstdc++fs

# Name der ausführbaren Datei
TARGET = startmenu

# Verzeichnisse für Quell- und Header-Dateien
SRC_DIR = src
INC_DIR = include

# Quell-Dateien
SRCS = $(SRC_DIR)/main.cpp \
       $(SRC_DIR)/startmenu.cpp \
       $(SRC_DIR)/BackgroundSubtractionPipeline.cpp \
       $(SRC_DIR)/TrackingPipeline.cpp \
       $(SRC_DIR)/Person.cpp \
       $(SRC_DIR)/MultiTracking.cpp\
       $(SRC_DIR)/tinyxml2.cpp\
       $(SRC_DIR)/Video.cpp \
       $(SRC_DIR)/Ball.cpp \
       $(SRC_DIR)/BallFunktions.cpp \
       $(SRC_DIR)/GameLogic.cpp


# Objekt-Dateien (erzeugt entsprechende Objektdateien im Quellverzeichnis)
OBJS = $(SRCS:$(SRC_DIR)/%.cpp=$(SRC_DIR)/%.o)

# Standard-Ziel zum Erstellen des Projekts
all: $(TARGET) ## Programm bauen

# Verknüpfe Objektdateien, um die endgültige ausführbare Datei zu erstellen
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS) $(LDFLAGS)

# Kompiliere jede Quelldatei zu einer Objektdatei
$(SRC_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(CXX) $(CXXFLAGS) -I$(INC_DIR) -c $< -o $@

# Bereinige das Projekt (entferne Objektdateien und die ausführbare Datei)
clean: ## Objektdateien und Programm entfernen
	rm -f $(OBJS) $(TARGET)

# Start aus dem Projektordner, weil Assets und Ausgaben relative Pfade haben
run: $(TARGET) ## Bauen und starten
	./$(TARGET)

help: ## Diese Übersicht
	@grep -E '^[a-z]+:.*##' $(firstword $(MAKEFILE_LIST)) | awk -F':.*## ' '{printf "  %-8s %s\n", $$1, $$2}'

# Phony-Ziele
.PHONY: all clean run help
