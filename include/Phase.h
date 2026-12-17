// Phase.h
// The Aldones phase code, Andrew's design, 2026-12-16.
//
// Three lines carry the phase number in binary, low line
// first: line A is bit 0, line B is bit 1, line C is bit 2.
// Every node reads the same code at the same edge, so the
// change of the code is the synchronizing event. Six phases
// work; one is held in reserve.
//
//   0  TargetingSend    the targeting goes out on UDP: send,
//                       synch edge, repeat; decisions latch
//                       on the repeat
//   1  TargetingStatus  failure reports for the targeting,
//                       on the 32 channel by 16 slot grid,
//                       each node in its own count slot
//   2  DataSend         the data packet goes out on UDP
//   3  DataStatus       failure reports for the data
//   4  Calculate        the stones compute on what they hold
//   5  Idle             rest; nothing is owed to the air
//   6  Reset            every node returns to its known
//                       initial state: buffers cleared,
//                       counts at zero, ready to be loaded
//   7  Reserved7        held for a phase not yet named
//
// Send and status come in pairs: a send phase is followed by
// its own status phase, so a failure is announced and
// repaired in the pair where it happened, and data is never
// sent on an unconfirmed targeting.
//
// The pin assignment for the three lines is Andrew's to
// rule; this header fixes only the numbering. See Aldones.h
// for the packet layouts and Kiai.h for the command field.

#ifndef ALDONES_PHASE_H
#define ALDONES_PHASE_H

#include <stdint.h>

enum class AldonesPhase : uint8_t {
  TargetingSend   = 0,
  TargetingStatus = 1,
  DataSend        = 2,
  DataStatus      = 3,
  Calculate       = 4,
  Idle            = 5,
  Reset           = 6,
  Reserved7       = 7
};

// Assemble a phase from the three lines, A low, C high.
static inline AldonesPhase aldones_phase_from_lines(bool lineA,
                                                    bool lineB,
                                                    bool lineC) {
  uint8_t code = (uint8_t)((lineA ? 1u : 0u) |
                           (lineB ? 2u : 0u) |
                           (lineC ? 4u : 0u));
  return (AldonesPhase)code;
}

#endif  // ALDONES_PHASE_H
