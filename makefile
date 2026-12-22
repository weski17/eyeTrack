# Eye Track: build with GNU make. Run from the project folder.
#
#   make          builds ./startmenu
#   make run      builds and starts the program
#   make clean    removes object files and the program
#   make help     lists the targets
#
# Requirements and known issues (e.g. -lstdc++fs on macOS): docs/BUILD.md

# Compiler
CXX = g++

# Compiler flags
CXXFLAGS = -Wall -std=c++17 `pkg-config --cflags opencv4`

# SFML and OpenCV libraries
LDFLAGS = -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio `pkg-config --libs opencv4` -lstdc++fs

# Name of the executable
TARGET = startmenu

# Directories for source and header files
SRC_DIR = src
INC_DIR = include

# Source files
SRCS = $(SRC_DIR)/main.cpp \
       $(SRC_DIR)/startmenu.cpp \
       $(SRC_DIR)/BackgroundSubtractionPipeline.cpp \
       $(SRC_DIR)/TrackingPipeline.cpp \
       $(SRC_DIR)/Person.cpp \
       $(SRC_DIR)/MultiTracking.cpp\
       $(SRC_DIR)/tinyxml2.cpp\
       $(SRC_DIR)/Video.cpp \
       $(SRC_DIR)/Ball.cpp \
       $(SRC_DIR)/BallFunctions.cpp \
       $(SRC_DIR)/GameLogic.cpp


# Object files (created next to the sources in the source directory)
OBJS = $(SRCS:$(SRC_DIR)/%.cpp=$(SRC_DIR)/%.o)

# Default target that builds the project
all: $(TARGET) ## Build the program

# Link the object files into the final executable
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS) $(LDFLAGS)

# Compile each source file into an object file
$(SRC_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(CXX) $(CXXFLAGS) -I$(INC_DIR) -c $< -o $@

# Clean the project (remove object files and the executable)
clean: ## Remove object files and the program
	rm -f $(OBJS) $(TARGET)

# Start from the project folder because assets and outputs use relative paths
run: $(TARGET) ## Build and run
	./$(TARGET)

help: ## Show this overview
	@grep -E '^[a-z]+:.*##' $(firstword $(MAKEFILE_LIST)) | awk -F':.*## ' '{printf "  %-8s %s\n", $$1, $$2}'

# Phony targets
.PHONY: all clean run help
