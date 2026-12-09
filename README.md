# JokeBear-CoreS3

An offline animated desktop pet for the M5Stack CoreS3 (320×240), ported from the
JokeBear Codex desktop pet (unofficial fan adaptation of JokeBear by Nagono).

**This repository contains source code only.** The original spritesheet, the generated
frame data and firmware binaries embed copyrighted artwork and are git-ignored.

## Behaviour
- Warm off-white background, one large centered character, no UI chrome.
- Plays idle, then randomly transitions to: laptop typing (calm / frustrated), rest, coffee,
  keyboard, burger, look-around (two 8-direction rows) and wave, then returns to idle.
- Tap the screen: wave (60%) or jump (40%). The source jump row is a static fallback
  (identical frames), so the firmware hops the frame vertically.
- Rendering: full-screen back buffer in PSRAM, one `pushSprite` per frame change (no flicker).

## Assets
Original atlas: `spriteVersionNumber 2`, 1536×2288 RGBA, 8×11 cells of 192×208 px.

| row | state | frames | row | state | frames |
|---|---|---|---|---|---|
| 0 | idle | 7 | 6 | coffee | 6 |
| 1 | typing_calm | 8 | 7 | keyboard | 6 |
| 2 | typing_frustrated | 8 | 8 | burger | 6 |
| 3 | wave | 4 | 9 | look_a | 8 |
| 4 | jump (static) | 5 | 10 | look_b | 8 |
| 5 | rest | 8 | | **total** | **74** |

`pet.json` has no timing data, so per-frame durations (ms) are set in
`tools/convert_assets.py` (`STATES`): 120–220 ms depending on state. They are my choice,
not values taken from the original; adjust there.

The converter composites each frame over the background colour at full resolution, crops all
frames to one common bounding box (relative positions preserved), scales once (Lanczos, ×1.109
→ 206×224) and writes native RGB565. 74 frames = 6.83 MB, embedded in the app image.
`partitions.csv` uses a single 12 MB app partition (no OTA) to fit it on the 16 MB flash.

## Build and upload
Requires Python 3 and PlatformIO.

```
py -m venv .venv
.venv\Scripts\pip install pillow platformio
# put the original pet at reference/original/ (pet.json + spritesheet.webp)
# or it falls back to ~/.codex/pets/jokebear-codexpet
.venv\Scripts\python tools\convert_assets.py
.venv\Scripts\pio run
.venv\Scripts\pio run -t upload --upload-port COM16
.venv\Scripts\pio device monitor -p COM16
```
Upload writes only bootloader, partition table, app and boot_app0; it does not erase the whole chip.
Serial log shows `boot`, the frame table address, and each `state ->` / `tap` event.

## Backup and recovery
Before the first flash, back up the whole chip (read-only; ~4 min):
```
python <platformio>\packages\tool-esptoolpy\esptool.py --port COM16 --baud 921600 read_flash 0 0x1000000 backup\cores3_factory_16MB.bin
```
Restore (this overwrites everything, including the partition table):
```
python esptool.py --port COM16 --baud 921600 write_flash 0 backup\cores3_factory_16MB.bin
```
If the device doesn't enumerate, hold the side reset button ~3 s until the green LED blinks
to enter download mode, then retry. `backup/` is git-ignored.
