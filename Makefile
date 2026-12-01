# Compiler and flags
CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -O2

# SDL2 flags
SDL_CFLAGS := $(shell sdl2-config --cflags)
SDL_LIBS   := $(shell sdl2-config --libs)

# Source files
SRCS = main.cpp cpu.cpp
HEADERS = cpu.hpp constants.hpp display.hpp

# Output executable
TARGET = chip8

all: $(TARGET)

$(TARGET): $(SRCS) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SDL_CFLAGS) $(SRCS) -o $(TARGET) $(SDL_LIBS)

clean:
	rm -f $(TARGET)
