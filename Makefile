# =============================================================================
# StudyWorld — Makefile
# Requires: g++ (C++17), SDL2 (libsdl2-dev)
#
# Usage:
#   make          — build the game
#   make run      — build and run
#   make clean    — remove build artefacts
#   make install-deps  — install SDL2 (Debian/Ubuntu)
# =============================================================================

CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -Iinclude
LDFLAGS  := -lSDL2

TARGET   := studyworld
SRCDIR   := src
INCDIR   := include
BUILDDIR := build

SRCS     := $(wildcard $(SRCDIR)/*.cpp)
OBJS     := $(patsubst $(SRCDIR)/%.cpp, $(BUILDDIR)/%.o, $(SRCS))

# ── Default target ────────────────────────────────────────────────────────────
.PHONY: all run clean install-deps

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILDDIR)/%.o: $(SRCDIR)/%.cpp | $(BUILDDIR)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(BUILDDIR):
	mkdir -p $(BUILDDIR)

# ── Run ───────────────────────────────────────────────────────────────────────
run: all
	./$(TARGET)

# ── Clean ─────────────────────────────────────────────────────────────────────
clean:
	rm -rf $(BUILDDIR) $(TARGET)

# ── Dependency installation (Ubuntu / Debian) ─────────────────────────────────
install-deps:
	sudo apt-get update && sudo apt-get install -y libsdl2-dev
