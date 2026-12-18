// Status.h
// The Aldones load report, Andrew's design, in its present
// form 2026-12-16.
//
// A report travels on the chain's single bidirectional
// commo line (see Signals.h) as a pulse count, sent by the
// addressed stone inside its report window:
//
//   5 pulses  Success   the load took
//   3 pulses  Failure   the load did not take
//   silence   NoReport  the stone never answered
//   any other Garbled   a count that is neither: a fault
//   count               in itself
//
// A report that is not exactly Success stops the world:
// the machine resets everything and the rate is adjusted
// as a design change, per Andrew's ruling. Failure,
// NoReport, and Garbled are diagnostics of the same
// standing, and the count preserves which of them it was.
//
// This supersedes the two-return-line form of earlier the
// same evening (wired-OR lines A and B, a verdict per line
// pair). One bidirectional line carries the report now
// because both ends are MPUs: a pulse string says what two
// lines said, and the pin goes back to the budget.

#ifndef ALDONES_STATUS_H
#define ALDONES_STATUS_H

#include <stdbool.h>
#include <stdint.h>

// The report. The values are labels only; nothing is read
// off lines anymore.
enum class AldonesStatus : uint8_t {
  NoReport = 0,
  Failure  = 1,
  Success  = 2,
  Garbled  = 3
};

// The pulse count a report sends. NoReport sends nothing:
// its count is zero and its meaning is the silence.
// Garbled is never sent, only received.
static inline uint8_t aldones_status_pulses(AldonesStatus s) {
  switch (s) {
    case AldonesStatus::Success: return 5;
    case AldonesStatus::Failure: return 3;
    default:                     return 0;
  }
}

// The report a received pulse count names, once the report
// window has closed. A count of zero is NoReport only when
// the window has in fact closed; before that, the count is
// still arriving and names nothing yet.
static inline AldonesStatus aldones_status_from_pulses(uint8_t pulses,
                                                       bool window_closed) {
  if (pulses == 5) return AldonesStatus::Success;
  if (pulses == 3) return AldonesStatus::Failure;
  if (pulses == 0 && window_closed) return AldonesStatus::NoReport;
  return AldonesStatus::Garbled;
}

// Whether a report lets the load proceed. Only Success
// does; everything else resets the machine.
static inline bool aldones_status_ok(AldonesStatus s) {
  return s == AldonesStatus::Success;
}

#endif  // ALDONES_STATUS_H
