// keeper_aldones.ino
// The Keeper (Keller, XIAO ESP32C6), Aldones edition, 2026-12-17.
//
// Andrew's design. The Keeper is the front door of Arilinn:
// telesart loads her by USB serial, and she loads the frame
// stones. This edition replaces the retired wired corner
// exchange of keller_aldones.ino; that sketch stays in the
// repo as the certified record of the wired leg.
//
// Intake (unchanged, certified 2026-12-16): a stored packet
// crosses from the host whole, as 1536 base64 symbols between
// 0xA5 markers (1152 bytes: 96 targeting, then the 1056-byte
// data packet; see Aldones.h). The Keeper decodes it, checks
// the magic and the checksum, and only then loads. Intake
// refusals keep their letters: S closing marker, B base64,
// M magic, C checksum, G intake gap.
//
// The load (Signals.h, Status.h, as wired 2026-12-17):
//   address lines   D0, D2, D3, D4, D5  (bits 0..4: channel
//                   in the low 2 bits, frame in the high 3)
//   output enable   D6   (low at rest: nothing is connected)
//   commo           D7   (one bidirectional open-drain line;
//                   it needs its pull-up to 3V3 on the chain)
//   run phase       D8, D9, D10  (parked at Idle in this
//                   edition; the phase is run-time, and no
//                   datastone is wired yet)
//   strap point     D1   (a point on the board; this edition
//                   does not read it)
//
// For each half of the packet, targeting first, then data:
// the Keeper sets the address, pulls the commo low, raises
// the enable, and sends the half by UDP. She then raises
// the commo (releases the line: the strobe, the instant the
// addressed frame stone latches) and sends the half again,
// because decisions latch on the repeat. Then she listens
// on the commo for the verdict, counted in pulses per
// Status.h: 5 success, 3 failure, silence no report, any
// other count garbled. A verdict that is not Success stops
// the load at that half; the machine's answer to a failed
// load is to reset everything, and the Keeper's part of
// that answer is to stop and say so.
//
// Host answers: ACK (0x06) when both halves took. An intake
// refusal is its single letter, as before. A load refusal
// is two letters: the half (T targeting, D data) and the
// verdict (F failure, N no report, X garbled).
//
// The air (ruled 2026-12-17): the frame stone is the access
// point and the Keeper joins it, so the tower is its own
// network, and the network is unencrypted. SSID ARILINN, no
// password. A frame stone's address as an access point is
// 192.168.4.1. The UDP port is a bench constant shared with
// the frame sketch, not a design ruling.
//
// Standing in for the compiler: TARGET_FRAME and
// TARGET_CHANNEL below. All packet circuits are known in
// advance, so the compiled design names the address of each
// load; until the compiler exists, the constants name the
// one frame stone on the bench.
//
// Checksum: FNV-1a 64 over the data packet with its
// checksum field zeroed. Placeholder, as before; the
// algorithm is not yet ruled.
//
// Board selection is the C6's own entry, XIAO_ESP32C6.

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include "Aldones.h"
#include "Kiai.h"
#include "Signals.h"
#include "Phase.h"
#include "Status.h"

// The tower's own network: the frame stone keeps it, the
// Keeper joins it. Unencrypted by ruling.
static const char *WIFI_SSID = "ARILINN";
static const IPAddress FRAME_IP(192, 168, 4, 1);
static const uint16_t ALDONES_UDP_PORT = 4210;

// The address this load is for, until the compiler names it.
static const uint8_t TARGET_FRAME   = 0;
static const uint8_t TARGET_CHANNEL = 0;

// Keeper lines, as wired 2026-12-17.
static const int ADDR_PIN[ALDONES_ADDRESS_BITS] = {D0, D2, D3, D4, D5};
static const int ENABLE_PIN = D6;       // out: high connects
static const int COMMO_PIN  = D7;       // open-drain, both ways
static const int PHASE_PIN[ALDONES_RUN_PHASE_LINES] = {D8, D9, D10};
static const int LED_PIN = 15;          // GPIO15, active low

static const uint8_t OOB_MARKER = 0xA5;
static const uint8_t PKT_ACK = 0x06;
// Intake refusal letters, as in the certified edition.
static const uint8_t NAK_SANDWICH = 'S';
static const uint8_t NAK_BASE64   = 'B';
static const uint8_t NAK_MAGIC    = 'M';
static const uint8_t NAK_CKSUM    = 'C';
static const uint8_t NAK_GAP      = 'G';
// Load refusal verdict letters (after the half's letter).
static const uint8_t LOAD_FAILURE  = 'F';
static const uint8_t LOAD_NOREPORT = 'N';
static const uint8_t LOAD_GARBLED  = 'X';

static const unsigned long INTAKE_GAP_MS = 5000;
// The verdict window: how long the Keeper listens on the
// commo for pulses before calling it silence. A bench
// constant, wide enough for a frame stone that is still
// checking its checksum when the strobe rises.
static const unsigned long REPORT_WINDOW_MS = 1000;
// Settle time between the address landing and the strobe.
static const unsigned long ADDRESS_SETTLE_MS = 2;

static WiFiUDP udp;
static char    b64Buf[ALDONES_STORED_BASE64_SYMBOLS];
static uint8_t storedBuf[ALDONES_STORED_PACKET_SIZE];
static int     b64Count = -1;           // -1: no intake open
static unsigned long intakeLastMs = 0;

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

// The commo line, open-drain: pulling low is speaking,
// releasing is raising (the pull-up on the chain does the
// lifting), and listening is an input.
static void commoPullLow() {
  pinMode(COMMO_PIN, OUTPUT_OPEN_DRAIN);
  digitalWrite(COMMO_PIN, LOW);
}
static void commoRaise() {
  pinMode(COMMO_PIN, OUTPUT_OPEN_DRAIN);
  digitalWrite(COMMO_PIN, HIGH);        // released: it rises
}
static void commoListen() {
  pinMode(COMMO_PIN, INPUT);
}

// Count verdict pulses in the report window. A pulse is the
// frame stone pulling the line low and letting go. Returns
// the Status.h reading of the count.
static AldonesStatus awaitVerdict() {
  unsigned long start = millis();
  int pulses = 0;
  int last = digitalRead(COMMO_PIN);
  while (millis() - start < REPORT_WINDOW_MS) {
    int now = digitalRead(COMMO_PIN);
    if (last == HIGH && now == LOW) pulses++;
    last = now;
  }
  if (pulses == ALDONES_SUCCESS_PULSES) return AldonesStatus::Success;
  if (pulses == ALDONES_FAILURE_PULSES) return AldonesStatus::Failure;
  if (pulses == 0)                      return AldonesStatus::NoReport;
  return AldonesStatus::Garbled;
}

static void sendUdp(const uint8_t *buf, int len) {
  udp.beginPacket(FRAME_IP, ALDONES_UDP_PORT);
  udp.write(buf, len);
  udp.endPacket();
}

// One half of the load: address, packet, strobe, repeat,
// verdict. The lines rest quiet again whatever happens.
static AldonesStatus loadHalf(const uint8_t *buf, int len) {
  uint8_t address = aldones_address(TARGET_FRAME, TARGET_CHANNEL);
  for (int i = 0; i < ALDONES_ADDRESS_BITS; i++) {
    digitalWrite(ADDR_PIN[i], ((address >> i) & 1) ? HIGH : LOW);
  }
  commoPullLow();
  delay(ADDRESS_SETTLE_MS);
  digitalWrite(ENABLE_PIN, HIGH);
  sendUdp(buf, len);
  commoRaise();                         // the strobe: latch
  sendUdp(buf, len);                    // decisions latch on the repeat
  commoListen();
  AldonesStatus verdict = awaitVerdict();
  digitalWrite(ENABLE_PIN, LOW);
  return verdict;
}

static void reportLoadRefusal(char half, AldonesStatus verdict) {
  Serial.write((uint8_t)half);
  if (verdict == AldonesStatus::Failure)  Serial.write(LOAD_FAILURE);
  if (verdict == AldonesStatus::NoReport) Serial.write(LOAD_NOREPORT);
  if (verdict == AldonesStatus::Garbled)  Serial.write(LOAD_GARBLED);
}

// The whole load: targeting first, then data. A half that
// does not take stops the load; nothing further is sent.
static void loadFrame() {
  AldonesStatus t = loadHalf(storedBuf, ALDONES_TARGETING_SIZE);
  if (t != AldonesStatus::Success) { reportLoadRefusal('T', t); return; }
  AldonesStatus d = loadHalf(storedBuf + ALDONES_TARGETING_SIZE,
                             ALDONES_DATA_PACKET_SIZE);
  if (d != AldonesStatus::Success) { reportLoadRefusal('D', d); return; }
  Serial.write(PKT_ACK);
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
  loadFrame();
  return true;
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);
  for (int i = 0; i < ALDONES_ADDRESS_BITS; i++) {
    pinMode(ADDR_PIN[i], OUTPUT);
    digitalWrite(ADDR_PIN[i], LOW);
  }
  pinMode(ENABLE_PIN, OUTPUT);
  digitalWrite(ENABLE_PIN, LOW);        // at rest, nothing is connected
  commoListen();
  // The phase lines rest at Idle until a run calls for them.
  uint8_t idle = (uint8_t)AldonesPhase::Idle;
  for (int i = 0; i < ALDONES_RUN_PHASE_LINES; i++) {
    pinMode(PHASE_PIN[i], OUTPUT);
    digitalWrite(PHASE_PIN[i], ((idle >> i) & 1) ? HIGH : LOW);
  }
  Serial.begin(115200);
  // Join the tower's network. The lamp blinks while she
  // looks for the frame stone and rests dark once she is on.
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID);
  while (WiFi.status() != WL_CONNECTED) {
    digitalWrite(LED_PIN, LOW);
    delay(250);
    digitalWrite(LED_PIN, HIGH);
    delay(250);
  }
  digitalWrite(LED_PIN, HIGH);
  udp.begin(ALDONES_UDP_PORT);
}

void loop() {
  if (b64Count >= 0 && millis() - intakeLastMs > INTAKE_GAP_MS) {
    b64Count = -1;                      // sender died mid-packet
    Serial.write(NAK_GAP);
    digitalWrite(LED_PIN, HIGH);
  }
  while (Serial.available() > 0) {
    uint8_t c = (uint8_t)Serial.read();
    digitalWrite(LED_PIN, LOW);
    aldonesService(c);
    digitalWrite(LED_PIN, b64Count >= 0 ? LOW : HIGH);
  }
}
