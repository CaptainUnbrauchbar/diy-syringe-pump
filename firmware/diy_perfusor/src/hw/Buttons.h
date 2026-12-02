#pragma once
#include <Arduino.h>

// Front panel keys. The first six sit in the 2 x 3 key matrix on the port expander (row-major: row 0
// = Up Down Left, row 1 = Right OK Syringe), StartStop has its own pin with an interrupt.
enum class Key : uint8_t { Up, Down, Left, Right, Ok, Syringe, StartStop, Count };

// Press and Release for every key; Long once after KEY_LONG_MS; Repeat every KEY_REPEAT_MS while
// the key stays down after Long. Chord: both keys of the chord (setChord) held together for its time;
// the event carries the first key of the chord.
enum class KeyAction : uint8_t { Press, Release, Long, Repeat, Chord };

struct KeyEvent {
  Key key;
  KeyAction action;
};

constexpr uint8_t KEY_COUNT = static_cast<uint8_t>(Key::Count);

const char* keyName(Key k);
const char* keyActionName(KeyAction a);

class Buttons {
public:
  // Runs inside the Start/Stop interrupt on a clean falling edge (the pin was high for at least
  // STOP_KEY_GUARD_MS before, so release bounce never counts). Keep it short and ISR-safe. Return
  // true when the press stopped a motion: takeIsrStop() then reports it once.
  using StartStopHandler = bool (*)();
  // The six matrix keys as a bit mask (bit i = Key i down), e.g. PortExpander::keyMask().
  using MatrixSource = uint8_t (*)();

  void begin(StartStopHandler onStartStop);
  void setMatrixSource(MatrixSource src) { matrixSource_ = src; }
  // Two keys held together for holdMs give one Chord event. Once both are down they give no Long or
  // Repeat until released; after the Chord their Release is swallowed too.
  void setChord(Key a, Key b, uint16_t holdMs);
  void scan();                    // call every loop, scans at KEY_SCAN_MS
  bool poll(KeyEvent& ev);        // next queued event, false if none
  bool isDown(Key k) const { return keys_[idx(k)].stable; }

  // True once after the interrupt stopped a motion (within the last second), so the debounced
  // Press event of the same key press can be swallowed and does not restart anything.
  bool takeIsrStop();
  uint32_t isrEdges() const;      // clean falling edges seen by the interrupt (diagnostics)

private:
  struct KeyState {
    bool stable = false;
    bool raw = false;
    bool longSent = false;
    bool swallow = false;         // part of a fired chord: no more events until released
    bool quiet = false;           // was part of a chord: no Long / Repeat until released
    uint32_t rawSince = 0;
    uint32_t pressedAt = 0;
    uint32_t lastRepeat = 0;
  };

  static uint8_t idx(Key k) { return static_cast<uint8_t>(k); }
  void readRaw(bool* raw);
  void push(Key k, KeyAction a);
  void updateChord(uint32_t now);

  static constexpr uint8_t QUEUE_SIZE = 16;
  KeyState keys_[KEY_COUNT];
  KeyEvent queue_[QUEUE_SIZE];
  uint8_t head_ = 0;
  uint8_t tail_ = 0;
  uint32_t lastScan_ = 0;
  MatrixSource matrixSource_ = nullptr;
  Key chordA_ = Key::Count, chordB_ = Key::Count;
  uint16_t chordMs_ = 0;
  bool chordOn_ = false;          // both keys down
  bool chordFired_ = false;
  uint32_t chordSince_ = 0;
};
