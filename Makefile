APP = Machine Noise.app
BIN = Machine Noise.app/Contents/MacOS/MachineNoise
FLAGS = -Os -fobjc-arc -Wall -Wextra -Wno-unused-parameter -framework Cocoa -framework AudioToolbox -fno-modules

.PHONY: all run
all: Machine\ Noise.app/Contents/MacOS/MachineNoise

Machine\ Noise.app/Contents/MacOS/MachineNoise: main.m engine.h jobs.h controls.h drives.h machines.h art.h Info.plist
	mkdir -p "$(APP)/Contents/MacOS"
	cp Info.plist "$(APP)/Contents/"
	clang $(FLAGS) main.m -o "$(BIN)"
	codesign --force -s - "$(APP)"

run: all
	open "$(APP)"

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
