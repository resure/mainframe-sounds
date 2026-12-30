# Mainframe Sounds

A small macOS app that recreates the sound of a computer room. A processor, two disks, a tape transport, a dot matrix printer, a punched card reader and a relay bank share one control panel.

Open the release ZIP and drag **Mainframe Sounds.app** into Applications. The universal build targets macOS 11 and later on Apple silicon and Intel.

To build from source, install the Xcode Command Line Tools and run `make run` in the project directory.

## Updates

If you use version 1.1 or earlier, download the first version with the updater manually from [GitHub Releases](https://github.com/resure/mainframe-sounds/releases). On macOS 12 or later, **Mainframe Sounds → Check for Updates…** checks immediately. On macOS 11, **View Releases…** opens the downloads page.

**Check Automatically** is on by default. The app checks GitHub Releases about once a day while it is open. If an update arrives during playback, **Update Available…** appears in the menu and the prompt waits until you press Stop. To download updates in the background and apply them when you quit, turn on **Install Updates on Quit**.

## Run the mainframe

Press **Start** or **Space**. **Job Path** shows all seven cabinets. Each switch below the display turns its cabinet on or off. An orange lamp means the unit is enabled. When it works, the lamp turns green and the cabinet lights up.

The units share jobs by default. A bright line below the cabinets connects the active unit to the processor in the center. A job might start with a stack of cards, pass through the relays and processor, seek on a disk and finish with a printout. To let the units work independently, uncheck **Mixer → Link Jobs** in the menu bar or press **L**.

- **Intensity** sets the pace of the whole room. Turn it up for shorter pauses and longer bursts. At zero, only the idle machinery runs. Linked jobs use one unit at a time through 50%. Above 50%, two units can work together. For example, a SCSI transfer can start during a Winchester seek. Higher settings make these overlaps more frequent. Both operations appear on Job Path.
- **Fan** adds soft airflow with a gentle, rain-like patter. The lower end of the slider gives you fine control over quiet backgrounds. At zero, you hear only the machinery at work, with quiet gaps between jobs.
- **Master** sets the output level. The up and down arrow keys also adjust it.

## Inspect a component

Click a cabinet on the display to open its cutaway. You can inspect a powered-off unit or adjust it before switching it on. The keys below the display still control power.

Click a tick to set the knob or drag around the rim to turn it. You can also scroll over the knob or drag in a straight line from its center or number. Up and right increase the value. Hold **Shift** while dragging for finer adjustments.

Blue controls **Frequency**, mint controls **Activity**, white controls **Volume** and coral controls **Pan**. Double-click Pan to center it. The cutaway and Mixer share the same settings.

Click **← Job Path** or press **Esc** to return to the schematic. This keeps playback and any solo running.

## Compact mode

Press **⌘⇧M** or **C**, click the diagonal arrows at the lower left or choose **Appearance → Compact Mode**. The mini player has three controls. **Volume** adjusts the master level, **Start/Stop** controls playback and the arrows restore the full panel. Both shortcuts switch back as well.

Press **M** for a quick mixer adjustment, then **M** or **Done** to return to the mini player. Playback and solo continue while you switch layouts. Each layout keeps its window size during a session. The app remembers your choice of mode on relaunch.

## Mix the room

Click **Mixer** or press **M** to reveal four sliders above each unit’s switch. Click **Done** or press **M** again to return to the previous view.

- **Frequency** sets the share of jobs that use this component. At 100% it joins every job. At 10% it joins about one in ten, with some variation in spacing. In independent or solo mode, higher values shorten the wait between bursts.
- **Activity** sets how much work the unit does each time, such as the number of disk seeks, cards or printed lines.
- **Volume** sets the level of one unit.
- **Pan** positions a unit in stereo. Double-click to center it. **Mixer → Spread Channels** distributes the units around the room and keeps the processor centered.

For a busy mainframe with occasional reports, set the processor to 100% Frequency, the drives to 85% and 65%, and the printer to 10%. Raise the printer’s Activity for longer reports. Setting either Frequency or Activity to zero keeps that unit idling. Switch its key off for silence.

**Option-click** a switch or press the number printed on it (**1–7**) to hear one unit alone. Use the left and right arrows to adjust its Activity. Repeat the shortcut or click **End solo** to restore the mix. **Esc** also ends solo once you’re out of the cutaway.

## Preferences and playback

The app remembers Intensity, Fan, per-unit settings and whether jobs are linked. It starts in standby. Older mixes follow their component names into the fixed layout. If a component was assigned more than once, the first enabled copy takes priority.

The light to the left of **MAINFRAME SOUNDS** turns on while any unit works and goes dark between jobs. It’s visible in both layouts. The multicolor display stays the same with either panel finish.

Toggle clicks and slider ticks in **Mainframe Sounds → Control Sounds**. Choose Follow System, Light or Dark from the Appearance menu. Drag a corner to resize the panel or use the green window button for fullscreen. Minimize to keep listening while the display sleeps.

AppKit draws the panel and Core Audio plays locally synthesized 48 kHz stereo. If output stops unexpectedly, the app retries while playback is requested. Press Stop to cancel. Playback works offline. The standard `make run` build has no updater or external dependencies.

Run `make test` for offline audio, scheduling, saved mixes, layout and redraw checks. Run `make test-audio` with an audio device available to test recovery. It stops and restarts only its own muted Core Audio queue.

## Build and test the updater

Run `make updater` to build the universal app at `.build/updates/Mainframe Sounds.app`. The first build uses the GitHub CLI to download a pinned [Sparkle](https://sparkle-project.org/) archive and verifies its SHA-256 checksum. Later builds reuse the framework. This local build is ad hoc signed.

Run `make test-updates` to check menu actions and playback reminders offline. `make test-feed` signs a disposable copy with a temporary key, verifies the feed and download, and checks that altered copies are rejected. Neither test needs the release key.

## Build a release

Increase `CFBundleVersion` for every update and set `CFBundleShortVersionString` to the release version. With Xcode selected, supply the release settings to `make release`.

- `APPLE_SIGNING_IDENTITY` selects a Developer ID Application identity in Keychain.
- `APPLE_API_KEY_PATH`, `APPLE_API_KEY` and `APPLE_API_ISSUER` give the path, key ID and issuer ID for an App Store Connect team key.
- Optional `RELEASE_NOTES` points to a Markdown file to embed in the signed feed.

Sparkle uses a separate signing key in Keychain under the app’s bundle identifier. Its public key must match `SUPublicEDKey` in `Info.plist`. On a new signing Mac, run `make sparkle` and [import the original key](https://sparkle-project.org/documentation/#eddsa-ed25519-signatures) from the encrypted backup with `.build/Sparkle/bin/generate_keys --account local.machinenoise.panel -f /path/to/backup`. Remove the temporary export afterward. Generating a replacement would prevent existing installations from accepting updates.

`make release` runs the tests, signs the universal app and its helpers, and submits the app to Apple for notarization. It staples the ticket and checks a fresh copy with Gatekeeper. Sparkle signs the final ZIP and the feed. The release script verifies both signatures, the bundle identifier, versions and download URL before moving the files into `dist/`.

Publishing is separate. Attach the ZIP, its `.sha256` checksum and the unchanged `appcast.xml` to the same GitHub release tagged `v<version>`. Mark it latest when all three assets are present. The app reads [the latest release’s feed](https://github.com/resure/mainframe-sounds/releases/latest/download/appcast.xml), which points to that version’s ZIP. Every future latest release needs its own signed feed.
