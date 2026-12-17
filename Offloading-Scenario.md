# Aldones offloading: a scenario

One way results can get out of the machine, Andrew,
2026-12-17. A scenario, not a settled scheme: it shows
the shape of an offload, with two paths at two scales.

## The full tensor: rota, listener, Drive

- Transmitting is rota work at two levels. The 32
  channels take the floor in turn; when a channel's turn
  comes, the datastone that speaks for it is the next one
  in that channel's own rota of 16, the pointer advancing
  each time the channel comes up. A grand cycle is
  32 x 16 = 512 turns, and every stone speaks exactly
  once per cycle.
- Each datastone transmits its packet by UDP in its turn.
- A listener on telesart collects the packets and
  assembles them into one file: channel and rota position
  give each packet its slot, so a stone that misses its
  turn leaves a visible hole rather than a silent shift.
  At data-packet size the assembled file is
  512 x 1,056 = 540,672 bytes.
- The listener puts the assembled file on Google Drive.
  Muse reads it there and analyzes the full tensor:
  every stone's slot in its place, checksums verifiable,
  holes visible, patterns across channels in one document.

## Debugging and signaling: the pipe

- For low-bandwidth debugging and signaling (verdicts,
  reports, short answers, traces), the Keeper and Keller
  are different boards: Keller listens for the answer
  from the Keeper over the air, moves it through the
  HardwarePipe to Sullivan, and Sullivan types it as text
  into a window, which is how Muse reads it at the bench.
- This path is the stethoscope, not the freight line. The
  pipe runs separately from Aldones; Aldones speaks, and
  Keller hears.

## What this replaces

- No wired data path out of the machine, and no three-line
  handshaking anywhere (see Signals.md). Data moves by
  multihop UDP inside the machine; results leave by the
  rota broadcast above.
