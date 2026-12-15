#!/usr/bin/make -f
# Bass Prism Pro desktop build: VST3 and CLAP plugins with the pedal face.
# (The 32-bit Windows build runs: make TARGETS="vst2 vst3")
NAME = bass-prism-pro
FILES_DSP = BassPrismPlugin.cpp
FILES_UI = BassPrismProUI.cpp
include ../../dpf/Makefile.plugins.mk
TARGETS = vst3 clap
all: $(TARGETS)
