# Gate tests

Desktop tests for the firmware's gate logic: notes, stuck notes, USB loss, MIDI all-notes-off and the stop button. They compile the sketch on a Mac or PC against a small fake of the Teensy core, so no Teensy or Arduino tools are needed, just a C++17 compiler (on a Mac, the Xcode command line tools).

```sh
test/run.sh
```

Each test prints `pass` or `FAIL`, and the script exits non-zero if any fail.

To test another version of the sketch, give its path:

```sh
git show origin/main:Firmware/miniKORG-700sMIDI_CV/miniKORG-700sMIDI_CV.ino > /tmp/old.ino
test/run.sh /tmp/old.ino
```

The original firmware fails several tests: a stray, repeated or lost note off leaves the gate stuck on, and a sleeping USB host or MIDI CC 120 or 123 doesn't release it.

## What they don't cover

- They don't run on a Teensy, so they can't catch problems in the real USB, timing or pins.
- They can't test a pulled USB cable: the board is USB-powered, so the firmware stops too. Holding the gate off then needs a pull-down resistor on the board. The USB tests stand for a sleeping host, which stops sending USB frames while the board keeps its power.

## Files

- `gate_test.cpp`: the tests
- `fake_teensy.h`, `stubs/Bounce2.h`: the fake Teensy core and button library
- `run.sh`: builds and runs the tests. It also declares the sketch's functions up front, as the Arduino builder does.
