# Staged LR330 LNAV reference modules

**Scope correction (user, 2026-12-23):** LR330 `fpln.h` / A330 CDU page-text
parsing is deliberately **not** ported.  FF757's own CDU/rteData/RouteSnapshot
parsers remain authoritative.  Only the pure decision/geometry helpers and the
read-only FF757 `RouteSnapshot -> ShadowRoute` adapter are staged here.

These files are copied **verbatim** from `E:\LR330 NAV plus\cpp\src` (A330 NAV+
1.0.14 source state, 2026-12-22) as the first phase of the user-authorized
full LR330 LNAV migration.  The namespace is still `a333`; nothing in the
FF757 plugin currently includes these headers.  They are therefore inert
until the adapter phases below wire them into `CduRouteReader`/guidance.

Current stage (1.2.102 phase 0, plus flyby core staged for 1.2.103 and CIFP RF core for 1.2.104):

- `rf_advance.h` — cross-frame RF completion / FMS-sequencing decision.
- `route_book_merge.h` — full-book merge/subset/prepend/tail-stall guards.
- `route_reanchor.h` — same-physical-waypoint selection after FPLN refresh.
- `hold_logic.h` — HOLD handover active-fix selection.
- `flyby_bank.h` — LR330 ordinary flyby bank law (compiled against the FF757
  `guidance.h` by original `flyby_bank_test`; still not wired into the plugin).
- `cifp_rf.h` / `cifp_rf.cpp` — LR330 pure CIFP RF parser/exact geometry and
  lazy airport index.  Original `cifp_rf_test` passes both the inline ZULS
  fixture and real-file lazy-load/reset checks with `.../X-Plane 12/` as argv.
- `shadow_route.h` — first read-only adapter from FF757 `RouteSnapshot` into
  LR330-style alternating waypoint/leg rows, with active mapping and RF flags
  (staged in 1.2.106; no live control, no XPLM).

Verbatim LR330 tests are built as separate host executables:
`757lvnv_lr330_rf_advance_tests`, `757lvnv_lr330_route_book_merge_tests`,
`757lvnv_lr330_route_reanchor_tests`.  They validate the reference decisions but
do not yet change FF757 flight behavior.

Next phases (planned, see docs/LR330_LNAV_MIGRATION.md):
1. Add an FF757 RouteTrack/Book adapter over `CduRouteReader` and switch route
   merge/re-anchor/RF-advance to these cores with regression tests.
2. Port LR330 DIR/HOLD/OFFSET state and geometry, then flyby/RF bank helpers
   that can replace the FF757-adapted controls without losing slow-roll limits.
3. Port lnav.cpp's state machine + status/log output, preserving the FF757
   datarefs/menus and VNAV separation, then final flight validation.
