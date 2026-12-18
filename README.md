# miniKORG-700s
CV - MIDI modification for the miniKORG-700s synth

Starting off with the TeensyLC Firmware using Teensyduino

## How it works

```mermaid
flowchart LR
    host["Computer / DAW"] -- "USB MIDI, also powers the board" --> teensy["Teensy LC"]
    stop["Stop switch"] -- "pin 14 to GND" --> teensy
    teensy -- "pin 26 DAC, 0–3.3 V" --> amp["TL082 op-amp<br/>gain ×2.83 (R1 820R, R2 1k5)<br/>then a buffer"]
    teensy -- "pin 11, low = gate on" --> t1["T1 PNP via R3 1k2<br/>supplied from the Teensy's 3.3 V"]
    teensy -- "pin 8" --> err(["MIDI ERR LED"])
    teensy -- "pin 9" --> cvled(["CV LED"])
    t1 --> gt(["GT LED"])
    amp -- "CV, 1.16–9.22 V" --> j1["J1 socket"]
    t1 -- "gate" --> j1
    j1 -- "V+ and V− from the Korg power the op-amp" --> amp
    j1 <--> korg["miniKORG-700S"]
    pd["10k pull-down to GND<br/>(to fit: holds the gate off<br/>when USB is pulled)"] -.- j1
```

- **CV:** the Teensy's DAC (pin 26) gives 0–3.3 V. The op-amp scales it by 2.83 to reach the Korg's range, 1.16 V at C3 to 9.22 V at C6.
- **Gate:** pin 11 drives PNP transistor T1. The gate is on while pin 11 is low. T1 runs from the Teensy's 3.3 V, so the gate can only be on while the board has USB power.
- **LEDs:** MIDI ERR (pin 8) lights for notes outside 48–84. CV (pin 9) lights while a note plays. GT is driven by the gate signal itself.
- **Stop switch:** connects pin 14 to ground and releases the gate.
- **Power:** the board runs from USB only. The op-amp runs from the Korg's own V+ and V−, through J1.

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
