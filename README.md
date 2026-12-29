# Machine Noise

A small macOS sound machine for vintage drives, mainframes, tape units and dot matrix printers.

With the Xcode Command Line Tools installed, run `make run` in the project directory. This builds and opens **Machine Noise.app**. The app starts silent. You can open it directly in Finder after the first build.

Choose a machine with **1–5** and press **Space** to start or stop it. Left and right adjust activity in single mode. Up and down adjust volume. Drag Fan down to zero to remove airflow noise while keeping the mechanical sounds. Drives take about three seconds to spin up. Minimize the window to keep listening without drawing the scope.

## Stereo mixer

Press **M** to open the mixer. Click a green source name to assign a machine. You can use the same model on multiple rows. Each row has a power switch, activity, volume and pan. Fan and Master affect the entire mix. The app saves the rows and the Link jobs setting and opens in single mode.

Drag the orange-striped **Pan** fader toward **L** or **R**. Double-click to center it. **Mixer → Spread Channels** keeps the first mainframe centered and distributes the other rows left and right. **Center All Channels** puts everything in the middle. Older saved mixes load centered.

## Linked jobs

Turn on two or more machines in the mixer and click **Link jobs** or press **L**. Press **Space** to start playback. The enabled machines take turns on a shared task. For example, the mainframe computes, a drive seeks, then the printer prints a report. The green outline follows each step. Machines keep humming between steps. Switch off **Link jobs** to let each machine work independently.

Try the initial mix of a mainframe, two drives and a printer. Switch on the tape unit to hear the full sequence. Lower activity makes a machine skip more jobs. At 10% the printer typically pauses for about 25 seconds between reports. Set activity to zero to leave a machine idling. Turn the row off to remove it entirely.

## Preferences and playback

Disable mechanical clicks in **Machine Noise → Control Sounds**. Master volume also controls clicks, including when stopped. Choose Follow System, Light or Dark from the Appearance menu. Drag a corner to resize the panel proportionally or use the green window button for fullscreen. Move the pointer to the top of the screen to reveal the window controls.

The drives switch between random seeks, sequential reads, sweeps and retries. The mainframe changes relay banks and load, the tape unit reads in batches and rewinds, and the printer varies line length, density, carriage speed and paper feeds. Each launch starts a fresh sequence.

AppKit draws the panel and Core Audio plays locally synthesized 48 kHz stereo. If output stops unexpectedly, the app retries while playback is requested. Press Stop to cancel. No samples, network access, external packages or Rust toolchain are needed.

Run `make test` for offline audio, scheduling, printer, layout and redraw checks. Run `make test-audio` with an audio device available to test recovery. It stops and restarts only its own muted Core Audio queue.
