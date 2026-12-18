// Just enough of the Teensy core to compile the sketch on a desktop.
// Time only moves when the test calls tick(), and the USB frame counter
// only moves while fakeUsbConnected is true.
#pragma once
#include <cmath>
#include <cstdint>

typedef uint8_t byte;
enum { LOW = 0, HIGH = 1, INPUT_PULLUP = 2, OUTPUT = 3 };
const int A12 = 26;

unsigned long fakeMillis = 0;
int fakePin[64];
float fakeAnalog[64];
bool fakeButtonPressed = false;
bool fakeUsbConnected = true;
volatile uint8_t USB0_FRMNUML = 0;

void delay(unsigned long ms) { fakeMillis += ms; }
void pinMode(int, int) {}
void digitalWriteFast(int pin, int value) { fakePin[pin] = value; }
void analogWriteResolution(int) {}
void analogWrite(int pin, float value) { fakeAnalog[pin] = value; }

struct elapsedMillis {
  unsigned long start = fakeMillis;
  operator unsigned long() const { return fakeMillis - start; }
  elapsedMillis &operator=(unsigned long value) {
    start = fakeMillis - value;
    return *this;
  }
};

typedef void (*NoteHandler)(byte channel, byte note, byte velocity);
typedef void (*ControlHandler)(byte channel, byte control, byte value);

struct FakeUsbMidi {
  NoteHandler noteOn = nullptr, noteOff = nullptr;
  ControlHandler controlChange = nullptr;
  void setHandleNoteOn(NoteHandler h) { noteOn = h; }
  void setHandleNoteOff(NoteHandler h) { noteOff = h; }
  void setHandleControlChange(ControlHandler h) { controlChange = h; }
  void read() {}
} usbMIDI;
