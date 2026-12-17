// keller_aldones.ino
// Keller (XIAO ESP32C6), Aldones edition, 2026-12-16.
//
// Andrew's design. This is the certified HardwarePipe supply
// sketch (handshake_supply_0) with the Aldones post office
// added. Wire mode to Sullivan is unchanged: serial bytes are
// handed across the three-line handshake, one bit at a time,
// and receipted only after Sullivan has taken them.
//
// The Aldones addition: a stored packet crosses from Python
// to Keller whole, as 1536 base64 symbols sandwiched between
// 0xA5 markers (1152 bytes: 96 targeting, then the 1056-byte
// data packet; see Aldones.h). Keller decodes it into her
// binary receive buffer, checks the magic and the checksum,
// then exchanges the full-size packet with the corner
// starstone over the auxiliary three-line handshake already
// wired for the DUT:
//
//   Keller D2 (clock) -> starstone D8
//   Keller D3 (data)  -> starstone D10
//   starstone D9 (ack)-> Keller D4
//
// Each bit follows the same four phases as the Sullivan link:
// set data, raise clock, wait for ack high, lower clock, wait
// for ack low. When all 1152 bytes have been taken, Keller
// answers ACK (0x06) on the serial line. A refusal answers a
// letter naming the failing check (S/B/M/C, or G when the
// intake gap timer fires) and nothing is forwarded.
//
// In this edition 0xA5 opens the packet intake. The single
// byte knock of the HardwarePipe edition is not carried here:
// the corner stone is reached by packet, not by pulse. The
// strap A, strap B, and four count lines Keller will drive at
// the corner are not assigned pins yet; that assignment is
// Andrew's to rule, and this test does not guess it.
//
// Checksum: FNV-1a 64 over the data packet with its checksum
// field zeroed. This is a placeholder. The algorithm is not
// yet ruled; the field's size and place are settled.
//
// Board selection is the C6's own entry, XIAO_ESP32C6.

#include <Arduino.h>
#include "Aldones.h"
#include "Kiai.h"

// Sullivan link (unchanged from the certified pipe).
static const int DATA_PIN  = D10;       // out: the bit
static const int CLOCK_PIN = D8;        // out: the offer
static const int ACK_PIN   = D9;        // in:  the taking

// Auxiliary link to the corner starstone.
static const int AUX_CLOCK_PIN = D2;    // out: the offer
static const int AUX_DATA_PIN  = D3;    // out: the bit
static const int AUX_ACK_PIN   = D4;    // in:  the taking

static const int LED_PIN = 15;          // GPIO15, active low
static const int STRAP_PIN = D1;        // in: test select

static const uint8_t OOB_MARKER = 0xA5;
static const uint8_t PKT_ACK = 0x06;
static const uint8_t PKT_NAK = 0x15;
// Diagnostic refusal letters (2026-12-16 bench session): Keller
// answers one of these instead of a bare NAK so the sender can
// name the failing check. 'S' closing marker wrong, 'B' base64
// decode failed, 'M' magic failed, 'C' checksum failed, 'G' the
// intake gap timer fired (sender starved mid-packet).
static const uint8_t NAK_SANDWICH = 'S';
static const uint8_t NAK_BASE64   = 'B';
static const uint8_t NAK_MAGIC    = 'M';
static const uint8_t NAK_CKSUM    = 'C';
static const uint8_t NAK_GAP      = 'G';

static const unsigned long TEST_PAUSE_MS = 100;
static const unsigned long HALT_MS  = 500;
static const unsigned long FLASH_MS = 150;
static const unsigned long INTAKE_GAP_MS = 5000;

// Keller's transitional buffers for this leg: base64 in,
// binary held for the corner exchange. Nothing rests here.
static char    b64Buf[ALDONES_STORED_BASE64_SYMBOLS];
static uint8_t storedBuf[ALDONES_STORED_PACKET_SIZE];
static int     b64Count = -1;           // -1: no intake open
static unsigned long intakeLastMs = 0;

static void waitAck(int ackPin, int level) {
  unsigned long start = millis();
  unsigned long lastToggle = start;
  bool flashing = false;
  bool lampLit = true;
  while (digitalRead(ackPin) != level) {
    unsigned long now = millis();
    if (!flashing && now - start >= HALT_MS) {
      flashing = true;
      lastToggle = now;
    }
    if (flashing && now - lastToggle >= FLASH_MS) {
      lastToggle = now;
      lampLit = !lampLit;
      digitalWrite(LED_PIN, lampLit ? LOW : HIGH);
    }
  }
  if (flashing) digitalWrite(LED_PIN, LOW);
}

static void sendByteOn(int dataPin, int clockPin, int ackPin, uint8_t c) {
  for (int i = 7; i >= 0; i--) {
    digitalWrite(dataPin, ((c >> i) & 1) ? HIGH : LOW);
    delayMicroseconds(5);
    digitalWrite(clockPin, HIGH);
    waitAck(ackPin, HIGH);
    digitalWrite(clockPin, LOW);
    waitAck(ackPin, LOW);
  }
}

static int b64Value(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  if (c == '+') return 62;
  if (c == '/') return 63;
  return -1;                            // '=' never occurs: 1152 % 3 == 0
}

// Decode exactly 1536 symbols into 1152 bytes. False on any
// symbol outside the alphabet.
static bool decodeStored() {
  int out = 0;
  for (int i = 0; i < ALDONES_STORED_BASE64_SYMBOLS; i += 4) {
    int v0 = b64Value(b64Buf[i]);
    int v1 = b64Value(b64Buf[i + 1]);
    int v2 = b64Value(b64Buf[i + 2]);
    int v3 = b64Value(b64Buf[i + 3]);
    if (v0 < 0 || v1 < 0 || v2 < 0 || v3 < 0) return false;
    storedBuf[out++] = (uint8_t)((v0 << 2) | (v1 >> 4));
    storedBuf[out++] = (uint8_t)(((v1 & 0xF) << 4) | (v2 >> 2));
    storedBuf[out++] = (uint8_t)(((v2 & 0x3) << 6) | v3);
  }
  return out == ALDONES_STORED_PACKET_SIZE;
}

// Placeholder checksum: FNV-1a 64 over the data packet with
// the checksum field zeroed, little-endian field order.
static bool checksumOk() {
  const uint8_t *pkt = storedBuf + ALDONES_TARGETING_SIZE;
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

static bool magicOk() {
  const uint8_t *pkt = storedBuf + ALDONES_TARGETING_SIZE;
  // "ALDN" as UTF-16 little-endian, the placeholder order.
  static const uint8_t magic[8] = {'A',0,'L',0,'D',0,'N',0};
  for (int i = 0; i < 8; i++) if (pkt[i] != magic[i]) return false;
  return true;
}

// The corner exchange: the whole stored packet, byte by
// byte, over the auxiliary handshake. Returns only when the
// corner stone has taken every bit.
static void forwardToCorner() {
  for (int i = 0; i < ALDONES_STORED_PACKET_SIZE; i++) {
    sendByteOn(AUX_DATA_PIN, AUX_CLOCK_PIN, AUX_ACK_PIN, storedBuf[i]);
  }
}

// Service one serial byte. True when the byte belonged to
// the Aldones intake.
static bool aldonesService(uint8_t c) {
  if (b64Count < 0) {
    if (c != OOB_MARKER) return false;
    b64Count = 0;
    intakeLastMs = millis();
    return true;
  }
  intakeLastMs = millis();
  if (b64Count < ALDONES_STORED_BASE64_SYMBOLS) {
    b64Buf[b64Count++] = (char)c;
    return true;
  }
  // The closing marker.
  b64Count = -1;
  if (c != OOB_MARKER)   { Serial.write(NAK_SANDWICH); return true; }
  if (!decodeStored())   { Serial.write(NAK_BASE64);   return true; }
  if (!magicOk())        { Serial.write(NAK_MAGIC);    return true; }
  if (!checksumOk())     { Serial.write(NAK_CKSUM);    return true; }
  forwardToCorner();
  Serial.write(PKT_ACK);
  return true;
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);
  pinMode(DATA_PIN, OUTPUT);
  digitalWrite(DATA_PIN, LOW);
  pinMode(CLOCK_PIN, OUTPUT);
  digitalWrite(CLOCK_PIN, LOW);
  pinMode(ACK_PIN, INPUT_PULLDOWN);
  pinMode(AUX_CLOCK_PIN, OUTPUT);
  digitalWrite(AUX_CLOCK_PIN, LOW);
  pinMode(AUX_DATA_PIN, OUTPUT);
  digitalWrite(AUX_DATA_PIN, LOW);
  pinMode(AUX_ACK_PIN, INPUT_PULLDOWN);
  pinMode(STRAP_PIN, INPUT_PULLDOWN);
  if (digitalRead(STRAP_PIN) != HIGH) {
    Serial.begin(115200);
  }
}

void loop() {
  if (b64Count >= 0 && millis() - intakeLastMs > INTAKE_GAP_MS) {
    b64Count = -1;                      // sender died mid-packet
    Serial.write(NAK_GAP);
    digitalWrite(LED_PIN, HIGH);
  }
  if (digitalRead(STRAP_PIN) == HIGH) {
    digitalWrite(LED_PIN, LOW);
    sendByteOn(DATA_PIN, CLOCK_PIN, ACK_PIN, (uint8_t)'a');
    digitalWrite(LED_PIN, HIGH);
    delay(TEST_PAUSE_MS);
    return;
  }
  while (Serial.available() > 0) {
    uint8_t c = (uint8_t)Serial.read();
    digitalWrite(LED_PIN, LOW);
    if (!aldonesService(c)) {
      sendByteOn(DATA_PIN, CLOCK_PIN, ACK_PIN, c);
      Serial.write(c);                  // receipt: she took it
    }
    digitalWrite(LED_PIN, b64Count >= 0 ? LOW : HIGH);
  }
}
