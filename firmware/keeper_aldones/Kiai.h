// Kiai.h -- the Aldones command vocabulary, enumerated.
// Companion to Aldones.h, which defines the packets.
//
// The data packet's command field is four UTF-16 code units,
// 64 bits (the "kiai" field). A command is a four-character
// word; commands are enumerated here as the 64-bit value of
// those four code units packed low to high, matching the
// little-endian serialization used by the test packet (the
// wire byte order is not yet ruled; see Aldones.h).
//
// A blank field, all zero, is NOP. Further commands are added
// to this enumeration as Andrew names them, and nowhere else:
// this file is the registry of the vocabulary.

#ifndef KIAI_H
#define KIAI_H

#include <stdint.h>

constexpr uint64_t kiai_pack(char16_t a, char16_t b, char16_t c, char16_t d) {
    return (uint64_t)a
         | ((uint64_t)b << 16)
         | ((uint64_t)c << 32)
         | ((uint64_t)d << 48);
}

enum class Kiai : uint64_t {
    // Blank: no operation. The packet carries data only.
    Nop = 0,
};

#endif // KIAI_H
