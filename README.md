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

## CV: measured voltages and the formula

The firmware works out each note's CV from a formula fitted to voltages measured on the Korg's own keyboard:

```
millivolts = 1160.7 × 2^((note − 48) / 12.039)
```

How far each measured voltage is from the formula, in cents (100 cents is a semitone):

```mermaid
%%{init: {"themeVariables": {"xyChart": {"plotColorPalette": "#257de0, #f47230"}}}}%%
xychart-beta
    title "Measured voltage minus formula, in cents"
    x-axis "MIDI note" [48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84]
    y-axis "Cents" -18 --> 6
    bar [-1.0, 0.7, -3.1, 0.6, -1.5, 2.3, 0.4, 3.2, 0.2, 1.1, -3.6, 2.7, 2.8, -16.6, 0.8, -1.8, -3.6, 0.6, -1.0, -2.9, -0.6, 0.5, 0.3, -1.3, -0.7, 1.4, 1.3, 2.1, 0.3, -1.1, 0.2, 1.0, -1.4, -0.0, -0.0, 0.6, -0.6]
```

Every note is within 4 cents of the formula except note 61 (C#4), 16.6 cents flat. That one measured 2430 mV against 2453 mV from the formula. It's probably a misreading, because the notes on either side fit the curve. The measurements were rounded to 10 mV, which alone means up to ±7 cents at the bottom of the range.

The voltages themselves (blue bars measured, orange line formula):

```mermaid
%%{init: {"themeVariables": {"xyChart": {"plotColorPalette": "#257de0, #f47230"}}}}%%
xychart-beta
    title "CV in millivolts: measured (bars) and formula (line)"
    x-axis "MIDI note" [48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84]
    y-axis "Millivolts" 0 --> 10000
    bar [1160, 1230, 1300, 1380, 1460, 1550, 1640, 1740, 1840, 1950, 2060, 2190, 2320, 2430, 2600, 2750, 2910, 3090, 3270, 3460, 3670, 3890, 4120, 4360, 4620, 4900, 5190, 5500, 5820, 6160, 6530, 6920, 7320, 7760, 8220, 8710, 9220]
    line [1161, 1229, 1302, 1380, 1461, 1548, 1640, 1737, 1840, 1949, 2064, 2187, 2316, 2453, 2599, 2753, 2916, 3089, 3272, 3466, 3671, 3889, 4119, 4363, 4622, 4896, 5186, 5493, 5819, 6164, 6529, 6916, 7326, 7760, 8220, 8707, 9223]
```

<details>
<summary>The numbers</summary>

| Note | Name | Measured (mV) | Formula (mV) | Difference (cents) |
|---:|---|---:|---:|---:|
| 48 | C3 | 1160 | 1160.7 | -1.0 |
| 49 | C#3 | 1230 | 1229.5 | +0.7 |
| 50 | D3 | 1300 | 1302.4 | -3.1 |
| 51 | D#3 | 1380 | 1379.5 | +0.6 |
| 52 | E3 | 1460 | 1461.3 | -1.5 |
| 53 | F3 | 1550 | 1547.9 | +2.3 |
| 54 | F#3 | 1640 | 1639.6 | +0.4 |
| 55 | G3 | 1740 | 1736.8 | +3.2 |
| 56 | G#3 | 1840 | 1839.7 | +0.2 |
| 57 | A3 | 1950 | 1948.8 | +1.1 |
| 58 | A#3 | 2060 | 2064.3 | -3.6 |
| 59 | B3 | 2190 | 2186.6 | +2.7 |
| 60 | C4 | 2320 | 2316.2 | +2.8 |
| 61 | C#4 | 2430 | 2453.5 | -16.6 |
| 62 | D4 | 2600 | 2598.9 | +0.8 |
| 63 | D#4 | 2750 | 2752.9 | -1.8 |
| 64 | E4 | 2910 | 2916.0 | -3.6 |
| 65 | F4 | 3090 | 3088.9 | +0.6 |
| 66 | F#4 | 3270 | 3271.9 | -1.0 |
| 67 | G4 | 3460 | 3465.8 | -2.9 |
| 68 | G#4 | 3670 | 3671.2 | -0.6 |
| 69 | A4 | 3890 | 3888.8 | +0.5 |
| 70 | A#4 | 4120 | 4119.3 | +0.3 |
| 71 | B4 | 4360 | 4363.4 | -1.3 |
| 72 | C5 | 4620 | 4622.0 | -0.7 |
| 73 | C#5 | 4900 | 4895.9 | +1.4 |
| 74 | D5 | 5190 | 5186.1 | +1.3 |
| 75 | D#5 | 5500 | 5493.4 | +2.1 |
| 76 | E5 | 5820 | 5819.0 | +0.3 |
| 77 | F5 | 6160 | 6163.9 | -1.1 |
| 78 | F#5 | 6530 | 6529.2 | +0.2 |
| 79 | G5 | 6920 | 6916.1 | +1.0 |
| 80 | G#5 | 7320 | 7326.0 | -1.4 |
| 81 | A5 | 7760 | 7760.2 | -0.0 |
| 82 | A#5 | 8220 | 8220.1 | -0.0 |
| 83 | B5 | 8710 | 8707.2 | +0.6 |
| 84 | C6 | 9220 | 9223.3 | -0.6 |

</details>

## Building and flashing

With [PlatformIO](https://platformio.org) installed and the board plugged in over USB:

```sh
pio run -t upload                   # normal firmware
pio run -e teensylc_debug -t upload # prints what it does over USB serial
```

No button press is needed: the Teensy is rebooted into its bootloader over USB. If an upload ever hangs, press the button on the Teensy.

## Testing

- `test/run.sh`: desktop tests of the gate logic. No hardware needed. See [test/README.md](test/README.md).
- `uv run tools/midi_roundtrip.py`: sends every note, out-of-range notes, a legato pair and MIDI all-notes-off to the real board, and checks its debug replies against the CV formula in the sketch. Flash the debug build first, then the normal build when done. Needs [uv](https://docs.astral.sh/uv/), which installs the script's Python packages.
