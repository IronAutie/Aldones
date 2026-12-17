// demux_s3.ino
// A 3-to-8 line decoder on a XIAO ESP32S3, one of a group
// of four, Andrew's design, 2026-12-16.
//
// The group fans Keller's loading contact out to the 32
// channels, one channel at a time. Each decoder has a six
// line lead in:
//
//   BUS0..BUS2  the common 3 bit bus: which of this
//               decoder's eight channels is addressed
//   OE          the common output enable: while it is low
//               every output of every decoder is off and
//               the lines stay quiet
//   CS0, CS1    the differentiated chip selects: this
//               decoder answers only when the pair reads
//               its own combination (see DECODER_ID)
//
// and eight select outputs, SEL0..SEL7, one per channel.
// A channel is connected when its select is high, which is
// when this decoder's chip selects match, the output
// enable is high, and the bus names that channel. Keller's
// three handshaking lines run common to the channel
// stones and are not switched here: a channel stone
// engages on its select, and it is the only stone that
// answers on the common ack.
//
// The four decoders are one sketch. DECODER_ID below is
// the addressing adjusted during programming: flash 0, 1,
// 2, 3 into the four boards, answering chip select pairs
// 00, 01, 10, 11 and covering channels 0-7, 8-15, 16-23,
// 24-31.
//
// Pin map (XIAO ESP32S3): the six lead in lines and the
// first four selects are edge pins. SEL4..SEL7 sit on the
// underside JTAG pads (GPIO39..42): this board's JTAG
// rides its USB, so the pads are free for line duty, the
// same reasoning as the stones. D2 (GPIO3) is deliberately
// unused: it is the S3's JTAG-source strapping pin.

#include <Arduino.h>

// This board's identity: 0, 1, 2, or 3. Set at programming.
#define DECODER_ID 0

// Lead in.
static const uint8_t PIN_BUS0 = D0;   // GPIO1
static const uint8_t PIN_BUS1 = D1;   // GPIO2
static const uint8_t PIN_BUS2 = D3;   // GPIO4
static const uint8_t PIN_OE   = D4;   // GPIO5
static const uint8_t PIN_CS0  = D5;   // GPIO6
static const uint8_t PIN_CS1  = D6;   // GPIO43

// Select outputs, SEL0..SEL7.
static const uint8_t PIN_SEL[8] = {
  D7,                                   // GPIO44
  D8,                                   // GPIO7
  D9,                                   // GPIO8
  D10,                                  // GPIO9
  39,                                   // MTCK pad
  40,                                   // MTDO pad
  41,                                   // MTDI pad
  42                                    // MTMS pad
};

void setup() {
  pinMode(PIN_BUS0, INPUT);
  pinMode(PIN_BUS1, INPUT);
  pinMode(PIN_BUS2, INPUT);
  pinMode(PIN_OE, INPUT);
  pinMode(PIN_CS0, INPUT);
  pinMode(PIN_CS1, INPUT);
  for (uint8_t i = 0; i < 8; i++) {
    digitalWrite(PIN_SEL[i], LOW);
    pinMode(PIN_SEL[i], OUTPUT);
  }
}

void loop() {
  // Which channel, if any, this decoder connects: the bus
  // value when the chip selects are ours and the output
  // enable is up, else -1 for none.
  int8_t want = -1;
  uint8_t cs = (uint8_t)((digitalRead(PIN_CS1) << 1) |
                         digitalRead(PIN_CS0));
  if (cs == DECODER_ID && digitalRead(PIN_OE) == HIGH) {
    want = (int8_t)((digitalRead(PIN_BUS2) << 2) |
                    (digitalRead(PIN_BUS1) << 1) |
                    digitalRead(PIN_BUS0));
  }

  // Break before make: every select down first, then the
  // one chosen select up, so two channels are never
  // connected in the same instant.
  for (uint8_t i = 0; i < 8; i++) {
    digitalWrite(PIN_SEL[i], LOW);
  }
  if (want >= 0) {
    digitalWrite(PIN_SEL[want], HIGH);
  }
}
