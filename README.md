# miniKORG-700s
CV - MIDI modification for the miniKORG-700s synth

Starting off with the TeensyLC Firmware using Teensyduino

## Building and flashing

With [PlatformIO](https://platformio.org) installed and the board plugged in over USB:

```sh
pio run -t upload                   # normal firmware
pio run -e teensylc_debug -t upload # prints what it does over USB serial
```

No button press is needed: the Teensy is rebooted into its bootloader over USB. If an upload ever hangs, press the button on the Teensy.

## Testing

- `test/run.sh`: desktop tests of the gate logic. No hardware needed. See [test/README.md](test/README.md).
- `uv run tools/midi_roundtrip.py`: sends every note, out-of-range notes, a legato pair and MIDI all-notes-off to the real board, and checks its debug replies against the voltage table in the sketch. Flash the debug build first, then the normal build when done. Needs [uv](https://docs.astral.sh/uv/), which installs the script's Python packages.
