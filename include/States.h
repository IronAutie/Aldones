// States.h
// The Aldones machine states on one analog line, Andrew's
// design, 2026-12-16. (This replaces the two-trinary-line
// draft of earlier the same evening: the array's stones are
// mixed C5 and C6, and exactly one ADC line sits on an edge
// pin on both boards, A0 at the D0 position. So the states
// ride that one line, divided into rungs.)
//
// The line is analog and bidirectional, one driver at a
// time under the phase schedule. Its range is divided into
// eight rungs of 0.4 V, one per state, laid up the ladder
// in cycle order, so a transition steps one rung and never
// crosses a foreign state: the ladder is the Gray code of
// a single line. The one long fall is Reset back to Idle,
// where a long guard dwell is natural. States are latched
// at the appointed instant, after the level has settled,
// never read continuously.
//
//   rung  nominal  state
//   0     0.0 V    Idle           the undriven state: the
//                                 line released reads idle
//   1     0.4 V    TargetTransmit the targeting goes out
//   2     0.8 V    TargetCheck    targeting status
//   3     1.2 V    DataTransmit   the data packet goes out
//   4     1.6 V    DataCheck      data status
//   5     2.0 V    Calculate      the stones compute
//   6     2.4 V    Reset          every node back to its
//                                 known initial state
//   7     2.8 V    Reserved       held in reserve, above
//                                 the running cycle
//
// The decision bands tile the measured range (about 0 to
// 3.1 V at the widest attenuation): each band is its rung's
// nominal plus or minus the 0.2 V margin, and the table
// below carries the bands, so a reading is classified by
// the band it falls in, never by closeness alone. The pin
// is A0 on both boards. Every stone reads the line; the
// state line is per channel (see Signals.h for the line
// tallies it sits in).
//
// Still open, the one item left in the signaling design:
// who drives a channel's state line. The resistive adder
// that would set the levels is in no current tally, and
// the noted alternative is state announced over RF, one of
// the machine's three commons (power, ground, RF).

#ifndef ALDONES_STATES_H
#define ALDONES_STATES_H

#include <stdint.h>

// The states, in cycle order up the ladder: the value is
// the rung.
enum class AldonesState : uint8_t {
  Idle           = 0,           // 0.0 V
  TargetTransmit = 1,           // 0.4 V
  TargetCheck    = 2,           // 0.8 V
  DataTransmit   = 3,           // 1.2 V
  DataCheck      = 4,           // 1.6 V
  Calculate      = 5,           // 2.0 V
  Reset          = 6,           // 2.4 V
  Reserved       = 7            // 2.8 V
};

// One state's band on the line, in millivolts: the nominal
// level a driver sets, and the band a reading must fall in
// to be classified as this state.
struct AldonesStateBand {
  AldonesState state;
  uint16_t nominal_mv;
  uint16_t low_mv;              // inclusive
  uint16_t high_mv;             // exclusive
};

static const AldonesStateBand ALDONES_STATE_BANDS[8] = {
  {AldonesState::Idle,              0,    0,  200},
  {AldonesState::TargetTransmit,  400,  200,  600},
  {AldonesState::TargetCheck,     800,  600, 1000},
  {AldonesState::DataTransmit,   1200, 1000, 1400},
  {AldonesState::DataCheck,      1600, 1400, 1800},
  {AldonesState::Calculate,      2000, 1800, 2200},
  {AldonesState::Reset,          2400, 2200, 2600},
  {AldonesState::Reserved,       2800, 2600, 3100}
};

// The margin around a nominal level: half the rung step.
static const uint16_t ALDONES_STATE_MARGIN_MV = 200;

// The nominal level a driver sets for a state, in
// millivolts.
static inline uint16_t aldones_state_nominal_mv(AldonesState s) {
  return ALDONES_STATE_BANDS[(uint8_t)s].nominal_mv;
}

// The state a measured level names: the band it falls in.
// Readings at or above the top band classify as Reserved.
static inline AldonesState aldones_state_from_mv(uint16_t mv) {
  for (uint8_t i = 0; i < 8; i++) {
    if (mv >= ALDONES_STATE_BANDS[i].low_mv &&
        mv < ALDONES_STATE_BANDS[i].high_mv) {
      return ALDONES_STATE_BANDS[i].state;
    }
  }
  return AldonesState::Reserved;
}

#endif  // ALDONES_STATES_H
