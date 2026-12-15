#!/usr/bin/make -f
# Bass Prism Pro desktop build: VST3 and CLAP plugins with the pedal face.
# (The 32-bit Windows build runs: make TARGETS="vst2 vst3")
NAME = bass-prism-pro
FILES_DSP = BassPrismPlugin.cpp
FILES_UI = BassPrismProUI.cpp T3KLink.cpp
include ../../dpf/Makefile.plugins.mk
# TONE3000 link (pedal face only): opening the browser, and the link check on Windows
ifeq ($(WINDOWS),true)
EXTRA_UI_LIBS += -lshell32 -ladvapi32
endif
TARGETS = vst3 clap
all: $(TARGETS)
