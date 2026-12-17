# Signals

The signaling situation for the Aldones machine, as designed
with Andrew on 2026-12-16. Companion to Aldones.h (packet
layout), States.h (the state line), Counter.h (the sweep),
and Status.h (report verdicts).

## Principles

- Every tier is the same shape: shared lines out, internal
  decode at the receivers, one engaged talker at a time.
- Decoding lives in firmware. A sender puts a value on
  shared lines; each receiver compares it against its own
  programmed number and engages only on a match. No tier
  expands a value into one-hot physical select lines, so
  no hardware decoder (3-to-8 or otherwise) exists anywhere.
- Both ends of every conversation are MPUs, not fixed
  function ICs, so a line carries a conversation, not a
  single function: encoded fast pulse strings are the
  vocabulary, and the vocabulary is free to grow.
- Values are latched only at the appointed instant, after
  the lines settle. A report that is not exactly success
  resets everything rather than retrying the piece.

## Tier 1: Keller to the frame stones

- The tile itself crosses by UDP: Keller uploads the
  packet to the frame stone over the air, per the packet
  design in Aldones.h. (An earlier form of this design
  ran 3 handshaking lines from Keller to the frame chain
  as the data path; that is obsolete, and it was the
  source of the one tally that would not close.)
- 5 address lines, wired and shared with Keller's entire
  chain of 8 frame stones. The high 3 bits name the frame
  (one of 8), the low 2 bits the channel inside it (one
  of 4). Keller drives the value; the selection itself
  happens inside the frame stone whose number matches.
- 1 output enable over the shared lines: while it is low,
  nothing is connected and the lines rest quiet.
- 1 bidirectional commo line, shared with the whole frame
  chain, open-drain as in tier 2: Keller raises it as the
  load strobe for the hop, and the selected frame stone
  pulses it back for success or failure, so the first hop
  has the same positive confirmation as the second and a
  failed upload is reported to Keller, never assumed.
- Keller's tally: 5 + 1 + 1 = 7 of her 11 edge lines. Her
  handshaking lines remain hers for the Sullivan
  debugging charter, not for frame loading.

## Tier 2: frame stone to its datastones

- 4 address lines, shared between the frame stone's whole
  chain of 16 datastones (a channel). The same 4 lines are
  the counter sweep: the count that names whose turn it is
  to load also names whose slot it is to report at check.
  Order is the Gray table in Counter.h.
- 1 bidirectional commo line, shared by the chain,
  open-drain with a pull-up: neither end ever drives high,
  contention is impossible, and a pin's direction is
  runtime state inside a single sketch. The frame stone
  pulses the load strobe on it after the address settles;
  the addressed datastone loads on the rising edge and
  answers on the same line in pulse counts: 5 pulses for
  success, 3 for failure, silence for no-show. Richer
  pulse-string messages are available whenever the two
  firmwares agree on them.
- Datastone tally: 4 in + 1 bidirectional + the state line
  below = 6 signal lines.

## State

- The machine state rides one analog line per channel,
  read by every stone on A0: the eight rungs of States.h
  (idle, target transmit, target check, data transmit,
  data check, calculate, reset, reserved).
- Open: who drives a channel's state line. The resistive
  adder that would drive it is not in any current tally;
  the noted alternative is state announced over RF, one of
  the three machine-wide commons (power, ground, RF).

## Frame stone tally

- Andrew's count, 2026-12-16: 5 lines up to Keller, 4
  lines down to the data stones, 1 bidirectional commo
  line: 10 lines, 11 with the state line read, exactly
  the XIAO's edge count, the tile arriving by UDP at no
  pin cost.
- Keller's bidirectional line (above) lands on the frame
  stone as one more line, which makes 12 with state.
  Two folds restore 11, unruled as yet: state announced
  over RF instead of read on A0, or the two commo lines
  are one party line through the frame stone (the load
  protocol is strictly sequential, so the two hops never
  need a commo line at the same moment).
