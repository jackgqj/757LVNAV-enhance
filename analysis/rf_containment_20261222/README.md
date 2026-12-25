# FF757 RF containment failure LS610 → LS614 — 2026-12-22

Evidence: `flight_1.2.95_ls610_ls614.log` (237,841 bytes, 1,664 lines,
`Output/757LVNAVPlus.log` after the 17:23–17:49 local flight, build 1.2.95).
Host exploration model: `rf_pre_roll_sim.py` (planar FF757 roll/AP lag model
used to choose the 0.18 NM look-ahead and 8 s pre-roll; not flight proof).

Route legs (CIFP dump line 712–721):

- leg4: LS608 → LS610, R=5.70 NM, LEFT 18.4°
- leg5: LS610 → LS614, R=6.00 NM, LEFT 90.3°  (the reported arc)
- leg6: LS614 → LS819, R=14.10 NM, RIGHT 24.4°

## What the log shows

1. **Entry into LS608→LS610 started on the wrong bank.** The first RF frame
   of leg4 (line 1181) is already `arc=0.0/18.4`, `rerr=-0.16`, `bank=+10.1°`
   while the planned bank is `-14.3°` (left). The preceding RF arc turned
   right; there was no RF pre-roll to reverse/unwind the bank before entry.
   The arc then ran inside (`rerr -0.22…-0.16`) and the controller had only
   shallow left bank (line 1202 `bank=-3.8°, bankCmd=-4.6°`).
2. **The active leg left the previous RF arc too early at line 1203.**
   Line 1202 is still `RF ARC active=4 leg=4 arc=13.2/18.4`. Line 1203 is
   `LNAV authority source=ROUTE wpt=LS614 leg=5`, without any
   `CDU active from page` / `CDU active sync` / `stall escape` log. The
   unlogged path is `CduRouteReader::advanceActiveIfNeeded()`'s geometric
   fallback (`airnavUsable==false`): it projected onto the straight chord
   from LS610 to LS614, which is invalid for an RF leg, and advanced before
   the exit radial. It skipped the last 5.2° of leg4.
3. **Leg5 LS610→LS614 then entered with the wrong bank and lagged for the
   entire first half.** First RF frame line 1265: `arc=0.0/90.3`,
   `rerr=-0.14`, `track=98.5`, `base=89.8`, `bank=-1.4°`, `bankCmd=+5.8°`
   (held prior leg target), planned nominal bank `-15.7°`. Bank did not reach
   `-25°` until about arc 18°. `bankCmd` was already at the **-25° bank limit**
   from about arc 9° onwards. `rerr` grew to **+0.48 NM** at line 1322
   (`arc≈37°, bank=-25.6°, bankCmd=-25.0°`) and stayed >0.2 NM for tens of
   degrees. The screenshot (`TRK 040`) is inside this excursion.
4. **The next opposite-turn arc also started wrong.** Line 1473
   (LS614→LS819, right turn) has `rerr=+0.19`, `bank=-3.3°` (still left),
   `bankCmd=+13.5°` at arc 0.1° — again no RF pre-roll for the reversal.

So the reported deviation was not caused by a too-large allowed radial error.
The bank command was already saturated at its 25° limit while the error was
growing; the aircraft simply never had the correct bank at the entry because
(a) the previous RF arc was abandoned early by the geometric fallback and
(b) no RF entry pre-roll existed for the FF757's slow roll / alternating arcs.

The existing RNP monitor default (auto: 2.0 NM enroute / 1.0 terminal / 0.3
approach) and the RF capture gate (`|rerr|<=1.5 NM` before, 3.0 NM once
tracking) are far wider than **RNP 0.05**, but they are capture/alert gates,
not the target accuracy. At 0.05 NM the old hard-coded `atan2(rerr, 1.0 NM)`
rotates the target only 2.9°; the controller was deliberately insensitive at
the RNP scale. They cannot be tightened as capture gates without dropping the
arc; instead the radial steering gain and roll-in timing must be fixed.

## Changes for 1.2.96 (+rftight)

- `ActiveFixReached` RF-entry release now applies **only when the current leg
  is not itself an RF arc**.  An active RF arc is held until its exit radial
  by the existing RF branch, even when the next leg is also RF.
- `CduRouteReader::advanceActiveIfNeeded()` geometric fallback now calls
  `ClampAdvancePastRfArcs` before its chord projection; chord geometry cannot
  advance off an unflown RF arc.
- RF target radial look-ahead: **1.0 NM → 0.18 NM** (new cfg key
  `lnav_rf_radial_lookahead_nm=0.18`).  At 0.05 NM error the target now rotates
  about 15.5° instead of 2.9°, using the existing bounded bank/radial loops
  rather than loosening the error budget.
- RF entry pre-roll: **8 s of arc** (new cfg key `lnav_rf_roll_lead_sec=8`).
  During `rfLeadIn` guidance publishes the signed RF arc bank and a linear 0→1
  weight; `ComputeBankTarget()` uses the FF757 flyby lead law
  (`FdTurnLeadBankDeg` + `FdTurnLeadLimitDeg`, actual bank held when same sign,
  same-sign intercept up to 6°) before RF capture.  RF capture itself is
  unchanged (`swept >= -1°`), and the generic flyby arc branch stays off.
- Log: `LNAV servo` appends `rfp=%.2f` (pre-roll weight; 0 outside).
- No RUD changes in this version (the 1.2.95 cfg gains stay: RUD `out=+0.250`
  is visible in this flight at lines 1080/1083/1086/1089/1092).

## Verification

- `ctest` 10/10; **1042 checks, 0 failures** expected after adding:
  - `rf_entry`: 9 → **25 checks** (8s pre-roll fields, config defaults, disable
    switch, tight radial capture tolerance adjustment);
  - `rf_bank`: 62 → **67 checks** including a 2-D host model of the R6/375kt
    LS610→LS614 entry: with pre-roll + 0.18 look-ahead, max path error
    **0.040 NM**, pre-entry x-track 0.007 NM, bank at entry −13.6°;
    without pre-roll max **0.059 NM** (control);
  - `sequencing`: 62 → **64 checks** (active RF held despite next RF; geometric
    RF gate).
- Host model only; the 0.05 NM assertion is a regression guard for this
  geometry, not an RNP certification or a flight proof.  Next flight must
  confirm `RF ARC` never leaves before `arc >= tot-1.3` unless exit bridge
  (`rfx=1`) or a real leg change; `rfp` should ramp up before `arc=0` on a
  level entry, and `rerr` on LS610→LS614 should stay near the 0.05 scale.
