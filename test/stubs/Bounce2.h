// Fake of the Bounce2 library for the desktop tests: the test sets
// fakeButtonPressed to make the next update() report one press.
#pragma once

extern bool fakeButtonPressed;

namespace Bounce2 {
struct Button {
  void attach(int, int) {}
  void interval(int) {}
  void setPressedState(int) {}
  void update() {}
  bool pressed() {
    bool p = fakeButtonPressed;
    fakeButtonPressed = false;
    return p;
  }
};
}
