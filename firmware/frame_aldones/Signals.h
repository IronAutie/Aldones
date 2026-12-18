// Signals.h
// The Aldones signaling, Andrew's design, settled in its
// present form on the evening of 2026-12-16. The narrative
// document is Signals.md in this repository; this header is
// its embodiment in code, and Aldones.h's maintenance rule
// applies here too: a ruled change updates this file in the
// same breath.
//
// The governing principle: decoding lives in firmware, not
// in hardware. A sender puts a value on shared lines; every
// receiver compares it against its own programmed number
// and engages only on a match. No tier expands a value into
// one-hot select lines, so no hardware decoder exists
// anywhere in the machine.
//
// Every tier has the same shape: shared lines out, internal
// decode at the receivers, one engaged talker at a time.
// Both ends of every conversation are MPUs, so a line
// carries a conversation, not a single function: encoded
// fast pulse strings are the vocabulary on the commo lines,
// and the vocabulary is free to grow.
//
// The tile itself crosses by multihop UDP (see Aldones.h):
// the Keeper to the frame stone, the frame stone onward to its
// data stones. The wired lines do selection, latching, and
// reporting only. No three-line handshaking remains
// anywhere in the design (ruled 2026-12-17); the handshake
// stands as the certified bench record, not as a transport.
//
// Addresses cascade, each tier forwarding a narrower
// address than it received:
//
//   the Keeper, 5 lines:   high 3 bits the frame (one of 8),
//                      low 2 bits the channel in the frame
//                      (one of 4). 32 values, the channels
//                      of the machine.
//   Frame stone,       the stone in the channel (one of
//   4 lines:           16), on the same lines as the
//                      Counter.h sweep.
//
// 5 + 4 = 9 address bits, the 512 data stones.

#ifndef ALDONES_SIGNALS_H
#define ALDONES_SIGNALS_H

#include <stdint.h>

// ============================================================
// Topology
// ============================================================

static const uint8_t ALDONES_FRAMES            = 8;
static const uint8_t ALDONES_CHANNELS_PER_FRAME = 4;
static const uint8_t ALDONES_CHANNELS          = 32;   // 8 x 4
static const uint8_t ALDONES_STONES_PER_CHANNEL = 16;
static const uint16_t ALDONES_STONES           = 512;  // 32 x 16

// ============================================================
// Address bits
// ============================================================

// the Keeper's five address lines: frame in the high bits,
// channel-in-frame in the low bits.
static const uint8_t ALDONES_FRAME_BITS   = 3;
static const uint8_t ALDONES_CHANNEL_BITS = 2;
static const uint8_t ALDONES_ADDRESS_BITS = 5;  // frame + channel

// The frame stone's four address lines: the stone in the
// channel. Also the Counter.h sweep; see Counter.h.
static const uint8_t ALDONES_STONE_BITS   = 4;

// Compose the Keeper's 5-bit address value from a frame number
// (0..7) and a channel-in-frame number (0..3).
static inline uint8_t aldones_address(uint8_t frame, uint8_t channel) {
  return (uint8_t)(((frame & 0x07) << ALDONES_CHANNEL_BITS) |
                   (channel & 0x03));
}

// The frame an address value names.
static inline uint8_t aldones_address_frame(uint8_t address) {
  return (uint8_t)((address >> ALDONES_CHANNEL_BITS) & 0x07);
}

// The channel-in-frame an address value names.
static inline uint8_t aldones_address_channel(uint8_t address) {
  return (uint8_t)(address & 0x03);
}

// The full 9-bit identity of a data stone: the Keeper's 5-bit
// address in the high bits, the stone-in-channel in the
// low 4 bits.
static inline uint16_t aldones_stone_id(uint8_t address, uint8_t stone) {
  return (uint16_t)(((uint16_t)address << ALDONES_STONE_BITS) |
                    (stone & 0x0F));
}

// ============================================================
// Line tallies, as counted 2026-12-16. Every tally closes
// against the XIAO's 11 edge lines.
// ============================================================

// the Keeper: 5 address lines + 1 output enable + 1
// bidirectional commo line for loading, and 3 run-phase
// lines (below): 10 in all. The tile crosses by UDP and
// costs no pin. While the enable is low, nothing is
// connected and the shared lines rest quiet.
static const uint8_t ALDONES_KEEPER_LINES = 10;

// Frame stone: 5 address lines in from the Keeper, 4 address
// lines out to its data stones, 1 bidirectional commo
// line. The commo line is one line serving both hops:
// the Keeper raises it from above, the data stones answer on
// it from below, which is what bidirectional means.
static const uint8_t ALDONES_FRAME_STONE_LINES = 10;

// Data stone: 4 address lines in + 1 bidirectional commo
// line for loading, + 3 run-phase lines: 8 in all. No A0:
// at load time the commo strobe is the stone's signal,
// and at run time the phase arrives wired from the Keeper.
static const uint8_t ALDONES_DATA_STONE_LINES = 8;

// ============================================================
// Run time
//
// Loading and running have different signaling. At run
// time the Keeper takes 3 lines and wires them in parallel to
// all data stones: the run phase, driven by the Keeper alone,
// machine-wide, in the three-line binary code of Phase.h.
// This is what retired the analog state ladder of
// States.h: nobody drives it because nobody reads it.
// ============================================================

static const uint8_t ALDONES_RUN_PHASE_LINES = 3;

// ============================================================
// The bidirectional commo lines
//
// One line per chain, open-drain with a pull-up: neither
// end ever drives high, only pulls low or lets go, so
// contention is impossible, and a pin's direction is
// runtime state inside a single sketch (OUTPUT_OPEN_DRAIN
// to speak, input to listen; the OneWire library is the
// standing proof of the pattern).
//
// On each hop the sender raises the line as the load
// strobe, after the address has settled: the appointed
// instant at which the addressed receiver latches and
// loads. The receiver then answers on the same line in
// pulse counts (see Status.h): 5 pulses for success, 3 for
// failure, silence for no report. The Keeper's line serves her
// chain of frame stones; each frame stone's line serves
// its chain of data stones and, through the frame stone's
// single bidirectional pin, the Keeper's hop as well.
// ============================================================

static const uint8_t ALDONES_SUCCESS_PULSES = 5;
static const uint8_t ALDONES_FAILURE_PULSES = 3;

#endif  // ALDONES_SIGNALS_H
