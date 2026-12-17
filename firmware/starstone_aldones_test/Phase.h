// Phase.h -- SUPERSEDED, kept for the record, 2026-12-16.
//
// The phase code began as three digital lines carrying a
// phase number in binary. Later the same evening the phases
// moved onto one analog line as the rungs of States.h: one
// ADC line, A0, is the only such line on an edge pin on
// both the C5 and C6 stones, and the three-line code is
// retired. Nothing new should include this file.
//
// The phases and the states are the same eight beats of
// the cycle under two names; the mapping is fixed here so
// the earlier drafts stay readable:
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
