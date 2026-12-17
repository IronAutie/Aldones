# Aldones

A deterministic dataflow co-processor built from XIAO
ESP32C6/C5 boards ("starstones"), designed by Andrew Fine,
2026-12-16. A consumer peripheral meant to be driven by an
AI: SCSI command discipline over a USB transport. The
Keeper is the front door (named for the Keeper of the
Arilinn Tower on Darkover; on the bench, Keller fills the
role). The Keeper is a C6 until succeeded by a C5 (ruled
2026-12-17); the corner starstone is where packets and
wired control enter the constellation. The frame and data
stones of the first machine are likewise C6s (ruled
2026-12-17): Arilinn is an all-C6 machine, and the C5
succession comes later.

Aldones is the general design. The first machine built to
it is named Arilinn (ruled 2026-12-17), for the Tower her
Keeper keeps.

## The packet

In storage, a packet is whole: **1152 bytes** = 96 bytes of
targeting (four 24-byte slice descriptions: X, Y, Z, stack)
plus the 1056-byte data packet (32-byte header, 1024 bytes
of data). Only on the air is it split: targeting first, so a
stone pays 24 bytes of dwell per transmitter to learn whether
the data is its business, then the data packet. Each piece
rides in a single IP fragment; the system is semi-synchronous
and synchronicity is the scarce currency.

Definitions live in `include/Aldones.h`; the command
vocabulary (the kiai field) is enumerated in `include/Kiai.h`.
Blank command is NOP: stet, let it stand.

Not yet ruled, and marked as placeholders wherever they
appear: the UTF-16 byte order on the wire, and the checksum
algorithm (FNV-1a 64 stands in for now).

## First transport test

Three pieces, one path: Python to Keller to corner starstone.

- `tools/aldones_send.py` builds a stored packet (wildcard
  targeting, counting-pattern data) and sends it to Keller
  as 1536 base64 symbols between 0xA5 markers.
  `python3 tools/aldones_send.py --self-test` checks the
  packet form with no hardware attached.
- `firmware/keller_aldones/` is Keller modified from the
  certified HardwarePipe supply sketch: wire mode to Sullivan
  unchanged, plus the Aldones post office. She decodes the
  packet, checks magic and checksum, forwards all 1152 bytes
  to the corner stone over the auxiliary handshake, and
  answers ACK or NAK on the serial line.
- `firmware/starstone_aldones_test/` is the corner stone: it
  takes the packet bit by bit, checks it, counts it, and
  stops on a marked line for the debugger.

Wiring for the test (the auxiliary link of record):

- Keller D2 (clock) to starstone D8
- Keller D3 (data) to starstone D10
- starstone D9 (ack) to Keller D4
- grounds joined; each board on its own USB

Run order: upload the starstone test, upload keller_aldones,
then `python3 tools/aldones_send.py --port <Keller's port>`.
ACK means the corner stone took every bit.

## Still open

- Pin assignment for strap A, strap B, clock, and the four
  count lines Keller drives at the corner.
- The return leg: corner stone to Keller to Python.
- UDP broadcast of targeting and data, the load pulse, and
  the full stone buffer set (neighbor pair, 512-entry target
  array, 8-element stack, accumulator, intermediate buffer).
- Checksum algorithm and wire byte order, Andrew's to rule.
