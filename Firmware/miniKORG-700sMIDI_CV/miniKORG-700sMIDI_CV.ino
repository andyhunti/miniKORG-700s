// Compile for Teensy LC as Serial + MIDI

#include <Bounce2.h>

//#define DEBUG
#ifdef DEBUG
#define DEBUG_PRINT(x)     Serial.print (x)
#define DEBUG_PRINTLN(x)   Serial.println (x)
#else
#define DEBUG_PRINT(x)
#define DEBUG_PRINTLN(x)
#endif

Bounce2::Button button = Bounce2::Button();
#define GATEPIN 11
#define OUTPUTINDICATORPIN 9
#define NOTEOUTOFRANGEPIN 8
#define KILLNOTESBUTTONPIN 14
const byte cvPin = A12;

const byte LOWESTNOTE = 48;
const byte HIGHESTNOTE = 84;

// The KORG's pitch CV, in millivolts, roughly doubles every octave:
//   millivolts = BASEMILLIVOLTS * 2 ^ ((note - LOWESTNOTE) / SEMITONESPEROCTAVE)
// Fitted to the voltages measured on the KORG's own keyboard for notes 48-84. It's within 4 cents of every
// measurement except note 61, which measured 2430 mV against 2460 from the curve and is probably a misreading.
// To retune: BASEMILLIVOLTS is the CV for note 48 (sets overall pitch); SEMITONESPEROCTAVE sets the octave
// stretch (12 would be exact octaves). Measure a low C and a high C on the KORG's keyboard to find both.
const float BASEMILLIVOLTS = 1160.7;
const float SEMITONESPEROCTAVE = 12.039;
// the KORG is monophonic, so only the most recent note matters. If a note off goes missing, the next note clears it.
const byte NONOTE = 255;
byte activeNote = NONOTE;

// the USB host sends a frame marker every 1ms. If they stop for this long the host is asleep or has stopped talking.
const unsigned long USBTIMEOUTMS = 50;

float ampGain = (1496.f / 815.f) + 1;
/*
   ampGain calculation
   Rf    1496r
         ----- = 1.83558282208589 + 1 = 2.8558282208589
   RIn  =  815r
*/
void setup() {
#ifdef DEBUG
  Serial.begin(115200);
  delay(500);
  Serial.flush();
#endif

  // KILL ALL NOTES PIN
  button.attach(KILLNOTESBUTTONPIN, INPUT_PULLUP);
  button.interval(100);
  button.setPressedState(LOW);

  // GATE PIN
  // pull this high on startup, before enabling the output so that the gate doesn't blip
  digitalWriteFast(GATEPIN, HIGH);
  pinMode(GATEPIN, OUTPUT);
  // gate pin is pulled low when the current needs to pass
  // GATE INDICATOR LED
  pinMode(OUTPUTINDICATORPIN, OUTPUT);
  // ERROR LED
  pinMode(NOTEOUTOFRANGEPIN, OUTPUT);

  // ADC
  analogWriteResolution(12);
  analogWrite(cvPin, 0);

  usbMIDI.setHandleNoteOn(OnNoteOn);
  usbMIDI.setHandleNoteOff(OnNoteOff);
  usbMIDI.setHandleControlChange(OnControlChange);

  // flash the leds in sequence to show start up has finished
  digitalWriteFast(NOTEOUTOFRANGEPIN, HIGH);
  delay(100);
  digitalWriteFast(NOTEOUTOFRANGEPIN, LOW);

  digitalWriteFast(OUTPUTINDICATORPIN, HIGH);
  delay(100);
  digitalWriteFast(OUTPUTINDICATORPIN, LOW);

  digitalWriteFast(GATEPIN, LOW);
  delay(100);
  digitalWriteFast(GATEPIN, HIGH);
}

void loop() {
  usbMIDI.read();
  checkUsbAlive();
  button.update();
  if (button.pressed()) allNotesOff();
}

void OnNoteOn(byte channel, byte pitch, byte velocity) {
  // we ignore channel
  DEBUG_PRINT("NoteOn ");
  // constrain pitches to LOWESTNOTE (C3) -> HIGHESTNOTE in Midi
  // this will limit, don't ignore lower or higher - makes it easier to debug if we at least get some signal.
  // the error light will stay on unless a note off is sent on the out of range note
  if (pitch > HIGHESTNOTE || pitch < LOWESTNOTE) {
    DEBUG_PRINTLN("out of range");
    digitalWriteFast(NOTEOUTOFRANGEPIN, HIGH);
  } else {
    float korgVal = BASEMILLIVOLTS * powf(2.0f, (pitch - LOWESTNOTE) / SEMITONESPEROCTAVE);
    float scaledVal = ((korgVal / ampGain) / 3300.0);
    float dacVal = scaledVal * 4095;

    analogWrite(cvPin, dacVal);
    digitalWriteFast(GATEPIN, LOW);
    digitalWriteFast(OUTPUTINDICATORPIN, HIGH);
    activeNote = pitch;

    DEBUG_PRINT("note: ");
    DEBUG_PRINT(pitch);
    DEBUG_PRINT(" dac value: ");
    DEBUG_PRINT(dacVal);
    DEBUG_PRINT("\tkorg millivolts: ");
    DEBUG_PRINTLN(korgVal);
  }
}

void OnNoteOff(byte channel, byte pitch, byte velocity) {
  DEBUG_PRINT("NoteOff ");
  DEBUG_PRINTLN(pitch);
  if (pitch > HIGHESTNOTE || pitch < LOWESTNOTE) {
    digitalWriteFast(NOTEOUTOFRANGEPIN, LOW);
  } else if (pitch == activeNote) {
    // ignore note offs for earlier notes, so that overlapping (legato) notes don't cut off the current one
    releaseGate();
  }
}

void OnControlChange(byte channel, byte control, byte value) {
  // 120 = all sound off, 123 = all notes off. We ignore channel
  if (control == 120 || control == 123) allNotesOff();
}

// release the gate if the USB host goes to sleep or stops sending frames while the Teensy still has power.
// This can't catch a pulled cable: the board is USB powered, so the Teensy stops too. That case needs a
// pull-down resistor on the gate output.
// usb_configuration can't be used for this as the Teensy core doesn't clear it on disconnect.
void checkUsbAlive() {
  static uint8_t lastFrame = 0;
  static elapsedMillis sinceFrame;
  static bool usbAlive = false;

  uint8_t frame = USB0_FRMNUML;
  if (frame != lastFrame) {
    lastFrame = frame;
    sinceFrame = 0;
    usbAlive = true;
  } else if (usbAlive && sinceFrame > USBTIMEOUTMS) {
    usbAlive = false;
    DEBUG_PRINTLN("usb lost");
    allNotesOff();
  }
}

void releaseGate() {
  DEBUG_PRINTLN("gate off");
  activeNote = NONOTE;
  digitalWriteFast(GATEPIN, HIGH);
  digitalWriteFast(OUTPUTINDICATORPIN, LOW);
}

void allNotesOff() {
  DEBUG_PRINTLN("all notes off");
  releaseGate();
  digitalWriteFast(NOTEOUTOFRANGEPIN, LOW);
}
