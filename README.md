# Mainframe Sounds

A small macOS app that recreates the sound of a computer room. A processor, two disks, a tape transport, a dot matrix printer, a punched card reader and a relay bank share one control panel.

Open the release ZIP and drag **Mainframe Sounds.app** into Applications. The universal build targets macOS 11 and later on Apple silicon and Intel.

To build from source, install the Xcode Command Line Tools and run `make run` in the project directory.

## Run the mainframe

Press **Start** or **Space**. The numbers on the schematic match the switches and mixer channels. Click a switch to enable or disable a component. An orange lamp means the unit is enabled. When it works, the lamp turns green and the unit lights up on the schematic.

The units share jobs by default. A bright line below the cabinets connects the active unit to the processor in the center. A job might start with a stack of cards, pass through the relays and processor, seek on a disk and finish with a printout. To let the units work independently, uncheck **Mixer → Link Jobs** in the menu bar or press **L**.

- **Intensity** sets the pace of the whole room. Turn it up for shorter pauses and longer bursts. At zero, only the idle machinery runs.
- **Fan** adjusts airflow. Set it to zero to hear just the machinery.
- **Master** sets the output level. The up and down arrow keys also adjust it.

## Compact mode

Press **⌘⇧M** or **C**, click the diagonal arrows at the lower left or choose **Appearance → Compact Mode**. The mini player has three controls. **Volume** adjusts the master level, **Start/Stop** controls playback and the arrows restore the full panel. Both shortcuts switch back as well.

Press **M** for a quick mixer adjustment, then **M** or **Done** to return to the mini player. Playback and solo continue while you switch layouts. Each layout keeps its window size during a session. The app remembers your choice of mode on relaunch.

## Mix the room

Click **Mixer** or press **M** to reveal four sliders above each unit’s switch. Click **Done** or press **M** again to return to the schematic. Playback continues in both views.

- **Frequency** sets the share of jobs that use this component. At 100% it joins every job. At 10% it joins about one in ten, with some variation in spacing. In independent or solo mode, higher values shorten the wait between bursts.
- **Activity** sets how much work the unit does each time, such as the number of disk seeks, cards or printed lines.
- **Volume** sets the level of one unit.
- **Pan** positions a unit in stereo. Double-click to center it. **Mixer → Spread Channels** distributes the units around the room and keeps the processor centered.

For a busy mainframe with occasional reports, set the processor to 100% Frequency, the drives to 85% and 65%, and the printer to 10%. Raise the printer’s Activity for longer reports. Setting either Frequency or Activity to zero keeps that unit idling. Switch its key off for silence.

**Option-click** a switch or press **1–7** in panel order to hear one unit alone. Use the left and right arrows to adjust its Activity. Press **Esc** or repeat the shortcut to restore the mix. The full panel also has an **End solo** button.

## Preferences and playback

The app remembers Intensity, per-unit settings and whether jobs are linked. It starts in standby. Older mixes follow their component names into the fixed layout. If a component was assigned more than once, the first enabled copy takes priority.

The light to the left of **MAINFRAME SOUNDS** turns on while any unit works and goes dark between jobs. It’s visible in both layouts. Choose **Appearance → Display Color → Green** or **Amber** to change the light, schematic and mixer displays together. The app remembers this independently of the light or dark panel finish.

Toggle clicks and slider ticks in **Mainframe Sounds → Control Sounds**. Choose Follow System, Light or Dark from the Appearance menu. Drag a corner to resize the panel or use the green window button for fullscreen. Minimize to keep listening while the display sleeps.

AppKit draws the panel and Core Audio plays locally synthesized 48 kHz stereo. If output stops unexpectedly, the app retries while playback is requested. Press Stop to cancel. No samples, network access, external packages or Rust toolchain are needed.

Run `make test` for offline audio, scheduling, saved mixes, layout and redraw checks. Run `make test-audio` with an audio device available to test recovery. It stops and restarts only its own muted Core Audio queue.

## Build a release

Run `make test universal` to test the app and compile both architectures. To sign and notarize it, run `sh scripts/notarize.sh` from the project root with Xcode selected and these settings supplied to the script.

- `APPLE_SIGNING_IDENTITY` selects a Developer ID Application identity in Keychain.
- `APPLE_API_KEY_PATH`, `APPLE_API_KEY` and `APPLE_API_ISSUER` give the path, key ID and issuer ID for an App Store Connect team key.

`make release` combines both steps. The script submits the signed app to Apple, attaches the notarization ticket, then checks the signature, ticket and Gatekeeper assessment on a freshly extracted copy. The ZIP and SHA-256 checksum go into `dist/`. Publishing is a separate step.
