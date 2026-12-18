#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10,<3.14"
# dependencies = ["mido>=1.3", "python-rtmidi>=1.5", "pyserial>=3.5"]
# ///
"""Round-trip test for the miniKORG-700s firmware on a real Teensy.

Sends MIDI to the board and reads back its debug output over USB serial,
checking that every note reaches the firmware and maps to the CV the sketch's
formula gives.
Needs the debug build: `pio run -e teensylc_debug -t upload`.

    uv run tools/midi_roundtrip.py
"""
import re
import sys
import time
from pathlib import Path

import mido
import serial
from serial.tools import list_ports

SKETCH = Path(__file__).resolve().parent.parent / "Firmware/miniKORG-700sMIDI_CV/miniKORG-700sMIDI_CV.ino"
TEENSY_VID = 0x16C0
REPLY_TIMEOUT = 0.5  # seconds to wait for each debug line
QUIET_TIME = 0.2     # seconds to watch for a line that must not come
# the Teensy prints floats to 2 places, and works in single precision
MV_TOLERANCE = 0.05
DAC_TOLERANCE = 0.02


def expected_values():
    """The note range, CV formula constants and amp gain, read from the sketch itself."""
    text = SKETCH.read_text()

    def constant(name):
        return float(re.search(rf"{name}\s*=\s*([\d.]+)", text).group(1))

    rf, rin = map(float, re.search(r"ampGain\s*=\s*\(([\d.]+)f?\s*/\s*([\d.]+)f?\)\s*\+\s*1", text).groups())
    lowest, highest = int(constant("LOWESTNOTE")), int(constant("HIGHESTNOTE"))
    base, per_octave = constant("BASEMILLIVOLTS"), constant("SEMITONESPEROCTAVE")
    millivolts = [base * 2 ** (i / per_octave) for i in range(highest - lowest + 1)]
    return lowest, millivolts, rf / rin + 1


def find_ports():
    midi = [name for name in mido.get_output_names() if "minikorg" in name.lower()]
    if not midi:
        sys.exit(f"No miniKORG MIDI port. MIDI outputs: {mido.get_output_names()}")
    serials = [p.device for p in list_ports.comports() if p.vid == TEENSY_VID]
    if not serials:
        sys.exit("No Teensy serial port. Is the debug build flashed? `pio run -e teensylc_debug -t upload`")
    return midi[0], serials[0]


class Board:
    def __init__(self, midi_name, serial_name):
        self.midi = mido.open_output(midi_name)
        self.serial = serial.Serial(serial_name, timeout=0.05)
        time.sleep(0.2)
        self.serial.reset_input_buffer()

    def send(self, message):
        self.midi.send(message)

    def expect(self, pattern, timeout=REPLY_TIMEOUT):
        """Wait for a debug line matching pattern; return its match, or None."""
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            line = self.serial.readline().decode(errors="replace").strip()
            if line:
                match = re.search(pattern, line)
                if match:
                    return match

    def stays_quiet(self, pattern):
        return self.expect(pattern, QUIET_TIME) is None


def main():
    lowest, millivolts, gain = expected_values()
    highest = lowest + len(millivolts) - 1
    midi_name, serial_name = find_ports()
    print(f"MIDI: {midi_name}\nSerial: {serial_name}\nNotes {lowest}-{highest}, amp gain {gain:.4f}\n")
    board = Board(midi_name, serial_name)
    failures = []

    def check(ok, name):
        print(f"{'pass' if ok else 'FAIL'}  {name}")
        if not ok:
            failures.append(name)

    board.send(mido.Message("control_change", control=123, value=0))
    check(board.expect(r"all notes off") is not None, "CC 123 (all notes off) is received")

    for note in range(lowest, highest + 1):
        board.send(mido.Message("note_on", note=note, velocity=100))
        match = board.expect(r"note: (\d+) dac value: ([\d.]+)\s+korg millivolts: ([\d.]+)")
        mv = millivolts[note - lowest]
        dac = mv / gain / 3300 * 4095
        if match is None:
            check(False, f"note {note}: no reply")
        else:
            got_note, got_dac, got_mv = int(match[1]), float(match[2]), float(match[3])
            check(got_note == note and abs(got_mv - mv) <= MV_TOLERANCE and abs(got_dac - dac) <= DAC_TOLERANCE,
                  f"note {note}: {got_mv:.2f} mV, DAC {got_dac:.2f} (expected {mv:.2f} mV, DAC {dac:.2f})")
        board.send(mido.Message("note_off", note=note, velocity=0))
        check(board.expect(rf"NoteOff {note}$") is not None and board.expect(r"gate off") is not None,
              f"note {note}: note off releases the gate")

    for note in (0, lowest - 1, highest + 1, 127):
        board.send(mido.Message("note_on", note=note, velocity=100))
        check(board.expect(r"out of range") is not None, f"note {note} is reported out of range")
        board.send(mido.Message("note_off", note=note, velocity=0))
        board.expect(rf"NoteOff {note}$")

    board.send(mido.Message("note_on", note=60, velocity=100))
    board.send(mido.Message("note_on", note=64, velocity=100))
    board.send(mido.Message("note_off", note=60, velocity=0))
    board.expect(r"NoteOff 60$")
    check(board.stays_quiet(r"gate off"), "legato: releasing the earlier note keeps the gate on")
    board.send(mido.Message("note_off", note=64, velocity=0))
    check(board.expect(r"gate off") is not None, "legato: releasing the last note turns the gate off")

    board.send(mido.Message("note_on", note=60, velocity=100))
    board.send(mido.Message("control_change", control=120, value=0))
    check(board.expect(r"all notes off") is not None, "CC 120 (all sound off) releases a held note")

    total = len(failures)
    print(f"\n{'all passed' if not total else f'{total} failed'}")
    return 1 if total else 0


if __name__ == "__main__":
    sys.exit(main())
