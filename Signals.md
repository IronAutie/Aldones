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

## The name

- The loader's name in Aldones is the Keeper, for the
  Keeper of the Arilinn Tower on Darkover: the one who
  holds the circle together, through whom its work is
  channeled. On the bench the role is filled by Keller;
  the design documents name the role, not the board.

## Tier 1: the Keeper to the frame stones

- The tile itself crosses by UDP: the Keeper uploads the
  packet to the frame stone over the air, per the packet
  design in Aldones.h, and the frame stone relays it
  onward by UDP to its datastones: multihop UDP, down the
  same cascade the wires select on, each hop's arrival
  confirmed by that hop's commo report. (An earlier form
  of this design ran 3 handshaking lines from the Keeper to
  the frame chain as the data path; that is obsolete, and
  it was the source of the one tally that would not
  close.)
- 5 address lines, wired and shared with the Keeper's entire
  chain of 8 frame stones. The high 3 bits name the frame
  (one of 8), the low 2 bits the channel inside it (one
  of 4). The Keeper drives the value; the selection itself
  happens inside the frame stone whose number matches.
- 1 output enable over the shared lines: while it is low,
  nothing is connected and the lines rest quiet.
- 1 bidirectional commo line, shared with the whole frame
  chain, open-drain as in tier 2: the Keeper raises it as the
  load strobe for the hop, and the selected frame stone
  pulses it back for success or failure, so the first hop
  has the same positive confirmation as the second and a
  failed upload is reported to the Keeper, never assumed.
- The Keeper's tally for loading: 5 + 1 + 1 = 7 of her 11
  edge lines.
- No three-line handshaking remains anywhere in the
  design (ruled 2026-12-17): data moves by multihop UDP
  end to end, and every wire in this document carries
  control only: selection, strobe, report, phase. The
  handshake stands as the certified bench record, in the
  test sketches here and in HardwarePipe; it is not a
  transport the design uses.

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
- Data stone tally: 4 in + 1 bidirectional = 5 signal
  lines for loading, + 3 run-phase lines = 8 in all.

## Run time

- Loading and running have different signaling. At run
  time the Keeper takes 3 lines and wires them in parallel to
  all data stones: the run phase, driven by the Keeper alone,
  machine-wide. The code on the lines is the three-line
  binary code of Phase.h.
- This settles the state question the load design left
  open. A data stone needs no A0: at load time the commo
  strobe is its signal, and at run time the phase arrives
  on the Keeper's 3 wired lines. The analog state ladder of
  States.h is retired; nobody drives it because nobody
  reads it.
- The Keeper's full tally: 7 load lines + 3 run-phase lines
  = 10 of her 11 edge lines.

## Frame stone tally

- Andrew's count, 2026-12-16: 5 lines up to the Keeper, 4
  lines down to the data stones, 1 bidirectional commo
  line: 10 lines, the tile arriving by UDP at no pin
  cost. (An 11th line, a state read on A0, left the tally
  when the run phase moved to the Keeper's 3 wired lines.)
- The bidirectional line is one line, not two: the same
  line the frame stone speaks to its data stones on is
  the line the Keeper raises from above. One bidirectional
  pin at the frame stone serves both hops, which is what
  bidirectional means. The tally closes at 11 with no
  folds.
