// Status.h
// The Aldones load report on two return lines, Andrew's
// design, 2026-12-16.
//
// Each channel has two return lines, A and B, running from
// its sixteen stones back to the channel stone. They are
// wired-OR: open-drain, pulled up at the channel stone, and
// a stone may only pull a line down, never drive it up, so
// no two stones can ever contend. During a check sweep a
// stone speaks only in its own count slot (see Counter.h),
// so the reading names that slot's stone.
//
//   A       B       report
//   pulled  silent  Success       the load took
//   silent  pulled  Failure       the load did not take
//   silent  silent  NoReport      the stone never answered
//   pulled  pulled  Contradiction both claimed at once: a
//                                 fault in itself
//
// A Failure anywhere stops the world: the machine resets
// everything and the rate is adjusted as a design change,
// per Andrew's ruling. NoReport and Contradiction are
// diagnostics of the same standing. Which pins carry A and
// B is Andrew's to rule.

#ifndef ALDONES_STATUS_H
#define ALDONES_STATUS_H

#include <stdbool.h>
#include <stdint.h>

// The report, valued as the two lines: A in bit 1, B in
// bit 0, a set bit meaning that line is pulled.
enum class AldonesStatus : uint8_t {
  NoReport      = 0x0,          // A silent, B silent
  Failure       = 0x1,          // A silent, B pulled
  Success       = 0x2,          // A pulled, B silent
  Contradiction = 0x3           // A pulled, B pulled
};

// The report a pair of line readings names. Asserted means
// pulled (the lines rest high; pulling down is speaking).
static inline AldonesStatus aldones_status_from_lines(bool a_asserted,
                                                      bool b_asserted) {
  return (AldonesStatus)((a_asserted ? 0x2 : 0x0) |
                         (b_asserted ? 0x1 : 0x0));
}

// Whether a report pulls each line.
static inline void aldones_status_lines(AldonesStatus s, bool *a_asserted,
                                        bool *b_asserted) {
  *a_asserted = ((uint8_t)s & 0x2) != 0;
  *b_asserted = ((uint8_t)s & 0x1) != 0;
}

#endif  // ALDONES_STATUS_H
