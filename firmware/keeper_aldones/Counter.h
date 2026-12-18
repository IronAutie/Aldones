// Counter.h
// The Aldones turn counter, Andrew's design, 2026-12-16.
//
// Four digital lines carry a count of sixteen turns, 0 to
// 15: within a channel, the sixteen transmitters (or
// reporters) speak in turn by count. The same sweep serves
// both halves of the cycle: during the transmit states it
// names whose turn it is to speak, and during the check
// states it hands each node its own slot to report in, so
// a failure report's speaker is known by the count at
// which it spoke.
//
// The four lines are shared by the frame stone's whole
// chain of sixteen data stones (see Signals.h): the frame
// stone puts a stone's number on them as the load address,
// each data stone decodes the value internally against its
// own programmed number, and the same sweep then serves as
// the check slots. One set of lines, both duties.
//
// The lines change in Gray order: consecutive counts
// differ on exactly one line, so no stone can read a count
// that was never sent while the lines are mid-change. The
// cycle closes cleanly: 15 back to 0 is also a single
// line's change. Being digital, the lines land on any edge
// pins, the same on C5 and C6 stones. Which pins is
// Andrew's to rule.

#ifndef ALDONES_COUNTER_H
#define ALDONES_COUNTER_H

#include <stdint.h>

// The number of turns in one sweep.
static const uint8_t ALDONES_COUNT_TURNS = 16;

// The line pattern for each count, in Gray order: index by
// count, value is the four lines as bits 0 to 3.
static const uint8_t ALDONES_COUNT_GRAY[16] = {
  0x0, 0x1, 0x3, 0x2, 0x6, 0x7, 0x5, 0x4,
  0xC, 0xD, 0xF, 0xE, 0xA, 0xB, 0x9, 0x8
};

// The line pattern a count puts on the counter lines.
static inline uint8_t aldones_count_lines(uint8_t count) {
  return ALDONES_COUNT_GRAY[count & 0x0F];
}

// The count a line pattern names: the inverse of the table
// above, by the standard Gray decode.
static inline uint8_t aldones_count_from_lines(uint8_t lines) {
  uint8_t n = lines & 0x0F;
  n ^= (uint8_t)(n >> 2);
  n ^= (uint8_t)(n >> 1);
  return n & 0x0F;
}

#endif  // ALDONES_COUNTER_H
