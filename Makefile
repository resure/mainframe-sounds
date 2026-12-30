APP = Mainframe Sounds.app
BIN = $(APP)/Contents/MacOS/MainframeSounds
MIN_OS := $(shell /usr/libexec/PlistBuddy -c "Print :LSMinimumSystemVersion" Info.plist)
FLAGS = -mmacosx-version-min=$(MIN_OS) -Os -fobjc-arc -Wall -Wextra -Wno-unused-parameter -framework Cocoa -framework AudioToolbox -fno-modules
SOURCES = main.m engine.h jobs.h controls.h fan.h drives.h machines.h cards.h relays.h art.h cabinets.h cutaway.h cutaway_art.h unit_keys.h Info.plist Makefile

.PHONY: all run
all: Mainframe\ Sounds.app/Contents/MacOS/MainframeSounds

Mainframe\ Sounds.app/Contents/MacOS/MainframeSounds: $(SOURCES) .build/Mainframe.icns
	mkdir -p "$(APP)/Contents/MacOS" "$(APP)/Contents/Resources"
	cp Info.plist "$(APP)/Contents/"
	cp .build/Mainframe.icns "$(APP)/Contents/Resources/"
	clang $(FLAGS) main.m -o "$(BIN)"
	codesign --force -s - "$(APP)"

.build/Mainframe.icns: icon.m
	mkdir -p .build/Mainframe.iconset
	clang -Os -fobjc-arc -framework Cocoa icon.m -o .build/icon
	.build/icon .build/Mainframe.iconset
	iconutil -c icns .build/Mainframe.iconset -o $@

run: all
	open "$(APP)"

.PHONY: universal sparkle updater test-updates test-feed release
universal: .build/MainframeSounds .build/Mainframe.icns

.build/MainframeSounds: $(SOURCES)
	mkdir -p .build
	clang $(FLAGS) -arch arm64 -arch x86_64 main.m -o $@

sparkle: .build/Sparkle/.ready

.build/Sparkle/.ready: scripts/sparkle.sh
	sh scripts/sparkle.sh

.build/MainframeSounds-updater: $(SOURCES) updates.h .build/Sparkle/.ready
	clang $(FLAGS) -arch arm64 -arch x86_64 -DMAINFRAME_UPDATES=1 -F.build/Sparkle main.m -o $@

updater: .build/MainframeSounds-updater .build/Mainframe.icns
	sh scripts/package-updater.sh ".build/updates/$(APP)"

test-updates: sparkle
	clang $(FLAGS) -F.build/Sparkle updates_test.m -o .build/updates_test
	.build/updates_test

test-feed: .build/MainframeSounds-updater .build/Mainframe.icns
	sh scripts/test-appcast.sh

release: test test-updates test-feed
	sh scripts/notarize.sh

.PHONY: test
test:
	mkdir -p .build
	clang -Os test.c -framework AudioToolbox -o .build/levels
	.build/levels
	clang $(FLAGS) panel_test.m -o .build/panel_test
	.build/panel_test

.PHONY: test-audio
test-audio:
	mkdir -p .build
	clang $(FLAGS) queue_test.m -o .build/queue_test
	.build/queue_test
