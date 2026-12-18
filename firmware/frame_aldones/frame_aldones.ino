// frame_aldones.ino
// A frame stone (XIAO ESP32C6), Aldones edition, 2026-12-17.
//
// Andrew's design. The frame stone is the middle tier of
// Arilinn: the Keeper loads it, and it will load its sixteen
// datastones. This first edition proves the Keeper-to-frame
// hop only; the counter lines down to the datastones are
// parked, and no datastone need be wired for the proof.
//
// The air (ruled 2026-12-17): the frame stone is the access
// point and the Keeper joins it, so the tower is its own
// network, and the network is unencrypted. SSID ARILINN, no
// password. As an access point her address is 192.168.4.1.
// The UDP port is a bench constant shared with the Keeper
// sketch, not a design ruling.
//
// Her pads, as wired 2026-12-17:
//   address in    D0, D2, D3, D4, D5  (bits 0..4, the same
//                 numbers the Keeper drives)
//   enable in     D6   (while low, nothing is connected
//                 and she does not answer)
//   commo         D7   (one bidirectional open-drain line,
//                 shared by both hops; it needs its pull-up
//                 to 3V3 on the chain)
//   counter out   D8, D9, D10  (down to the datastones;
//                 parked low in this edition)
//   breakpoint    D1   (the fourth counter line, borrowed
//                 for the bench: raise it with a jumper to
//                 3V3 and she stops at the strobe, prints
//                 the wires as they stand, and waits until
//                 the line drops; Andrew's debugger, built
//                 into the stone, 2026-12-17)
//
// The load, from her side (Signals.h, Status.h): the Keeper
// sets her address on the wires, holds the commo low, and
// sends a half of the packet by UDP, targeting (96 bytes)
// first, then data (1056 bytes). The Keeper raises the
// commo, and that rising edge is the strobe, the instant
// she latches; the half is sent again, because decisions
// latch on the repeat, so she waits a short grace for the
// repeat to land and judges the latest copy. Only the
// addressed stone answers: if the enable is low or the
// address on the wires is not hers, she stays silent, and
// silence is the no-report verdict. Her answer is pulses
// on the commo: 5 for success, 3 for failure.
//
// What she checks: a targeting half succeeds by arriving
// whole at its full size; the slice arithmetic is the
// compiler's, not hers. A data half succeeds when its
// magic and checksum check, the same checks the Keeper
// ran at intake. Checksum: FNV-1a 64 with the field zeroed,
// the placeholder, not yet ruled.
//
// Standing in for the compiled identity: MY_FRAME and
// MY_CHANNEL below name the one frame stone on the bench.
//
// Board selection is the C6's own entry, XIAO_ESP32C6.

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include "Aldones.h"
#include "Kiai.h"
#include "Signals.h"
#include "Status.h"

// The tower's own network: she keeps it, the Keeper joins
// it. Unencrypted by ruling.
static const char *WIFI_SSID = "ARILINN";
static const uint16_t ALDONES_UDP_PORT = 4210;

// Her compiled identity, until the compiler names it.
static const uint8_t MY_FRAME   = 0;
static const uint8_t MY_CHANNEL = 0;

// Frame stone pads, as wired 2026-12-17.
static const int ADDR_PIN[ALDONES_ADDRESS_BITS] = {D0, D2, D3, D4, D5};
static const int ENABLE_PIN = D6;       // in: high connects
static const int COMMO_PIN  = D7;       // open-drain, both ways
static const int COUNTER_PIN[3] = {D8, D9, D10};  // parked low
static const int BREAK_PIN = D1;        // in: raised = stop at the strobe
static const int LED_PIN = 15;          // GPIO15, active low

// Grace after the strobe for the repeat copy to land.
static const unsigned long STROBE_GRACE_MS = 100;
// Verdict pulse shape: low this long, released this long.
// The Keeper counts falling edges inside a 1000 ms window;
// five pulses at this shape take about 200 ms.
static const unsigned long PULSE_LOW_MS  = 20;
static const unsigned long PULSE_HIGH_MS = 20;

static WiFiUDP udp;
static uint8_t rxBuf[ALDONES_DATA_PACKET_SIZE];
static int  lastHalfSize = 0;           // 96 or 1056, 0 = none
static bool halfWaiting = false;        // a half arrived since the last strobe
static bool strobePending = false;
static unsigned long strobeMs = 0;
static int lastCommo = HIGH;

// Placeholder checksum: FNV-1a 64 over the data packet with
// the checksum field zeroed, little-endian field order.
static bool checksumOk(const uint8_t *pkt) {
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

static bool magicOk(const uint8_t *pkt) {
  // "ALDN" as UTF-16 little-endian, the placeholder order.
  static const uint8_t magic[8] = {'A',0,'L',0,'D',0,'N',0};
  for (int i = 0; i < 8; i++) if (pkt[i] != magic[i]) return false;
  return true;
}

// The address the wires are showing, bit for bit as the
// Keeper drives it.
static uint8_t wireAddress() {
  uint8_t a = 0;
  for (int i = 0; i < ALDONES_ADDRESS_BITS; i++) {
    if (digitalRead(ADDR_PIN[i]) == HIGH) a |= (uint8_t)(1 << i);
  }
  return a;
}

static bool addressedToMe() {
  if (digitalRead(ENABLE_PIN) != HIGH) return false;
  return wireAddress() == aldones_address(MY_FRAME, MY_CHANNEL);
}

// Answer on the commo: count pulses, pulled low and let go.
static void pulseVerdict(int pulses) {
  pinMode(COMMO_PIN, OUTPUT_OPEN_DRAIN);
  for (int i = 0; i < pulses; i++) {
    digitalWrite(COMMO_PIN, LOW);
    delay(PULSE_LOW_MS);
    digitalWrite(COMMO_PIN, HIGH);      // released: it rises
    delay(PULSE_HIGH_MS);
  }
  pinMode(COMMO_PIN, INPUT);
}

// The bench breakpoint. Inline, per Andrew's ruling: it
// compiles as it stands, defined before its use, with no
// prototype games. Called at the strobe, before judging:
// if D1 is raised, she prints the wires exactly as they
// stand and waits there until the line drops. While she
// waits, the Keeper's verdict window runs out and the
// Keeper answers no report; that is the price of the stop,
// not a fault.
static inline void breakpointAtStrobe() {
  if (digitalRead(BREAK_PIN) != HIGH) return;
  Serial.print("breakpoint: address bits (bit4..bit0) ");
  for (int i = ALDONES_ADDRESS_BITS - 1; i >= 0; i--) {
    Serial.print(digitalRead(ADDR_PIN[i]) == HIGH ? '1' : '0');
  }
  Serial.print(", wire address ");
  Serial.print(wireAddress());
  Serial.print(", enable ");
  Serial.print(digitalRead(ENABLE_PIN) == HIGH ? "high" : "low");
  Serial.print(", half ");
  Serial.println(lastHalfSize);
  Serial.println("stopped: drop D1 to let her judge");
  while (digitalRead(BREAK_PIN) == HIGH) {
    delay(10);
  }
  Serial.println("breakpoint released");
}

// Judge the half that just strobed and answer for it. Her
// serial diary (bench diagnostics, 2026-12-17) says what
// she saw: the wire address, the enable, and her verdict.
static void judgeAndAnswer() {
  breakpointAtStrobe();
  halfWaiting = false;
  Serial.print("strobe: half ");
  Serial.print(lastHalfSize);
  Serial.print(" wire address ");
  Serial.print(wireAddress());
  Serial.print(" enable ");
  Serial.println(digitalRead(ENABLE_PIN) == HIGH ? "high" : "low");
  if (!addressedToMe()) {
    Serial.println("not addressed to me: staying silent");
    return;                             // silence: no report
  }
  bool ok;
  if (lastHalfSize == ALDONES_TARGETING_SIZE) {
    ok = true;                          // arrived whole, at size
  } else if (lastHalfSize == ALDONES_DATA_PACKET_SIZE) {
    ok = magicOk(rxBuf) && checksumOk(rxBuf);
  } else {
    ok = false;
  }
  Serial.println(ok ? "verdict: 5 pulses" : "verdict: 3 pulses");
  pulseVerdict(ok ? ALDONES_SUCCESS_PULSES : ALDONES_FAILURE_PULSES);
  digitalWrite(LED_PIN, LOW);           // back to rest: lit, network up
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);
  for (int i = 0; i < ALDONES_ADDRESS_BITS; i++) {
    pinMode(ADDR_PIN[i], INPUT);
  }
  pinMode(ENABLE_PIN, INPUT);
  pinMode(COMMO_PIN, INPUT);
  for (int i = 0; i < 3; i++) {
    pinMode(COUNTER_PIN[i], OUTPUT);
    digitalWrite(COUNTER_PIN[i], LOW);  // parked until tier 2
  }
  pinMode(BREAK_PIN, INPUT_PULLDOWN);   // raised by a jumper to 3V3
  // Keep the tower's network. The lamp lights once it is up.
  Serial.begin(115200);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_SSID);
  udp.begin(ALDONES_UDP_PORT);
  Serial.print("ARILINN up at ");
  Serial.println(WiFi.softAPIP());
  digitalWrite(LED_PIN, LOW);
}

void loop() {
  // The strobe is the commo rising: the Keeper let go. Watch
  // for it first, before the packet work: the strobe can
  // outrun the half's arrival in her loop, so the edge is
  // recorded when it happens and the grace below covers a
  // half still landing. (First bench run, 2026-12-17: gating
  // the edge on a half already waiting lost the strobe and
  // the stone stayed silent.)
  int commo = digitalRead(COMMO_PIN);
  if (lastCommo == LOW && commo == HIGH && !strobePending) {
    strobePending = true;
    strobeMs = millis();
  }
  lastCommo = commo;
  // Collect halves as they land; keep the latest copy.
  int packetSize = udp.parsePacket();
  if (packetSize > 0) {
    int n = udp.read(rxBuf, ALDONES_DATA_PACKET_SIZE);
    if (n == ALDONES_TARGETING_SIZE || n == ALDONES_DATA_PACKET_SIZE) {
      lastHalfSize = n;
      halfWaiting = true;
      Serial.print("half arrived: ");
      Serial.println(n);
    }
  }
  // Judge once the repeat has had its grace to land. A
  // strobe with no half behind it is not hers to answer.
  if (strobePending && millis() - strobeMs >= STROBE_GRACE_MS) {
    strobePending = false;
    if (halfWaiting) judgeAndAnswer();
  }
}
