// starstone_aldones_test.ino
// The corner starstone, first Aldones transport test,
// 2026-12-16. Andrew's design.
//
// The corner stone is the constellation's front door: Keller
// exchanges full-size stored packets (1152 bytes: 96
// targeting, then the 1056-byte data packet) with this stone
// alone. This test receives one such packet over the
// auxiliary three-line handshake already wired for the DUT:
//
//   Keller D2 (clock) -> starstone D8   (in)
//   Keller D3 (data)  -> starstone D10  (in)
//   starstone D9 (ack)-> Keller D4      (out)
//
// Each bit, mirror of the sender: wait for clock high, take
// the data line, raise ack; wait for clock low, lower ack.
// Eight bits, most significant first, make a byte. After
// 1152 bytes the stone checks the magic and the checksum,
// counts the packet, and stops on the marked line in the
// debugger, the same witness form as starstone_1. It then
// re-arms for the next packet.
//
// Buffers follow the blackboard ruling: a Keller incoming
// packet and a Keller outgoing packet, held apart from the
// stack. The neighbor pair, the 512-entry target array, the
// 8-element stack, the accumulator, and the intermediate
// buffer are named in Aldones.h's design record and arrive
// in later layers; this test carries only what the transport
// proof needs.
//
// Checksum: FNV-1a 64 placeholder, matching keller_aldones
// and tools/aldones_send.py. The algorithm is not yet ruled.
//
// Solo check without Keller: none at this layer. The stone
// waits for clock edges; with no sender the lamp stays dark
// and packetCount stays zero, which is the correct testimony
// for an absent partner.
//
// Board selection is the C6's own entry, XIAO_ESP32C6. The
// stone keeps its own USB, which powers it and carries JTAG.

#include <Arduino.h>
#include "Aldones.h"
#include "Kiai.h"

static const int CLOCK_PIN = D8;        // in:  Keller's offer
static const int DATA_PIN  = D10;       // in:  the bit
static const int ACK_PIN   = D9;        // out: the taking
static const int LED_PIN   = 15;        // GPIO15, active low

// The Keller pair: transitional, nothing rests here.
static uint8_t kellerIn[ALDONES_STORED_PACKET_SIZE];
static uint8_t kellerOut[ALDONES_STORED_PACKET_SIZE];

volatile long loopCount = 0;
volatile long packetCount = 0;          // whole packets taken
volatile long goodCount = 0;            // magic and checksum held
volatile long badCount = 0;

void breakpointHere() {
  packetCount = packetCount + 1;        // SET THE BREAKPOINT HERE
}

static uint8_t receiveByte() {
  uint8_t value = 0;
  for (int i = 0; i < 8; i++) {
    while (digitalRead(CLOCK_PIN) != HIGH) { }
    value = (uint8_t)((value << 1) |
                      (digitalRead(DATA_PIN) == HIGH ? 1 : 0));
    digitalWrite(ACK_PIN, HIGH);        // taken
    while (digitalRead(CLOCK_PIN) != LOW) { }
    digitalWrite(ACK_PIN, LOW);         // line free again
  }
  return value;
}

static bool magicOk() {
  const uint8_t *pkt = kellerIn + ALDONES_TARGETING_SIZE;
  static const uint8_t magic[8] = {'A',0,'L',0,'D',0,'N',0};
  for (int i = 0; i < 8; i++) if (pkt[i] != magic[i]) return false;
  return true;
}

static bool checksumOk() {
  const uint8_t *pkt = kellerIn + ALDONES_TARGETING_SIZE;
  uint64_t h = UINT64_C(0xCBF29CE484222325);
  for (int i = 0; i < ALDONES_DATA_PACKET_SIZE; i++) {
    uint8_t b = (i >= 16 && i < 24) ? 0 : pkt[i];
    h ^= b;
    h *= UINT64_C(0x100000001B3);
  }
  uint64_t carried = 0;
  for (int i = 7; i >= 0; i--) carried = (carried << 8) | pkt[16 + i];
  return h == carried;
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);          // dark: waiting
  pinMode(CLOCK_PIN, INPUT_PULLDOWN);   // rest is LOW
  pinMode(DATA_PIN, INPUT_PULLDOWN);
  pinMode(ACK_PIN, OUTPUT);
  digitalWrite(ACK_PIN, LOW);           // nothing taken yet
}

void loop() {
  loopCount++;
  // Wait for the first clock edge of a packet, lamp dark.
  if (digitalRead(CLOCK_PIN) != HIGH) return;

  digitalWrite(LED_PIN, LOW);           // lit: receiving
  // The first bit is already being offered; receiveByte
  // takes it from the standing clock.
  for (int i = 0; i < ALDONES_STORED_PACKET_SIZE; i++) {
    kellerIn[i] = receiveByte();
  }
  // Stage the outgoing copy: what came in stands ready to
  // go back when the return leg is built.
  for (int i = 0; i < ALDONES_STORED_PACKET_SIZE; i++) {
    kellerOut[i] = kellerIn[i];
  }
  if (magicOk() && checksumOk()) {
    goodCount++;
  } else {
    badCount++;
  }
  breakpointHere();
  digitalWrite(LED_PIN, HIGH);          // dark: re-armed
}
