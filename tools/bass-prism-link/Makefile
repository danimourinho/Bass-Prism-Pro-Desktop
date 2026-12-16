#!/usr/bin/make -f
# Bass Prism Pro Link: the little helper that brings TONE3000 sign-ins back from the web browser.
#   Windows: bin/bass-prism-pro-link.exe        macOS: bin/Bass Prism Pro Link.app
# A copy also goes inside the plugin folders (bass-prism-pro.vst3/Contents/Resources on Windows,
# .../Contents/Helpers on macOS), so the .zip downloads work without the installer (see linkReady in T3KLink.cpp).
# Linux needs no program: the pedal face sets up a small script itself.
VERSION = 2.7.1
BIN = ../../bin
UNAME := $(shell uname -s)

ifeq ($(OS),Windows_NT)
ifeq ($(origin CC),default)
CC = gcc
endif
all: $(BIN)/bass-prism-pro-link.exe
	if [ -d $(BIN)/bass-prism-pro.vst3/Contents ]; then mkdir -p $(BIN)/bass-prism-pro.vst3/Contents/Resources && cp $< $(BIN)/bass-prism-pro.vst3/Contents/Resources/; fi
else ifeq ($(UNAME),Darwin)
all: $(BIN)/Bass\ Prism\ Pro\ Link.app
	for b in $(BIN)/bass-prism-pro.vst3 $(BIN)/bass-prism-pro.clap; do \
		if [ -d "$$b/Contents" ]; then rm -rf "$$b/Contents/Helpers/Bass Prism Pro Link.app" && mkdir -p "$$b/Contents/Helpers" && cp -R "$(APP)" "$$b/Contents/Helpers/"; fi; \
	done
else
all:
	@echo "Bass Prism Pro Link: nothing to build on this system"
endif

$(BIN)/bass-prism-pro-link.exe: link-win.c
	mkdir -p $(BIN)
	$(CC) -O2 -Wall -Wextra -municode -mwindows $(CFLAGS) $< -o $@ -lshell32 -ladvapi32 $(LDFLAGS)

APP = $(BIN)/Bass Prism Pro Link.app
$(BIN)/Bass\ Prism\ Pro\ Link.app: link-mac.m Info.plist
	rm -rf "$(APP)"
	mkdir -p "$(APP)/Contents/MacOS"
	sed "s/VERSION/$(VERSION)/g" Info.plist > "$(APP)/Contents/Info.plist"
	printf 'APPL????' > "$(APP)/Contents/PkgInfo"
	$(CC) -O2 -Wall -fobjc-arc $(CFLAGS) link-mac.m -o "$(APP)/Contents/MacOS/bass-prism-pro-link" -framework Cocoa $(LDFLAGS)
	codesign --force --sign - "$(APP)"

clean:
	rm -rf $(BIN)/bass-prism-pro-link.exe "$(BIN)/Bass Prism Pro Link.app"

.PHONY: all clean
