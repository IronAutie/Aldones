// States.h
// The Aldones machine states on two analog lines, Andrew's
// design, 2026-12-16.
//
// Lines A and B are analog and bidirectional. Each carries
// one of three levels, spoken as fractions of full scale
// (the 3.3 V rail): 0, 1/2, and 1. Two trinary lines give
// nine codes, and the states are assigned along a Gray
// sequence in base three: consecutive states in the cycle
// differ by one level on one line, so a transition never
// crosses a foreign code. States are latched at the
// appointed instant, after the levels have settled, never
// read continuously; the guard dwell is what the slow
// clock buys.
//
//   pos  A    B    state
//   1    0    0    Idle           the undriven state: both
//                                 lines at rest read idle
//   2    0    1/2  TargetTransmit the targeting goes out
//   3    0    1    TargetCheck    targeting status
//   4    1/2  1    DataTransmit   the data packet goes out
//   5    1/2  1/2  DataCheck      data status
//   6    1/2  0    Reserved6      held in reserve
//   7    1    0    Calculate      the stones compute
//   8    1    1/2  Reserved8      held in reserve
//   9    1    1    Reset          every node back to its
//                                 known initial state
//
// The one multi-step transition in the table is the wrap
// from Reset back to Idle, where a long guard dwell is
// natural. This is the analog companion to Phase.h: the
// same phase discipline carried on two trinary lines
// instead of three binary ones. Which encoding the machine
// runs is Andrew's to rule. The pin assignment for A and B
// (analog-capable pins) is likewise his.

#ifndef ALDONES_STATES_H
#define ALDONES_STATES_H

#include <stdint.h>

// One line's level, as a trit: fractions of full scale.
enum class AldonesLevel : uint8_t {
  Zero = 0,                     // 0
  Half = 1,                     // 1/2
  Full = 2                      // 1
};

// The states, in Gray order: the value is the Gray index,
// one less than the position in the table above.
enum class AldonesState : uint8_t {
  Idle           = 0,           // pos 1: A 0,   B 0
  TargetTransmit = 1,           // pos 2: A 0,   B 1/2
  TargetCheck    = 2,           // pos 3: A 0,   B 1
  DataTransmit   = 3,           // pos 4: A 1/2, B 1
  DataCheck      = 4,           // pos 5: A 1/2, B 1/2
  Reserved6      = 5,           // pos 6: A 1/2, B 0
  Calculate      = 6,           // pos 7: A 1,   B 0
  Reserved8      = 7,           // pos 8: A 1,   B 1/2
  Reset          = 8            // pos 9: A 1,   B 1
};

// The levels of each state, by Gray index: {A, B}.
static const uint8_t ALDONES_STATE_LEVELS[9][2] = {
  {0, 0},                       // Idle
  {0, 1},                       // TargetTransmit
  {0, 2},                       // TargetCheck
  {1, 2},                       // DataTransmit
  {1, 1},                       // DataCheck
  {1, 0},                       // Reserved6
  {2, 0},                       // Calculate
  {2, 1},                       // Reserved8
  {2, 2}                        // Reset
};

// The levels a state puts on the lines.
static inline void aldones_state_levels(AldonesState s,
                                        AldonesLevel *a,
                                        AldonesLevel *b) {
  *a = (AldonesLevel)ALDONES_STATE_LEVELS[(uint8_t)s][0];
  *b = (AldonesLevel)ALDONES_STATE_LEVELS[(uint8_t)s][1];
}

// The state a pair of classified levels names. Every pair
// names exactly one state: the table covers the whole grid.
static inline AldonesState aldones_state_from_levels(AldonesLevel a,
                                                     AldonesLevel b) {
  for (uint8_t i = 0; i < 9; i++) {
    if (ALDONES_STATE_LEVELS[i][0] == (uint8_t)a &&
        ALDONES_STATE_LEVELS[i][1] == (uint8_t)b) {
      return (AldonesState)i;
    }
  }
  return AldonesState::Idle;    // unreachable: grid is full
}

#endif  // ALDONES_STATES_H
