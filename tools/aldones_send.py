#!/usr/bin/env python3
"""aldones_send.py: Python to Keller, one Aldones stored packet.

Andrew's design, 2026-12-16. The stored packet is 1152 bytes:
96 bytes of targeting (four 24-byte slice descriptions: X, Y,
Z, stack; each wildcard, start, end as uint64), then the
1056-byte data packet (32-byte header, 1024 bytes of data).
On the serial leg it crosses whole, as 1536 base64 symbols
sandwiched between 0xA5 markers. Keller (the Keeper)
decodes it, checks it, loads the frame stone with it, and
answers ACK (0x06) when the frame stone's verdict pulses
say both halves took.

Header (data packet bytes):
  0..7    magic, UTF-16 "ALDN" (little-endian placeholder)
  8..15   command, blank = NOP (see Kiai.h)
  16..23  checksum, uint64 little-endian: FNV-1a 64 over the
          data packet with the checksum field zeroed.
          Placeholder algorithm, not yet ruled.
  24..31  reserve, zero

Usage:
  python3 aldones_send.py --port /dev/ttyACM0
  python3 aldones_send.py --port /dev/ttyACM0 --file tile.bin
  python3 aldones_send.py --self-test

With no --file, a test packet is built: wildcard targeting on
all four axes, counting-pattern data. --file sends a stored
packet of exactly 1152 bytes as it stands.

Opening the port resets Keller; the sender waits five seconds
for her boot, then sends and waits for the verdict. The
verdict covers the whole load: ACK means the frame stone
took both halves. A load refusal is two letters from the
Keeper: the half (T targeting, D data) and the frame stone's
verdict (F failure, N no report, X garbled pulse count).
The serial leg is paced at the certified 10 ms per 64 bytes
unless --pace says otherwise.
"""

import base64
import os
import struct
import sys
import termios
import time
import tty

TARGETING_LEN = 96
DATA_PACKET_LEN = 1056
STORED_LEN = TARGETING_LEN + DATA_PACKET_LEN   # 1152
WILDCARD = 0xFFFFFFFFFFFFFFFF
MARKER = 0xA5
ACK = 0x06
NAK = 0x15
# Diagnostic refusal letters from Keller (2026-12-16): each
# names the check that refused the packet.
REFUSALS = {
    ord('S'): "S: the closing byte was not the 0xA5 marker "
              "(stream length or alignment is off)",
    ord('B'): "B: base64 decode failed (a symbol outside the "
              "alphabet reached Keller)",
    ord('M'): "M: magic failed (decoded bytes are not an "
              "Aldones packet where Keller expected one)",
    ord('C'): "C: checksum failed (packet decoded cleanly but "
              "its contents do not match its checksum)",
    ord('G'): "G: intake gap (bytes stopped arriving for over "
              "five seconds mid-packet)",
}
BOOT_WAIT_S = 5
VERDICT_WAIT_S = 60   # the load's two verdict windows fit easily

# Load refusal verdict letters (2026-12-17): the Keeper sends
# the half's letter (T or D) and then one of these.
LOAD_VERDICTS = {
    ord('F'): "F: the frame stone answered failure (3 pulses)",
    ord('N'): "N: no report (the frame stone stayed silent)",
    ord('X'): "X: a garbled pulse count (neither 5 nor 3)",
}

FNV_OFFSET = 0xCBF29CE484222325
FNV_PRIME = 0x100000001B3
MASK64 = 0xFFFFFFFFFFFFFFFF


def fnv1a64(buf):
    h = FNV_OFFSET
    for b in buf:
        h ^= b
        h = (h * FNV_PRIME) & MASK64
    return h


def build_test_packet():
    stored = bytearray(STORED_LEN)
    # Targeting: (*, 0, 0) on X, Y, Z, stack.
    for axis in range(4):
        struct.pack_into("<QQQ", stored, axis * 24, WILDCARD, 0, 0)
    pkt = TARGETING_LEN
    stored[pkt:pkt + 8] = "ALDN".encode("utf-16-le")
    # Command blank = NOP. Reserve zero.
    for i in range(1024):
        stored[pkt + 32 + i] = i % 256
    cks = fnv1a64(stored[pkt:pkt + DATA_PACKET_LEN])
    struct.pack_into("<Q", stored, pkt + 16, cks)
    return bytes(stored), cks


def wrap(stored):
    assert len(stored) == STORED_LEN
    return bytes([MARKER]) + base64.b64encode(stored) + bytes([MARKER])


def self_test():
    stored, cks = build_test_packet()
    packet = wrap(stored)
    assert len(stored) == 1152, len(stored)
    assert len(packet) == 1538, len(packet)
    assert packet[0] == MARKER and packet[-1] == MARKER
    back = base64.b64decode(packet[1:-1])
    assert back == stored
    pkt = back[TARGETING_LEN:]
    assert pkt[0:8].decode("utf-16-le") == "ALDN"
    assert pkt[8:16] == b"\x00" * 8, "command not blank"
    check = bytearray(pkt)
    struct.pack_into("<Q", check, 16, 0)
    assert fnv1a64(check) == cks
    for axis, name in enumerate(("X", "Y", "Z", "stack")):
        w, s, e = struct.unpack_from("<QQQ", back, axis * 24)
        assert w == WILDCARD and s == 0 and e == 0, name
    print(f"stored packet: {len(stored)} bytes "
          f"(96 targeting + 1056 data packet)")
    print(f"wire form: {len(packet)} bytes "
          f"(A5 + {len(packet) - 2} base64 + A5)")
    print(f"checksum (FNV-1a placeholder): 0x{cks:016X}")
    print("verified: sizes, markers, base64 round-trip, "
          "magic, blank command, wildcard targeting, checksum")
    return 0


def send(port, stored, pace_ms=0):
    packet = wrap(stored)
    f = os.open(port, os.O_RDWR)
    try:
        tty.setraw(f)
        time.sleep(BOOT_WAIT_S)
        sent = 0
        while sent < len(packet):
            if pace_ms:
                sent += os.write(f, packet[sent:sent + 64])
                termios.tcdrain(f)
                time.sleep(pace_ms / 1000.0)
            else:
                sent += os.write(f, packet[sent:])
        termios.tcdrain(f)
        t_sent = time.time()
        print(f"sent {len(packet)} bytes; waiting for Keller's verdict")
        deadline = time.time() + VERDICT_WAIT_S
        while time.time() < deadline:
            # One byte at a time, short waits, so a stray wire
            # echo cannot be mistaken for the verdict for long.
            r, _, _ = __import__("select").select([f], [], [], 1.0)
            if not r:
                continue
            b = os.read(f, 1)
            if b and b[0] in REFUSALS:
                print(f"refused after {time.time() - t_sent:.2f} s: "
                      + REFUSALS[b[0]])
                return 1
            if b and b[0] in (ord('T'), ord('D')):
                # A load refusal: the half's letter, then the
                # frame stone's verdict letter.
                r, _, _ = __import__("select").select([f], [], [], 5.0)
                v = os.read(f, 1) if r else b""
                half = "targeting" if b[0] == ord('T') else "data"
                verdict = LOAD_VERDICTS.get(
                    v[0] if v else -1, "an unreadable verdict")
                print(f"refused after {time.time() - t_sent:.2f} s: "
                      f"the {half} half: {verdict}")
                return 1
            if b == bytes([ACK]):
                print("ACK: the Keeper checked the packet and "
                      "the frame stone took both halves")
                return 0
            if b == bytes([NAK]):
                print("NAK: Keller refused the packet "
                      "(sandwich, base64, magic, or checksum)")
                return 1
        print("no verdict within "
              f"{VERDICT_WAIT_S} s: is the Keeper on the port, "
              "and the frame stone powered and on the air?")
        return 1
    finally:
        os.close(f)


def main(argv):
    if "--self-test" in argv:
        return self_test()
    port = "/dev/ttyACM0"
    path = None
    pace_ms = 10   # the certified intake pace, 2026-12-16
    i = 1
    while i < len(argv):
        if argv[i] == "--port" and i + 1 < len(argv):
            port = argv[i + 1]
            i += 2
        elif argv[i] == "--file" and i + 1 < len(argv):
            path = argv[i + 1]
            i += 2
        elif argv[i] == "--pace" and i + 1 < len(argv):
            pace_ms = int(argv[i + 1])
            i += 2
        else:
            print(__doc__)
            return 2
    if path:
        with open(path, "rb") as fh:
            stored = fh.read()
        if len(stored) != STORED_LEN:
            print(f"{path} is {len(stored)} bytes; a stored "
                  f"packet is exactly {STORED_LEN}", file=sys.stderr)
            return 2
    else:
        stored, _ = build_test_packet()
    return send(port, stored, pace_ms)


if __name__ == "__main__":
    sys.exit(main(sys.argv))
