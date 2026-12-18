// Desktop tests for the gate logic in the miniKORG-700s firmware.
// Run with test/run.sh. See test/README.md.
#include <cstdio>
#include <functional>
#include <vector>
#include "fake_teensy.h"
#include "prototypes.h"  // written by run.sh, as the Arduino builder does
#include SKETCH

const int GATE_PIN = 11;  // the gate is on while this pin is LOW

bool gateOn() { return fakePin[GATE_PIN] == LOW; }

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
  std::function<void()> run;
};

std::vector<Test> tests = {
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
     noteOn(84);
     noteOff(48);
     EXPECT(gateOn());
     noteOff(84);
     EXPECT(!gateOn());
   }},
  {"a note held for 10 minutes stays on", [] {
     noteOn(60);
     tick(10 * 60 * 1000);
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
  std::printf("\n%zu tests, %d failed\n", tests.size(), failures);
  return failures ? 1 : 0;
}
