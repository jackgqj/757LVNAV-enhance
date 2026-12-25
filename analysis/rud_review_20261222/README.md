# FF757 RUD authority review — 2026-12-22

Evidence: `flight_1.2.93_1708.log`, a snapshot of `Output/757LVNAVPlus.log`
taken while the user was flying 1.2.93 (1,618 lines; 358 servo rows, 350 RF ARC;
209 `RUDDER coord:` rows).

## Finding

`rudder_coord_max` was already **0.25** in both the source default and the
aircraft cfg (`Output/preferences/757LVNAVPlus.cfg`).  It was not the active
limit.  With the old gains (`k_bank=0.006`, `k_beta=0.03`, `k_roll=0.012`) the
RUDDER output in the flight peaked at **|out| = 0.163** and never approached
0.25.  At the largest RF radial error (`rerr +0.32 NM`, left RF arc, lines
1199–1220, bank −25.6°), the RUD output was only **−0.154…−0.160**, beta about
−0.08°.  RUD arc assist was 0.0 throughout: `w=0`, because RF legs do not set
`flybyArcActive`.

So the limit number was fine; the coordination law could not use it.

## Change for 1.2.95 (+rudauth; intermediate 1.2.94 was not deployed)

The three coordination gains are multiplied by **1.6** in the defaults and in
the aircraft cfg, while `rudder_coord_max` stays **0.25** and slew stays
0.4/s:

| gain | old | new |
| --- | ---: | ---: |
| `rudder_coord_k_bank` | 0.0060 | 0.0096 |
| `rudder_coord_k_beta` | 0.0300 | 0.0480 |
| `rudder_coord_k_roll` | 0.0120 | 0.0192 |

On the 1.2.93 logged distribution, scaling those same inputs by 1.6 brings
25 rows to the 0.25 cap; the high-bank/high-error rows around line 1208–1214
now reach ~0.25 instead of ~0.16.  At 10° bank with zero slip/roll rate the
trim is 0.096, still well below the cap (not a constant full-scale rudder).
The beta feedback is scaled by the same factor, so its relative shape is
unchanged; slew 0.4/s, total cap 0.25, additive trim recovery, drift/fight/div
releases and ground/AP gating are unchanged.

`tests/rudder_tests.cpp::TestFullRudderAuthorityReachable` locks in the
default gains, the 0.25 cap, and a steep-turn input from line 1214 yielding
−0.25 after slew clamp.  Full ctest 10/10 and 1019 checks after the merged
`+rfseq` change (host only).

The source/active cfg is only changed when X-Plane is closed; the sim's exit
SaveConfig can otherwise overwrite it.  Binary deployment and final hash are
recorded in `HANDOFF.md` §8.0at.
