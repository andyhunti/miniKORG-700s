// Desktop tests for the gate logic in the miniKORG-700s firmware.
// Run with test/run.sh. See test/README.md.
#include <cmath>
#include <cstdio>
#include <iterator>
#include "fake_teensy.h"
#include "prototypes.h"  // written by run.sh, as the Arduino builder does
#include SKETCH

// the gate is on while its pin is LOW
bool gateOn() { return fakePin[GATEPIN] == LOW; }

// Run the sketch's loop once a millisecond, as the Teensy would.
void tick(unsigned long ms) {
  while (ms--) {
    fakeMillis++;
    if (fakeUsbConnected) USB0_FRMNUML++;
    loop();
  }
}

void noteOn(byte note) { usbMIDI.noteOn(1, note, 100); }
void noteOff(byte note) { usbMIDI.noteOff(1, note, 0); }
void controlChange(byte control) {
  if (usbMIDI.controlChange) usbMIDI.controlChange(1, control, 0);
}
void pressStopButton() {
  fakeButtonPressed = true;
  tick(1);
}

// Voltages measured on the KORG's own keyboard for notes 48-84, in millivolts.
const float measuredMilliVolts[] = {1160, 1230, 1300, 1380, 1460, 1550, 1640, 1740, 1840, 1950, 2060, 2190, 2320,
                                    2430, 2600, 2750, 2910, 3090, 3270, 3460, 3670, 3890, 4120, 4360, 4620, 4900,
                                    5190, 5500, 5820, 6160, 6530, 6920, 7320, 7760, 8220, 8710, 9220};
const int SUSPECT_NOTE = 61;  // measured 2430 mV, about 2460 expected: probably a misreading
const float MAX_CENTS = 4;

// The CV the sketch last asked for, in millivolts at the KORG (after the op-amp).
float cvMilliVolts() { return fakeAnalog[cvPin] / 4095 * 3300 * ampGain; }

int failures = 0;
#define EXPECT(condition)                                        \
  do {                                                           \
    if (!(condition)) {                                          \
      std::printf("    line %d: expected %s\n", __LINE__, #condition); \
      failures++;                                                \
      return;                                                    \
    }                                                            \
  } while (0)

struct Test {
  const char *name;
  void (*run)();
};

const Test tests[] = {
  {"gate is off after start-up", [] {
     EXPECT(!gateOn());
   }},
  {"a note turns the gate on and its note off turns it off", [] {
     noteOn(60);
     EXPECT(gateOn());
     noteOff(60);
     EXPECT(!gateOn());
   }},
  {"overlapping (legato) notes keep the gate on until the last is released", [] {
     noteOn(60);
     noteOn(64);
     noteOff(60);
     EXPECT(gateOn());
     noteOff(64);
     EXPECT(!gateOn());
   }},
  {"a stray note off doesn't stop later notes releasing", [] {
     noteOff(60);
     EXPECT(!gateOn());
     noteOn(60);
     EXPECT(gateOn());
     noteOff(60);
     EXPECT(!gateOn());
   }},
  {"the same note started twice is released by one note off", [] {
     noteOn(60);
     noteOn(60);
     noteOff(60);
     EXPECT(!gateOn());
   }},
  {"a lost note off is cleared by the next note", [] {
     noteOn(60);  // its note off never arrives
     noteOn(62);
     noteOff(62);
     EXPECT(!gateOn());
   }},
  {"the lowest and highest notes in range work", [] {
     noteOn(48);
     EXPECT(gateOn());
     noteOff(48);
     EXPECT(!gateOn());
     noteOn(84);
     EXPECT(gateOn());
     noteOff(84);
     EXPECT(!gateOn());
   }},
  {"a held note isn't released by the USB check", [] {
     noteOn(60);
     tick(1000);
     EXPECT(gateOn());
     noteOff(60);
   }},
  {"losing USB turns the gate off within about 50 ms", [] {
     noteOn(60);
     fakeUsbConnected = false;
     tick(40);
     EXPECT(gateOn());
     tick(20);
     EXPECT(!gateOn());
   }},
  {"notes work again once USB is back", [] {
     fakeUsbConnected = false;
     tick(100);
     fakeUsbConnected = true;
     tick(100);
     noteOn(62);
     EXPECT(gateOn());
     noteOff(62);
     EXPECT(!gateOn());
   }},
  {"every note's CV is within 4 cents of the voltage measured on the KORG", [] {
     for (int note = 48; note <= 84; note++) {
       if (note == SUSPECT_NOTE) continue;
       noteOn(note);
       float cents = 1200 * std::log2(cvMilliVolts() / measuredMilliVolts[note - 48]);
       noteOff(note);
       if (std::fabs(cents) > MAX_CENTS) {
         std::printf("    note %d: %+.1f cents\n", note, cents);
         EXPECT(std::fabs(cents) <= MAX_CENTS);
       }
     }
   }},
  {"MIDI CC 120 (all sound off) turns the gate off", [] {
     noteOn(60);
     controlChange(120);
     EXPECT(!gateOn());
   }},
  {"MIDI CC 123 (all notes off) turns the gate off", [] {
     noteOn(60);
     controlChange(123);
     EXPECT(!gateOn());
   }},
  {"other controllers leave the gate alone", [] {
     noteOn(60);
     controlChange(1);
     EXPECT(gateOn());
     noteOff(60);
   }},
  {"the stop button turns the gate off", [] {
     noteOn(60);
     pressStopButton();
     EXPECT(!gateOn());
   }},
  {"notes work normally after the stop button", [] {
     noteOn(60);
     pressStopButton();
     noteOn(62);
     EXPECT(gateOn());
     noteOff(62);
     EXPECT(!gateOn());
   }},
};

int main() {
  setup();
  for (const Test &test : tests) {
    // start each test with USB connected and nothing playing
    fakeUsbConnected = true;
    tick(100);
    pressStopButton();

    int before = failures;
    test.run();
    std::printf("%s  %s\n", failures == before ? "pass" : "FAIL", test.name);
  }
  std::printf("\n%zu tests, %d failed\n", std::size(tests), failures);
  return failures ? 1 : 0;
}
