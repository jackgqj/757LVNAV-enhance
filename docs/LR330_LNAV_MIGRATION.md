# LR330 → FF757 full LNAV stack migration

User authorization (2026-12-23, after 1.2.101 restored CIFP-native RF parsing):
“现在可以把LR那套LNAV全部移植了”.  Reference is read-only:
`E:\LR330 NAV plus\cpp\src` (A330 NAV+ 1.0.14, 2026-12-22).  The goal is an
entire LR330 LNAV stack port, while keeping the already-validated FF757 vehicle
adaptation (slow-roll bank limits, FF757 CDU/menu/datarefs) and the navpaths /
CIFP-native coordinate resolution.

## Phase 0 — DONE in 1.2.102

Pure, dependency-light LR330 decision headers copied verbatim into
`src/lr330/` and built as **separate** host tests (not linked into win.xpl):

| module | purpose | tests |
| --- | --- | --- |
| `rf_advance.h` | cross-frame RF completion/FMS-sequence latch, synthetic-flyby-busy exclusion | `757lvnv_lr330_rf_advance_tests` |
| `route_book_merge.h` | full scan vs subset, HLC/UU905 loss guard, prepend/extend/tail-stall, repeated fixes, DIR replacement | `757lvnv_lr330_route_book_merge_tests` |
| `route_reanchor.h` | occurrence-preserving waypoint match (successor, course±5°, arc/radius tie-breaks) | `757lvnv_lr330_route_reanchor_tests` |
| `hold_logic.h` | DIR-aware HOLD handover active fix | collected for phase 2 |
| `flyby_bank.h` | LR330 ordinary fly-by bank/gate helpers (staged in 1.2.103) | `757lvnv_lr330_flyby_bank_tests` |
| `cifp_rf.h/.cpp` | LR330 pure CIFP RF row parser/exact geometry/lazy airport index (staged in 1.2.104; not yet wired) | `757lvnv_lr330_cifp_rf_tests` (also tests real local ZULS via trailing-slash root) |
| `shadow_route.h` | first read-only RouteSnapshot → alternating waypoint/leg rows adapter, active mapping, RF flags; drives pure merge/reanchor kernels | `757lvnv_lr330_shadow_route_tests` (2-leg RF snapshot + merge guard) |

The copied header namespace remains `a333` intentionally, to make auditing the
upstream logic/distinction easy until each adapter is wired.  1.2.102 adds no
LNAV production behavior over 1.2.101; ctest now has 13 suites, all pass.

## Remaining phases

1. **RouteTrack / Book adapter**: FF757 route snapshots still come from
   `CduRouteReader`/`RouteReader`, not LR330's `FplnBook`.  Build a typed adapter
   that maps FF757 CDU rows/legs to the generic row shape expected by
   route_book_merge/reanchor, wire the pure decisions, retain buildSnapshot and
   active-advance logging.  Add equivalence tests from the LR330 UU905/UU614/
   LS610 fixtures before switching live behavior.
2. **DIR / HOLD / OFFSET**: port `dir_geom.h`, `hold_logic.h`, `offset.h`,
   `offset_geom.h`; map LR330 `FplnPage`/`T-P` to FF757 CDU pages and ensure
   HOLD is handed to the native FMS as LR330 does.
3. **RF / flyby control**: port LR330 `rf_bank.h` and `flyby_bank.h` with the
   FF757-specific slow-roll bounds kept as parameters; port `rf_advance.h` latch
   into the active-leg filter using physical RF identity.
4. **lnav.cpp state machine**: bring up LR330's UpdateTrack/DIR/HOLD/FPLN flow
   behind the FF757 CDU input and XPLM output adapter; keep the FF757 VNAV
   separation.  Replace old route/guidance layers only after tests show no
   regression.
5. **Flight validation / rollout**: 13+ host suites, package, deploy, log review
   of RF sorting, route book rows, `rfp/rfx/prog` and menu status; keep 1.2.101
   backup as rollback.

## Guardrails

- **Do not port LR330 `fpln.h` / A330 CDU page-text parsing.**  The user
  explicitly rejected it on 2026-12-23: FF757's existing CDU/rteData/RouteSnapshot
  parser remains the input parser.  The LNAV migration starts at the
  `RouteSnapshot` adapter (`shadow_route.h`), never at raw page text.
- CIFP remains the only RF geometry source; native `earth_fix.dat` is the
  coordinate partner (CIFP `.dat` has no fix lat/lon).  GNS430 only remains as
  a fallback for ordinary CDU route idents/cycle display.
- Never deploy while X-Plane is running; hash build==installed and back up first.
- Do not delete legacy FF757 decisions until an equivalent LR330 port and
  regression tests pass; the current live RF stack is `+rftight` (1.2.99+) and
  all 1052 existing checks must stay green.
