// Phase.h -- the run-time phase code, Andrew's design.
//
// Three digital lines carry the phase number in binary,
// low line first: line A is bit 0, line B is bit 1, line C
// is bit 2. At run time the Keeper drives these lines, wired
// in parallel to all data stones (see Signals.h): the
// phase is the Keeper's to announce and every stone reads the
// same code, so the change of the code is the
// synchronizing event.
//
// The code's history, for the record: it began as the
// load-cycle phase code, was set aside the same evening
// for the analog state ladder of States.h, and returned
// in this run-time role when the load cycle's signaling
// moved to the commo lines and the ladder lost its last
// reader.
//
// The phases and the States.h states are the same eight
// beats of the cycle under two names; the mapping is fixed
// here so the ladder drafts stay readable:
//
//   TargetingSend    -> TargetTransmit
//   TargetingStatus  -> TargetCheck
//   DataSend         -> DataTransmit
//   DataStatus       -> DataCheck
//   Calculate        -> Calculate
//   Idle             -> Idle
//   Reset            -> Reset
//   Reserved7        -> Reserved

#ifndef ALDONES_PHASE_H
#define ALDONES_PHASE_H

#include <stdint.h>
#include "States.h"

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

// The state a retired phase name means, on the States.h
// ladder.
static inline AldonesState aldones_state_from_phase(AldonesPhase p) {
  switch (p) {
    case AldonesPhase::TargetingSend:   return AldonesState::TargetTransmit;
    case AldonesPhase::TargetingStatus: return AldonesState::TargetCheck;
    case AldonesPhase::DataSend:        return AldonesState::DataTransmit;
    case AldonesPhase::DataStatus:      return AldonesState::DataCheck;
    case AldonesPhase::Calculate:       return AldonesState::Calculate;
    case AldonesPhase::Idle:            return AldonesState::Idle;
    case AldonesPhase::Reset:           return AldonesState::Reset;
    default:                            return AldonesState::Reserved;
  }
}

#endif  // ALDONES_PHASE_H
