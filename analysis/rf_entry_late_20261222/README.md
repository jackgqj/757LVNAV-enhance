# FF757 late ROUTE → RF ARC switch — 2026-12-22

Evidence snapshot: `flight_1.2.93_ls983_late_switch.log` (339,809 bytes,
`Output/757LVNAVPlus.log` at 17:13:25, FF757 1.2.93).

The last leg pair is `IDBON → LS983` (straight, true 70.4°) followed by
`LS983 → LS985` (RF R=12.00 NM, right turn, 75.0°).  The ND screenshot
showed the aircraft near LS983 with `TRK 070`, still visually inside/along
the planned arc.

Log evidence:

- `CDU scan done` line 2005 rebuilt the route with
  `active=1 activeLeg=1 nextLeg=2 nextId=LS985`; leg[2] is the RF arc
  (`R=12.00 turn=+1 sweep=75.0 entry=LS983`).
- `CDU active from page 1 held (fix ahead): 1 (LS983) stays, page 1 showed 2 (LS985)`
  at line 2048.  The FMS had already sequenced the page to the RF leg, but
  `ActiveFixReached` held the old entry fix.
- `ROUTE` at line 2050: `trk 70.3`, `dist 0.2 NM` before LS983, `bank +0.4`.
  At line 2054 (0.6 NM after) and 2057 (1.3 NM after) still `src=ROUTE`,
  `bank +0.2 → +1.0`, `bankCmd +0.6 → +1.6`.
- `CDU active from page 1: 1 (LS983) -> 2 (LS985)` at line 2060.
- First RF servo line 2061: `src=RF ARC arc=7.50 tot=75.0 rerr=+0.13`,
  `bank=+1.2 bankCmd=+2.0`, then line 2105 `bankCmd +25.0` at arc 8.2°.
  The aircraft was already 7.5° around the circle before RF guidance existed.
  `rerr` grew from +0.13 to +0.41 NM by arc 14.6° (line 2119), while the
  bank slowly rolled in (1.2 → 21.7°).

## Root cause

`ActiveFixReached` (FF757 `src/sequencing.h`) was written for ordinary
fly-by corners: it holds the old fix until the aircraft is past its inbound
perpendicular by `kSequenceReachedNm = 1.5 NM` (or rolls out on the chord).
At an RF entry the next leg is tangent to the inbound; the aircraft must
start RF guidance **at** the entry fix, and it never becomes "rolled out
on the outbound chord".  The special-case in LR330's `UpdateTrack` advances
the track at the fix (`remain < 0.12 NM`) and its RF entry rule forbids a
chord fly-by.  FF757's fixed 1.5 NM overflight hold therefore delayed the
switch to the new arc by ~1.5 NM (~25 s at 230 kt).

## Fix in 1.2.95 (`+rfseq`)

`ActiveFixReached` now returns true when the **next** leg is a usable RF arc
(radius ≥ 0.3 NM, sweep > 5°, entry is the current fix).  This happens
before the overflown/chord gates.  The caller sources only propose the next
fix after the FMS page/anchor has sequenced, and guidance's existing
`rfLeadIn` keeps flying the inbound tangent line before the circle, then
`rfEngaged` begins RF capture at its existing gate (`swept >= -1°`, within
1.5 NM of the radius).  The entry fix is therefore no longer held for the
1.5 NM overflight.  Ordinary fly-by corners (next leg not RF) retain the
original hold; an RF arc two legs ahead does not release the current corner.

Tests added to `tests/sequencing_tests.cpp` use the real LS983 geometry:
0.25 NM before LS983 with next leg RF must release; clearing the RF flag
must hold an ordinary corner; an RF arc two legs ahead must not release the
current corner.  Result: sequencing 58 → 62 checks, full ctest 10/10,
1019 checks 0 failures.  Host-only; next flight should show the first RF
frame near `arc≈0` (not 7.5°), `bank≈0`, `rerr≈0`, then bank rolling in
earlier and `rerr` peak well below the 0.41 NM seen here.
