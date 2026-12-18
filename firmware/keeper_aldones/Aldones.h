// Aldones.h -- the Aldones packets, as designed by Andrew Fine, 2026-12-16.
// The signaling the packets travel under: see Signals.h
// (shared buses, internal decode, the bidirectional commo
// lines) and Signals.md. The run-time phase: see Phase.h
// (three lines, Keeper-driven, to all data stones;
// States.h is the retired analog ladder). The turn
// counter: see Counter.h. The load
// report, pulse counts on the commo line: see Status.h.
//
// the Keeper uploads the tile to the frame stone by UDP, and
// the frame stone relays it onward by UDP to its data
// stones: multihop, no wired data path anywhere. The
// wired lines carry no packet data; they select, latch,
// and report.
//
// Two packets travel together, and this file is split the same
// way: a TARGETING struct and a DATA struct. A short targeting
// packet goes first, carrying the addressing: the four slice
// descriptions. A data packet follows, carrying everything
// else. A listening stone pays only the targeting packet's
// small cost to learn whether the data packet is its business.
//
// Both packets ride in single IP fragments (UDP payload ceiling
// 1472 bytes at MTU 1500). The data packet leaves 416 bytes of
// frame room for Reed-Solomon parity, which rides after the
// packet in the frame; the parity block structure is to be
// re-derived for the 1056-byte packet.
//
// In storage the two packets are kept together as one
// full-size stored packet of 1152 bytes: targeting first (the
// order they arrive), then the data packet. Only on the air
// do they travel separately.
//
// On the Python-to-Keller serial leg the stored packet crosses
// whole, as 1536 base64 symbols sandwiched between 0xA5
// markers. The Keeper splits it for the air; starstones join what
// they receive back into the stored form.
//
// Not yet ruled: the UTF-16 byte order on the wire, and the
// checksum algorithm. The checksum field's size and place are
// settled; its computation is Andrew's to name.

#ifndef ALDONES_H
#define ALDONES_H

#include <stdint.h>
#include <stddef.h>

#define ALDONES_UDP_PAYLOAD_MAX  1472

// A slice field with every bit raised is the wildcard: "*",
// every slice along that axis.
#define ALDONES_WILDCARD  UINT64_C(0xFFFFFFFFFFFFFFFF)

// ============================================================
// TARGETING
//
// The targeting packet: 96 bytes = four slice descriptions
// of 24 bytes each (X, Y, Z, stack). Each description splits
// in sequence: wildcard, start, end, 8 bytes apiece. The
// wildcard makes start and end moot for that axis. The
// targeting packet's own framing is not yet ruled.
// ============================================================

#define ALDONES_TARGETING_SIZE            96
#define ALDONES_TARGETING_BASE64_SYMBOLS 128

// One slice description, 24 bytes: which slices of the tensor
// the data packet covers along one axis (or in the stack).
struct AldonesSlice {
    uint64_t wildcard;
    uint64_t start;
    uint64_t end;
};

// The targeting packet: addressing only.
struct AldonesTargeting {
    AldonesSlice x;
    AldonesSlice y;
    AldonesSlice z;
    AldonesSlice stack;
};

// ============================================================
// DATA
//
// The data packet: 1056 bytes = 32-byte header + 1024 bytes
// of data. Header map (bytes):
//    0.. 7  magic     char16_t[4], u"ALDN"
//    8..15  command   char16_t[4], left blank; blank = NOP
//   16..23  checksum  uint64_t, over header and data combined
//   24..31  reserve, kept unspent
// ============================================================

#define ALDONES_DATA_SIZE             1024
#define ALDONES_DATA_HEADER_SIZE        32
#define ALDONES_DATA_PACKET_SIZE      (ALDONES_DATA_HEADER_SIZE + ALDONES_DATA_SIZE)
#define ALDONES_DATA_BASE64_SYMBOLS   1408
#define ALDONES_PARITY_BUDGET         (ALDONES_UDP_PAYLOAD_MAX - ALDONES_DATA_PACKET_SIZE)

#define ALDONES_STORED_PACKET_SIZE    (ALDONES_TARGETING_SIZE + ALDONES_DATA_PACKET_SIZE)
#define ALDONES_STORED_BASE64_SYMBOLS 1536

static const char16_t ALDONES_MAGIC[4] = { u'A', u'L', u'D', u'N' };

// The command field is left blank: all zero. A blank command
// means NOP: the packet carries data and no operation, and a
// stone that receives it does nothing beyond the ordinary
// staging and storing its slices direct. The command
// vocabulary is enumerated in Kiai.h.
static const char16_t ALDONES_CMD_NOP[4] = { 0, 0, 0, 0 };

// The data packet's header: everything other than targeting.
struct AldonesDataHeader {
    char16_t magic[4];
    char16_t command[4];
    uint64_t checksum;
    uint64_t reserve;
};

struct AldonesDataPacket {
    AldonesDataHeader header;
    uint8_t data[ALDONES_DATA_SIZE];
};

// The stored form: targeting and data kept together as one
// 1152-byte unit in a stone's buffers and stack. Only the air
// form is split.
struct AldonesStoredPacket {
    AldonesTargeting targeting;
    AldonesDataPacket packet;
};

#ifdef __cplusplus
static_assert(sizeof(AldonesSlice) == 24, "slice description must be 24 bytes");
static_assert(sizeof(AldonesTargeting) == ALDONES_TARGETING_SIZE, "targeting packet must be 96 bytes");
static_assert(sizeof(AldonesDataHeader) == ALDONES_DATA_HEADER_SIZE, "data header must be 32 bytes");
static_assert(sizeof(AldonesDataPacket) == ALDONES_DATA_PACKET_SIZE, "data packet must be 1056 bytes");
static_assert(sizeof(AldonesStoredPacket) == ALDONES_STORED_PACKET_SIZE, "stored packet must be 1152 bytes");
#endif

#endif // ALDONES_H
