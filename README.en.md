# Orbit Guard

[中文说明](README.md)

<img align="right" width="240" src="assets/orbit-guard-en.gif" alt="Simulated gameplay showing a gold tank clearing brick walls with a silver star hammer.">

Pilot a gold tank through three brick mazes and defend the eagle at the bottom of the screen. Your tank fires a fan of shots as you steer. Collect the teal hammer and a silver star swings around your tank, knocking out rivals and batting away incoming shots. Watch your swing near home. The hammer can break your own walls, too.

## Play

1. On the title screen, press **Up** to switch controls and tap **Down** to toggle sound. Press **OK** to start. No internet connection is needed.
2. **Tilt** is selected when the motion sensor is available. Hold the device nearly flat with the screen facing up until calibration finishes. Tilt in the direction you want to go. Return to the starting angle to stop. When stopped, press Up to turn left or Down to turn right.
3. In **Buttons** mode, the tank moves forward automatically. Up turns left and Down turns right. Tap OK to stop or start moving again. You can still turn and fire while stopped.
4. To pause, press **OK** in Tilt mode or hold **OK** in Buttons mode. While paused, change controls or sound, press OK to resume or hold OK to return to the title screen.

<br clear="right">

Each wave brings 20 rivals. Defeat them and press OK to advance. The run ends if you lose all your hearts or the eagle takes a hit. Your best score is saved at the end of the run.

## Settings

On the title, pause, level clear or results screen, **hold Down** for half a second. Tap OK to cycle through the options. Use Up and Down to adjust the selected value. **Hold OK** to save and return. The game remembers your choices after a restart.

- Brightness changes immediately, from 10% to 100% (default 80%).
- Volume ranges from 0% to 100% (default 70%). Listen for a sample sound as you adjust it. Choose 0% to mute.
- Set the display to turn off after 15 or 30 seconds, 1, 2 or 5 minutes of inactivity, or choose Never. The default is 1 minute. The screen stays on during battle.

Press Up, Down or OK once to wake the screen. This first press has no other effect. If saving fails, hold OK again to retry. A second failure returns you to the game with your changes in effect for this session only.

Run `./tools/preview_settings.sh` with a C compiler and FFmpeg to render previews in `build/settings/`.

## Pickups and warnings

| Pick up | Effect |
| --- | --- |
| Teal hammer | A spinning star clears bricks, steel, enemies and incoming shots. |
| Gold S | A wider, faster spread that can break through steel. |
| Blue clock | Freezes rivals and their shots for a few seconds. |
| Pink heart | Restores a life, up to three, and grants a temporary shield. |

The top row shows your wave, remaining rivals, score and battery level when available. Look for the base warning at the bottom. If the sensor disconnects or calibration times out, the game pauses and switches to Buttons. Press OK to continue.

## Build the English version

Orbit Guard targets the FoloToy AI Passport with an ESP32-C3 and 8 MB of flash. Activate ESP-IDF 5.5.3 or set `AI_PASSPORT_IDF_ROOT` to its installation directory. The default is `$HOME/esp/esp-idf-v5.5.3`.

```sh
ORBIT_LANG=en ./tools/build.sh
```

The script runs the tests, builds the English UI and device logs, and verifies the merged firmware and partition layout. The full image is `build/en/FoloToy-AI-Passport-full.bin` for offset `0x0`. Its debug archive is in `build/en/firmware/<sha256>/`. Flashing the full image replaces the installed game and may reset settings or scores. Omit `ORBIT_LANG=en` for a Chinese build under `build/`.

## Host tests and preview

Use Bash, Python 3.9 or later and a C11 compiler. The preview requires FFmpeg with libx264.

```sh
ORBIT_LANG=en ./tools/validate.sh --static
ORBIT_LANG=en ./tools/preview.sh
```

The tests include a playable three-wave route, collisions, pickups, motion input, audio, English caption layout and display updates. The preview uses the actual game logic, renderer and sound mixer. It writes a video with sound, a GIF and a contact sheet to `build/en/`. The simulated frame rate is 40 fps. The device reports its own frame rate over USB.

## Code and artwork

- [Game logic](main/game.c) advances in 10 ms steps. [Motion input](main/tilt.c) uses a calibrated neutral position, filtering and separate thresholds for steering and stopping.
- [The renderer](main/paint.c) sends changed regions to the display using two RGB565 buffers totaling 15 KiB. [Sound effects](main/sfx.c) use a 16 kHz mono synthesizer.
- All graphics are included. Regenerate the sprites with [orbit_sprites.py](tools/orbit_sprites.py) and the title illustration with [hero_sprite.py](tools/hero_sprite.py). To rebuild English labels, run `python3 -B tools/lettering.py --en`. The illustration and label scripts require Pillow. For labels, set `ORBIT_FONT_DIR` to the directory containing SourceHanSansCN-Heavy.otf and SourceHanSansCN-Medium.otf.

The game uses the [AI Passport](https://github.com/FoloToy/ai-passport) board support package and adapts display, sound and input code from [Skyrail Dash](https://github.com/lewangdev/skyrail-dash). See the [MIT license](LICENSE).
