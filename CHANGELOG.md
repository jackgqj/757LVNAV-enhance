# Changelog

## 1.3.0 — 2026-12-25 (RF radial look-ahead default 0.8 NM, clean version string)

RF radial look-ahead `lnav_rf_radial_lookahead_nm` now defaults to 0.8 NM in code (clamp 0.05–2.0): a 0.05/0.07/0.15 NM radial error rotates the target about 3.6°/5.0°/10.6° and the ±30° clamp is not reached until 0.46 NM, so the correction stays proportional to the error. Version string is the clean `1.3.0` (no `-EXPERIMENT` tag chain). RF bank law, ±10° track trim, 8/8/6 radial loop, 8° reverse-bank cap and bank limits unchanged; `src/rf_bank.h` inside-correction floor stays band-limited (35% nominal ≤0.15 NM, fading to nothing at 0.35 NM, 8° reverse beyond). Host entry model (R6/375 kt, 8 s pre-roll) now uses the same 0.8 NM look-ahead as the plugin: 0.058 NM with pre-roll, 0.083 NM without; with-pre-roll assertion relaxed to ≤0.06 NM, no-pre-roll >0.05 NM kept.

ctest 17/17, 1030 host checks 0 failures; win.xpl 3,910,427 B SHA256 `5FE0D265E6D4C78E02980F97571BAF0D3FB483FD77850A38F2D1CC6A7C9EA269`; not deployed; packages 1.3.0. Not flight-tested.

## 1.2.111-EXPERIMENT+…+cifpcoord+lr330stage — 2026-12-23 (RF advance corrected per-frame feedback)

Replaced 1.2.110's inaccurate mapping (caller request treated as FMS sequence, busy hardcoded false, no useful latch). New adapter uses RouteSnapshot geometry for distToFix/nearFix/closest/arcFinished/signed remain, CDI distance>+1NM or course>15deg for fmsSequenced, guidance flybyArcActive/turnProgress/source for arcBusy/syntheticArcBusy. Plugin samples after computeLnav every frame via RouteReader::observeRfAdvance, updating DecideRfAdvance cross-frame ready latch even with no sequence request; refresh's LrClamp consumes the latched decision. Reset clears latch. FF757 parsing unchanged, no LR330 fpln.

ctest17/17; win.xpl 3,898,616 B SHA256 `891B8ACEB7C73833236559A29E7984ECACAE1A90940871F137B86C45AB9CEF3D`; deployed; old1.2.110 kept. Packages1.2.111. Not flight-tested.

## 1.2.110-EXPERIMENT+…+cifpcoord+lr330stage — 2026-12-23 (RF advance live)

Added `src/lr330/rf_advance_adapter.h`: maps FF757 RouteLeg/current position to LR330 DecideRfAdvance inputs and keeps a cross-frame ready latch per active leg. `cdu_reader.cpp` now routes its four RF clamp call sites through `LrClampAdvance` (geometry clamp first, then DecideRfAdvance for the active RF leg; no advance => hold current index). FF757 CDU parsing unchanged.

ctest17/17; win.xpl 3,895,652 B SHA256 `7AEA4E21D298F6244960293254493089F8DF6ABE228AB2C37B6EB40289B0D6B8`; deployed; old1.2.109 saved. Packages1.2.110. Not flight-tested.

## 1.2.109-EXPERIMENT+…+cifpcoord+lr330stage — 2026-12-23 (LR330 merge/reanchor take over live CDU scans)

Added `src/lr330/cdu_book_adapter.h` and tests: maps FF757 CduLeg destination
list to LR330 alternating waypoint/leg rows with full CduLeg payload roundtrip,
active context/candidates.  `CduRouteReader::finishScan()` now (complete scans
with same-route cached book) first runs `PlanRouteBookMerge` +
`ApplyRouteBookMerge` and `SelectReanchorWaypoint`; logs `LR330 book
takeover: action=...`.  Old FF757 newFirstIdx/prepend heuristics only fallback
if adapter produces no waypoint.  RF advance still uses existing radial guard /
ClampAdvancePastRfArcs; DecideRfAdvance live takeover remains next step.  All
CDU text parsing remains FF757's.

ctest17/17. win.xpl 3,897,506 B SHA256
`AFF87FC102F72BBD41F9B90F35D6922D5D312DCDFBC5AF3BDDEBAEC7DA4CCE6D`.
Deployed; old1.2.108 `win.xpl.bak-1.2.108`; packages1.2.109/checksum.

## 1.2.108-EXPERIMENT+…+cifpcoord+lr330stage — 2026-12-23 (do not port LR330 FPLN parser)

User correction: the LR330 `fpln.h` / A330 CDU page-text parser is not wanted;
FF757's existing CDU/rteData/RouteSnapshot parsing must stay authoritative.
Removed `src/lr330/fpln.h`, `tests/lr330_fpln_smoke_test.cpp` and the
`757lvnv_lr330_fpln_smoke_tests` CMake target; added explicit guardrail in
`src/lr330/README.md` and docs/LR330_LNAV_MIGRATION.md.  Retain pure LR330
decision/geometry cores, read-only FF757 RouteSnapshot shadow adapter and the
1.2.107 live `lr330 shadow:` diagnostic log.

ctest **16/16**.  win.xpl 3,872,804 B, SHA256
`AED9356EEC8A1105AB6DD64EDE375D38FFC4FFF0E01B49DBF2470884AC28ACE4`.
Deployed; old 1.2.107 kept as `win.xpl.bak-1.2.107` and
`backup/pre_no_lr330_fpln_1.2.108/`.  Packages 1.2.108; checksums
`backup/757LVNAVPlus-1.2.108.sha256`.  Migration goal remains active.

## 1.2.107-EXPERIMENT+…+cifpcoord+lr330stage — 2026-12-23 (shadow route diagnostics live)

Phase 2 read-only integration: `plugin.cpp::LogRouteSnapshot()` now calls
`a333::BuildShadowRoute(r)` and appends to each route dump:
`lr330 shadow: usable=… rows=… activeWptRow=… activeLegRow=… activeLegRf=… nextLegRf=…`.
No guidance, sequencing or autopilot output consumes the shadow view yet; it
exists solely for next-flight comparison with the live FF757 active index.

ctest 17/17.  win.xpl 3,872,804 B, SHA256
`E7C87738CD20DD24CB2CBAE497F82CFE21948A57A4BDE4772C27999EA3F3D8C2`.
Deployed; old 1.2.106 kept as `win.xpl.bak-1.2.106` and
`backup/pre_lr330_shadowlive_1.2.107/`.  Packages 1.2.107; checksums
`backup/757LVNAVPlus-1.2.107.sha256`.  Migration goal active.

## 1.2.106-EXPERIMENT+…+cifpcoord+lr330stage — 2026-12-23 (RF shadow route adapter)

Phase 2 start: added `src/lr330/shadow_route.h`, a read-only adapter that
converts an FF757 RouteSnapshot into LR330-style alternating waypoint/leg
rows with active waypoint/leg mapping and RF flag/radius, without XPLM or
control changes.  `757lvnv_lr330_shadow_route_tests` verifies a two-leg
RF snapshot and that the rows drive `PlanRouteBookMerge` (active subset keeps
the old book).

ctest **17/17**, win.xpl 3,867,006 B, SHA256
`95CAEB0D9C4CAF664C0D9DB766610D6D13857D1FB6290A402EB0C45EF3EE803F`.
Deployed; old 1.2.105 kept as `win.xpl.bak-1.2.105` and
`backup/pre_lr330_shadow_1.2.106/`.  Packages 1.2.106; checksums
`backup/757LVNAVPlus-1.2.106.sha256`.  Goal still active.

## 1.2.105-EXPERIMENT+…+cifpcoord+lr330stage — 2026-12-23 (LR330 FPLN parser staged)

Added LR330 `fpln.h` verbatim under src/lr330 and a small host test derived
from LR330's climb/descent page fixtures (T/C/T/D pseudo-fix filtering,
SelectActiveByLegCourse active/next).  CTest `757lvnv_lr330_fpln_smoke_tests`
passes.  Still reference/staging only; win.xpl behavior unchanged.

ctest **16/16**.  win.xpl 3,867,006 B, SHA256
`EBA0CC8D4CD03A3CF7013BC452515FC0AAD8BB6D99B718A1EB89D895C4144940`.
Deployed; old 1.2.104 kept as `win.xpl.bak-1.2.104` and
`backup/pre_lr330_fpln_1.2.105/`.  Packages 1.2.105; checksums
`backup/757LVNAVPlus-1.2.105.sha256`.  Goal active.

## 1.2.104-EXPERIMENT+…+cifpcoord+lr330stage — 2026-12-23 (LR330 CIFP RF core staged)

Staged LR330 `cifp_rf.h` and `cifp_rf.cpp` verbatim under `src/lr330/` and
the original `cifp_rf_test.cpp` as tests/lr330_cifp_rf_test.cpp, built by
CTest `757lvnv_lr330_cifp_rf`.  It passes the inline ZULS DEP28R fixture
(4 arcs exact radii/turns/centres/sweeps) and the real local ZULS file lazy
load/reset checks when given `E:/SteamLibrary/steamapps/common/X-Plane 12/`.
This is reference/staging only; win.xpl behavior is unchanged.

ctest **15/15**, original suites all green.  `win.xpl` 3,867,006 B, SHA256
`FB5291E1B81AA94856C5063A7F16433166B3CE3FC0558305D0FF3FBED9D7DCBF`.
Deployed after X-Plane exited; old 1.2.103 kept as `win.xpl.bak-1.2.103` and
`backup/pre_lr330_cifprf_1.2.104/`.  Packages 1.2.104; checksums
`backup/757LVNAVPlus-1.2.104.sha256`.  Migration goal remains active.

## 1.2.103-EXPERIMENT+…+cifpcoord+lr330stage — 2026-12-23 (LR330 flyby core staged)

Continues migration phase 0: added LR330 `flyby_bank.h` verbatim under
`src/lr330/` and its original `flyby_bank_test.cpp` as
`tests/lr330_flyby_bank_test.cpp`.  It compiles against FF757 `guidance.h` and
its original test passes as CTest `757lvnv_lr330_flyby_bank`.  Still not
wired into `win.xpl`; flight behavior is unchanged from 1.2.101/1.2.102.

ctest **14/14**, original suites all green.  `win.xpl` 3,867,006 B, SHA256
`2E7B621B9A007B2901EC89C1CDF2D157245A97603B7E80F4D69520C11FFD4D45`.
Deployed after X-Plane exited; old 1.2.102 as `win.xpl.bak-1.2.102` and
`backup/pre_lr330_flyby_1.2.103/`.  Packages 1.2.103 win/src; checksums
`backup/757LVNAVPlus-1.2.103.sha256`.  Full migration still active; see
`docs/LR330_LNAV_MIGRATION.md` and HANDOFF §8.0bb.

## 1.2.102-EXPERIMENT+…+cifpcoord+lr330stage — 2026-12-23 (LR330 LNAV migration phase 0)

User authorized: “现在可以把LR那套LNAV全部移植了”.  This phase adds the first
portable LR330 LNAV reference modules beside the current FF757 stack without
changing flight behavior:

- copied verbatim from read-only `E:\LR330 NAV plus\cpp\src` into `src/lr330/`:
  `rf_advance.h`, `route_book_merge.h`, `route_reanchor.h`, `hold_logic.h`;
- ported their original host tests as `tests/lr330_*_test.cpp`, built by three
  new CTest targets (`757lvnv_lr330_rf_advance`, `_route_book_merge`,
  `_route_reanchor`).  They are not linked into `win.xpl` yet.

ctest **13/13**, original **1052 checks** all green, three LR330 suites pass.
Version suffix `+lr330stage`; win.xpl 3,867,006 B, SHA256
`79A6E8D95EBE2883B9369F458F8530A2AF36898C07C02C4278639459CFCEC3B0`.
X-Plane exited; deployed and read back identical.  Old 1.2.101 kept as
`win.xpl.bak-1.2.101` and `backup/pre_lr330stage_1.2.102/`.  Packages
`757LVNAVPlus-win-1.2.102.zip` / `757LVNAVPlus-src-1.2.102.zip`; checksums
`backup/757LVNAVPlus-1.2.102.sha256`.

Remaining phases (FF757 route snapshot ↔ FplnBook adapter, live merge/reanchor/
RF advance integration, DIR/HOLD/OFFSET, bank port, lnav.cpp state machine)
are tracked in `docs/LR330_LNAV_MIGRATION.md` and HANDOFF §8.0bb.  This phase
is groundwork, NOT completion of the full port.  Deployed, not flight-tested.

## 1.2.101-EXPERIMENT+…+rftight+navpaths+cifpcoord — 2026-12-23 (fix unsorted native index; CIFP cycle display)

1.2.100 flight evidence: `CIFP procedure: CIFP procedure build failed`, RF legs
turned into bogus arcs (`leg5 R2.70 turn+1 sweep226.1 entry=LS606
centre=29.35743/90.77692` instead of the correct ~130°/29.33203/90.80675), and
the status window/ND showed `LNAV ACTIVE src=ROUTE` (native FMS arc).

Root cause: `ensureNativeIndex()` populated `nativeIndex_` without sorting it,
while `indexLookupNative()` used `std::lower_bound` (binary search requires
ident order).  Wrong coordinates for LS016/etc corrupted RF centers, entry
coordinates, sweep and CIFP procedure building.  Fix: sort nativeIndex_ by id
after loading; add a regression test where earth_fix file order is non-lexical
and `resolveNative(AAAT1)` must still resolve.  This was a lookup-index bug,
not a data-source or RF-law change.

Display: `LoadNavdataCycle()` now prefers native CIFP cycle:
`Custom Data/cycle_info.txt` → `Resources/default data/cycle_info.txt` →
FF757 STSFF → GNS430, labels `[CIFP native]` / `[CIFP default]`.  Status and
startup log show the native CIFP cycle actually paired with the RF data.

Tests: cifp 44→45; ctest 10/10; total **1052 checks, 0 failures**
(683/12/27/27/48/45/64/54/25/67).  `win.xpl` 3,867,006 B, SHA256
`E165A626D110E8F6F74EBE930431D2A37BA9B493E862B9A11719FB1BECF73348`;
version suffix ends `+rftight+navpaths+cifpcoord`.  X-Plane exited; deployed
and read back identical.  Replaced 1.2.100 kept as `win.xpl.bak-1.2.100` and
`backup/pre_cifp_sort_1.2.101/installed_1.2.100_win.xpl`.  Packages
`757LVNAVPlus-win-1.2.101.zip` / `757LVNAVPlus-src-1.2.101.zip`; checksums
`backup/757LVNAVPlus-1.2.101.sha256`.  Deployed, not flight-tested.
See HANDOFF §8.0ba.

## 1.2.100-EXPERIMENT+…+rftight+navpaths+cifpcoord — 2026-12-22 (CIFP/native coordinate resolution, deployed)

User: “坐标解析干脆也用CIFP吧”.  X-Plane CIFP `.dat` rows carry identifiers,
turn/radius/center, but no fix lat/lon (only runway rows have coordinates), so
the coordinate partner is the native X-Plane `earth_fix.dat` / `earth_aptmeta.dat`,
not direct CIFP-row parsing and not GNS430.

- `NavDatabase::resolveNative()` uses a separate index/cache containing ONLY
  `Custom Data/earth_fix.dat` (fallback default earth_fix).  `addEarthFixRows`
  now takes a destination vector.  `AnnotateRfArcs`, CIFP procedure resolution
  and CIFP intercept pseudo-fix resolution use resolveNative; normal CDU route
  ident lookup keeps its mixed index.
- `CifpDatabase::loadAirports` and
  `CifpProcedureDatabase::nearestAirport/airportLatLon` prefer native
  `Custom Data/earth_aptmeta.dat` (fallback default), then legacy GNS430
  Airports.txt only if no native file exists.
- RF geometry/source remains CIFP-only as in 1.2.99.  GNS430/navpaths support
  remains for cycle/route use but is no longer on the RF/CIFP coordinate path.
- Tests: cifp 42→44 (`resolveNative` must choose native earth_fix over a
  same-ident GNS430 waypoint and must not resolve a GNS-only waypoint),
  procedure 26→27 (native earth_aptmeta preferred).  ctest 10/10, total
  **1051 checks, 0 failures** (683/12/27/27/48/44/64/54/25/67).
- `win.xpl` 3,864,354 B, SHA256
  `BEE6CEFC3BDA07AE015AF7B7A2FC877C85FB1E8014C10406D88348BA047629BA`;
  version suffix `+rftight+navpaths+cifpcoord`.  X-Plane exited; deployed and
  read back identical.  Replaced 1.2.99 kept as `win.xpl.bak-1.2.99` and
  `backup/pre_cifpcoord_1.2.100/installed_1.2.99_win.xpl`.
  Packages `757LVNAVPlus-win-1.2.100.zip` / `757LVNAVPlus-src-1.2.100.zip`;
  checksums `backup/757LVNAVPlus-1.2.100.sha256`.  Deployed, not flight-tested.
  See HANDOFF §8.0az.

## 1.2.99-EXPERIMENT+…+rfseq+rftight+navpaths — 2026-12-22 (LR330-based RF re-fix, deployed)

After the user-requested 1.2.95 RF rollback in 1.2.98, the live flight again
showed the LS608→LS610 short RF arc entering with the previous right-turn bank
(+9.5°), then leaving RF via the exit bridge (`src=ROUTE rfx=1`) with only
−1…−3° bank while `rerr` grew from −0.19 to **+0.56 NM**; ANP reached 2.07 NM.
The screenshot `TRK102` is the subsequent right-bank recovery towards LXA
(xtk −1.2…−1.4 NM).  CIFP was confirmed as the RF geometry source:
`CIFP RF legs: leg1 LS608->LS610 R5.70 L 18`; the log startup showed v1.2.98 and
`navdata paths: STSFF=1 GNS430=0 custom_earth_fix=1 CIFP=1`.

User instruction: **RF数据全部用CIFP的**, then **使用LR330的项目逻辑重修复**.
1.2.99 restores the LR330-derived `+rftight` stack from
`backup/pre_rfrollback_1.2.98` (1.2.97 code): guidance.cpp/h, config.cpp/h,
cdu_reader.cpp, sequencing.h, plugin.cpp and the four RF test files.  It gives
the RF leg its independent bank loop derived from LR330, 0.18 NM RF radial
look-ahead, 8 s entry pre-roll using `FdTurnLead*`, active-RF sequencing guards,
and keeps the FF757 slow-roll bounded-trim / reverse-bank adaptation.  RF
geometry remains CIFP-only: all `rfArc=true` producers are CIFP annotation /
CIFP procedure builder; the legacy GNS430 `ffArcsForAirport` reader has no
production caller.  GNS430/earth_fix supply point coordinates only.
`+navpaths` is unchanged and retained.  Version ends `+rfseq+rftight+navpaths`.

Clean rebuild was mandatory (restored files have old mtimes): ctest 10/10,
**1048 checks, 0 failures** (guidance 683, bank 12, procedure 26,
procedure_route 27, cdu 48, cifp 42, sequencing 64, rudder 54, rf_entry 25,
rf_bank 67).  Host pre-roll model: R6/375 kt entry max 0.040 NM vs 0.059 without
pre-roll.  Host test only; chained/reversed RF flights still need validation.

`win.xpl` 3,701,830 B, SHA256
`33F5DD1D48543246047E4FBE1B7B6D9DC6B3172DF6AE8B05B293C9FFAA7B2147`.
X-Plane had exited, so 1.2.99 was deployed and the aircraft hash read back
identical; 1.2.98 is `win.xpl.bak-1.2.98`, pre-change source
`backup/pre_rf330_1.2.99`.  cfg RF keys restored: radial look-ahead 0.18,
roll lead 8 s.  Packages `757LVNAVPlus-win-1.2.99.zip` /
`757LVNAVPlus-src-1.2.99.zip`; checksums `backup/757LVNAVPlus-1.2.99.sha256`.
See HANDOFF §8.0ay.  **Deployed, not flight-tested.**

## 1.2.98-EXPERIMENT+…+rfseq+navpaths — 2026-12-22 (RF rollback, deployed, awaiting flight)

User request: **RF回退1.2.95**.  RF lateral code/test baseline is restored
exactly from `backup/pre_rftight_1.2.96` (1.2.95), removing all 1.2.96
`+rftight` changes: `ActiveFixReached` current-RF guard, geometric-fallback RF
clamp, 0.18 NM RF radial look-ahead, 8 s RF pre-roll/`rfp`, and the two config
keys `lnav_rf_radial_lookahead_nm` / `lnav_rf_roll_lead_sec`.  The 1.2.95
`+rfseq`, `+rfbank` and `+rudauth` remain.  Restored files: guidance.cpp/h,
config.cpp/h, cdu_reader.cpp, sequencing.h, plugin.cpp RF hunks, and
guidance/rf_entry/rf_bank/sequencing tests.  A clean rebuild was required
because copied backup files have older timestamps; the first incremental build
reused stale 1.2.96 objects and was discarded.

The 1.2.97 `+navpaths` changes are retained in full (GNS430
`Custom Data/GNS430/navdata/` fallback, FF757 STSFF preferred, custom
`earth_fix.dat` before default, CIFP/procedure Airports.txt fallback, cycle
`[GNS430]` and `navdata paths:` startup diagnostics).  Version suffix is
`1.2.98-…+rfseq+navpaths` with no `+rftight`.

**Tests:** ctest 10/10, **1025 checks, 0 failures**
(683 / 12 / 26 / 27 / 48 / 42 / 62 / 54 / 9 / 62 in ctest order).  This is
1.2.95's 1019 plus only the six navpaths checks; rf_entry 9, rf_bank 62,
sequencing 62, guidance 683 are back at 1.2.95 values.  Host tests only.

**Build/deployment:** `win.xpl` **3,698,025 B**, SHA256
`5D8512D559D238ACD4A04B3BCBACEC9D7A139C3B291344E06BDEAF0176C26D65`.
Build at 18:1x while X-Plane PID 60200 was still running; after it exited at
18:2x the binary was deployed and its SHA read back identical.  The aircraft
now has 1.2.98; replaced 1.2.96 is in `win.xpl.bak-1.2.96` and
`backup/pre_rfrollback_1.2.98/installed_1.2.96_win.xpl`.  The two obsolete cfg
keys were removed.  Backup of the superseded
1.2.97 work: `backup/pre_rfrollback_1.2.98/`; the 1.2.97 packages exist but
were never deployed and are superseded by 1.2.98.
Packages `757LVNAVPlus-win-1.2.98.zip` / `757LVNAVPlus-src-1.2.98.zip`;
checksums `backup/757LVNAVPlus-1.2.98.sha256`.  Details: HANDOFF §8.0ax.

## 1.2.97-EXPERIMENT+…+rftight+navpaths — 2026-12-22 (built, awaiting deployment/flight)

Custom NAIP data was not seen when its GNS430 package followed the standard
X-Plane layout confirmed by the user:
`Custom Data/GNS430/navdata/`.  The attached log is v1.2.90 and is not from
this machine; it showed `[Custom Data]` (not `[FF757 STSFF]`) for the cycle
and `CIFP procedure: no CIFP departure match`.

**Code findings (1.2.96):**

- `nav_database.cpp` read GNS430 `Waypoints/Navaids/Airports.txt` only under
  `Custom Data/STSFF/navdata/`; `Custom Data/GNS430/navdata/` was never tried.
- It read only `Resources/default data/earth_fix.dat`, not the documented
  custom `Custom Data/earth_fix.dat`; the resolve() probe could also return
  false when STSFF Waypoints.txt was absent even though other sources existed.
- Both CIFP airport loaders (`CifpDatabase::loadAirports` and
  `CifpProcedureDatabase::nearestAirport`/`airportLatLon`) also read
  `Airports.txt` only from STSFF.  Without that file, CIFP cannot geolocate the
  airport or match a departure even if the `Custom Data/CIFP/*.dat` file is
  present.
- `LoadNavdataCycle()` did not list a GNS430 path, so it displayed the native
  cycle and made GNS430 look unread.

**1.2.97 `+navpaths` changes:**

- New `src/nav_paths.h`: shared `Gns430NavdataRoots()` order
  `Custom Data/STSFF/navdata/` → `Custom Data/GNS430/navdata/` (FF757 first,
  one complete GNS430 triple per selected root, no cross-cycle mixing);
  `EarthFixCandidates()` = `Custom Data/earth_fix.dat` →
  `Resources/default data/earth_fix.dat`.
- `NavDatabase::ensureIndex()` uses those roots and earth-fix order; resolve
  probe recognises either GNS430 root or earth_fix as a real source.
- CIFP and procedure airport lookups fall back to GNS430 `Airports.txt`.
  Only path loading changed; RF geometry, bank and sequencing are untouched.
- Cycle candidates add `Custom Data/GNS430/navdata/cycle_info.txt` with label
  `[GNS430]`.  Startup logs `navdata paths: STSFF=%d GNS430=%d
  custom_earth_fix=%d CIFP=%d` so a future log shows which trees were seen.
- Version suffix `+navpaths`.

**Tests:** `cifp_tests` 37→**42** (GNS430 Waypoints/Navaids/Airports resolve;
only-custom earth_fix.dat resolves; CifpDatabase finds `ZGNS` from GNS430
Airports.txt); `procedure_tests` 25→**26** (CifpProcedureDatabase nearest
airport from GNS430 Airports.txt).  `ctest` 10/10, total **1048 checks,
0 failures** (683/12/26/27/48/42/64/54/25/67).

**Build/deploy:** `win.xpl` **3,701,830 B**, SHA256
`7D643E752932983CEE147C9EF0FAF2049069F612E87B546603415718BBD91F0D`.
Built and packaged while X-Plane was running, so **not deployed**; aircraft
still has 1.2.96 (`B65EA560…1D443`).  Before deploying, back it up as
`win.xpl.bak-1.2.96`; pre-change backup is `backup/pre_navpaths_1.2.97/`.
Packages `757LVNAVPlus-win-1.2.97.zip` and
`757LVNAVPlus-src-1.2.97.zip`; checksums
`backup/757LVNAVPlus-1.2.97.sha256`.  See HANDOFF §8.0aw.

## 1.2.96-EXPERIMENT+…+rudauth+rfseq+rftight — 2026-12-22 (deployed, awaiting flight)

RF containment after the user reported 「610和614之间的弧偏差严重」 and asked
whether the error limits were too loose for RNP 0.05.  Evidence snapshot:
`analysis/rf_containment_20261222/flight_1.2.95_ls610_ls614.log` (237,841 B,
1,664 lines, the 1.2.95 flight ending 17:49:43).

**What happened (not a too-small command cap):**

- First RF frame of the R6/left/90.3° arc LS610→LS614 (line 1265) was
  `arc=0.0/90.3, rerr=-0.14, bank=-1.4°, bankCmd=+5.8°` against a planned
  `-15.7°`.  `bankCmd` already hit the **-25° bank limit** around arc 9°; the
  slow FF757 roll did not reach -25° until arc ~18°.  `rerr` grew to
  **+0.48 NM** at line 1322 (arc≈37°) and stayed >0.2 NM for tens of degrees.
  The screenshot (`TRK 040`) is inside that excursion; the ±10°/±6° trim caps
  were not the binding limit — the 25° bank command was saturated.
- **Premature active-leg release:** line 1202 was `RF ARC active=4 leg=4
  arc=13.2/18.4`; line 1203 became `LNAV authority source=ROUTE wpt=LS614
  leg=5` with no CDU-page/airnav/stall log.  The only unlogged mutation path is
  `advanceActiveIfNeeded()`'s geometric fallback: with Airnav temporarily
  unusable it used the straight chord `cur→nxt` on the RF arc and advanced
  before the exit radial (skipping the last 5.2°).  In addition, the new
  1.2.95 `ActiveFixReached` RF-entry special case did not exclude a current
  leg that is itself RF, so a following RF arc could release the active one.
- **No RF entry pre-roll:** the preceding leg4 LS608→LS610 entered (line 1181)
  at `arc=0`, `bank=+10.1°` (right) against a planned `-14.3°` left bank; it
  tracked inside at `rerr -0.16…-0.22`.  The next opposite arc LS614→LS819
  entered at line 1473 with `bank=-3.3°` (still left) and `rerr=+0.19`.
  FF757's slow roll plus alternating RF arcs cannot start bank at the tangent
  and stay within RNP scale.
- **RNP 0.05 answer:** the auto RNP alert (2.0/1.0/0.3 NM) and RF capture gate
  (1.5 NM before / 3.0 NM tracking) are far wider than 0.05 NM, but they are
  capture/alert gates, not an allowed-error budget.  At 0.05 NM error the old
  fixed radial look-ahead of 1.0 NM rotated the target only 2.9°, so the loop
  was too insensitive at RNP scale.  Tightening the capture gate itself would
  drop the RF arc during roll-in rather than help.  `rnp_nm=0.05` can be set
  for 0.05 alert monitoring; control targets are fixed below.

**Changes (`+rftight`):**

- `sequencing.h::ActiveFixReached`: RF-entry release applies only when the
  current leg is **not** RF (`!isRf`).  An active RF arc is held until its exit
  radial by its existing `isRf && WaypointBehind` path, even if the next leg is
  also RF.
- `cdu_reader.cpp::advanceActiveIfNeeded()` geometric fallback: before its
  chord projection, call `ClampAdvancePastRfArcs(route_, activeIndex_,
  activeIndex_+1, lat, lon)` and break if it does not allow the advance.
- **Tighter RF radial steering:** new cfg `lnav_rf_radial_lookahead_nm`
  default **0.18 NM** (range 0.05–2.0).  In `computeLnav` RF branch:
  `corr = atan2(rerr, lnavRfRadialLookaheadNm)` instead of hard-coded 1.0 NM.
  At 0.05 NM error the target now rotates about 15.5° instead of 2.9°; all
  existing limits stay (±10° track trim, radial 8/8/6 with |turnBank|-0.5
  limit, 8° reverse-bank cap, 25° bank cap).
- **RF entry pre-roll:** new cfg `lnav_rf_roll_lead_sec` default **8.0 s of
  arc** (0 disables).  During `rfLeadIn`, guidance publishes
  `rfPreRollValid`, signed `rfPreRollBankDeg = dir*reqBank`, and linear
  `rfPreRollWeight = clamp((swept+leadDeg)/leadDeg,0,1)` where
  `leadDeg = clamp(omega*leadSec, 0, total/2)`.  `ComputeBankTarget()` runs
  the existing FF757 FD lead law (`FdTurnLeadBankDeg` with same-sign bank hold
  and ≤6° same-sign intercept, then `FdTurnLeadLimitDeg`) before RF capture;
  ordinary fly-by arcs do not enter this branch.  Radio/attitude/trim/gates
  unchanged.  Servo log adds `rfp=%.2f` (pre-roll weight, 0 elsewhere).
- Aircraft cfg updated after X-Plane exited: `lnav_rf_radial_lookahead_nm=0.18`,
  `lnav_rf_roll_lead_sec=8`; 1.2.95 RUD gains stay 0.0096/0.048/0.0192.
  During the 1.2.95 flight `RUDDER ... out=+0.250` appears at lines
  1080/1083/1086/1089/1092, confirming actual RUD now reaches the cap.

**Tests / build / deploy:**

- `rf_entry_test`: 9 → **25 checks** (pre-roll window/weight/disable/defaults/
  handoff; RF target tolerance adjusted from 2° to 8° for the intentional
  0.18 NM radial gain).  `rf_bank_test`: 62 → **67 checks**, new 2-D host model
  of the R6/375 kt/left 90.3° entry with real `FdTurnLead*` and
  `RfBankTargetDeg`: pre-roll max path error **0.040 NM**, pre-entry x-track
  **0.007 NM**, bank at entry **−13.6°**; no-pre-roll control max **0.059 NM**.
  `sequencing_test`: 62 → **64 checks** (active RF held despite next RF; RF
  clamp on the current leg).  Total **1042 checks, 0 failures**, `ctest`
  **10/10**.
- `build/dist/64/win.xpl` **3,681,254 B**, SHA256
  `B65EA5609B414FB6CFB7AEC2C1BB4D61C9D128E2BA3BCFCC55EACAD00171D443`;
  version string ends `+rudauth+rfseq+rftight`.  14 imports; exported XPLM
  entry points are XPluginStart/Stop/Enable/Disable/ReceiveMessage (5).
  After X-Plane exited, old 1.2.95 was backed up to
  `backup/pre_rftight_1.2.96/installed_1.2.95_win.xpl` and aircraft
  `win.xpl.bak-1.2.95`; source/cfg pre-change backups are in the same folder;
  installed binary matches the build hash.
- Packages `757LVNAVPlus-win-1.2.96.zip` / `757LVNAVPlus-src-1.2.96.zip`;
  checksums `backup/757LVNAVPlus-1.2.96.sha256`.  **Deployed, not flight-tested.**
  Host 0.05 NM assertion is a regression guard for this geometry, not an RNP
  certification or flight proof.  Details/next-flight checks: `HANDOFF.md` §8.0av.

## 1.2.95-EXPERIMENT+…+rfentry+rfbank+rudauth+rfseq — 2026-12-22 (deployed, awaiting flight)

Two live-flight-driven fixes, merged into one release:

1. `+rudauth`: make the existing **0.25** rudder-coordination cap reachable in
   steep turns (user: 「RUD限制调高到0.25(有时候会飞脱ND线)」; the chosen
   meaning after log review was to let the actual RUD output use 0.25, not to
   raise the already-0.25 cap).
2. `+rfseq`: fix **ROUTE → RF ARC switching ~1.5 NM too late** at an RF entry
   (user: 「ROUTE切换RF ARC的时机过晚（LR330的项目里有修复实例）」).  The RF
   entry stays at the entry fix and commits to the arc as soon as the FMS
   page/anchor names it, instead of holding the old fix for its 1.5 NM
   overflight guard.

### +rudauth — actual RUD authority reaches 0.25

**Evidence.** Snapshot `analysis/rud_review_20261222/flight_1.2.93_1708.log`
(taken during the 1.2.93 flight; 1,618 lines, 358 servo rows, 350 RF ARC,
209 `RUDDER coord:` rows).  Both `config.h` and the live
`Output/preferences/757LVNAVPlus.cfg` already had `rudder_coord_max=0.25`.
With the old gains (bank 0.006, beta 0.03, roll 0.012) the maximum actual
`out` was **0.163** across the 209 rows and never came near the cap.  On the
largest RF radial error (`rerr +0.32 NM`, left RF arc, lines ~1199–1220, bank
−25.6°, beta about −0.08°), raw coordination was only **−0.154…−0.160**;
`assist=0` throughout (RF legs do not set `flybyArcActive`, so arc assist
does not run there).  So the bottleneck was the calibration, not the cap
number.

- **Change**: scale all three coordination gains by 1.6 in `config.h` defaults
  and in the aircraft cfg: `rudder_coord_k_bank` **0.006 → 0.0096**,
  `rudder_coord_k_beta` **0.03 → 0.048**,
  `rudder_coord_k_roll` **0.012 → 0.0192**.  Ratios among the three terms,
  sign conventions, deadband, EMA and recovery are unchanged.
- **Unchanged safety / limits**: `rudder_coord_max` stays **0.25**, slew
  stays 0.4/s, additive trim-base recovery / drift / fight / beta-divergence
  releases and ground/AP/LNAV gates all unchanged.  No new cfg keys; this
  change does not touch RF law, VNAV, flyby or CDU/route code.
- **Result**: at 25–26° bank with small beta/roll rate the command now reaches
  the **±0.25** cap; at 10° bank it is about 0.096 (not full rudder everywhere).
  Scaling the 1.2.93 logged inputs by 1.6 moves 25 rows to the 0.25 cap,
  concentrated in the high-bank portions (including the peak RF deviation rows
  where output was ~0.16).
- **Tests**: `rudder_tests` 45 → **54 checks**; new checks pin the 1.6× defaults,
  the unchanged 0.25 cap, left/right symmetry, a logged steep-turn input
  yielding −0.25, and a 10° bank yielding 0.096.

### +rfseq — ROUTE → RF ARC switch at the entry, not 1.5 NM past it

**Evidence.** Snapshot
`analysis/rf_entry_late_20261222/flight_1.2.93_ls983_late_switch.log`
(339,809 B, 17:13:25).  Route `IDBON → LS983` straight INBOUND70.4°, then
`LS983 → LS985` RF R12/right/75°.  At line 2048 page 1 already showed
`2 (LS985)`, but `CDU active from page 1 held (fix ahead): 1 (LS983) stays`.
At line 2050 `dist=0.2` before LS983 (`src=ROUTE bank=+0.4`); at 2054/2057
the aircraft was already 0.6/1.3 NM past LS983, still ROUTE (`bankCmd` only
+0.6→+1.6).  Line 2060 finally advanced to `2 (LS985)`; the first RF frame
line 2061 was already **`arc=7.50/75.0, rerr=+0.13, bank=+1.2, bankCmd=+2.0`**.
Only at line 2105 (`arc=8.2`) did `bankCmd` jump to +25; by line 2119
(`arc=14.6`) `rerr=+0.41 NM` with bank still +21.7°.  At 230 kt, waiting
1.5 NM past the entry costs ~25 s and enters the arc 7.5° late.

**Root cause.** `ActiveFixReached` in `src/sequencing.h` is the ordinary
fly-by hold: it requires `d > kSequenceReachedNm=1.5 NM` past the inbound
perpendicular, or rollout onto the outbound chord.  An RF arc is tangent at
its entry fix and its exit is on a chord, so that gate never releases at the
point the arc must start.  LR330's `UpdateTrack` advances at its fix
(`remain < 0.12 NM`/closest) and its `rf_entry_test`/guidance rule forbids a
chord fly-by, so RF takes over from radial 0.

- **Change**: in `ActiveFixReached`, before the ordinary overflown/outbound
  tests, return true when the **next** leg `route.leg(idx+1)` is a usable RF
  arc (`rfArc && rfTurn!=0 && rfRadiusNm>0.3 && rfTotalSweptDeg>5`) that
  starts at the current fix (`firstWpt==idx` or `rfEntryWpt==idx`).  Callers
  only propose the next fix after the FMS page/anchor has sequenced; guidance
  then flies its existing `rfLeadIn` on the inbound tangent line before entry
  and captures via the existing `rfEngaged` gate (`swept >= -1°`, radial
  error ≤1.5 NM).  No RF bank-law change.
- **Guard rails retained**: ordinary fly-by corners still use the 1.5 NM
  overflight hold (next leg not RF); an RF arc two legs ahead does not release
  the current corner.  The `ClampAdvancePastRfArcs` rule still prevents
  skipping an unflown RF arc itself.
- **Tests**: new real-coordinate cases in `tests/sequencing_tests.cpp`:
  at 0.25 NM before LS983 with next leg RF `ActiveFixReached` must be true;
  clearing `rfArc` restores the pre-fix hold; the one-leg page advance into RF
  is allowed; RF two legs ahead does not release an ordinary corner.
  sequencing 58 → **62 checks**.  Revert proof: compiling the same test with
  `backup/pre_rudauth_1.2.94/src/sequencing.h` fails exactly **1** assertion
  (`next leg RF: release the entry fix before it is overflown`).

### Validation, build and deployment (combined 1.2.95)

- Full **1019 checks, 0 failures**: `683 / 12 / 25 / 27 / 48 / 37 / 62 / 54 / 9 / 62`;
  `ctest` **10/10**.
- `build/dist/64/win.xpl` **3,677,449 B**, SHA256
  `0131C506FEB90F0FCCADEC455B4D2F5446F7183F978193C103480E242E6459A3`; 14 imports,
  4/4 entry exports.  Version string ends `+rfentry+rfbank+rudauth+rfseq`.
- After the 1.2.93 flight exited, installed 1.2.93 (`38D8FEFB…62EC0`) was backed up
  to `backup/pre_rudauth_1.2.94/installed_1.2.93_win.xpl` and aircraft
  `win.xpl.bak-1.2.93`; final installed binary matches the build hash above.
  Intermediate 1.2.94 was never deployed or packaged.
- Active cfg updated and read back after X-Plane exit:
  `rudder_coord_k_bank=0.0096`, `_k_beta=0.048`, `_k_roll=0.0192`, with
  `rudder_coord_max=0.25`, `enable_rudder_coord=1` unchanged.  Pre-change cfg at
  `backup/pre_rudauth_1.2.94/757LVNAVPlus.cfg.before`.
- Packages: `757LVNAVPlus-win-1.2.95.zip`, `757LVNAVPlus-src-1.2.95.zip`;
  sizes and SHA256 in `backup/757LVNAVPlus-1.2.95.sha256`.  Host tests only,
  **not flight-verified**.

## 1.2.93-EXPERIMENT+…+tightleadbank+rfentry+rfbank — 2026-12-22 (deployed, awaiting flight)

RF, referencing LR330's RF stack: fix how a straight leg enters an RF arc, stop
the dedicated bank law from oscillating on FF757's slow roll response, and keep
the end-of-arc hand-over tied to the physical arc.  No VNAV/fly-by/HOLD changes
and no new configuration keys.

**Evidence before the change.** Archived 1.2.92 `+rffix` flight log:
`analysis/rf_review_20261222/rffix_flight_757LVNAVPlus.log` (614 `src=RF ARC`
frames in 20 blocks; 7 `src=ROUTE rfx=1` exit-bridge frames).  Before the last
R12/75° RF arc, `active=2 next=3` showed 28 ordinary fly-by servo frames
(line 2179–2267) with `tz=1 tot=37.7`; that is the RF exit chord's half-sweep
angle.  The turn opened 3.3 NM before the entry and captured at line 2268
`rerr=-0.44`, track 91.2 against the ~69.5° entry tangent.  On line 2417
`rerr=-0.01` the unbounded inside `kTrack*trackErr` gave `rtc=-17.4`,
`bankCmd=-9.0`; lines 2421/2426/2427 continued −12.4/−13.7/−13.6°, the bank
rolled from +16.7 through zero to −8.7° and track reversed 128.3→127.4 before
the log ended.  38 of that arc's 107 RF frames commanded bank opposite the
planned turn.  The exit bridge itself worked (small bounded commands).

- **RF entry (ported from LR330 `rf_entry_test`)**: `guidance.cpp` ROUTE branch
  now requires `!next->rfArc` when deriving `haveNext`, so an RF exit chord is
  never treated as an ordinary fly-by outbound leg.  The straight leg reaches
  the tangent entry; the RF branch takes over on the circle.  Ordinary fly-by
  anticipation is unchanged.
- **Dedicated FF757 RF bank law** (`src/rf_bank.h`, `ComputeBankTarget()`
  before the generic gates; direct-bank mode): RF feed-forward and radial
  capture are never disabled by the generic direction/trend checks (`rfu=1`
  on RF).  Track trim is bounded ±10° inside and outside.  Inside gain blends
  smoothly from `0.3*kTrack` at zero error to full `kTrack` by 0.15 NM inside
  error.  The rate-damped radial term runs inside and outside (existing cfg
  `lnav_bank_arc_radial_gain/damp/max_deg`, 8/8/6 in the aircraft config,
  radial rate ±2 NM/s) but is itself limited to `|turnBank|-0.5`, so it cannot
  reverse the turn alone.  Total command against the planned turn is capped
  at 8°.  The logged oscillating frame now gives −2.6° rather than −13.6°;
  no −25° reverse-bank command is produced.  RF frames no longer contaminate
  the generic arc's radial-rate/trend/filter memory.
- **Physical-arc exit bridge** (LR330 rule, ported): identity is
  `{exit fix, radius, successor}`; row/leg index is not used, so CDU rescans
  that renumber legs keep the bridge.  While guidance has left `RF ARC` but
  the tracked leg is still that same physical arc, hold a bounded ±10°
  course-only exit tangent (`rfx=1`); adjacent same-direction RF arcs follow
  the live tangent using normal track gain.  A real leg advance releases it.
  Entry/exit radial-rate memory is reset across arcs and on ClearRollOverride.
- **Diagnostics**: `LNAV servo` gains `rfu= rtc= rrc= rfx=` (RF gate active,
  RF track trim, RF radial trim, exit bridge).  Non-RF frames log rtc/rrc=0,
  rfx=0.  Existing `ff=` and all other fields remain.
- **Tests**: new `757lvnv_rf_entry` (9 checks; the ported regression failed 4
  checks on the unmodified 1.2.91 guidance).  New `757lvnv_rf_bank` (62 checks):
  healthy arc, logged frame, left/right reverse-bank cap, NaN guard, physical
  identity across rescans and separation by radius/successor, exit bridge and
  chained arcs, and FF757 slow-roll closed-loop host model (FD 3°/s, AP
  0.2°/s per degree of bar gap, 3°/s cap, 1 s delay) for R12/230kt normal
  entry, R6/300kt inside error, R4.7/160kt short left arc and the logged
  capture error.  Full result: **1006 checks, 0 failures** (935 existing +
  9 + 62), `ctest` **10/10**.
- **Build**: `build/dist/64/win.xpl` **3,677,449 B**, SHA256
  `38D8FEFB22FB438AF686A4B1D10C9D63DC1BF0A282DAA5230DED40E0B4462EC0`;
  14 imports (KERNEL32 + 12 UCRT api-set + XPLM_64.dll), 4/4 entry exports,
  load smoke with minimal PATH and temporary XPLM copy passed.
- **Deploy**: X-Plane was not running.  Installed 1.2.92 `+rffix`
  (`582CB518…F710`) backed up to
  `backup/pre_rf_757_1.2.93/installed_1.2.92_rffix_win.xpl` and the aircraft's
  `win.xpl.bak-1.2.92`; final installed/built hashes match the 38D8…EC0 above.
  **Deployed, not flight-verified.**  Pre-change source backup is
  `backup/pre_rf_757_1.2.93/`.
- **Packages**: `757LVNAVPlus-win-1.2.93.zip`, `757LVNAVPlus-src-1.2.93.zip`;
  checksums in `backup/757LVNAVPlus-1.2.93.sha256`.  The design, evidence and
  next-flight checks are in `HANDOFF.md` §8.0as.

## 1.2.92 rolled back to 1.2.91 — 2026-12-18

At the user's request the working tree and `build/dist` are back on 1.2.91:
`+rffix` removed (`src/rf_bank.h`, `tests/rf_bank_tests.cpp`, the RF branch in
`plugin.cpp::ComputeBankTarget()` and the `757lvnv_rf_bank` CMake target),
`version.h` back to `1.2.91-…+tightleadbank`.  Rebuilt 3,669,433 B, sha
`3524EC6C…9F0090` (same size as the 12-11 build; only the linker timestamp
differs from `A9BA445F…B816FF`); **935 checks / 0 failures**, `ctest` **8/8**.
The deployed aircraft is still 1.2.92 (`win.xpl.bak-1.2.91` is the rollback
copy).  The 1.2.92 entry below is kept as history.

## 1.2.92-EXPERIMENT+…+tightleadbank+rffix — 2026-12-17 (deployed)

LNAV/RF: port the RF control fix from the A330 project (its 0.4.9).  An RF arc
used the generic arc branch of `ComputeBankTarget()`: its direction / trend
gates could drop the feed-forward, and the generic fallback then pinned the
nominal bank and never let the command reverse, so an inside-circle radial
error had no closed loop at all.  A330 2026-12-13 LS803->LS602: `rerr` grew
-0.06 -> -0.73 NM while the wings sat on the nominal bank.  When the radial
sweep completed, guidance stopped reporting `RF ARC` while the active leg could
still be that arc, and the straight-leg law rebuilt a synthetic turn to the
exit fix (A330: +25 deg of opposite bank until the FMS sequenced).

- `+rffix`: new header `src/rf_bank.h` (pure functions, no XPLM) holding
  `RfBankTargetDeg()` and the end-of-arc bridge; `ComputeBankTarget()` gets a
  dedicated RF branch.  Inside the circle (`rerr < 0`) the command is
  `turnBank + lnav_bank_k_track * trackErr` (total limit
  `lnav_bank_max_deg`): the rotated target's capture may reverse the nominal
  bank, and the generic radial term is NOT added there (it fights that
  capture).  Outside the circle the bounded, rate-damped radial term is
  unchanged (`lnav_bank_arc_radial_gain/damp/max_deg`, rate clamp
  +/-2 NM/s) and the track trim stays `0.3 * kTrack` within +/-10 deg.  The
  tangent-direction and course-trend gates are kept as diagnostics only
  (`rfu=` in the servo log) and can no longer remove the inside-circle loop.
- RF exit bridge: while `source != "RF ARC"` and the active leg is still the
  SAME physical arc (exit fix + radius + next fix; a CDU rescan that renumbers
  legs does not release it), the bank law holds the arc's exit tangent with a
  bounded course-only command (<= +/-10 deg).  Chained same-direction arcs
  follow the live arc tangent with the normal track gain.  A real leg advance
  releases the bridge immediately.
- Entering / advancing to another arc resets the law's trend and radial-rate
  memory; RF frames no longer feed the fly-by branch's radial-rate memory.
- Servo log: `rfu=` (gate), `rtc=` (track trim), `rrc=` (radial trim),
  `rfx=` (exit bridge).
- Not ported (A330-only): CIFP exact RF geometry (this project has its own
  `cifp_parser`), DIR re-entry suppression, `InitTrack` mirror / entry-tangent
  guess, OFFSET.
- New host suite `757lvnv_rf_bank_tests` (`tests/rf_bank_tests.cpp`), **50
  checks**: logged inside-capture frames, outside / healthy arc, closed-loop
  radial convergence (final |rerr| < 0.02 NM, peak < 0.35 NM), exit-bridge
  identity and +/-10 deg cap, leg identity / chained arcs / tangents.
- Totals: `683 / 12 / 25 / 27 / 48 / 37 / 58 / 45 / 50` = **985 checks, 0
  failures**, `ctest` **9/9**.
- Revert proof (host model, same start: rerr -0.06 NM, bank -18 deg, track
  256.9, 159 kt, R 4.7 NM, 180 s): the previous law ends at rerr **-0.840 NM**
  (peak 1.362 NM); the ported law converges to **+0.000 NM** (peak 0.196 NM).
  Logged inside frames: `-4.50 / -4.50 / +7.23 / +7.69` deg before,
  `+17.34 / +16.50 / +20.16 / +21.20` deg after.  Host regression only, not an
  X-Plane flight result.
- Build: `build/dist/64/win.xpl` 3,676,937 B, sha
  `582CB518C94C92EF225EDADF6821BEED9D44EC3528737D920D32CDCCCE31F710`;
  deployed after X-Plane exited (installed == build, version string
  confirmed); previous 1.2.91 is `win.xpl.bak-1.2.91`
  (`A9BA445F…B816FF`).
- Release packages (built after deployment):
  `757LVNAVPlus-win-1.2.92.zip` (1,100,664 B, 16 entries, zip sha
  `47416A9A…C467B`; the packaged `win.xpl` was extracted and matched to the
  build sha) and `757LVNAVPlus-src-1.2.92.zip` (530,198 B, 65 entries, zip
  sha `0F85BB31…85B80`).  The packaged `RELEASE_NOTES.md` is still the 1.2.91
  one.

## 1.2.91-EXPERIMENT+…+alphafilter+tightleadbank — 2026-12-11 (deployed)

LNAV: cap the roll-in lead bank on tight, large-angle corners.  Live 1.2.90
NJ112 (90.2 deg, planned radius 1.5 NM, 185 kt): the lead window rolled to
22 deg before the arc, so the aircraft entered at track 267.7 against a
244.0 base - **23.7 deg already turned**.  The mid-arc kTrack then correctly
saw the track lead (-14 to -30 deg) and flattened the bank to 6.5 deg
(`km` 0.5 -> 1.12 through arc 32 deg); the bank never went negative, so a
no-reverse guard would not have fired.  The arc was early-turned and flat.

- `+tightleadbank`: when the planned radius is below
  `lnav_turn_fd_tight_radius_nm` (default 1.8) and the turn is at least 75
  deg, the lead window uses at most `lnav_turn_fd_tight_lead_bank_deg`
  (default 12).  The mid-arc law still uses the full planned bank, so the
  entry turn is ~12-13 deg instead of 24 and the bank returns to 22 through
  the arc.  Wide/high-speed 90 deg corners (radius >= 1.8) and shallow
  corners are unchanged; the RF branch never calls this helper.
- New keys: `lnav_turn_fd_tight_radius_nm` (0 disables),
  `lnav_turn_fd_tight_lead_bank_deg` (0 disables).
- guidance 677 -> **683**, **935 total**, 0 failures
  (683/48/37/25/27/12/58/45), `ctest` 8/8.  New checks: tight 90 deg ->
  12, left turn -> -12, wide/shallow/disabled/already-low -> unchanged.
  Fallback proof: disabling the cap fails exactly the 2 tight checks.
- Build: 3,669,433 B, sha
  `A9BA445F6C8CFF9135286E174FC3E620E20615A511868504444B0E0CF9B816FF`;
  deployed after X-Plane exited; previous 1.2.90 is
  `win.xpl.bak-1.2.90` (`692A4100…B03D794CF`).
- Release packages rebuilt for 1.2.91 (final, after the CONFIG/HANDOFF
  updates): `757LVNAVPlus-win-1.2.91.zip` (1,094,834 B, 16 entries, zip sha
  `050AC0E4…D165D9C2`) and `757LVNAVPlus-src-1.2.91.zip` (515,294 B,
  63 entries, zip sha `A037F9B1…34B25666`); the win binary was extracted
  and matched to the build sha.
- Repacked 12-12 because the 12-11 archives still carried the 1.2.69/1.2.79
  README: `757LVNAVPlus-win-1.2.91.zip` (1,096,391 B, 16 entries, zip sha
  `BA14D768…ADFB7B7`) and `757LVNAVPlus-src-1.2.91.zip` (516,954 B,
  63 entries, zip sha `A1B1C831…36C182`).  Packaged README sha
  `3B1CE3F8…01FFED` (both archives, = workspace file), packaged `win.xpl`
  unchanged at `A9BA445F…B816FF`.  The CHANGELOG/HANDOFF copies inside the
  archives are the pre-repack revision, as before.

## 1.2.90-EXPERIMENT+…+shorttitle+alphafilter — 2026-12-11 (deployed)

VNAV: smooth the measured-alpha feed-forward.  Live 1.2.86 log (172
`VNAV servo` rows) showed the AoA dataref stepping between ~6.5 and ~2.5 deg;
`theta = gamma + alpha` then stepped 3-4.7 deg (10 target steps >= 1.5 deg,
e.g. 5.29 -> 1.53 -> 6.12, 4.74 -> 1.02 -> 5.42).  The FD output was rate
limited to 1-1.4 deg per step, but the elevator followed the square wave as an
up/down oscillation.  The final authority handoff
`VNAV TAKEOVER -> ROUTE/MCP -> VNAV mode not detected` also stepped the output
by -4.39 deg; that handoff is **not** changed in this build (user: only the
alpha filter).

- 1.5 s low-pass on measured alpha, then a 0.5 deg/s slew on the effective
  alpha used by the feed-forward.  Samples below the frozen bias are treated
  as dropouts: the last filtered value is held and decays toward the bias;
  they never pull the nose down instantly.  The first valid sample initializes
  the filter (no transient), and the filter resets when VNAV is released.
- No new cfg key.  `VNAV TAKEOVER` logs `a=` as the filtered/effective alpha,
  so the slew is visible in flight: it should change by <= 0.5 deg/s.
- guidance 671 -> **677**, **929 total**, 0 failures
  (677/48/37/25/27/12/58/45), `ctest` 8/8.  New checks: first sample
  initializes at 5.5, a drop to 1.0 is held above 4.5, each step <= 0.5 deg,
  recovery also <= 0.5 deg.  Fallback proof: using raw alpha again fails
  exactly the 3 hold/slew checks.
- Build: `build/dist/64/win.xpl` 3,668,921 B, sha
  `692A4100…B03D794CF`.  **Deployed** after X-Plane exited; the previous
  1.2.86 binary is `win.xpl.bak-1.2.86` (`4E81B29D…05769B21`).  This build also
  contains the pending 1.2.87 `+navcycle`, 1.2.88 `+navpreload` and 1.2.89
  `+shorttitle`.
- Release packages: `757LVNAVPlus-win-1.2.90.zip` (1,093,301 B, 16 entries,
  zip sha `91B44995…ADD78DD0`, package `64/win.xpl` = `692A4100…B03D794CF`)
  and `757LVNAVPlus-src-1.2.90.zip` (511,667 B, 63 entries, zip sha
  `DEEACFA4…B3F2534`).  Verified: forward-slash paths, `64/win.xpl` is the
  first entry, package binary matches `build/dist`, source package contains
  `src/navdata_cycle.h`.

## 1.2.89-EXPERIMENT+…+navpreload+shorttitle — 2026-12-11 (dev build)

UI: the status-window heading is short again.  It used to print all of
`LVNV_VERSION`, i.e. `757 LNAV/VNAV Plus v1.2.86-EXPERIMENT+destakeover+…`,
which filled the whole first line.

- `ShortVersion()` keeps only the numeric prefix of `LVNV_VERSION` (up to the
  first `-`); the status window heading is now
  `757 LNAV/VNAV Plus  v1.2.89`.  The log (`starting`, About) and the plugin
  description keep the full experiment/feature string.
- No behavior or test changes: **923 checks, 0 failures**, `ctest` 8/8.
- Build: `build/dist/64/win.xpl` 3,668,409 B, sha
  `2DAA3AE9…F5A382B`.  **Not deployed** (X-Plane running); 1.2.87
  (`+navcycle`) and 1.2.88 (`+navpreload`) are also still pending and are
  included in this build.

## 1.2.88-EXPERIMENT+…+navcycle+navpreload — 2026-12-11 (dev build)

Performance: build the navigation indexes at plugin start, not on the first
route scan.  Live measurement of the lazy path (same files, same code):

| Operation | Before | After preload |
| --- | --- | --- |
| First route resolve (index + earth_fix) | **793 ms** | **0.19 ms** |
| Second resolve (cache) | 0.00 ms | 0.00 ms |
| earth_fix.dat scan for one new fix | **387 ms** | 0 ms (indexed) |

- `NavDatabase::preload()` builds one sorted index from `Waypoints.txt`
  (311k rows), `Navaids.txt` (12.6k), `Airports.txt` (56k) and
  `Resources/default data/earth_fix.dat` (241k).  Cap raised to 700k entries
  (~11 MB).  `scanEarthFix()` is gone; `resolve()` no longer reads a file.
- `CduRouteReader::preloadNavData()`, `CifpProcedureDatabase::preloadNavData()`
  and `RouteReader::preloadNavData()` delegate to both databases; the plugin
  calls it in `XPluginStart`.  The CDU and CIFP readers each own a
  `NavDatabase`, so each builds its own copy: ~666 ms and ~11 MB per instance
  (measured), total ~1.3 s / ~22 MB during loading; the flight loop does only
  binary searches.  A shared index between the two is a possible follow-up.
- cifp **34 -> 37**, **923 total**, 0 failures (671/48/37/25/27/12/58/45),
  `ctest` 8/8.  New test: a temporary root with one row in each source,
  preload, then resolve an earth_fix-only ident plus a waypoint and airport.
  Fallback proof: removing `addEarthFixRows()` fails exactly the earth_fix
  check.
- Build: `build/dist/64/win.xpl` 3,667,557 B, sha
  `66FA1B37…1DCEF1D93`.  **Not deployed** (X-Plane running); 1.2.87
  (`+navcycle`) is also still pending and is included in this build.
- Before this change the working tree was backed up as
  `757LVNAVPlus-src-1.2.87-preindex.zip` (499,580 B) plus
  `757LVNAVPlus-uncommitted-1.2.87-preindex.patch` (152,718 B).

## 1.2.87-EXPERIMENT+…+ktrackseg+navcycle — 2026-12-11 (dev build)

Feature: display the current navdata AIRAC cycle.

- New header-only parser `src/navdata_cycle.h` reads the Navigraph
  `cycle_info.txt` format (`AIRAC cycle : 2612` and
  `Valid (from/to): 26/NOV/2026 - 23/DEC/2026`), with CRLF handling and
  whitespace trimming.  A 4-digit cycle found on a later
  `Valid for AIRAC cycle …` line is also accepted.
- Lookup order at plugin start: `Custom Data/STSFF/navdata/cycle_info.txt`
  (the FF757 navdata the route reader actually uses), then
  `Custom Data/cycle_info.txt`, then `Resources/default data/cycle_info.txt`.
  The status window shows the source label (`FF757 STSFF` / `Custom Data` /
  `default`); if none is found it shows `NAVDATA : cycle info not found`.
- Status window: new `NAVDATA : AIRAC 2612  26/NOV/2026 - 23/DEC/2026
  [FF757 STSFF]` line below the title; window height 380 -> 400 px so the
  extra line does not overlap the menu hint.  The log gets the same line at
  start, e.g. `navdata: AIRAC 2612 (26/NOV/2026 - 23/DEC/2026) [FF757 STSFF]`.
- guidance 667 -> **671**, **920 total**, 0 failures
  (671/48/34/25/27/12/58/45), `ctest` 8/8.  New checks: cycle and validity
  parsed from a CRLF `cycle_info.txt`, missing info stays empty, cycle
  recovered from the `Valid for AIRAC cycle` line.  Fallback proof: forcing
  the parser to return an empty result fails exactly the 3 positive checks.
- Build: `build/dist/64/win.xpl` 3,658,903 B, sha
  `28ADEB5E…AFF7C42A`.  **Not deployed** (X-Plane running); the live 1.2.86
  stays until the next exit.

## 1.2.86-EXPERIMENT+…+vnavrwy+ktrackseg — 2026-12-10 (deployed)

LNAV: the mid-arc track-error gain is segmented so the roll-in lead's own
pre-turn no longer commands a reverse bank.  Live NJ112 2026-12-10 (90.2 deg
right corner, 185 kt): at arc 2 deg the aircraft was already 13-19 deg into the
turn (track 262.9 vs tangent 243.5); the full kTrack 2.5 demanded
`22 + 2.5*(-19.4) = -26 deg`, the FD 8 deg lead limiter held the bar 8 deg below
the wings, the bank rolled 20.4 -> -2.4 deg (the left "correction"), then the
tangent caught up and the aircraft rolled right again - the S-turn.

- `+ktrackseg`: the mid-arc gain is 0.5 for the first ~22 % of the arc, then
  smoothly blends to the configured main gain by ~44 % (smoothstep, computed
  from `turnArcDeg / turnArcTotalDeg`).  The bank law itself
  (`FdTurnArcBankDeg`) is unchanged; only its kTrack argument is scheduled.
  The lead/roll-out windows keep the configured gain.
- New key `lnav_turn_fd_k_track_entry` (default 0.5, clamp 0-4); live
  `lnav_turn_fd_k_track` set to **1.4** per the user's choice (was 2.5).
- Servo line adds `km=` (effective mid-arc gain; 0 outside the mid-arc).
- guidance 662 -> **667**, **916 total**, 0 failures
  (667/48/34/25/27/12/58/45), `ctest` 8/8.  New checks: entry 0.5 at arc 0,
  0.5 through 20 deg of 90, ~0.97 at 30 deg, 1.4 by 40 deg, main gain when the
  total is invalid.  Fallback proof: forcing the helper to return the main
  gain fails exactly the 3 entry/blend checks.
- Build: `build/dist/64/win.xpl` 3,660,066 B, sha
  `4E81B29D…05769B21`.  Deployed after X-Plane exited; the 1.2.85 binary is
  backed up as `win.xpl.bak-1.2.85` (`15E62E27…68A40B82`).  Live cfg:
  `lnav_turn_fd_k_track=1.4`, `lnav_turn_fd_k_track_entry=0.5`.

## 1.2.85-EXPERIMENT+…+shallowlead+vnavrwy — 2026-12-10 (dev build)

VNAV: the descent profile is anchored on the runway/approach end, not on the
last route constraint.  The ZSNJ STAR contains the missed approach after the
runway: `FF06 1810 -> ZSNJ06 9700 -> NJ411 3940 -> NJ412 4930 -> NJ116 5910`.
`BuildVnavProfile` built backwards from the last constraint (NJ116 5910), so
the whole path sat ~4,000 ft high (FL200 live log: `path 41398 ft`, gradient
-340 ft/NM) and VNAV stayed in `ROUTE HOLD`; the 5910A at SNQ is a floor, not
a target.

- `+vnavrwy`: the constraint list is truncated at the **lowest published
  altitude** in the route (the last fix at that altitude), i.e. the
  runway/approach end.  Later constraints (the go-around climb) no longer
  shape the descent.  No missed approach in the route, or the last constraint
  already the lowest -> no change.  The passed-constraint anchor behind the
  aircraft is kept, so sequencing does not restart the path.
- The A/B semantics is left exactly as 1.2.79 (A=ceiling, B=floor).  The 1.2.82
  A=floor change was rolled back because it lifted the path to 42,000 ft; that
  was the missed-approach end, now removed.  Whether A should become a floor
  is a separate question to re-evaluate against the FMS path, not part of this
  fix.
- guidance 660 -> **662**, **911 total**, 0 failures
  (662/48/34/25/27/12/58/45), `ctest` 8/8.  New regression: a route ending
  with the ZSNJ missed approach, aircraft 10 NM before NJ112 at 9,000 ft,
  must stay on the FF06-anchored path (not ROUTE HOLD).  Fallback proof:
  removing the truncation fails exactly the 2 new checks.
- Build: `build/dist/64/win.xpl` 3,659,505 B, sha
  `15E62E27…68A40B82`.  **Not deployed** (X-Plane running).  1.2.84
  (`+shallowlead`) was built but never deployed; 1.2.85 contains both changes.

## 1.2.84-EXPERIMENT+…+vnavpseudo+shallowlead — 2026-12-10 (dev build)

LNAV: shallow corners no longer start the turn a mile early.  Live PD302
(2026-12-10, 29.8 deg right corner, 250-300 kt): the full 16.75 s roll-in lead
opened the turn zone 2.1 NM before the fix, the wings were at 17 deg bank 1.2 NM
out and 22 deg at the 0.7 NM tangent, and the track was already 14 deg into the
turn at the tangent - visually a corner cut even though the radial error was
only -0.10 NM.

- `+shallowlead`: for corners `<= kShallowTurnMaxDeltaDeg` (45 deg) the
  **nominal** FD roll-in lead is capped at the planned tangent distance
  (`lnav_turn_shallow_lead_factor = 1.0`, 0 disables the cap).  The same capped
  lead drives the zone opening distances and the feed-forward ramp, so the
  weight still starts at 0 on the zone boundary.  A reversal keeps its own
  (longer) lead, and an entry intercept may still extend the window from the
  capped base (up to 2x) so a large entry error is not starved.
- 90 deg corners are untouched: their tangent (e.g. 2.25 NM at 250 kt) is
  longer than the full 1.19 NM lead, so `min()` never binds.  Cutting the lead
  globally would leave them at ~13 deg bank at the tangent, fly wide and pin the
  radial loop at the limit (the 1.2.74-1.2.76 failure).
- New key `lnav_turn_shallow_lead_factor` (0-2, default 1.0); saved/loaded.
- guidance 657 -> **660**, **909 total**, 0 failures
  (660/48/34/25/27/12/58/45), `ctest` 8/8.  New regression: a 30 deg corner at
  1.8 NM opens its zone with the cap off and stays closed with the cap on; a
  90 deg corner keeps the zone open at the same distance.  Fallback proof:
  disabling the cap fails exactly the 30 deg "capped" check.
- Build: `build/dist/64/win.xpl` 3,658,993 B, sha
  `8C0C97F6…9C996393`.  **Not deployed**: X-Plane was running at build time;
  deploy per HANDOFF §3.3 after it exits.

## 1.2.83-EXPERIMENT+destakeover+vnavtrack+…+rolloutremain+arcdone+alphaaoa+vsint+vnavpseudo — 2026-12-09 (dev build)

LNAV: a completed fly-by arc is never held again; VNAV follows the profile
with the measured AoA plus a VS integrator, and pseudo-fix sentinels no longer
become altitude constraints.  This re-applies only the safe halves of the
abandoned 1.2.81/82 work (tag `archive/1.2.82-abandoned`) and leaves the
1.2.82 A/B semantics change out.

- LNAV `+arcdone`: `TurnHoldStillNeeded(..., arcComplete)` returns false once
  the planned arc has reached its far tangent, `turnHoldValid_` is cleared on
  that frame, and both the sticky and the normal latch refuse to re-arm the
  corner on the next frame.  Live NJ105 STAR 2026-12-06: the FMS sequenced
  NJ112->NJ105 early, the latch kept `base` at the old leg's 244 while the
  desired course sat on the new 334 leg, and the 60 deg track clamp turned the
  discrepancy into a full circle (xtk -4.87 NM, CDI full scale).  The archive's
  1.2.82 fix only guarded the sticky latch; the normal latch is guarded here as
  well, and a regression flies a corner, re-projects the old fix ahead, and
  checks that `base` follows the new leg on the next frame.
- VNAV `+alphaaoa`: takeover feed-forward is `theta = gamma_req + alpha`
  (`gamma_req = asin(reqVS / 60 / V)`), using `sim/flightmodel/position/alpha`
  when plausible; the frozen level-flight bias remains the fallback and is
  marked `(bias)` in the note.  Live 12-06 the bias was 3.28 deg at FL350 while
  the descent alpha was ~2.2 deg, a ~1 deg model error = ~800 fpm.
- VNAV `+vsint`: VS-error integral (`vnav_takeover_ki = 4e-5`,
  `vnav_takeover_i_max_deg = 2`), frozen on gross errors (`|vsError| > 1200`),
  cleared on engage, level-off and release.  Removes the P-only offset
  (reqVS -2869 vs vs -2224, `pathErr` stuck at +965 ft).
- VNAV `+vnavpseudo`: `FindVnavTarget` and `BuildVnavProfile` skip FF757
  pseudo-fixes such as `(500)/(520)`.  Their 50000 ft sentinel altitude was read
  as a crossing constraint and lifted the reverse-built path to 50025 ft.
- **Not re-applied**: the 1.2.82 A/B semantics change (`AltAtOrAbove` as a
  floor).  It was the cause of `path 39640 ft / dev -28520` and the takeover
  never engaging; the 12-09 rollback to 1.2.79 already removed it.
- Servo line: `pitch=`, `aoa=`, `g=`, `i=`; takeover note adds `g/a/i`.
- guidance 637 -> **657**, **906 total**, 0 failures
  (657/48/34/25/27/12/58/45), `ctest` 8/8.  Fallback proofs: forcing
  `alphaValid=false` fails the 4 alpha checks; disabling the integral update
  fails the 3 integral checks; removing the pseudo-fix filter fails the
  sentinel check; removing both arcComplete guards and the `turnHoldValid_`
  clear fails the NJ105 release check with `base = 90` instead of 19.1.
- Build: `build/dist/64/win.xpl` 3,658,481 B, sha
  `E68404E4…D089D2C727`.  Not deployed at build time; deploy per HANDOFF
  §3.3 after X-Plane exits.

## 1.2.79-EXPERIMENT+destakeover+vnavtrack+…+leadintercept+rolloutremain — 2026-12-06 (deployed, flight-tested)

LNAV: the wings no longer level before the corner is finished.

Live 12-06 09:0x (v1.2.78, ZSHC, NINAS 159.0 -> 68.7, 90.3 deg left): roll-out
flagged at arc 62.3/90.3 with 24.8 deg of turn still to fly (track 93.5 against
an outbound course of 68.7).  The wings were level by arc 83.9, track 77.9 -
9.2 deg short - and the straight-leg law had to finish the turn.  The fade was
sized from the planned turn rate and the FD slew rate plus a 5 s tail, i.e. it
assumed the wings unload as fast as the bar.  The FF757 unloads at ~1.0-1.2
deg/s, half that rate, so the fade opened with a quarter of the turn still to
fly; the 75 deg turn earlier in the same flight shows the same shortfall.

- Roll-out is driven by the turn still to be flown: the feed-forward weight
  stays 1 while the outbound course is further away than
  `lnav_turn_fd_roll_out_err_deg` (8 deg), then falls in proportion to the
  remainder.  A lagging aircraft keeps its bank; an autopilot that unloads
  faster simply rolls out later, with the same shape.
- The reference still switches to the outbound course at that point, so the FD
  bar moves by the knee (<= 8 deg) instead of the 20+ deg jump the old window
  produced while the wings were still rolling.
- Removed: `lnav_turn_fd_roll_out_tail_sec`, `lnav_turn_fd_roll_out_margin_deg`
  (old cfg files still load; the keys are ignored).  New:
  `lnav_turn_fd_roll_out_err_deg = 8.0`.
- Servo line: `rt=` = degrees of turn still to be flown.
- guidance 634 -> **637**, **886 total**, 0 failures
  (637/48/34/25/27/12/58/45), `ctest` 8/8.  On the NINAS case the old window
  gives w = 0.98 with 24.8 deg to go and 0 with 8.9 deg to go; the new law
  holds w = 1 until 8 deg remain.

## 1.2.78-EXPERIMENT+destakeover+vnavtrack+synthturn+turnholdident+turnleadbank+ruddercoord+rollinlead+leadhold+arcrudder+leadintercept — 2026-12-06 (dev build)

LNAV: same-sign intercept convergence inside the FD lead window, plus the
config-save fix for the arc-rudder keys.  User flew 1.2.77+arcrudder (cfg
arc_k=0.4 / arc_max=0.15 in effect, assist signs/clamps verified correct in the
RUDDER log) and still reported "依然飞出去" on NINAS->LASAM (90.3 deg left, ND
green arc bulging east).  Log `.workbuddy/log-1206-arcrudder-tuned.log`
(1169 lines, v1.2.77):

- Lead window opened with track 179.5 vs inbound 159 (~20 deg intercept error
  unconverged), xtk -0.16.  The 1.2.77 lead law is pure schedule+hold, so
  bankCmd only reached -12 as w ramped: the intercept stalled and the aircraft
  crossed the inbound line AFTER the tangent point (entry xtk +0.09 NM, ~8 deg
  outward drift).
- Mid-arc rerr then grew monotonically +0.07 -> +0.66 NM with bank pinned at
  -25.7 for the whole turn; the tangent reference moves with the aircraft's own
  radial, so track error stayed ~4 deg and nothing pulled it back.
- The rudder assist was correct but reactive (0.4*w*rerr, effective -0.09 under
  the shared 0.25 clamp) - not the root cause, untouched.
- Secondary bug: config save() did not write `rudder_coord_arc_k/arc_max`
  (load had them), so every X-Plane exit silently dropped the tuning.

Fix (leadintercept):
- `guidance.h`: `FdTurnLeadInterceptDeg(trackErr, arcBank, kTrack, maxExtra)`
  adds `sign(arcBank)*min(kTrack*|err|, maxExtra)` ONLY when the error demands
  more turn bank (`err*arcBank > 0`); opposite-sign (pre-roll) error stays
  excluded, so the 12-05 cut-point unload regression cannot return.
  `kFdTurnLeadInterceptMaxDeg = 6.0`.  `FdTurnLeadBankDeg` = schedule/hold +
  intercept, clamped at the bank limit.  `FdTurnInterceptLeadSec(entryErr,
  sign, omega, cap)` = same-sign |err|/omega, capped.
- `guidance.cpp`: `leadSec = max(leadSec, min(base + interceptSec, 2*base))` -
  the lead window stretches (up to 24 s) so an entry still intercepting can
  converge before the tangent point; reversal extension and the nearArc guard
  unchanged; leadDeg/rollInDeg scale with leadSec, cut-point w=1 boundary kept.
- `plugin.cpp`: the lead branch calls `FdTurnLeadBankDeg` (kTrack 2.5, extra
  cap 6, bank limit 25); the existing FD lead limit stays after it.
- `config.cpp`: save() now writes `rudder_coord_arc_k` / `rudder_coord_arc_max`.
- RF ARC branch, `FlybyArcDesiredTrueDeg`, mid-arc `FdTurnArcBankDeg`, roll-out
  law: untouched.

Tests: guidance 618->634 (+16: intercept sign/cap/gating 5, composition clamp /
opposite-sign keeps the 1.2.77 law 3, intercept lead seconds 4, cfg arc-key
roundtrip 4), total **883, 0 failures** (634/48/34/25/27/12/58/45), ctest 8/8.
Temporary `FdTurnLeadInterceptDeg` -> 0: exactly the 5 new intercept/composition
cases fail (634 checks, 5 failures) -> restored -> 0.

Deployed after X-Plane exited (12-06 08:4x): 3,656,909 B, sha
`8467225528527A732D44ED4529D8E6C96160EE3304401ACD79230761B0F50365`, byte-match,
version string, 14 imports, trimmed-PATH load 3/3.  Replaced 1.2.77 saved as
`win.xpl.bak-arcrudder` (`B9EE6DE1…7DC1`).  cfg (backed up as
`757LVNAVPlus.cfg.bak-leadintercept`) restored `rudder_coord_arc_k=0.4` /
`rudder_coord_arc_max=0.15` (dropped by the 1.2.77 save bug on the last exit);
the save fix keeps them from now on.  NOT FLOWN.

Flight checkpoints (same NINAS leg): lead window bankCmd ~ roll-8 immediately
(no more -12 stall); tangent-point xtk within ±0.03 NM and track-inbound <= 3
deg; mid-arc rerr peak < 0.15 NM, bank not pinned for the whole turn; ND green
arc hugs the magenta; after exit the cfg arc keys survive.  If the cut point
over-rolls inside, lower `kFdTurnLeadInterceptMaxDeg` (6 -> 4).

## 1.2.77-EXPERIMENT+destakeover+vnavtrack+synthturn+turnholdident+turnleadbank+ruddercoord+rollinlead+leadhold+arcrudder — 2026-12-06 (dev build)

LNAV: rudder arc-tracking assist on top of ruddercoord.  User diagnosis after
the 1.2.76 flight ("转的明显不对", aircraft rolled back to 1.2.75): holding the
NINAS-LASAM arc needs rudder assistance, not bank alone.  The 1.2.76 log
(`.workbuddy/log-1206-leadhold.log`) shows the lead window and cut bank fixed
(cut bank -20.4 -> -22) but the aircraft cutting INSIDE the circle
(rerr -0.08 -> -0.17) while the mid-arc bank law unloaded (bankCmd -12.8 ->
+0.3), xtk to -1.7 NM, ND trend arc too wide.

- `rudder_controller.h`: `RudderArcAssistTrim(turnBank, radialErr, weight,
  kArc, maxArc)` — rudder INTO the turn when outside the planned circle
  (radialErr > 0), out of it when inside; faded by `turnFeedForwardWeight`
  (arrives with the lead window, leaves before roll-out), 0.05 NM deadband,
  capped at maxArc.  Trim ratio units, right positive.
- `plugin.cpp WriteRudderCoord`: assist added to the coordination raw before
  the shared slew/clamp; gated by `flybyArcActive && turnBankValid` (synthetic
  fly-by arcs only; RF legs untouched).  The 2 s log line now prints
  assist/rerr/w.  Base recovery, drift/fight/beta guards unchanged; no
  override flags are set.
- cfg: `rudder_coord_arc_k` (default 0.25 trim ratio/NM, clamp [0,1]),
  `rudder_coord_arc_max` (default 0.08, clamp [0,0.5]).  User cfg unchanged
  (`enable_rudder_coord=1` stays).
- Bank laws, RF ARC branch, `FlybyArcDesiredTrueDeg`, lead timing: untouched.

Tests: rudder 33->45 (+12), total **867, 0 failures**
(618/48/34/25/27/12/58/45), ctest 8/8.  Temporary sign flip -> exactly the 5
sign cases fail -> restored -> 0.

Deployed after X-Plane exited (12-06 07:4x): 3,656,909 B, sha
`B9EE6DE12D29397FF1BCB710ED57B3A575DC47BB5492ED082B1449E931297DC1`, byte-match,
version string, 14 imports, trimmed-PATH load 3/3.  Replaced 1.2.75 re-saved
as `win.xpl.bak-rollinlead` (same sha).  NOT FLOWN.

Flight checkpoints: mid-arc rerr peak < 0.1 NM (no more -0.17 inside cut);
RUDDER log assist signs into/out of the turn with rerr and fades with w;
xtk converges; ND trend hugs the magenta arc; no beta-divergence release.

## 1.2.76-EXPERIMENT+destakeover+vnavtrack+synthturn+turnholdident+turnleadbank+ruddercoord+rollinlead+leadhold — 2026-12-06 (dev build)

LNAV: the lead window and the roll-out window of the FD-led fly-by turn now use
the pure curvature feed-forward schedule.  The track-error term is removed from
both windows; the mid-arc bank law, the RF ARC branch, `FlybyArcDesiredTrueDeg`
and the 1.2.75 lead timing are untouched.

Live 12-05 late night (v1.2.75, `.workbuddy/log-1205-rollinlead-ninas.log`,
NINAS 90.3 deg left, tb=-22): the 1.2.75 lead timing is correct (w=1 before the
cut), but the bank command assembly fought the schedule in both windows:
- Lead window (reference = inbound course, `FdTurnArcBankDeg`, k=2.5):
  pre-rolling necessarily deviates from inbound.  With track still short of
  inbound the term pinned bankCmd at -25 while w was only 0.03-0.37
  (L1049-1055); with track past inbound it unloaded the command (L953 cut
  bankCmd -4.5 = -22+2.5*7, wings -6.4; L1067-1073 NINAS cut bankCmd -9.6/-4.9,
  wings -9.7 instead of -22).
- Roll-out window (reference = outbound course, k=lnavBankKTrack=1.4): rolling
  out necessarily has not reached outbound (~20 deg of error) and pinned
  bankCmd at ±25 for the first half of the fade (L1201-1278: w 0.99->0.50,
  bankCmd -25 throughout, wings -19.6->-25; same on the 49.3 deg right turn
  L1485-1560 and the 58.8 deg left turn L1894+).  The wings never levelled
  before the arc end; the next corner entered with -24.5 residual bank.
- Consequence: insufficient bank at the cut -> outside the arc -> the mid-arc
  radial loop pinned at -25 for the whole turn (rerr +0.09->0.19, xtk to
  -1.1 NM), ND trend line stood off the magenta arc ("依然飞出去").

Fix:
- `guidance.h`: `FdTurnLeadInBankDeg(weight, arcBank, roll)` =
  `arcBank * max(weight, holdFrac)`, holdFrac = same-sign
  `clamp(|roll|/|arcBank|, 0, 1)` else 0.  The lead window can only grow bank,
  never unload it; opposite-sign or level entries follow the schedule alone
  (the 1.2.73 reversal lead extension still covers opposite entries).
- `LnavOutput.turnLeadIn` flag, set in the `signedArc <= 0` branch of
  `computeLnav`.
- `plugin.cpp ComputeBankTarget`: roll-out bank = `w * arcBank` (pure
  schedule, fades to 0 by fadeEnd); lead bank = `FdTurnLeadInBankDeg`; mid-arc
  `FdTurnArcBankDeg` unchanged.  The FD lead limit, the roll-out track-rate
  damping and the final clamp are unchanged.

Tests: guidance 603->618 (+15: 8 lead-law cases, 2 roll-out kTrack=0 semantics,
5 turnLeadIn probes), total **855, 0 failures** (618/48/34/25/27/12/58/33),
ctest 8/8.  Temporary revert of the flag -> exactly the 3 lead probes fail ->
restored -> 0.

Deployed after X-Plane exited (12-06 03:1x): 3,656,397 B, sha
`E6851925CFB8A5968D833B8AF66CEA6D5AF6921CB6A2663FD0754D18801282B4`, byte-match,
version string, 14 imports (no libstdc++/libgcc), trimmed-PATH load 3/3.
Previous 1.2.75 kept as `win.xpl.bak-rollinlead` (`A6A8B848…B993`).  cfg
unchanged (`enable_rudder_coord=1` stays).  NOT FLOWN.

Flight checkpoints: cut bank ≈ ±22 (no more -6/-10); lead window neither pins
early nor unloads on overshoot; roll-out bankCmd follows the fade (no ±25 pin),
wings near level at arc end; next corner enters near level; mid-arc rerr
< 0.1 NM; ND trend line hugs the magenta arc.

## 1.2.75-EXPERIMENT+destakeover+vnavtrack+synthturn+turnholdident+turnleadbank+ruddercoord+rollinlead — 2026-12-05 (dev build)

LNAV: the fly-by roll-in lead now covers the roll rate the FD lead limit actually
sustains, and the feed-forward weight reaches 1 BEFORE the tangent point, so the
wings are at the planned arc bank when the arc starts and the ND trend line hugs
the magenta arc.

Live 12-05 21:5x (v1.2.74 with `enable_rudder_coord=1`,
`.workbuddy/757LVNAVPlus-rudder-test.log`, HC601 89.8 deg left, tb=-22): beta stayed
~0 (the rudder coordination works and is not the root cause), but at the tangent
point (`arc=1.0`) the wings were at bank -2.8 deg; the planned -22 deg was not
reached until arc 21.7 deg (a quarter into the turn).  The early-arc outside error
(`rerr` +0.23 NM) then pinned the mid-arc bank command at the -25 deg limit for
the whole turn, the actual turn rate never matched the planned arc rate, the
green prediction line stood off the magenta arc and the roll-out overshot to
xtk -2.57 NM.

Root cause (bank / geometry channel, two stacking defects):
- The base 12 s roll-in lead is shorter than 22 deg / 1.6 deg/s = 13.75 s, the
  time the FD lead limit (8 deg) and the FF757 AP gain (0.2 deg/s per deg of
  lead) sustain.  1.2.73's opposite-bank extension only covered opposite-direction
  entries; same-sign and level entries kept the too-short 12 s.
- The feed-forward weight wIn only ramped over the last
  `lnav_turn_fd_roll_in_sec` (2 s, ~3.3 deg of arc) of the lead window, so w was
  ~0 for most of the window: the FD bar was suppressed and the wings arrived at
  the tangent point nearly level.

Fix (RF ARC branch, `FlybyArcDesiredTrueDeg` and the mid-arc bank law untouched):
- `FdTurnRollInLeadSec(base, arcBank, rollRate, lag)` =
  `max(base, |arcBank|/max(rollRate,0.5) + lag)` in `guidance.h`; `computeLnav`
  uses it for ALL entry directions (the 1.2.73 opposite-bank max() stays on top).
  leadNm / turn zone follow automatically.
- `leadDeg = FdTurnRollInLeadDeg(omega, leadSec)` so w = 1 at the tangent point
  (with the old constant it was 12/13.75 = 0.873).
- `rollInDeg = FdTurnRollInDeg(omega, max(lnav_turn_fd_roll_in_sec, leadSec - lag),
  absDelta)`: w reaches 1 lag seconds before the tangent point and the bar holds
  the full arc bank over the last lag seconds, so the wings are at ~22 deg at the
  cut.  The bar ramps 22 deg / 13.75 s = 1.6 deg/s = the sustained roll rate, so
  the 8 deg lead margin never binds.
- New cfg key `lnav_turn_fd_roll_in_lag_sec=3.0` (AP lag margin, clamp 0-10).

Regression: 3 helper checks; GS400 probe moved 1.5 -> 2.2 NM (new leadNm 1.96);
new 1.5 NM case asserts turnZone=1, w in (0.5,0.9) (0.688), desired = inbound
course, turnArcDeg=0; GS573 level entry at 2.2 NM now zone=1 (leadNm 2.67 vs old
2.01).  Temporarily reverting the three law sites fails exactly the 3 new cases;
restored, 0.  guidance 594 -> **603** (**840 total**: 603/48/34/25/27/12/58/33),
`ctest` **8/8**.

Deployed to the aircraft at 22:3x (X-Plane closed): 3,656,397 B, sha
`A6A8B848…B993`, version string confirmed, 14 imports (no libstdc++/libgcc),
3/3 entry points load with a minimal PATH (System32 only + XPLM_64.dll).
The replaced 1.2.74 is kept as `win.xpl.bak-ruddercoord` (`65025BC1…DC44`).
cfg untouched (the new key persists on first start).  Not flown.

## 1.2.74-EXPERIMENT+destakeover+vnavtrack+synthturn+turnholdident+turnleadbank+ruddercoord — 2026-12-05 (dev build)

LNAV: opt-in rudder turn coordination.  During an LNAV turn the plugin adds a
small rudder-trim bias to drive sideslip (beta) toward zero, so the wings'
heading matches the track and the ND trend line hugs the magenta arc instead of
standing off it.  DEFAULT OFF; the turn geometry, bank law, RF arc and FD
roll/pitch channels are untouched.

- Channel: an ADDITIVE bias on `sim/cockpit2/controls/rudder_trim` only.  No
  override flag is set, so the FF757 AP roll/pitch, the yaw damper and the VNAV
  pitch-authority guard (which watches `override_artstab`/`servos_on`) are never
  touched.  Each frame the base (pilot/model) trim is recovered by subtracting
  our previous contribution, the new bias is added and the sum written back;
  release restores the base.
- Law (`rudder_controller.h`, header-only, unit tested):
  `raw = kBank*bank + kBeta*beta + kRoll*rollRate` (right bank / right slip /
  right roll rate -> right rudder), deadbanded (|bank|<1 and |beta|<0.5 -> 0),
  clamped to +/-`rudder_coord_max` and slew-limited to `rudder_coord_slew_per_s`.
  Roll rate is an EMA of d(bank)/dt.  `AircraftState.betaDeg` is populated from
  `sim/flightmodel/position/beta`.
- Fail-safes: release on trim-base drift (>0.5), on the model fighting the write
  (readback mismatch 5 frames), on beta diverging (>8 deg for ~2 s), and whenever
  the AP/LNAV/airborne guards fail.  `ClearRudderOverride()` is mirrored at every
  existing pitch/roll/nav release site.
- New cfg keys (default off): `enable_rudder_coord=0`, `rudder_coord_max=0.25`,
  `rudder_coord_slew_per_s=0.4`, `rudder_coord_k_bank=0.006`,
  `rudder_coord_k_beta=0.03`, `rudder_coord_k_roll=0.012`.  Published read-only
  `757lvnv/rudder_coord_ratio`; a `RUDDER coord:` log line every ~2 s while
  active; a one-time read-only probe of beta / rudder_trim / override_joystick /
  artstab_heading / yoke_heading at start.
- Regression: new `757lvnv_rudder` suite (33 checks).  Full run 831 checks /
  8 suites, 0 failures.  With the switch off the plugin writes no trim and
  behaves exactly as 1.2.73.

## 1.2.73-EXPERIMENT+destakeover+vnavtrack+synthturn+turnholdident+turnleadbank — 2026-12-05 (dev build)

LNAV: the fly-by turn zone now opens early enough to reverse an OPPOSITE bank
before the tangent point, so a high-speed corner no longer bulges outside the
planned arc with the ND trend line stuck outside the magenta path.

Live 12-05 17:0x (v1.2.72, `.workbuddy/log-1205-turnwide-1700.log`, NINAS 74 deg
right at GS 573): the wings entered the turn zone at bank -15 (residual
intercept / transient command) while the corner needed +22.  The FD lead limit
(`lnav_turn_fd_max_lead_deg=8`) sustains only ~1.6 deg/s of roll, so unwinding
~37 deg takes ~23 s - far more than the 12 s base roll-in lead.  The aircraft
crossed the tangent point still rolling, drifted 0.84 NM outside the planned
circle (`rerr` +0.16 -> +0.84) and the radial loop pinned `bankCmd` at the 25 deg
limit for the whole arc without closing the error; the green prediction line
never converged onto the magenta arc ("航迹预计线过不来").

- `computeLnav` now extends the roll-in lead by the time needed to roll from the
  CURRENT bank to the planned arc bank at the lead-limited roll rate, but only
  when the current bank opposes the turn direction (`sign * state.bankDeg < 0`).
  Same-sign and level entries keep the tuned 12 s lead unchanged.  The arc
  geometry, the RF-style tangent law and the RF ARC branch are untouched.
- `AircraftState.bankDeg` (actual roll angle) is populated from
  `sim/cockpit2/gauges/indicators/roll_AHARS_deg_pilot` so the pure guidance
  function can see the wings; defaults to 0 (tests / no dataref = old behaviour).
- Regression: GS 573, 3 NM before the tangent point - level wings and same-sign
  bank keep `turnZone=0` (base lead), opposite bank (+24 against a left turn)
  opens the zone (`turnZone=1`, arc owns the bank, reference still inbound, no
  arc angle counted).  Temporarily disabling the extension reproduces the old
  gating (2 failures); with the fix 596 checks / 7 suites, 0 failures.

## 1.2.72-EXPERIMENT+destakeover+vnavtrack+synthturn+turnholdident — 2026-12-05 (dev build)

LNAV: a route rescan that renumbers the LEGS list can no longer drop a held turn.

Live 12-05 16:2x (v1.2.71, ZSHC RWY24 departure,
`.workbuddy/log-1205-synthturn-0900.log`): the 1.2.71 synthturn fix held the
HC601 left turn (89.8 deg, base 249.2) correctly through the DER24 re-projection
and the FMS sequence - it rolled out and released on course (L920-922).  The
reported "slight overshoot" was the NEXT two corners:

- HC307 (159.4 -> 68.8, 90.6 deg left) armed at L929, arc 40.8 of 90.6 at L969.
  A rescan at L970 dropped DER24 (`wpts 30 -> 29`, `wpt[0]` DER24 -> HC601), so
  every leg index shifted down one.  The latch was stored as a bare index; it
  now pointed at the outbound HC307 -> HC306 leg.  At L1036 the corner was gone
  (`tb=0/0 tot=0 arc=0`), `base=68.7 dist=16.0 net=1 track112.2` - a 43 deg
  straight intercept from full bank, track overshooting 68.8 by ~3.3 deg (L1112).
- HC306 (68.8 -> 118.1, 49.3 deg right) armed at L1129.  A rescan at L1144
  dropped HC601 (`wpts 29 -> 28`), renumbering again.  At L1207 `base=118.1
  track75.7 xtk+1.42 net=1 tb=0/0` - same dropped corner, full-bank right
  intercept, track to 121.4+ (L1283, ~3.3 deg past 118.1), with a brief
  `NAV UNABLE RNP ANP 2.64` (L1206, cleared L1210).

The latch (`latchedLeg_` / `turnHoldLeg_`) was anchored to a leg INDEX.  The
FF757 renumbers its LEGS list whenever a rescan deletes an already-passed fix,
so the index silently re-anchored to the outbound leg and `legStillAhead` read
"ahead" on it - the corner was handed to the straight-leg law mid-turn.

- The latch now also stores the corner fix IDENT (`latchedCornerId_`, the end
  fix of the latched inbound leg).  Every frame `computeLnav` re-resolves
  `latchedLeg_` (and `turnHoldLeg_` while the hold is armed) by searching the
  current LEGS list for that ident, so a renumbering keeps the same physical
  corner.  If the corner fix itself has left the route the latch is dropped.
  The 1.2.71 synthturn guard, the short-leg guard and the RF branch are
  untouched.
- Regression: new renumbering case - latch the BBB -> CCC inbound at the CCC
  corner (000 -> 090 right turn), then delete AAA so every index shifts down
  one; assert the latch re-resolves to the same inbound leg (base 000, right
  arc) instead of the outbound.  Temporarily disabling the re-resolution gives
  3 failures (base 89.999, arc dropped), exactly the live upset; restored, 0.

Unit: guidance 582 -> **588** (**792 total**, 0 failures:
588/48/34/25/27/12/58), `ctest` 7/7.

Deployed to the aircraft at 16:53 (X-Plane closed): 3,651,976 B, sha
`453C7601…4CA0`, version string confirmed, 14 imports (no libstdc++/libgcc),
3/3 entry points load with a minimal PATH (System32 only + XPLM_64.dll).
The replaced 1.2.71 is kept as `win.xpl.bak-synthturn` (`4F657724…0B86`).
No new config keys.

## 1.2.71-EXPERIMENT+destakeover+vnavtrack+synthturn — 2026-12-05 (dev build)

LNAV: a re-projected runway-end pseudo-fix can no longer flip a held turn.

Live 12-04 18:3x (v1.2.70, ZSHC RWY24 departure,
`.workbuddy/log-1204-shortleg-1833.log`): the HC601 corner was flying correctly -
`src=ROUTE/SYNTH base=249.2 tot=89.8 tb=1/-22.0`, left turn, arc 61.9 -> 70.1 of
89.8, roll-out armed (L411-419).  Then the FMS sequenced to HC307 mid-corner
(L420) and a rescan re-projected DER24.

DER24 is not in the navdata: `cdu_reader` synthesizes it at the runway end and
re-projects it from the CDU remaining distance on every rescan
(`synthetic=true`).  While it sits at the airport (30.238218, 120.408303, L214)
the `DER24 -> HC601` leg is 0.03 NM, so 1.2.70's `kMinLegNm` guard rebuilds the
inbound from the CDI course - that is the correct 249.2 above.  After the
sequence the rescan moved DER24 onto HC601 (L291) and then 7.9 NM behind the
aircraft (30.050237, 120.082634, L454).  The leg is now ~19 NM - long enough to
pass the short-leg guard - but its bearing is the drifted line's 51.8, not the
FMS course.  Guidance took the endpoints again (`src=ROUTE`, no `/SYNTH`), the
held 89.8 deg LEFT turn flipped to 107.6 deg RIGHT (`tb=1/22.0`) while the wings
were at -26 deg left, `ff` dropped to 0, `rerr +0.78` (L488), and the aircraft
rolled right to chase the flipped turn: xtk +2.21 -> +4.96 NM (L522, `ovr=1`,
`fmsDot +6.55`), ending in `NAV UNABLE RNP: ANP 2.09` (L627).  `legStillAhead`
still read "ahead" on the drifting line, so the latch kept steering the finished
HC601 corner throughout.

- A synthetic start is now excluded exactly like a placeholder pseudo-fix
  (`(500)`, `D323P`): `legStillAhead` returns false for it (no latch on a line
  that drifts with the FMS), and the inbound geometry rebuilds from the CDI
  course instead of the endpoints even when the leg is long
  (`!start->synthetic` in the course-line condition).  The 1.2.70 short-leg
  guard and the RF branch are untouched.
- Regression: new DER24 synthturn case, 11 checks in 4 phases (inbound 8 NM,
  tangent freeze, sequence + re-projection keeps the frozen left turn, release
  after roll-out).  Temporarily reverting the two lines gives 6 failures in
  that case; restored, 0.

Unit: guidance 571 -> **582** (**786 total**, 0 failures:
582/48/34/25/27/12/58), `ctest` 7/7.

Deployed to the aircraft at 08:5x (X-Plane closed): 3,649,865 B, sha
`4F657724…0B86`, 14 imports, 3/3 entry points load with a minimal PATH.
The replaced 1.2.70 is kept as `win.xpl.bak-shortleg` (`67D151E8…C6978`).
No new config keys.

## 1.2.70-EXPERIMENT+destakeover+vnavtrack+shortleg — 2026-12-04 (dev build)

LNAV: a zero-length leg can no longer define a course line.

Live 12-04 18:0x (v1.2.69, ZSHC SUPA8D departure, 1500 ft): the FMS was flying
249 to HC601 with a CDI dot of -0.11, while the plugin reported
`src=ROUTE base=173.6 xtk=-12.42 dist=12.8`, raised NAV UNABLE RNP 14.63/2.00
and - now that the cross-track safety net exists - rolled into a 25 deg
intercept away from the departure.

`DER24 -> HC601` is 0.03 NM: the SID puts its first fix on the runway end, so
the leg's bearing is pure noise (it read 173.6 where the leg to the fix is
249).  Cross-track against that 0.03 NM arrow, extended 100 NM, is 12.4 NM for
an aircraft that is exactly on the FMS course.  Before 1.2.68 this only produced
a bogus ANP and an RNP warning because cross-track was out of the control chain;
the safety net turned it into a control input, which is the reported upset.

- A leg shorter than `kMinLegNm` (0.5 NM) is treated like a missing start fix:
  the course line is rebuilt from the FMS CDI course instead of the endpoints.
  Normal legs are untouched.
- The new case reproduces the log: with the threshold at 0 the test fails with
  base 167.5 deg and 12.4 NM of cross-track, exactly what the aircraft saw.

Unit: guidance 567 -> **571** (**775 total**, 0 failures:
571/48/34/25/27/12/58), `ctest` 7/7.

Deployed to the aircraft at 18:12 (X-Plane closed): 3,649,865 B, sha
`67D151E8…C6978`, 14 imports, 3/3 entry points load with a minimal PATH.
Rollback chain rebuilt from the packages after the aircraft folder was replaced
by the 1.2.63 full package: `win.xpl.bak-xnetlatch` (1.2.69),
`win.xpl.bak-xtknet68` (1.2.68), `win.xpl.bak-xtknet` (1.2.66),
`win.xpl.bak-1.2.63` (replaced build). No new config keys.

## 1.2.69-EXPERIMENT+destakeover+vnavtrack+xnetlatch — 2026-12-04 (dev build)

LNAV: the 1 NM cross-track safety net latches, so it captures instead of flapping.

1.2.68 put the plugin's own offset back into the lateral chain past 1 NM but
released it the moment |xtk| fell back under 1.0.  A closed-loop run of the
shipping code (`tools/xtk_net_sim.cpp`: real `Guidance`, real bank law, FF757
bar at 3 deg/s and wings at 0.2 deg/s per degree of gap, 3.5 NM offset at
250 kt) shows what that does: `bankCmd` saturates at 25 deg in the first frame,
the capture runs for 73 s, then the target course steps 12 deg and the wings
answer with a 25 deg reversal - and it reverses again 35 s later, with the
offset parked at 0.9 NM instead of closing.

- The net is a latch now: engage at 1 NM, release at 0.1 NM
  (`kXtkNetEngageNm` / `kXtkNetReleaseNm`).  The intercept in `guidance.cpp` and
  the bank term in `plugin.cpp` read the same latch, exported as
  `LnavResult::xtkSafetyNetActive`.
- It is dropped while a planned turn is being flown: a turn grows the
  cross-track against the leg being left by design.  The intercept is also
  forced to zero on an arc when xtk control is off, so the net can never rotate
  an RF or fly-by tangent by the 30 deg intercept.
- The servo line carries `net=0/1`.

Unit: guidance 561 -> **567** (**771 total**, 0 failures:
567/48/34/25/27/12/58), `ctest` 7/7.  Closed loop: 3.5 NM saturates at 25 deg
in the first frame; 1.2 NM commands 14 deg; 0.8 NM stays at 0; 2.0 NM on a
straight leg peaks at 21 deg and closes to 0.17 NM with no reversals.

## 1.2.68-EXPERIMENT+destakeover+vnavtrack+xtknet — 2026-12-04 (dev build)

LNAV: a gross cross-track offset no longer leaves the aircraft paralleling the
leg with the wings level.

With `lnav_xtk_control_enable=0` (the default, and what the aircraft flies) the
plugin's own cross-track is deliberately out of the control chain - the FMS CDI
convergence is the only lateral reference.  That reference can be unusable: a
route reload or a sequencing difference puts the CDI on another leg, and the
plugin then sees `corr = +0.00`.  Live 12-04 17:4x, after a route reload:
`xtk = +3.54 NM`, `corr = 0.00`, `bankCmd = 0.0`, wings level, `fmsDot` running
off scale from -0.04 to -2.14 while the aircraft flew 13 NM to the fix
parallel to the leg.  Nothing in the chain asked for a turn.

- `ControlXtkNm` now takes a safety net (1 NM): below it the old behaviour
  stands exactly, above it the plugin's own geometry goes back into the chain
  (`legIntercept` for the target course, `ComputeBankCommandDeg` for the bank),
  which commands a full intercept at 3.5 NM.
- 1 NM is ~20x the normal straight-leg tracking error, so ordinary noise and
  CDI bias still stay out of the loop; only a genuine failure state trips it.

Unit: bank 8 -> **12** checks, guidance 561 unchanged (**765 total**,
0 failures: 561/48/34/25/27/12/58), `ctest` 7/7.  The xtk-gate cases now assert
the new contract: 0.53 NM stays out, 2.40 NM goes in, and a 6 NM offset makes
the target course intercept.

## 1.2.67-EXPERIMENT+destakeover+vnavtrack+rftrack — 2026-12-04 (dev build)

LNAV: RF arcs roll out before the end, and stop losing their feed-forward.

Live log 12-04 17:0x (v1.2.66, 239 RF frames, the DEP28L departure with 130, 95
and 18 deg arcs inside 6 NM) shows two separate defects, mean |xtk| 0.2 NM:

1. **No roll-out lead.** `turnBankDeg` stayed at the published-radius bank to
   the last degree.  At the exit of the 130 deg arc the wings were still at
   +27 deg, the bar needs ~15 s to take that off (3 deg/s, wings 0.2 deg/s per
   degree of gap) and the aircraft rolled 18 deg past the outbound course -
   straight into the 18.4 deg reverse arc, which then started 0.5 NM off and
   grew to 0.78 NM.  The roll-out window is now timed by the roll rate
   (`omega * bank / rollRate`, capped at 45% of the arc) and the bank
   feed-forward is unloaded linearly across it.  A following RF leg that turns
   the same way keeps full bank, so a continuous multi-leg arc is not unloaded
   in the middle.
2. **The feed-forward was dropped for whole legs.** The bank law's direction
   check compared the *rotated target* with the turn: inside the circle the
   target is deliberately rotated against the turn, so an aircraft that was
   merely inside read as "bank points the wrong way" and fell to the weak
   fallback (26 frames of ff=0 on LS803->LS602, a steady 0.3 NM offset it could
   never close).  `LnavResult` now carries `arcTangentMagDeg` and the check
   reads the tangent; a genuine direction error still trips it.  The fallback
   on an RF leg also gets the 10 deg trim instead of 4.

Unit: 553 -> **561** checks in guidance (**761 total**, 0 failures:
561/48/34/25/27/8/58), `ctest` 7/7.  New checks: the tangent does not move
with the radial error while the target does, the last degrees of an arc unload
the bank (mid-arc still holds it), and the RF fallback trims 10 deg.

## 1.2.66-EXPERIMENT+destakeover+vnavtrack+rfgain — 2026-12-04 (dev build)

LNAV: the arc capture loop is faster, mainly by letting the intercept trim work.

1.2.65 fed the RF arc's radial error to the bank law, but the loop was still
soft.  Live log 12-04 06:3x (v1.2.65, 260 RF frames): `rerr` is now real
(+/-0.03 ... +/-0.52 NM), yet 0.52 NM inside took 32 s to come back to 0.1 NM,
and the 0.9 NM entry error in the sim takes 56 s.

- The intercept trim in `ComputeBankTarget` - `0.3 * bankKTrack * trackErr` -
  was clamped to +/-4 deg, which is right for a fly-by corner where the
  feed-forward owns the bank but starves an RF arc, where the desired course is
  already rotated by `atan2(radialErr, 1 nm)` (up to 30 deg).  On RF legs the
  clamp is now 10 deg (`kRfCaptureTrimMaxDeg`); fly-by corners keep 4.
- Shipped arc radial gains 4/6/4 -> **8/8/6** (gain/damp/max).  0.5 NM now buys
  ~4 deg of extra bank instead of 2.
- Simulated closure (tools/rf_radial_sim.py, 3 deg/s roll, FF757 0.2 deg/s per
  degree): 0.9 NM outside on R 14.1 at 350 kt 56 s -> **41 s**; 0.5 NM inside on
  R 6.0 at 300 kt 33 s -> **27 s**; no overshoot in any case.  The floor is now
  the 25 deg bank limit and the aircraft's roll rate, not the gains.

Unit: 550 -> **553** checks in guidance (**753 total**, 0 failures:
553/48/34/25/27/8/58), `ctest` 7/7.  New checks assert the shipped gain is at
least 8/6 and that 0.5 NM yields more than 3.5 deg of bank trim.

## 1.2.65-EXPERIMENT+destakeover+vnavtrack+rfradial — 2026-12-03 (dev build)

LNAV: an RF arc now closes the loop on its own radius.

The RF branch published `turnBankDeg` (the bank the published radius needs) but
not `turnRadialErrNm`, which the fly-by branch fills.  The arc controller's
radial term therefore saw a hard 0.00 NM on every RF leg, so the wings stayed on
the nominal-radius bank and an offset built up during roll-in was never
corrected.  Live 22:0x, LS614->LS819 (R 14.10, 24.4 deg, right): entering from a
90 deg left arc the aircraft drifted outside while the wings rolled; `rerr=+0.00
arc=0.0 tot=0.0` on all 350 frames, xtk grew -0.56 -> -0.89 NM, and the command
stayed at 7 deg (the nominal radius) plus the 4 deg track trim - it never
steepened to come back.

- The RF branch now publishes the radial error, the swept/total angle, the
  along-arc remainder and the radius, so `ArcRadialBankCorrectionDeg` (4 deg/NM,
  capped at 4, rate-damped) runs on RF arcs exactly as it does on fly-by arcs.
- `rerr`/`arc`/`tot` in the LNAV servo line are live on RF legs, so this can be
  read off the log next time.

Unit: 544 -> **550** checks in guidance (**750 total**, 0 failures:
550/48/34/25/27/8/58), `ctest` 7/7.  New cases assert the radial error sign and
magnitude (0.5 NM outside / inside), the reported sweep, and that the resulting
bank trim steepens for an outside error and shallows for an inside one.

## 1.2.64-EXPERIMENT+destakeover+vnavtrack+rfarc — 2026-12-03 (dev build)

LNAV: an RF arc no longer drops to the straight-leg law mid-turn.

`ComputeBankTarget` drops the arc feed-forward whenever the target-course error
points against the turn bank, using a 2 deg gate.  On an RF arc the aircraft
tracks 1-3 deg either side of the tangent as a matter of course, so the gate
crossed every few frames and each crossing switched between the arc law
(`turnBank + radial correction`) and the straight-leg cross-track law, 26 deg
apart.  Live 21:4x on LS608->LS610, `bankCmd` stepped -4.2 -> +21.2, the bar is
rate-limited to 3 deg/s, and the track sat at 17 deg for ten seconds - the
reported "heading stuck on the RF arc".

- The feed-forward gate now has hysteresis (drop at 2 deg, re-arm at 0.5 deg).
- When the feed-forward is dropped on any planned arc, RF included, the bank
  comes from `ArcFeedForwardFallbackDeg` (holds `turnBank` with a bounded track
  trim) instead of the straight-leg cross-track law.  The fly-by arc keeps its
  experimental switch; RF is unconditional.

Unit: 543 -> **544** checks in guidance (**744 total**, 0 failures:
544/48/34/25/27/8/58), `ctest` 7/7.

## 1.2.63-EXPERIMENT+destakeover+vnavtrack — 2026-12-03 (dev build)

VNAV: the descent takeover is on by default.

1.2.62 shipped the new descent law behind `vnav_des_takeover=0`, so a fresh
install kept the legacy augmenter and none of the 1.2.61-62 VNAV work applied
until the user edited the cfg.  The default is now 1; `=0` still restores the
old augmenter without swapping the binary.  `vnav_path_profile` stays 0 - the
takeover forces the continuous profile backbone itself.

Unit: 543 checks in `757lvnv_tests` (**743 total**, 0 failures:
543/48/34/25/27/8/58), `ctest` 7/7.  Two new checks assert the shipped defaults
(takeover on, profile-alone off); the rest of the suite opts out explicitly so
it keeps testing the legacy path.

## 1.2.62-EXPERIMENT+destakeover+vnavtrack — 2026-12-03 (dev build)

Profile slope: the low-pass is shortened from 45 s to 15 s.

45 s settled too slowly.  During a deceleration the aircraft kept flying the
old gradient for another couple of miles before the path caught up, which is
the wrong way round - the speed is already known.  15 s follows a speed change
within about 40 s, and at 2 kt/s it still moves the slope by well under 0.01
deg per frame, so the path does not step.

Unit: 541 checks in `757lvnv_tests` (**741 total**, 0 failures), `ctest` 7/7.

## 1.2.61-EXPERIMENT+destakeover+vnavtrack — 2026-12-03 (dev build)

VNAV DES: stop handing pitch back every 10 seconds, and stop learning the
level-flight bias in a descent.

Live log 21:0x had `reqVS=-1685` against `vs=-1650` for minutes, plus a
300 fpm hole every 10-15 s.  Two independent causes:

- **Before-TOD chattered on the tracking error.** The gate was
  `pathDev < -50 ft`, and a descent holds within +-50 ft of the path as a
  matter of course.  Each crossing set `passThrough`, released pitch priority,
  let the FF757 level off for ~2 s and then took the axis back.  The gate is now
  hysteretic: enter below -500 ft, leave above -200 ft.  Cruise is unaffected -
  the backwards-extrapolated profile sits thousands of feet above the aircraft.
- **The bias estimator ran in the descent.** Its `steady` test was
  `|vsAccel| < 150` alone, which is true in a steady idle descent too.  There
  it measures (alpha + the error of the VS-per-degree constant) and feeds back
  into the pitch command: bias up -> target up -> pitch up -> measurement up.
  The log shows bias climbing 4.89 -> 5.40 deg over 200 s, worth ~250 fpm.  It
  now updates only in level flight (`|vs| < 300`); a first estimate is still
  taken in a descent so a mid-air takeover can engage.
- **The MCP floor vanished for one frame.** `selectedAltFt` publishes 0 while
  the FF757 rescans its route.  That dropped the descent floor, let the profile
  fall from the MCP to the next constraint and started a chase: the log goes
  `targetAlt=20004 reqVs=0` and the next frame `target=13430 dev=+6572`, then
  200 s at max VS while `pathErr` bled off from 6572 to 0.  The last valid MCP
  altitude is now held across such frames, and the floor stays while the
  aircraft is within 150 ft of it.
- **The profile slope was pinned at 3.0 deg.** `VnavProfileAngleForGs` now
  moves it with groundspeed - 3.0 at 300 kt, 0.1 deg per 25 kt, clamped to
  2.8-3.2 - and `computeVnav` low-passes it (45 s) so a speed change cannot
  step the whole path.  This is as close as a plugin without a performance
  model gets to the FMS idle path, which steepens with speed; 400 kt now gives
  3.2 deg instead of 3.0.

Unit: 533 -> **541** checks in `757lvnv_tests` (**741 total**, 0 failures:
541/48/34/25/27/8/58), `ctest` 7/7.  New cases cover the slope law (base,
shallow, both clamps), 150 ft below the profile not being "before TOD", and a
0 ft MCP frame not moving the profile.  The profile fixtures moved to 400 kt /
3.2 deg and 15190 ft so they still sit on the idle line.

Still open: the feed-forward constant is ~6 % optimistic, so plain P
(`Kp=0.6`) leaves 40-60 fpm of steady-state VS error.  Closing that needs a
bounded integrator, deliberately not added here.

## 1.2.60-EXPERIMENT+destakeover+earlyturn — 2026-12-03 (dev build)

Sequencing: an early turn is recognised 4 NM before the fix, not 1.

`+seqoutbound` released the SS303 corner by track alignment, but the gate that
decided how far ahead the fix may still be while doing so was 1.0 NM.  The live
trace behind it (`Output/757LVNAVPlus.log`, 19:52) rolled out 6 NM abeam with an
along-track projection of about -0.85 NM - 0.15 NM of margin.  Turn a little
earlier and the same corner deadlocks again: the fix is held, guidance re-arms
a turn that can no longer be flown, and `arc` pins at 75.2/75.2.

- `TurnedOntoOutbound` now also measures how far the wing has left the
  **inbound** course (previous fix -> active fix; a single-point leg falls back
  to `RouteLeg::inboundCourseTrueDeg`).  At or beyond 25 deg the along-track
  gate relaxes from -1.0 to -4.0 NM.  A wide corner leaves the inbound course
  by 60-70 deg once flown, while a shallow turn - whose inbound and outbound
  differ by only a few degrees - can never produce that, so it keeps the tight
  gate and its corner is not cut away.
- Same evidence reaches every index source for free: the LEGS page poll, the
  Airnav anchor (`CDU active sync held (fix ahead)`) and `StallEscapeTarget` all
  call `ActiveFixReached`.

Unit: 55 -> **58** checks in `757lvnv_sequencing_tests` (**733 total**, 0
failures: 533/48/34/25/27/8/58), `ctest` 7/7.  The old "2 NM before the beam is
still inside the corner" case now asserts a release (that case *is* an early
turn); new cases cover 4.5 NM ahead (still held) and a 10 deg turn entered 3 NM
early (still held).

## 1.2.59-EXPERIMENT+destakeover+legstart — 2026-12-03 (dev build)

Guidance: a leg whose start fix is still ahead is never flown.

`+seqoutbound` made the ZSPD 16R wedge recoverable, but not impossible.  The
cause of the wedge was that `base` read 3.8 - the outbound course of the SS303
corner - while the aircraft was still on 288, miles before the fix.  The CDU
reader's own log for the same frames says it *held* SS303 (`CDU active from
page 1 held (fix ahead)`), so the leg the guidance was flying came from the
index, and the FF757 renumbers its LEGS list as fixes drop off it.  Whatever
moved it, nothing downstream checks the one thing that cannot be renumbered:
geometry.

- **Geometric refusal** in the ROUTE branch: if the leg about to be flown
  starts at a fix that is still ahead of the aircraft (signed projection of the
  aircraft onto the leg < -0.5 NM) and the corner into it is a real turn
  (> 5 deg), the leg is refused and the previous leg is flown instead.  The
  corner's own arc then arms from the lead-in distance and the turn is flown
  where it belongs.  `LnavResult::refusedLeg` / `refusedStartNm` carry the
  refusal, and the servo line prints `ref=` next to `leg=`.
- This is deliberately independent of the latch: the latch needs
  `legStillAhead()`, which is exactly the function a renumbering can confuse.
  The unit test runs with `lnav_turn_latch = 0` to prove the guard stands on
  its own.

Unit: 527 -> **533** checks in `757lvnv_tests` (**730 total**, 0 failures:
533/48/34/25/27/8/55), `ctest` 7/7.  The new case (SS303, aircraft 5 NM before
the fix, index already on SS303 -> SS304, latch off) fails four checks on the
previous build: `base` 357.3 instead of 282.1 and no corner at all.

Deployed 20:2x (X-Plane closed); the previous binary is
`win.xpl.bak-seqoutbound`.

Scope, honestly: this makes "turn before the corner" structurally impossible
for this shape of failure.  It cannot help when the route itself is read wrong
- a bad ident match, a direct-to, or a fix whose coordinates are re-projected
behind the aircraft - because then the geometry it checks is wrong too.  Those
cases still end up in the `+seqoutbound` recovery path, which returns to the
line instead of wedging.

## 1.2.58-EXPERIMENT+destakeover+seqoutbound — 2026-12-03 (dev build)

Sequencing: a corner that has been turned is a corner that has been flown.

Live ZSPD 16R, 19:5x (`+seqguard`, log `.workbuddy/log-1203-seqguard-1952.log`,
140 servo frames): SS303 is a 75 deg right turn (288 -> 357) on a 460 kt
segment, so the planned fly-by radius is 7.6 NM and the turn should start
5.9 NM before the fix.

- The corner was dropped about 2 NM before its tangent point: the servo line
  went to `base=3.8` (the outbound course) with the aircraft still on 288 and
  `xtk=+7.28`, so the straight-leg law asked for a 60 deg intercept and the
  aircraft turned 288 -> 356 with 25 deg of bank seven miles before the fix.
- A 7.6 NM radius turn started that early cannot come back: the aircraft
  rolled out parallel to the outbound course, about 6 NM east of it, and never
  came near SS303.  All three release gates required the aircraft to be back
  on the line (`|cross| < 0.5`, `< 2`), so the active fix stayed at SS303, the
  FMS page never advanced (`CDU active from page 1 held (fix ahead)`), and the
  guidance re-armed the corner it could no longer fly: `arc` pinned at
  75.2/75.2, `dist` growing 5.4 -> 6.0 NM, `bankCmd +10.8` against a track that
  was already 8 deg from the outbound.
- A rewind (`CDU active sync rejected` path) put the active fix back on SS303
  from 5 NM abeam in the same window, which is what re-armed the arc.

Changes:

- **`TurnedOntoOutbound()`** (sequencing.h): the corner is released when the
  wings are within 15 deg of the outbound course **and** the fix is at or past
  its beam (`out.along > -1 NM`) within 20 NM.  Track alignment does not care
  how wide the turn was, which is exactly what the cross-track gates could not
  express.  It cannot cut a planned arc short: on the fly-by circle the
  aircraft only meets both halves as the arc ends.
- `ActiveFixReached()` takes the true track and applies that release; the page
  poll, the AirnavDis anchor and the rescan remap all pass it, so a wide turn
  now advances the active fix instead of wedging it.
- **The arc must be near the aircraft to be flown** (`nearArc`, tolerance
  `max(2 NM, 0.35 R)`).  "Fix behind the wing" alone re-armed a finished corner
  from 5 NM away and pinned `turnProgress` at 1.0 while the aircraft flew off.
  Away from the circle the straight-leg intercept is flown instead - it can
  actually get back to the line.

Unit: 48 -> **55** checks in `757lvnv_sequencing_tests` (**724 total**, 0
failures: 527/48/34/25/27/8/55), `ctest` 7/7.  Two of the seven new checks
fail on the previous build (the release and the "still turning through 300"
case).

Deployed 19:5x (X-Plane closed); the previous binary is
`win.xpl.bak-seqguard`.

Still open: why the corner was dropped ~2 NM before its tangent point is not
proven from this log - the servo line shows `base` switching to the outbound
while the aircraft is still on the inbound, and nothing in the log says who
moved the index.  The new release makes that state recoverable instead of
terminal; if it recurs, the log now carries `leg=` (guide leg) next to
`active=` so the two can be compared directly.

## 1.2.57-EXPERIMENT+destakeover+seqguard — 2026-12-03 (dev build)

Sequencing: an abeam fix is not an overflown fix.

Live ZSPD 16R, 19:2x, `+destakeover+seqescape` (18 servo frames, log kept at
`.workbuddy/log-1203-destakeover-1930.log`):

- The aircraft was 6.5 NM short of PD311 on the `(500) -> PD311` inbound (track
  159, fix bearing 146.6), but 5.4 NM abeam of that line.
- `CDU stall escape: 2 (PD311) -> 3 (PD302), fix behind` fired anyway: the
  inbound projection is `+3.5 NM` because any position in the forward
  half-plane projects positive, and the outbound hard escape (`d > 6`,
  `out.along > 1`) saw `+1.8 NM` for the same reason.
- Guidance then flew `PD311 -> PD302` (base 258.9) from 6 NM off: `xtk +6.0`,
  `corr -40`, 25 deg of bank and a 100 deg right turn six miles before the
  corner, followed by 80 `CDU active sync rejected: 3 (PD302) -> 2 (PD311)`.

Fix: `kOverflownCrossNm = 2.0`.  Both "overflown" tests (inbound perpendicular
and the outbound hard escape) now also require `|cross| < 2 NM`, so a fix a few
miles abeam no longer counts as passed.  A genuinely overflown fix - 9 NM down
the outbound line with zero cross-track, the SS304 stall this escape was added
for - still advances.

This build also carries the work that was pending in the tree: the opt-in
full-DES VNAV takeover (`vnav_des_takeover`, default off; absolute pitch from
the profile's required VS, engages only while descending, VNAV SPD passes
through) and the stall escape itself.

Tests: **717 checks, 0 failures** (`527 / 48 / 34 / 25 / 27 / 8 / 48`),
`ctest` 7/7.  The new case reproduces the live geometry and fails on the
previous build (`ActiveFixReached` true, escape 2 -> 3).

Deployed 19:3x (X-Plane closed); previous build is `win.xpl.bak-seqescape`.

## 1.2.56-EXPERIMENT+fdlead+cdi4+seqfix — 2026-12-03

Turn law rework: the fly-by turn is now FD-led (ToLiss style) instead of a
fixed-time-table feed-forward, with the FD bar's lead over the wings bounded so
the FF757 autopilot can actually follow it. The straight-leg CDI convergence no
longer parks the aircraft on a 0.1 NM offset, and the sequencing fixes hold.

### What changed

- **FD-led path turn** (`lnav_turn_mode=1`, default). The bank target is the
  planned arc bank weighted by a feed-forward that fades in from 12 s before the
  tangent point and out to zero 5 s before the arc end, plus 2.5 x the track
  error against the arc tangent (radial-error look-ahead 2 NM). The bar moves
  first and the wings follow it; nothing steps to full bank at zone entry and
  nothing snaps level at the arc end.
- **FD bar lead limited to 8°** (`lnav_turn_fd_max_lead_deg`). The FF757 AP rolls
  at about 0.2 °/s per degree of bar-to-bank gap, so an unbounded bar pinned
  itself at the 25° cap with the wings 12–15° behind (the 06:2x flight rolled to
  25.7° and flew 0.33 NM outside the planned circle). With the limit the steady
  roll is ~1.6 °/s and the bar stays just ahead of the wings.
- **12 s lead-in, 5 s roll-out tail, 2° margin** (`lnav_turn_fd_roll_in_lead_sec`,
  `…_roll_out_tail_sec`, `…_roll_out_margin_deg`). The roll-in to 22° takes ~14 s
  with the lead limit, so the turn zone opens early enough to have bank on at the
  tangent point, and the feed-forward is gone before the arc ends.
- **Shallow corners scale the bank** (`FdTurnArcBankScale` = `clamp(Δ/25°, 0.15,
  1.0)`). The planned radius comes from the bank limit, so a 3.4° corner used to
  ask for the full 22°: the bar reached +19°, the wings +15°, and the track swung
  6.8° past the outbound course before rolling back (live AND, 2026-12-03).
- **The corner survives an FMS sequence** (`TurnHoldStillNeeded`). The FMS
  sequences at its turn-anticipation point, which lies on the arc; releasing the
  latch there handed the rest of the turn to the straight-leg law, whose command
  only asymptotes to zero — the wings stayed banked and the track crossed the
  outbound course (SUPAR -> OKTUG at 461 kt: 1.2° / 0.19 NM). The corner is now
  latched while the arc is flown and held until the wings are within 2° of the
  outbound course, guarded by `max(3 NM, 2.5 x turn radius)`.
- **Sequencing guards from the development builds**: legs that start on an
  FF757 pseudo-fix no longer take part in the turn latch, and the CDI deviation
  at a turn-initiation point is no longer borrowed for the current leg (both
  fixed the false `NAV UNABLE RNP` after a rescan re-projected `(500)`).
- **Straight-leg offset closes now.** The convergence law returned 0 as soon as
  the deviation was at or below 0.05 NM - the accuracy being asked for - so the
  offset parked there. With the FMS `cdi` reading 0-0.03 NM while the true offset
  was 0.13 NM (live 2026-12-03, 40% of straight-leg frames) the parking point
  showed up as 0.1-0.2 NM. The floor is now `lnav_cdi_converge_min_nm`
  (**0.008 NM**), and the direct-bank deadband (`BankDeadbandApplies()`) no
  longer levels the wings while 0.2 deg or more of convergence bias is
  commanded - with xtk control off it used to swallow the 1 deg bias that a
  0.1 NM offset produces. The gain is now **20 deg/NM** with an **8 deg** cap
  (e-fold 2.9 NM instead of 5.7) and the floor 0.008 NM: 0.15 -> 0.03 NM now
  takes about 4.5 NM / 35 s at 450 kt instead of 9 NM / 70 s. Flight test: steady offset **0.03 NM or better**.
- RF arc guidance and VNAV are unchanged.

### Flight evidence

2026-12-02 / 12-03, one machine, ZSHC departure and ZSPD departure, four flights:

- 75° left (265 kt), 58.8° left (461 kt), 108° (464 kt) and 29.8° turns: radial
  error -0.12 … +0.32 NM on the arcs, no sign flip in `bankCmd`.
- 11 frames sat at the 25° cap on the 108° turn at 464 kt with a headwind
  component — plan radius from groundspeed, i.e. command saturation.
- Straight legs: `corr/cdi` median 10.00, CDI back to zero without crossing;
  steady offset 0.03 NM or better after the floor/deadband fix (0.01-0.03).

### Validation

`494 / 8 / 25 / 27 / 48 / 34 / 33` = **669 checks, 0 failures**, `ctest` 7/7.
Eleven new checks cover the floor (0.03 NM now commands 0.6 deg, 0.01 NM does
not), the deadband bypass and the end-to-end `computeLnav` bias.
Import table: `KERNEL32.dll` + 12 x `api-ms-win-crt-*` + `XPLM_64.dll`.

Package `757LVNAVPlus-win-1.2.56.zip` (1,034,956 B, 15 entries), win.xpl
`4F0FEA26…63E0`, zip `88D984BD…ED30`.

## 1.2.56 dev build 5 — branch `tolix-turn` (+bnkscale) — 2026-12-03 (not flight-tested)

User report on the first flight of `+turnhold` (ZSHC, 06:2x): "after passing AND
it turned the other way".  The turn hold worked - the corner survived the
sequence at both OKTUG and AND - but a shallow corner is flown with the full
turn bank:

- AND is a 3.4° course change (OKTUG -> AND 59.6°M, AND -> GOVNI 62.9°M).
  `turnArcTotalDeg` was 3.4, yet the FD ramped to +19° of bank within 8 frames
  and the wings reached +15.3°: track 59.3 -> 61.3 -> 64.4 -> 66.1, i.e. 6.8°
  of swing for a 3.4° bend, 3.2° past the outbound course.  The FD then had to
  bank -5.3° to pull it back.
- Cause: `arcBankDeg` comes from the planned radius and groundspeed only
  (460 kt at 22° = 7.6 NM), never from the size of the turn.  The 3.4° arc is
  0.45 NM / 3.5 s long, while the 12 s turn-zone lead is 2.8 NM - six times the
  arc - so the full bank goes out well before the corner and the aircraft turns
  through the course before the fade can bring it back.

Changes:

- **`FdTurnArcBankScale(absDelta)`** = `clamp(Δ / 25°, 0.15, 1.0)`, applied to
  the arc bank.  Turns of 25° and up are unchanged (the 58.8° and 75° corners
  that were flown keep their full bank); a 3.4° bend gets 15% (~3.3°), a 12.5°
  bend half.  The floor keeps a near-straight leg from getting no bank at all.

Unit: 474 -> **483** checks in `757lvnv_tests` (658 total, 0 failures:
483/8/25/27/48/34/33), `ctest` 7/7.  3 of the 9 new checks fail on the previous
build.

Deployed 06:5x (X-Plane closed); the previous binary is
`win.xpl.bak-turnhold-1203` (there is also an unrelated 2026-11-28
`win.xpl.bak-turnhold`, do not confuse the two).

Still open: the 12 s lead-in itself is not capped by the turn size; scaling the
bank covers it for now.  If a 8-15° corner still swings, cap the lead at
`absDelta`.

## 1.2.56 dev build 4 — branch `tolix-turn` (+turnhold) — 2026-12-02 (not flight-tested)

User reports on the `+latchfix` flight (ZSHC, 21:5x): "the bank was reduced
early (which caused the overshoot)" and "the deviation is too large, it should
stay within 0.05 NM".  The first one is fixed here; the second is not.

What the log shows (SUPAR -> OKTUG, 58.8° left, TAS 420 / GS 479, R 1.7 NM):

- At arc 42 of 58.8° the FMS sequenced (`CDU active from page 1: 1 (SUPAR) ->
  2 (OKTUG)`).  `turnFeedForwardWeight` went 0.82 -> 0 and the bank command
  stepped from -25 to -13.6 within a frame or two: the corner geometry was
  dropped and the straight-leg law (`k_track` 1.27 x the 10.7° of remaining
  track error) took over.
- That command only asymptotes to zero - unlike the arc's fade it never runs
  out to level on the outbound course - so the wings stayed banked, the track
  coasted 70.3 -> 61.8 -> 58.4 and crossed the course by 1.2° with a 0.19 NM
  peak cross-track, then had to be pulled back.
- Cause: `legStillAhead()` returns false as soon as the along-track passes the
  corner, which on a fly-by corner happens ON the arc, 15-20° before the turn
  is finished.  The FMS sequencing at that same point is normal behaviour, not
  a glitch.

Changes (ROUTE branch of `computeLnav`; the RF arc code is not touched):

- **Turn hold across the sequence.**  While a fly-by arc is being flown the
  leg is latched (`latchedLeg_ = guideLeg`), because the FMS may sequence
  before the corner was ever latched.  When `legStillAhead()` turns false the
  corner is no longer released immediately: `TurnHoldStillNeeded()` (pure
  function in `guidance.h`) keeps it while the wings are more than 2° off the
  outbound course, guarded by `max(3 NM, 2.5 x turn radius)` - a 400 kt / 22°
  circle is 5.8 NM across, so a fixed 3 NM cut the hold short (found by the
  unit test).
- The corner keeps its own geometry during the hold, so the feed-forward keeps
  fading on schedule and the wings arrive level; the arc releases as usual once
  it completes, and straight legs keep the existing law.

Unit: 458 -> **474** checks in `757lvnv_tests` (649 total, 0 failures:
474/8/25/27/48/34/33), `ctest` 7/7.  The new block (60° corner, 400 kt,
sequence at arc 40°) fails on the previous build (5 failures) and passes here.

Deployed 22:08 (X-Plane closed); the previous binary is `win.xpl.bak-latchfix`,
`+fdturn3` was restored from `757LVNAVPlus-win-1.2.55-fdturn3.zip` as
`win.xpl.bak-fdturn3` (the old `bak-latchfix` name actually held that build).

Not fixed, next: on the straight leg the cross-track sat at 0.11-0.16 NM and
did not close (`bankCmd` ended at 0).  With `lnav_xtk_control_enable=0` the
offset is only closed by the CDI convergence law (`gain 10°/NM`, 5.7 NM time
constant), which asks for 0.78° at 0.08 NM; the FMS `cdi` reads about half the
reconstructed `xtk`, and the loop follows the smaller number.

## 1.2.56 dev build 3 — branch `tolix-turn` (+latchfix) — 2026-12-02 (not flight-tested)

User report on the first flight of `+fdturn3` (ZSHC SUPA8D, 21:2x): "heading
stuck" — a screenshot at HC307 with the aircraft still on TRK 159, the course
of the leg *before* HC307, where the route turns 90° left.

What the log shows:

- The reader did its job: it held HC604 through the turn, then advanced to
  HC307 (`CDU active from page 1: 1 (HC604) -> 2 (HC307)`, route dump
  `active=2 activeId=HC307`).  Every steering frame afterwards still said
  `active=1 next=2 base=234.1 course=159.0 arc=75.1/75.1` for 25 s.
- Cause: a CDU rescan during the turn re-projected the FF757 pseudo-fix
  `(500)` from its proper place (30.21N 120.39E) to 17 NM **beyond** HC604
  (29.90N 119.96E).  Leg 1 became `(500) -> HC604` pointing backwards, the
  aircraft's projection on it was "short of the end" forever, and when the
  reader advanced, the sticky turn latch (`legStillAhead`) adopted that leg as
  "the corner still being flown" and never let go.
- The FD-led turn itself was fine: `rerr` stayed within +0.12 … +0.21 NM of
  the planned circle for the whole 75° (first build: 0.33).  But the FD bar
  and the bank sat at the 25° limit from 15° to 57° of the arc: TAS was above
  GS in the first half of the turn (wind 276/28), the plan radius is taken
  from groundspeed, and holding that circle needed more than 26°.  Not changed
  here; noted for the turn law.

Changes (both in the ROUTE branch of `computeLnav`; the RF arc code is not
touched):

- **Latch ignores legs that start on a pseudo-fix.**  The ROUTE branch already
  flies such a leg as a single-point leg with a CDI-derived inbound; the
  latch now applies the same rule (`placeholderIdent(start)`), so no
  re-projection of `(500)` can hold the aircraft on a finished corner.
- **CDI cross-track is only borrowed while the CDI is on this leg** (within
  10° of the synthetic inbound course).  The FMS sequences at its
  turn-initiation point; the CDI deviation then refers to the *next* leg and
  read −2.15 NM with the aircraft on its inbound, which raised a false
  `NAV UNABLE RNP: ANP 3.24` one second later.
- Unit: 440 → **458** checks in `757lvnv_tests` (631 total, 0 failures:
  458/8/25/27/48/34/33), `ctest` 7/7.  The two new blocks fail on the
  previous build (3 failures) and pass on this one.

Deployed 21:41 (X-Plane closed); the previous binary is `win.xpl.bak-latchfix`.

## 1.2.56 dev build 2 — branch `tolix-turn` (+fdturn3) — 2026-12-02 (flight-tested 21:2x)

User report after the first flight of the branch: "when the FD bar moves, the
roll does not follow it".  The log (ZSHC, 06:2x) agrees and shows why:

- **The FF757 autopilot rolls at about 0.2°/s per degree of gap between FD bar
  and bank** (cap ~3°/s, ~1.5 s delay), fitted on the HC306 → HC606 turn:
  FD target +25 (the limit) within 5 s of the turn zone, bank +4.7 / +18.7 /
  +25.7 at 5 / 10 / 15 s.  ToLiss rolls at ~3°/s with the bar only 5–7° ahead;
  the FF757 needs a 12–15° gap for that rate.  With the first build the bar sat
  12–15° ahead of the wings and pinned at 25° for most of the arc, the
  aircraft rolled to 25.7° (plan 22°) and flew 0.33 NM outside the circle.
- The first build's 3 s lead assumed a fast AP (simulation 0.02 NM outside);
  with the real AP the bank at the tangent point was ~1°, hence the wide arc.

Changes:

- **FD lead limiter** `lnav_turn_fd_max_lead_deg` = **8°**: while the arc owns
  the bank the FD target is clamped to bank ± 8°.  The bar now moves just
  ahead of the wings and the aircraft follows it (steady ~1.6°/s roll), the
  ToLiss look.  **0 = off** (first-build behaviour).
- **Lead 3 → 12 s** (`lnav_turn_fd_roll_in_lead_sec`): the roll-in to 22° takes
  ~14 s with the limit, so the turn zone opens 12 s before the tangent point
  (~1 NM at 300 kt) and ~12° of bank is on at the tangent point.
- **Roll-out tail** `lnav_turn_fd_roll_out_tail_sec` = **5 s**: the
  feed-forward is gone 5 s before the arc end (the bank lags the bar by ~5 s),
  and the fade window uses the roll rate the autopilot can sustain
  (0.2 × lead limit) instead of the FD slew rate.
- FD re-engagement no longer snaps: on (re)init the bar starts at the current
  bank and slews.  In the 06:2x flight the first write after LNAV authority
  was regained jumped straight to −25°.
- Servo log: new `fd=` (the FD bar actually written, slew limited) and one
  line per second while a turn is in progress (5 s elsewhere), so the
  bar/bank relationship can be read off the log.
- `tools/fdturn_sim_ff757.py`: closed-loop sim with the FF757 AP model.
  It reproduces the flight (first build 0.33 NM outside, bar 12° ahead);
  the new build: ≤0.03 NM outside / 0.03–0.04 inside, bar ≤7° ahead, bank 12°
  at the tangent point and 14–17° at the arc end, overshoot ≤1° (300 kt/90°,
  265 kt/75°, 400 kt/60°).
- Unit: 425 → **440** checks in `757lvnv_tests` (615 total, 0 failures:
  440/8/25/27/48/34/33), `ctest` 7/7.

Trade-off: a tighter FD follow means a slower roll-in than ToLiss (14 s vs
8 s), so the roll starts ~1 NM before the ND arc; the inbound-course reference
in the lead window keeps the early turn to a few degrees of track.
`lnav_turn_fd_max_lead_deg=10` rolls in faster (bar 8–9° ahead), 6 tighter.

Also seen in the same flight, not changed here: the HC604 corner was flown as
a 25° bank turn 5 NM early with a `NAV UNABLE RNP` — the FF757 route
renumbering (pseudo-fix `(500)` dropped on rescan) turned the new leg into the
active one before the latch could hold it.  Known residual from 1.2.55
(HANDOFF §8.0a).

## 1.2.56 dev build 1 — branch `tolix-turn` (+fdturn) — 2026-12-02

Goal: make the fly-by turn behave like the ToLiss A346 — *the roll follows the
FD bar, and when to roll is decided by the route line, not by the moment a
turn zone is entered*.  Reference: user video `2026-12-02 05-37-12.mp4`
(ZSHC HC604 → HC307, 75° left turn, GS 254–270 kt).

**What ToLiss does (measured from the video).** Heading steady until the
tangent point; the FD bar moves 2–3° first; bank 0 → 22–25° over ~8 s
(≈3°/s) and stays 5–7° ahead of the aircraft; turn rate ≈2°/s → R ≈ 2.1–2.2 NM,
i.e. a **22–25° bank arc, lead factor 1.0**. The ND draws that arc and the
aircraft symbol stays on it the whole way.

**What the plugin did (1.2.55, 2026-11-29 log).** Arc at 17°→20° bank × lead
factor 1.4 (wide and early); on entering the turn zone `bankCmd` stepped
0 → 18° in one frame, `course` jumped +7.6–8.9° (1 NM look-ahead on a 0.13 NM
radial error); inside error up to 1.4 NM and 7–8° of heading lag in the turn.

**New default law — `lnav_turn_mode=1`, FD-led path turn.**

- Geometry: `lnav_turn_lead_factor` **1.4 → 1.0**, `lnav_turn_bank_deg` /
  `lnav_turn_bank_high_deg` **17 / 20 → 22 / 22** (ToLiss steady bank). The
  planned arc is the one the ND draws.
- The FD target is a continuous function of position on the planned path:
  `bank = w·φ_arc + k·(track error)` with the feed-forward weight `w` ramped
  0 → 1 before/into the arc and 1 → 0 over a roll-out window at the end.
  Mid-arc the reference is the arc tangent with a 2 NM radial look-ahead
  (`lnav_turn_fd_radial_lookahead_nm`); in the roll-out window it is the
  outbound course. After the arc the normal straight law takes over seamlessly.
- Roll-in lead: the turn zone opens `lnav_turn_fd_roll_in_lead_sec` = **3 s**
  before the tangent point (reference still the inbound course, only the
  feed-forward grows). Closed-loop simulation (AP lag 0.6 s, 3°/s rate limit):
  starting from zero *at* the tangent point leaves the aircraft 0.15 NM outside
  the circle while it rolls; 3 s → 0.02 NM.
- Bank margin: with the arc bank at the 25° limit the roll-in lag can never be
  recovered and the aircraft flies 0.13–0.23 NM outside; 22° keeps 3° in hand.
- FD bar slew `lnav_bank_rate_deg_s` **6 → 3°/s** (ToLiss roll rate).
- Roll-out window = turn rate × roll-out time + `lnav_turn_fd_roll_out_margin_deg`
  (2°): overshoot past the outbound course 0.4–3° in simulation (2.6–5.4° with
  the earlier half-time window).
- New keys: `lnav_turn_mode`, `lnav_turn_fd_k_track` (2.5),
  `lnav_turn_fd_radial_lookahead_nm` (2.0), `lnav_turn_fd_roll_in_lead_sec` (3.0),
  `lnav_turn_fd_roll_in_sec` (2.0), `lnav_turn_fd_roll_out_margin_deg` (2.0).
- Servo log gains `w=` (feed-forward weight), `tot=` (turn angle), `ro=`
  (roll-out window).
- **`lnav_turn_mode=0` restores the legacy feed-forward law unchanged** (set
  `lnav_turn_lead_factor=1.4`, `lnav_turn_bank_deg=17`, `lnav_turn_bank_high_deg=20`,
  `lnav_bank_rate_deg_s=6` for the exact 1.2.55 behaviour).
- Unit: 425/8/25/27/48/34/33 = **600 checks, 0 failures**, `ctest` 7/7.
- `tools/fdturn_sim.py`: the closed-loop simulator used for the tuning (pure
  Python; compares the legacy law with the FD-led law).

Not yet done: flight test on the FF757; `README.md` / `RELEASE_NOTES.md` still
describe the 1.2.55 release and are updated when the branch is merged.

Simulation summary (265 kt/75°, 450 kt/90°, 180 kt/30°, 180 kt/90°; max radial
error in the arc, heading lag at mid-arc, overshoot past the outbound course):

| Law | outside / inside (NM) | lag (°) | overshoot (°) |
| --- | --- | --- | --- |
| legacy 1.2.55 (20°, lead 1.4, 6°/s) | 0.01 / 0.02–1.95 | −1 … −8.5 | 4.6–8.3 |
| FD-led, bank 25°, lead 3 s | 0.04–0.24 / 0.001 | −0.5 … +5 | 0–1.7 |
| **FD-led, bank 22°, lead 3 s (shipped)** | **0.02 / 0.003** | **−0.5 … +2.8** | **0–3** |
| FD-led, bank 22°, lead 4 s | 0.00 / 0.006 | 0 … +0.4 | 0–3.8 |

## 1.2.55-EXPERIMENT+rfstyle+arcguard+noxtk+cdi2+seqfix — 2026-11-29

User report after the first `+seqfix` flight: on straight legs the lateral
offset was never corrected.  The log confirms it and the cause is the CDI
convergence **law**, not a stuck controller: on a 56 NM leg the FMS CDI held
0.17-0.21 NM (dot +0.17..+0.21) for 40 NM while `corr` was only +0.11 deg;
on the preceding leg 0.2 NM at 16 NM gave +0.44 deg.  `atan2(lnavGain * cdi /
cdiDistance)` aims the aircraft at the fix, so the intercept angle is a
fraction of a degree for most of any long leg and the aircraft flies parallel.

- New `lnav_cdi_converge_gain_deg_per_nm` = **10 deg/NM** (0..40).  While > 0
  the correction is `gain * cdiDeviation`, independent of the distance to
  the fix: 0.2 NM -> 2 deg, 0.6 NM and beyond -> the 6 deg cap.  The command is
  proportional to the deviation and acts on the ground track, so the offset
  decays exponentially (e-fold distance 57.3/gain NM = 5.7 NM) without
  crossing to the other side, and a steady crosswind is rejected.
  **0 restores the previous aim-at-the-fix law.**
- Unchanged: source (GPS CDI, sign calibrated by `cdiSign_`), 0.05 NM dead
  band, the 10 deg FMS-course guard, straight-legs-only gating (no fly-by arc,
  no turn zone), `lnav_cdi_converge_enable` / `_max_deg`.  RF ARC branch,
  RF-style fly-by law, `arcguard`, `noxtk` and the sequencing fixes untouched.
- Servo log gains `cdi=` (the CDI deviation used for convergence, NM).
- Unit: 11 new checks in `757lvnv_tests` (law, sign, cap, guards, legacy
  fallback, and end-to-end through `computeLnav` with the default config).

Regression: 367/8/25/27/48/34/33 = **542 checks, 0 failures**, `ctest` 7/7.
Flight-tested 2026-11-29 (straight-leg offsets converge, `corr/cdi` = 10; see
`RELEASE_NOTES.md` for the residual items).  Packaged as `757LVNAVPlus-win-1.2.55.zip`.

## 1.2.55-EXPERIMENT+rfstyle+arcguard+noxtk+cdi+seqfix — 2026-11-29

Fixes the top items of the 11:40 flight (`…+noxtk+cdi`, HANDOFF.md §8.1):
three false **NAV UNABLE RNP** alerts and the sequencing fight that put the
route back on the single-point HC604 leg mid-turn.  The RF-style fly-by law,
the RF ARC branch, `arcguard`, `noxtk` and the CDI convergence are untouched.

- **ANP measured against the path being flown** (#3).  The ROUTE branch fed
  `|xtk|` relative to the inbound *extension* into `updateRnp()`; on a 90 deg
  fly-by at R 4.46 NM that reads 2.1 -> 2.8 NM with the aircraft exactly on its
  planned circle.  The monitor is now fed after the turn-anticipation block:
  `|radialErr|` while on the planned arc (as the RF branch does), the
  outbound cross-track once the arc is complete, `|xtk|` otherwise.  A real
  1.5 NM deviation from the circle still alerts (unit control).
- **A rescan no longer rewinds the active index** (#1).  `finishScan()` preferred
  the page-1 index unconditionally; it goes stale during the multi-second scan
  while the Airnav anchor advances, and the rescan then dragged `active` back
  (`scan done active=0` ~6 NM after HC604, mid-turn to HC307).  New
  `RescanKeepIndex()`: page 1 may pull the index forward, never back; a
  legitimate rewind is left to the next page poll, which has the guards.
- **Single-point first leg keeps its corner** (#2).  Two parts:
  1. `RouteLeg::inboundCourseTrueDeg` (true course printed on the LEGS row)
     lets `ActiveFixReached()` protect the first *real* fix of a mid-route scan
     through a synthetic inbound line, instead of releasing it unconditionally.
     Dynamic FF757 pseudo-fixes stay a free release.
  2. `SyntheticInboundCourse` in `guidance.cpp`: the synthetic inbound of that
     leg was rebuilt from the FMS CDI course every frame, so the FMS
     sequencing step (234 -> 153 at HC604, right at the arc start) rotated
     the line and the planned arc was abandoned ten degrees in, homed at full
     bank, ANP 2.94 NM.  A course step is now adopted only after ~2 s of
     persistence and never once the turn zone has frozen the leg.
- **`held (fix ahead)` logged once per (fix, target) pair** (#7): the Airnav
  poll runs every 0.5 s and a 90 deg arc is held for a minute (421 identical
  lines, ~15% of the 11:40 log).
- Servo log gains `rerr=` (radial error against the planned fly-by circle, +
  = outside) so the arc-recentre question (#4) can be judged from the log
  instead of the inbound-relative `xtk`.  `CIFP procedure: SUPA8D ,` no
  longer prints an empty transition.
- **New test suite `757lvnv_sequencing_tests`** (`tests/sequencing_tests.cpp`):
  the active-index gate helpers moved from a private namespace in
  `cdu_reader.cpp` into header-only `src/sequencing.h` and are now unit-tested
  on the real ZSHC SUPA8D geometry.  Guidance tests add the ANP path reference
  (with the off-arc control) and the frozen synthetic inbound.

Not changed on purpose: the 2 -> 1 `active` changes after a rescan are the
cache being renumbered (the fix drops off page 1), not a rewind — `activeId`
stays on the same fix.  A runway-start route now holds its single-point first
leg until ~1.5 NM past the threshold (the same release every other leg has).

Regression: 356/8/25/27/48/34/33 = **531 checks, 0 failures**, `ctest` 7/7.
Not yet flight-tested; the release package remains `757LVNAVPlus-win-1.2.54.zip`.

## 1.2.55-EXPERIMENT+rfstyle+arcguard+noxtk+cdi — 2026-11-29

With `lnav_xtk_control_enable=0` a straight leg held the correct heading but
kept a constant lateral offset.  Answer the user's question by using the
**FF757 / X-Plane GPS CDI** as the convergence source on straight legs instead
of our reconstructed route xtk.

Why CDI is the better source: it is the deviation the FMS actually displays,
its dot sign is calibrated against a trusted route (`cdiSign_`), it saturates
with the CDI scale, and `cdiFallback` already has a gentle
`atan2(gain*correction / distance)` law.  The earlier 25 deg route intercept
and the phantom cross-track from reconstructed geometry were the source of the
repeated right-bank twitches.

- New `lnav_cdi_converge_enable` = **1** (0 disables -> pure heading hold) and
  `lnav_cdi_converge_max_deg` = **6 deg**.
- New `GpsCdiConvergeDeg()` helper, applied in `guidance.cpp` just after
  `desiredTrue -= interceptDeg`.  Since both `navTargetMag` and the direct bank
  controller derive from `g_lnav.desiredCourseMagDeg`, one change drives both
  outputs.  6 unit checks (sign, deadband, cap, disabled, disagreement).
- Guards: only while `lnavXtkControlEnable=0`; only on straight legs
  (`!flybyArcActive`, `turnProgress<=0`); only when `cdi.valid && xtkValid`;
  only when the FMS CDI course agrees with our leg within 10 deg (a sequencing
  jump onto another leg otherwise injects a wrong correction); sub-0.05 NM
  noise ignored.  RF ARC branches and the fly-by arc radial law are untouched.
- GPS CDI input, `cdiSign_` calibration and the `cdiFallback` branch are
  unchanged.

Regression: 413 checks, 0 failures (6 suites), `ctest` 6/6.  Verify in flight
that straight-leg offsets decay without reintroducing banking twitches.  The
release package remains `757LVNAVPlus-win-1.2.54.zip`.

## 1.2.55-EXPERIMENT+rfstyle+arcguard+noxtk — 2026-11-29

Remove cross-track from the **control chain**, on the user's request after the
oscillation reports.  xtk was implicated in nearly every right-bank twitch and
S-turn: the leg-change `+24.5` came from the 25 deg intercept angle on
`desiredCourse`, and the severe oscillation came from a full opposite-bank
capture after the RF law over-turned.

- New `lnav_xtk_control_enable` = **0 (disabled)**.  With 0, xtk no longer
  contributes to:
  1. `legIntercept()` in `guidance.cpp` (desired-course intercept / Boeing
     capture angle, including its corner-carry state),
  2. the L1 look-ahead correction in `plugin.cpp`,
  3. `ComputeBankCommandDeg()`'s `kXtk * xtkAngle` term.
  Steering is then the leg course plus the RF arc radial correction only.
- A new `ControlXtkNm()` helper gates the values; 4 unit checks.
- **Kept**: xtk measurement for logs, published datarefs, RNP/ANP monitoring,
  and the GPS CDI source (a separate navigation input that needs it).  Also
  kept all legacy xtk config keys (`lnav_bank_k_xtk`, `lnav_xtk_blend_nm`,
  `lnav_max_intercept_deg`, ...) so setting `lnav_xtk_control_enable=1`
  restores the exact previous behaviour without rebuilding.
- Historical unit tests that assert the legacy intercept angles now set
  `cfg.lnavXtkControlEnable = 1.0`; a new block verifies the disabled default
  (desired course = leg course, xtk still reported).
- **Expected trade-off**: on a long straight leg the aircraft holds the correct
  HEADING but no longer actively converges back to the course line, so a
  lateral offset persists.  Verify in flight; set the switch to 1 if convergence
  is needed.
- `lnav_bank_leg_hold_sec=0.2`, `lnav_flyby_rf_lookahead_nm=1`, the roll-out
  clamp, the arcguard fall-back and the RF ARC branch are unchanged.

Regression: 407 checks, 0 failures (6 suites), `ctest` 6/6.  The release
package remains `757LVNAVPlus-win-1.2.54.zip`.

## 1.2.55-EXPERIMENT+rfstyle+arcguard+hold02r — 2026-11-29

Fix severe oscillation.  The RF-style law had **no roll-out constraint**: once
the aircraft drifted off the synthetic fly-by circle, `radialNow` kept
advancing and the target course sailed past the outbound course.  Live 10:58
trace on a 90 deg left turn (159.0 -> 68.8): `course` fell to **50.9** with
`corr=-108.06` (108 deg of turn), aircraft track 54.6.  The leg change then
applied a 25 deg intercept (`course=93.8`) and `bankCmd=+24.5`; combined with
CDU rescans flipping `active` 1 <-> 2 (7 changes, 215 `held` lines) this
produced an S-shaped oscillation and `ANP 7.99 nm exceeds RNP 2.00 nm`.

- `FlybyArcDesiredTrueDeg()` gains an optional `nextCourseDeg` argument: the
  RF tangent + `atan2` correction law is **unchanged**, but the result is
  clamped at the outbound course whenever it would turn past it.  A 4-arg
  overload (NaN) keeps existing callers/tests working.  `guidance.cpp` passes
  `nextCourseTrue`.  4 new unit checks.
- `lnav_bank_post_arc_xtk_suppress_sec` default **1.5 -> 0**.  That gate could
  not stop the leg-change right roll: the command came from the 25 deg
  INTERCEPT angle on `desiredCourse`, not from the bank controller's `xtk`
  term.  The key and helper stay available from cfg (0 = off) for experiments.
- `lnav_bank_leg_hold_sec` stays **0.2**; `lnav_flyby_rf_lookahead_nm` stays
  **1**; the RF ARC branch, bank feed-forward and arcguard fall-back are
  untouched.

Regression: 400 checks, 0 failures (6 suites), `ctest` 6/6.  The release
package remains `757LVNAVPlus-win-1.2.54.zip`.  If oscillation persists, the
last clean configuration is `win.xpl.bak-hold0` (arcguard + hold 0.5).

## 1.2.55-EXPERIMENT+rfstyle+arcguard+hold02 — 2026-11-29

Fix the remaining right-bank over-correction.  With `lnav_bank_leg_hold_sec=0`
the 1.2.53 leg-change twitch came back: on the switch
(`active 1 -> 2`, `base 118.3 -> 59.6`, `ff 1 -> 0`, `arc=38.1`) the command
went **-14.2 -> +8.1 -> +10.0** and the real roll went **-14.7 -> +7.6**
before returning to the left turn.  `xtk` had been re-measured against the
outbound leg (-0.53 NM) while the aircraft still had ~12 deg of roll-out left,
so the normal controller pulled it to the right.  `ArcFeedForwardFallbackDeg`
only guards frames that are still on the arc, so it cannot cover the leg change.

- `lnav_bank_leg_hold_sec` **0 -> 0.2 s** (user request): a short freeze again
  smooths the leg-change / ff-drop transient without the 0.5 s lag.
- New `lnav_bank_post_arc_xtk_suppress_sec` = **1.5 s** (0 disables): for a
  short window after leaving a fly-by arc, cross-track is ignored in the bank
  command while **track-error control stays active**.  This covers the whole
  roll-out (log samples are ~1.5-2 s apart, so a 0.2 s freeze alone cannot)
  without freezing the bank target.  RF ARC legs never arm the gate.
- New `PostArcXtkSuppress` helper with 5 unit checks.  Guidance geometry, the
  RF-style law and the arcguard fall-back are unchanged.

Regression: 396 checks, 0 failures (6 suites), `ctest` 6/6.  The release
package remains `757LVNAVPlus-win-1.2.54.zip`.

## 1.2.55-EXPERIMENT+rfstyle+arcguard+hold0 — 2026-11-29

Two housekeeping changes to the experimental build, on user request.  The
RF-style fly-by guidance law and the arcguard bank protection are untouched.

- `lnav_bank_leg_hold_sec` default **0.5 -> 0**.  The arcguard fall-back now
  keeps the bank command in the planned turn direction when the feed-forward
  is dropped, so the leg-change / ff-drop freeze only adds a lag; disabling it
  removes that lag.  Setting a small value still re-enables it if a transient
  roll reappears.  The live `757LVNAVPlus.cfg` is synced after X-Plane exits.
- **`LVNV_VERSION` shortened** from the 170-character cumulative patch string
  (`1.2.55-EXPERIMENT+vnav-profile+...+rfstyle+arcguard`) to
  `1.2.55-EXPERIMENT+rfstyle+arcguard+hold0`.  The status-window header draws
  `LVNV_NAME "  v" LVNV_VERSION` directly, so the old string overflowed the
  window.  Historical patch markers now live in this changelog instead of the
  binary's version string; the log still records a binary-distinct version.

Regression: 391 checks, 0 failures (6 suites), `ctest` 6/6.  The release
package remains `757LVNAVPlus-win-1.2.54.zip`.

## 1.2.55-EXPERIMENT+arcguard — 2026-11-29

**Experimental, not a release build.**  Keeps the RF-style fly-by guidance law
exactly as flight-tested (the user confirmed smooth, well-tracked arcs) and
fixes only its one defect: a sudden full-bank roll to the RIGHT in the middle
of a LEFT arc.

Live trace (09:45, `1.2.55-EXPERIMENT+rfstyle`): on the left arc
`ff=1 tb=1/-14.6 bankCmd=-15.4` at `arc=34.7`; at `arc=37.8` the feed-forward
was dropped (`ff=0`) with `active=1 -> 1` and `base` unchanged, and `bankCmd`
flipped to **+25.0** — the aircraft rolled right (`bank` -13.7 -> +8.5) before
resuming the left turn.  `xtk` against the straight leg had grown to -2.45 NM.

Cause: `ComputeBankTarget()`'s direction-consistency checks see the RF-style
target course cross to the right of the aircraft's heading, drop the
feed-forward, and fall through to `ComputeBankCommandDeg()`, whose `xtk` is
measured against a straight leg and is meaningless mid-arc.  `BankLegHold`
only watched `activeLeg` / base course, so it could not catch this path.

Changes (guidance geometry and the RF ARC branch are **untouched**):
- `LnavResult::flybyArcActive` marks only the experimental fly-by arc block;
  RF ARC legs stay false, so their bank controller is unchanged.
- New `ArcFeedForwardFallbackDeg()` keeps the planned turn direction with the
  same +/-4 deg track trim when the feed-forward is dropped on such an arc;
  it can never reverse the turn.  Gated on `lnav_flyby_rf_lookahead_nm > 0`,
  so setting it to 0 restores the exact 1.2.54 behaviour.
- `BankLegHold::apply()` now also freezes the target on a feed-forward
  1 -> 0 transition (4 new unit checks), covering the transient from any cause.
- `FlybyArcDesiredTrueDeg()` is restored to the RF ARC +/-30 deg cap; the
  earlier idea of weakening the law to 20 deg was discarded per user feedback.
- 4 unit checks for the fallback helper.

Regression: 391 checks, 0 failures (6 suites), `ctest` 6/6.  The bank
controller in `plugin.cpp` has no unit coverage beyond these helpers; verify
in flight.  `757LVNAVPlus-win-1.2.54.zip` remains the release package.

## 1.2.55-EXPERIMENT+rfstyle — 2026-11-29

**Experimental, not a release build.**  The complete pre-experiment state is
backed up in `backup-v1.2.54/` (source, tests, docs, `build/dist/64/win.xpl`,
the 1.2.54 zip, the deployed `win.xpl` and the live cfg).

Borrow the RF ARC guidance law for ordinary fly-by arcs, at the user's request.
The RF branch steers the tangent at the aircraft's **current radial** plus a
look-ahead correction back to the circle:

```text
desired = radialNow + dir*(90 + clamp(atan2(radialErr, L), +/-30 deg))
```

The legacy fly-by law used a fixed time-table (`inbound course + already-swept
angle + 1.5*asin(radialErr/R)`), which is open loop once the aircraft is off
the circle.  **The RF ARC branch itself is untouched** (it carries a
do-not-modify-without-approval notice); only the fly-by arc block now calls the
same formula through a new helper.

- New `lnav_flyby_rf_lookahead_nm` = **1.0 NM**; **0 disables** the experiment
  and restores the exact 1.2.54 law without rebuilding.
- New inline `FlybyArcDesiredTrueDeg()` with 6 unit checks.
- Roll-out freeze, bank feed-forward, radial bank feedback and the leg-change
  hold are unchanged.

Regression: 383 checks, 0 failures (6 suites), `ctest` 6/6.  This build is for
flight testing only — `757LVNAVPlus-win-1.2.54.zip` remains the release
package.

## 1.2.54+hold05 — 2026-11-29

Shorten the leg-change bank-target hold from **1.0 s to 0.5 s**
(`lnav_bank_leg_hold_sec`), on the user's request.  No logic change: the same
`BankLegHold` freezes the previous direct-bank target across a leg change, just
for a shorter window; the clamp (0..5 s), the 0-disable path and all other
parameters are unchanged.

Synchronised across `src/config.h`, `docs/CONFIG.md`, `RELEASE_NOTES.md`, the
live `757LVNAVPlus.cfg` (applied after X-Plane exits, because `SaveConfig()`
rewrites it on shutdown) and the release package.

Regression: 377 checks, 0 failures (6 suites), `ctest` 6/6.

## 1.2.53+leghold — 2026-11-29

Fix "a brief roll to the right, then the left turn continues" at a leg change
(live ZSHC SUPA8D, 08:04).  At the switch (`ovr=1`, `base` 234.1 -> 158.9,
`ff=0`, `xtk` re-measured to -2.36 NM) `bankCmd` jumped **-17.0 -> +15.6**;
the 6 deg/s rate limiter then carried the real roll through zero (`bank=+3.3`)
before the next frame commanded -25.0.  Cause: on the new leg the cross-track
term briefly out-votes the track error, so `ComputeBankCommandDeg()` returns a
target of the opposite sign.

- New `BankLegHold` freezes the previous direct-bank target for
  `lnav_bank_leg_hold_sec` (**1.0 s default, 0 disables**) whenever
  `activeLeg` or the base course changes.  No guidance geometry, no RF code and
  no steady-state control law is touched.
- New config key `lnav_bank_leg_hold_sec` (clamp 0..5 s), documented in
  `docs/CONFIG.md`.
- 6 unit checks for the hold (first sample, freeze, expiry, base-drift
  tolerance, disable).

Regression: 377 checks, 0 failures (6 suites), `ctest` 6/6.

## 1.2.52+gain4 — 2026-11-29

Tune the (bounded, damped) arc radial bank feedback from **3/3 to 4/4** on the
user's request, after the 1.2.51 conservative build proved safe in flight.
`lnav_bank_arc_radial_damp=6` and all three hard constraints (cap, rate
damping, no-reverse clamp) are unchanged; `guidance.cpp` is untouched.

- `lnav_bank_arc_radial_gain` 3 -> **4 deg/NM**
- `lnav_bank_arc_radial_max_deg` 3 -> **4 deg**
- Arc bank ceiling becomes about `14.6 + 4 + 4 = 22.6 deg`, still below the
  25 deg bank limit, so the 1.2.49 wind-up cannot recur.

The shipped default and the live `757LVNAVPlus.cfg` are kept in sync (the live
cfg is applied once X-Plane has exited, because `SaveConfig()` rewrites it on
shutdown).  Regression: 371 checks, 0 failures (6 suites), `ctest` 6/6.

## 1.2.51+arcfix — 2026-11-29

Keep the arc radial bank feedback but make it bounded and damped, instead of
disabling it (1.2.50).  1.2.49 drove `bankCmd` to the 25 deg limit and pushed
the aircraft through the planned circle; 1.2.50 switched the term off.  This
build re-enables it with three hard constraints:

- `lnav_bank_arc_radial_gain` **3 deg/NM** (was 8),
  `lnav_bank_arc_radial_max_deg` **3 deg** (was 8).  Arc bank can now reach at
  most `turnBankDeg + 3 + 4` (track term) ~= 22 deg — no 25 deg wind-up.
- New `lnav_bank_arc_radial_damp` = **6**: the rate of radial error backs the
  correction off as the error closes (no overshoot).
- The result is also clamped to `|turnBankDeg| - 0.5`, so the total bank can
  never reverse the planned turn.
- `radialCorrDeg` in `guidance.cpp` is **unchanged** — no geometry regression,
  and setting gain to 0 still restores the plain 1.2.48 behaviour.

An offline closed-loop simulation could not reliably separate the candidate
gains (the simplified model lacks the arc-exit hand-off), so the design is
deliberately conservative rather than tuned for maximum response.  8 unit
checks cover the helper (sign, deadband, cap, damping, no-reverse, disable).

Regression: 371 checks, 0 failures (6 suites), `ctest` 6/6.  The bank
controller in `plugin.cpp` has no unit coverage; verify in flight.

## 1.2.50+revertarc — 2026-11-29

Revert the 1.2.49 arc radial bank feedback.  **It made the turn worse, not
better**, and the user's screenshot at 07:34 caught it: at only `turn=38%` the
aircraft was already at `bank=-23.0`.

Live trace (1.2.49, ZSHC SUPA8D): on the arc `bankCmd` climbed -11.6 ->
-25.0 (capped), `xtk` first converged -0.87 -> -0.23 and then diverged to
-2.82, and the last frame flipped to `bankCmd=+25.0` — the aircraft was
pushed through the circle and had to be recovered with full opposite bank.
Compared with 1.2.48 (shallow but monotonic), this is an unstable oscillation.

Cause: `guidance.cpp` already closes the radial loop by adding
`radialCorrDeg` (up to +/-25 deg) to `desiredTrue`.  The new
`ArcRadialBankCorrectionDeg()` fed the *same* `radialErr` into `bankCmd` as
well, so one deviation was corrected twice — once in the target course and
once in the roll command.

- `lnav_bank_arc_radial_gain` default **8 -> 0** (and the live cfg).  With
  gain 0 the behaviour is exactly 1.2.48: `turnBankDeg + +/-4 deg` track
  correction, no radial term.
- The helper, its 6 unit checks and the two config keys are kept so a small
  gain (2-3) can be tried later under control; nothing is enabled by default.
- `docs/CONFIG.md` now documents the double-correction risk.

Regression: 369 checks, 0 failures (6 suites), `ctest` 6/6.

## 1.2.49+arcradial — 2026-11-29

Arc bank feedback fix (live: ZSHC SUPA8D, 07:22 — on the fly-by arc `bankCmd`
stayed around 17 deg while `xtk` grew 0.14 -> 0.93 NM; as soon as the arc was
abandoned the command jumped to 24.6 deg. "Too little bank in the arc, full
bank only when almost off the route".)

`ComputeBankTarget()`'s feed-forward branch used only `turnBankDeg` plus a
+/-4 deg track-error term.  Dropping the cross-track term there was correct
(it used to roll the wings back mid-turn), but it left the planned arc open
loop: when the aircraft fell outside the circle (AFDS lag, wind, entry offset)
nothing tightened the turn, so the radial error accumulated until the arc
geometry was abandoned and the normal controller suddenly applied full bank.

Changes:
- `LnavResult` exposes `turnRadialErrNm` (distance from the planned fly-by
  centre minus its radius, + = outside), set only inside the fly-by arc block.
  RF arcs stay at 0 and are unaffected.
- New `ArcRadialBankCorrectionDeg()` feeds that error back into the bank on the
  arc.  Its sign follows the turn direction, so it can only tighten or loosen
  that turn, never roll the wings back against it.  Deadband 0.1 NM, capped.
- New config keys `lnav_bank_arc_radial_gain` (8 deg/NM, **0 disables**) and
  `lnav_bank_arc_radial_max_deg` (8).  Setting the gain to 0 restores 1.2.48
  behaviour exactly, so the change is fully reversible without rebuilding.
- 6 new unit checks for the helper.

Regression: 369 checks, 0 failures (6 suites), `ctest` 6/6.  The bank
controller itself lives in `plugin.cpp` and has no unit coverage; verify in
flight.

## 1.2.48+bank20 — 2026-11-29

Fine-tune the high-speed fly-by bank: `lnav_turn_bank_high_deg` **22 -> 20**
(the 1.2.47 value was slightly too aggressive).  Synchronised across
`src/config.h`, `src/guidance.h` (`kFlyByBankHighDeg`), the shipped default
config, `docs/CONFIG.md`, `README.md`, `docs/HANDOFF_DEEPSEEK_HARNESS.md` and
the live `Output/preferences/757LVNAVPlus.cfg`.

At TAS 282 kt on the 90.3 deg ZSHC HC307 turn, with
`lnav_turn_lead_factor=1.4`:

| bank | radius | lead | arc length | 90 deg time |
|---|---|---|---|---|
| 18° | 4.99 NM | 5.01 NM | 7.87 NM | ~72 s |
| **20°** | **4.46 NM** | **4.48 NM** | **7.02 NM** | **~64 s** |
| 22° | 4.02 NM | 4.04 NM | 6.33 NM | ~58 s |

Low-speed `17°`, the 180/260 kt interpolation, the tangent roll-out and
`lnav_bank_max_deg=25` are unchanged.  No guidance logic changed; the
parameterised geometry tests (added in 1.2.47) cover this value as well.

Regression: 363 checks, 0 failures (6 suites), `ctest` 6/6.

## 1.2.47+bank22 — 2026-11-29

Default fly-by bank schedule raised at high speed:
`lnav_turn_bank_high_deg` **18 -> 22** (in `src/config.h`, the shipped default
config, and the live `Output/preferences/757LVNAVPlus.cfg`).  Low-speed value
`lnav_turn_bank_deg=17` and the 180/260 kt interpolation are unchanged, and
`lnav_turn_lead_factor` stays 1.4.

At TAS 282 kt on the ZSHC SUPA8D 90 deg HC307 turn this changes the scheduled
arc from 4.99 NM radius / 5.01 NM lead / ~72 s to **4.02 NM / 4.04 NM / ~58 s**.
The arc still rolls out tangent to the outbound leg; only the geometry changes.
`lnav_bank_max_deg=25` remains the hard limit used after a leg change.

Do not set this above the bank the AFDS actually holds in LNAV: a lead that is
too short makes the aircraft cut inside the new course and overshoot the corner.

Also in this build:
- `src/guidance.h` `kFlyByBankHighDeg` follows the new default (22).
- Three geometry assertions in `tests/guidance_tests.cpp` no longer hard-code
  18 deg: they now use `flyByBankDeg(cfg, 400)` / `kFlyByBankHighDeg` /
  a relative "shallower than scheduled bank" comparison, so the suite stays
  valid when this value is tuned again.
- `docs/CONFIG.md`, `README.md` and `docs/HANDOFF_DEEPSEEK_HARNESS.md` updated.

Regression: 363 checks, 0 failures (6 suites), `ctest` 6/6.

## 1.2.46+arcfull — 2026-11-29

Fly-by arc completion fix (live: ZSHC SUPA8D RW25, 06:35 — the aircraft looked
under-banked at HC307, rolling only 17 deg while the ND showed a 62 deg course
correction, then abruptly going to 24 deg bank and overshooting).

The bank was **not** the fault.  With `lnav_turn_bank_high_deg=18` at TAS 282 kt
and `lnav_turn_lead_factor=1.4`, the scheduled fly-by radius is 4.99 NM, the
turn starts 5.01 NM before the fix, the 90.3 deg arc is 7.87 NM long and takes
~72 s at 1.26 deg/s.  The live trace matches exactly: `tan=5.5`, `rem=0.5`
when `arc=49.2` — the aircraft is above the fix at *half* sweep, which is where
a 90 deg fly-by is supposed to be.  `bankCmd=-17.1` is the planned bank.

What broke the turn was sequencing: `CDU active from page 1: 1 (HC307) -> 2
(HC306)` fired at `rem=0.5`, `dist=1.2`.  `ActiveFixReached()` still had the
1.2.44 "within 1.5 NM of the fix" release, which cannot distinguish an aircraft
that has passed a fix from one that is merely close to it in the middle of an
arc.  Guidance was handed the outbound leg at 49 of 90 deg, `base` jumped
159.0 -> 68.7 and `bankCmd` -17.1 -> -24.4; the remaining 45 deg was flown as
a max-bank intercept with a 0.75 NM overshoot.

Changes (`cdu_reader.cpp` only; guidance and its RF block untouched):

1. Remove the `d < 1.5 NM && alongIn > 0` release.
2. Sequence onto the next leg only when rolled out: `alongOut > 3.0 NM` and
   lateral error `< 0.5 NM` from the outbound track.
3. Add a hard escape (`d > 6 NM && alongOut > 1.0 NM`) so wind, bank lag or a
   wider-than-planned arc can never pin the index.

Recomputed with the real ZSHC/ZSPD coordinates and the actual scheduled radius:
held 12/8/5/3 NM before the fix and through 50% of the arc, released at 75-100%
sweep; an overshoot releases within 2 NM.

Regression: 363 checks, 0 failures (6 suites), `ctest` 6/6.  `cdu_reader.cpp`
is still not covered by any test target.

## 1.2.45+synthfix — 2026-11-29

Departure drift fix (live: ZSHC SUPA8D RW25, 06:22 — right after liftoff the
ND showed the magenta route bending off to the left while the aircraft tracked
249 deg; the plugin reported `xtk=-0.06`, i.e. on its own centreline).

The active index was pinned to the FF757 pseudo-fix `(500)` for 149 consecutive
polls: `CDU active sync held (fix ahead): 1 ((500)) stays, anchor wanted 2
(HC604)`.  Servo stayed at `src=ROUTE base=249.0 tz=0 tan=0 rem=0` for the
whole climb while the real `(500)->HC604` leg is 234.2 — no turn anticipation
and no correction, because guidance was measuring cross-track against the
wrong (synthetic) leg.

`(500)`, `D323P`, `D331W` and similar entries are not navdata fixes.  In pass 2
of `buildSnapshot()` their coordinates are re-projected from the CDU's
remaining distance on every rebuild, so they move with the aircraft and no
chord/radial test can ever report "passed".  Guidance also disables turn
anticipation when the active leg ends on a parenthesised pseudo-fix.

Changes (all outside the RF/guidance blocks):

1. `RouteWaypoint` gains `synthetic`; `buildSnapshot()` sets it when a fix is
   synthesised from a CDU course/distance, and clears it for navdata fixes and
   for `(INTC)` intercepts rebuilt as fixed geometry from CIFP.
2. Pass 1 no longer lets `resize()` carry a stale `posValid`/coordinates into
   the next rebuild for unresolved idents — that stale flag could suppress the
   pass-2 synthesis entirely.
3. `ActiveFixReached()` releases immediately on a synthetic fix, so the FMS can
   sequence onto the next real fix (HC604) and turn anticipation engages.

Regression: 363 checks, 0 failures (6 suites), `ctest` 6/6.  `cdu_reader.cpp`
is still not covered by any test target; verified by the live trace and the next
flight.

## 1.2.44+flybyhold — 2026-11-29

Corner-anticipation fix (live: ZSHC SUPA8D RW25, 06:10 — at HC307 the 90 deg
turn started only 1.3 NM before the fix, was cut at 44 deg, and the aircraft
finished it with a 24.7 deg bank and a 6.8 deg overshoot).

The 1.2.43 `ActiveFixReached()` guard had two failure modes, both visible in
that trace:

1. **No inbound leg -> permanent hold.** `wpt[0]` is the dynamically
   re-synthesised `DER25` reference (its coordinates are rebuilt from
   `AirnavDis` on every snapshot).  Its leg is a single-point leg with
   `firstWpt == lastWpt`, so there is no inbound course to project onto, and
   the guard returned false forever: 307 consecutive
   `CDU active sync held (fix ahead): 0 (DER25) stays, anchor wanted 2 (HC604)`
   while the aircraft flew the entire departure.  Servo showed `tz=0 tan=0
   arc=0` for the whole HC604 leg — no turn anticipation at all.  A fix with
   no inbound leg now releases immediately; there is no corner to protect on
   it.

2. **`d < 1.5 NM` released in the middle of a fly-by arc.** On a 90 deg arc
   the aircraft passes within a NM of the fix at about half sweep while still
   ~45 deg short of the outbound course.  Releasing there hands guidance the
   next leg and cuts the arc in half (live trace: `rem=1.3/0.9/0.5`,
   `arc=37.6/40.8/44.2`, then `base` jumped 159.0 -> 68.7).  A plain
   `WaypointBehind()` (outbound chord) is no better: at HC307 that projection
   turns positive a quarter of the way through a left turn.

The guard now releases only when the aircraft has actually gone through the
corner: past the **inbound** perpendicular (the deadlock escape, valid at any
turn angle), or rolled out on the outbound leg — past its perpendicular *and*
laterally within 0.5 NM of it.  RF legs still use their swept-radial progress.
Recomputed with real ZSHC/ZSPD coordinates: held from 12 NM before the fix and
through the first half of the arc, released at ~75% sweep; an overshoot
releases within 2 NM past the fix.

Regression: 363 checks, 0 failures (6 suites), `ctest` 6/6.  `cdu_reader.cpp`
is still not covered by any test target; this fix is verified by the live
trace, the geometric recomputation and the next flight.

## 1.2.43+cornerhold — 2026-11-28

Corner overshoot fix (live: ZSHC SUPA8D RW25 — the aircraft flew through both
HC604 and HC307 instead of flying their fly-by arcs).

Two independent causes, both in `cdu_reader.cpp`; the RF/guidance code is
untouched.

1. **The 1.2.42 fix-ahead hold could deadlock.** `ActiveFixReached()` returned
   `false` unconditionally as soon as a next waypoint existed, so its own
   "within 1.5 NM" release was unreachable.  `WaypointBehind()` uses the
   *outbound* chord; at a ~90 deg corner (HC604 -> HC307 153 deg,
   HC307 -> HC306 63 deg) that chord is almost perpendicular to the inbound
   track, so the projection stays near zero both on approach and after the fix
   is overflown.  The live log ends with 60+ consecutive
   `CDU active sync held (fix ahead): 1 (HC307) stays` while `base` stays at
   159.0 and the fly-by arc has only reached 38 of the required 90 deg — the
   index would never sequence again.  The hold now also releases when the
   aircraft is on top of the fix, or past it along the *inbound* course.
   Verified against real ZSHC/ZSPD coordinates: still held from 12 NM before
   the fix (so turn anticipation is preserved), released once through it.

2. **A LEGS rescan could skip a corner without moving the numeric index.**
   The FMS drops the fix it has just overflown, so after a rescan the same
   index names the *next* fix.  Live trace at HC604: `tz=1 tan=3.2` with the
   fly-by arc already armed, then a `CDU scan` and `base` jumps 234.1 -> 158.9,
   `tz=0 tan=0 arc=0 corr=+45` — the arc is replaced by a 45 deg intercept.
   `buildSnapshot()` now remembers the pre-rebuild active **ident** (handed
   over from `finishScan()`, which knows the pre-rescan one) and refuses to
   activate a later fix while the old one has not been reached.  New log lines:
   `CDU advance held (fix ahead):` and `CDU advance: <fix> dropped from LEGS`.

Regression: 363 checks, 0 failures (6 suites), `ctest` 6/6.  `cdu_reader.cpp`
is still not covered by any test target; these two fixes are verified by the
live trace, the geometric recomputation above, and the next flight.

## 1.2.42+turnhold — 2026-11-28

Turn-anticipation sequencing fix (live: ZSPD HSN SID — the aircraft turned only
after passing NINAS even with `lnav_turn_lead_factor = 1.4`; the ND showed a
30-44 deg intercept onto NINAS -> LASAN instead of the fly-by arc).

The FMS advances its TO waypoint at the **turn initiation point**, which sits
`R*tan(delta/2)` before the fix — 8-13 NM at FL330.  Live trace:
`CDU active sync: 2 (NINAS) -> 3 (LASAN) airnavDist=16.78` while NINAS -> LASAN
is only 9 NM, i.e. the index moved 11.8 NM before NINAS.  From that moment the
active leg was LASAN -> BOLEX (`base=96.5`), guidance had no `next` leg at the
corner (`turn=0 tan=0.0`), and it homed onto the outbound course with a 30-44 deg
intercept: the stage had already armed the fly-by (`tan=12.5 tz=1`) and it was
thrown away.

- `cdu_reader.cpp`: new `ActiveFixReached()` guard.  The active index may only
  advance when the fix it would leave behind has actually been reached — behind
  the outbound perpendicular (`WaypointBehind`, arc-aware), or, when there is no
  outbound leg to test against, past the fix along the inbound course.  Applied
  to both sequencing sources: the `AirnavDis` anchor
  (`CDU active sync held (fix ahead):`) and the LEGS page poll
  (`CDU active from page 1 held (fix ahead):`).
- The held paths keep the page authority pinned to the leg being flown, so the
  geometric fallback cannot take over and undo the hold.
- Verified against the live geometry (real ZSPD coordinates): at the logged
  position the guard holds (11.8 NM before NINAS, outbound projection -3.46 NM),
  and it releases once the aircraft is past the outbound perpendicular, i.e. at
  the end of the fly-by arc.

## 1.2.41+turnlead — 2026-11-28

Fly-by turn lead default (the 1.2.40 package shipped `lnav_turn_lead_factor = 1.0`).

- `lnav_turn_lead_factor` default 1.0 -> 1.4. The factor now scales the fly-by
  arc radius rather than only shifting the turn start: 1.0 is a steady arc at the
  scheduled fly-by bank, tangent to both legs; 1.4 flies a wider, shallower arc
  that begins earlier but still rolls out tangent (no built-in cross-track and no
  post-turn over-correction). Existing `Output/preferences/757LVNAVPlus.cfg`
  files keep their stored value; delete that file to pick up the new default.
- `docs/CONFIG.md` describes the scaling behaviour instead of "1.0 = tangent".
- `tests/guidance_tests.cpp`: the geometry cases pin `lnavTurnLeadFactor = 1.0`
  (they assert the natural arc), plus a new block covering the scaled radius —
  no turn before its own tangent point, arc started just after it, steady bank
  shallower than the 18 deg fly-by bank, and a tangent roll-out on the outbound
  course.

## 1.2.40+rftrack — 2026-11-28

RF arc sequencing fix (live: ZULS DEP28L 28R — between LS602 and LS608 the
guidance source dropped from `RF ARC` to `ROUTE` and the ND showed a straight
segment instead of the R2.70 arcs).

The active waypoint could be sequenced **over** an RF arc that had not been
flown.  Two consecutive CIFP legs share one circle (LS602 -> LS606, R2.70,
95.7 deg and LS606 -> LS608, R2.70, 130.1 deg around LS016), and the FF757
sequences straight legs, so its LEGS page / `rteData/actWpt` named a fix one arc
ahead.  Live trace: page 1 gave 1 (LS602) -> 2 (LS606), the index then reached 3
(LS608), and guidance could not capture the leg-3 arc (the aircraft was still
95.6 deg before its entry radial), so it armed the RF lead-in and flew the
LS602 -> LS606 **chord**.

- `cdu_reader.cpp`: new `ClampAdvancePastRfArcs()`.  Advancing the active index
  from A to B completes legs [A, B); if one of them is an RF arc whose exit
  radial has not been reached, the advance stops on that arc instead of skipping
  it.  Applied to all three sequencing sources: the LEGS page poll
  (`CDU active from page 1 held on arc:`), the AirnavDis anchor
  (`CDU active sync held on arc:`) and the in-snapshot anchor fallback
  (`CDU advance held on arc:`), the last one re-checked after `AnnotateRfArcs`
  because that fallback runs before the legs are built.

## 1.2.39+leadmerge — 2026-11-28

CIFP merge fix (live: ZULS — LNAV flew a circle right after takeoff and the ND
appeared to skip the departure arcs; the active leg was LS610 -> LS420 while the
aircraft was still turning at LS602).

- `ProcedureRouteBuilder::merge` keeps the FMS fixes that sit between the start
  of the route and the CIFP join.  The departure detector often matches only the
  enroute transition of a SID (ZULS `DEP28L DUM27` starts at LS610) while the
  aircraft still has to fly the runway transition (`LS600 -> LS602 -> LS606 ->
  LS608`); starting the merged route at the first *common* fix dropped those
  legs, which put the active leg ~5 NM ahead and made LNAV chase it in a circle.
- Runway references (`RW28L`, and the bare `28R` / `10L` form the FF757 cache
  uses) are skipped when building that lead-in: they are not steerable fixes.
- The merged route is re-annotated against the airport RF table, so the lead-in
  and the enroute tail get their CIFP arc geometry even when the selected record
  does not contain them (`LS602 -> LS606 -> LS608` at R2.70).
- New regression cases in `tests/procedure_route_tests.cpp` cover the lead-in,
  the null-leg fallback and the active-index mapping.

## 1.2.38+legseq — 2026-11-28

Active-leg sequencing fix (live: ZULS DEP28R RW28R — the departure's CIFP RF
arcs LS803->LS602->...->LS610 were never flown; the ND drew a plain fly-by turn
instead of the R2.7 arc).  Parsing and guidance were verified correct offline;
what broke was which leg was active.

- The Airnav distance/bearing anchor no longer rewinds the active leg.  On the
  runway the threshold reference at index 0 (`RW10L`) matched `AirnavDis` as
  well as the real active fix, so the index was dragged `3 (LS606) -> 0` about
  300 times while LEGS page 1 pushed it back `0 -> 3` just as often.  A rewind
  is now allowed at most one leg, and only when the aircraft has not already
  flown past the waypoint it would rewind to.
- A LEGS page 1 read may advance the active leg by at most one leg per poll.
  The page lists the whole departure, so a single read used to name a fix three
  legs down the route while the aircraft was still on the runway.
- `ProcedureRouteBuilder::merge` no longer falls back to leg 0 when the FMS
  active fix is not part of the procedure prefix (a runway/airport reference).
  Leg 0 is the single-point leg whose `firstWpt == lastWpt`, so guidance stayed
  on `ROUTE/SYNTH` and every CIFP RF arc on the departure was skipped; the
  merged route now starts on the first real leg.
- New log lines for the next session: `CDU active sync rejected:` and
  `CDU active from page 1 clamped:`.

## 1.2.37+seqfix — 2026-11-28

Route sequencing / RF re-fly fix (live: ZULS DEP28L DUM28 right after takeoff
the ND drew a near-full circle and the aircraft turned back).

- `buildSnapshot` no longer lets the Airnav distance match teleport the active
  leg.  A fix that merely happened to sit at the right distance ahead could pull
  the index from 0 to 7 in one scan; the index may now only advance over
  waypoints the aircraft has actually flown past, with a hard cap of six legs.
- The CDU LEGS page can no longer rewind the active leg across an RF arc.  The
  FF757 sequences on its own CDI, which never settles on an arc this plugin is
  flying, so page 1 kept showing the arc exit (`LS819 -> LS614`) while the
  aircraft was already on the next leg; guidance then re-flew a completed arc
  and turned the aircraft around.
- `WaypointBehind` is arc-aware: on an RF leg it uses the arc's radial progress
  instead of the chord projection, which always reports "before the exit" while
  the aircraft is on the circle.
- An RF arc this plugin has already flown to its end is never re-captured, and
  no lead-in is armed for it.

## 1.2.36+vnav-profile+lnav-turn+cifp-nav+rnav1-bank — 2026-11-12

RNAV1 direct-bank lateral mode.  Bilingual release notes:
[`RELEASE_NOTES.md`](RELEASE_NOTES.md).

- Added `lnav_bank_direct` (default 1): instead of only writing a `nav_steer`
  heading, the plugin writes an absolute FD roll target computed from track
  error and cross-track (`lnav_bank_k_track`, `lnav_bank_k_xtk`,
  `lnav_bank_max_deg`, default 25° cap).  This holds the bank through a turn
  instead of letting the heading-direct controller roll out early.
- The direct-bank path sets `override_flightdir_roll=1`, writes the legacy FD
  roll and (when writable) the cockpit2 FD roll, and releases the
  `override_nav_heading` controller so only one lateral controller is active.
  If the FD roll dataref is not writable it falls back to heading-direct.
- New menu item **LNAV bank direct (RNAV1)** and status line `BankD=`.
- The fly-by corner and RF arc publish the bank their planned radius requires
  (`LnavResult::turnBankDeg`); direct bank uses it as feed-forward plus half of
  the track-error correction.  This removes the slow roll-in where the bank
  only built up after the aircraft crossed the fix.
- Direct-bank command slew is now `lnav_bank_rate_deg_s` (6°/s default,
  separate from the FD-roll bridge rate), so a 25° target is reached in about
  four seconds instead of being limited by the 3°/s baseline path.
- Direct bank on a planned fly-by corner now uses the corner feed-forward bank
  plus only a small track-error correction.  The cross-track term was
  producing a 15-20 deg opposing command at short look-ahead and rolling the
  wings back while only halfway through the turn; it is now applied only
  outside the fly-by arc.
- Direct bank has a small track/cross-track deadband and a 0.08 s command
  filter (`lnav_bank_deadband_deg`, `lnav_bank_deadband_nm`,
  `lnav_bank_filter_tau_s`) so instantaneous track jitter in turbulence is not
  fed straight into the FD roll target.
- Added mild track-rate damping (`lnav_bank_track_rate_damp=0.5`, capped ±6°)
  so a large direct-bank capture does not hold 25° past the course and then
  reverse.  The filter default is 0.08 s.
- RF legs now bypass the sticky turn latch entirely: no latch onto an RF leg
  and no carrying a pre-RF leg across an RF leg.  Ordinary LNAV leg latching is
  unchanged.  RF centre, radius, turn and sweep geometry are unchanged.
- RF feed-forward direction check now has a same-frame test: if
  `sign(turnBankDeg)` opposes the current target-course error, the
  feed-forward is ignored for that frame.  The course-trend check remains as a
  second guard.  This fixes the IDBON heading lock where a left RF
  feed-forward held the wings while the target course was to the right and the
  trend state had just reset.  RF centre/radius/turn geometry is unchanged.
- CIFP overlay performance: a successful merge is now cached for the lifetime
  of its route signature.  Only failed detections retry on the 5 s timer,
  removing the periodic detect/build/merge hitch during departure.
- CDU route dirty check: when the CDU content/active index is unchanged, the
  full route snapshot is no longer copied every frame; the CIFP-merged route is
  kept in place.
- VNAV profile before-TOD hold is no longer gated on `|VS| < 200`.  A
  non-zero vertical speed used to let a backwards-extrapolated path altitude
  (e.g. 65540 ft) become the PTH target; the target now stays at the aircraft
  altitude until the path intercepts.
- Removed automatic FMS DIR detection.  Before using DIR, switch the LNAV
  source to GPS CDI and keep it until the next waypoint; then return to ROUTE.
- VNAV path re-capture now follows `ROD_cmd = ROD_path + (h_actual − h_path)
  / τ` with `vnav_path_tau_min=1.5` (0.667 fpm/ft) by default, matching the
  B757 descent model; the old `vnav_path_dev_gain` remains as a fallback when
  τ is 0.
- VNAV required-VS clamp raised from 3000 to 4000 fpm
  (`vnav_max_vs_fpm=4000`) to match the B757 model's steeper capture capability.
- CDU altitude A/B qualifiers now use a ±200 ft boundary: A = ceiling at
  limit +200 ft, B = floor at limit −200 ft.  A satisfied boundary is skipped;
  otherwise the displayed altitude is the target.
- Tests: bank 8, procedure 25, procedure-route 16, guidance 217, CDU 48,
  CIFP 21.

## 1.2.36+vnav-profile+lnav-turn+cifp-nav — 2026-11-12

CIFP-only departure procedure integration.

- Added `CifpProcedureDatabase` and `ProcedureRouteBuilder`: parse the airport
  ARINC 424 SID sequence from `Custom Data/CIFP/<ICAO>.dat`, resolve every fix
  and RF centre through the nav database, and convert it to a `RouteSnapshot`
  with RF geometry.
- `RouteReader` detects the active SID from the route's first idents at the
  nearest airport (60 NM), merges the procedure prefix ahead of the FMS/CDU
  route at the last common fix, and keeps the FMS route after the join.  The
  merged route is cached by route signature.
- New `cifp_procedure_route` config key (default 1) and menu item
  **CIFP departure route**.  The status window shows the procedure ident,
  transition, resolved fix count and RF centre count.
- The plugin RF lookup now uses X-Plane CIFP only; the FF757 GNS430 `Proc`
  parser remains as legacy test code but is no longer a procedure source.
- Tests: procedure 25, procedure-route 16, guidance 222, CDU 48, CIFP 21.

## 1.2.36+vnav-profile+lnav-turn — 2026-11-10

RNAV-departure LNAV turn fixes (bank-aware fly-by path).

- The FF757 FMS sequences to the next waypoint at its own fly-by point, up to
  a minute before the fix at high speed (live ZSHC SUPAR8D: HC306 -> HC606
  9.4 NM early at 285 KT, SUPAR -> OKTUG 12.2 NM early at 461 KT).  Following
  the new active leg immediately made LNAV chase its line with a 30 deg
  intercept, start the turn many miles early and cut the corner.
- A compromise leg latch now keeps flying the previous leg until the
  aircraft has passed the shared fix, so that leg's fly-by arc owns the
  corner.  The latch is sticky: a second FMS sequence inside the same
  high-speed turn no longer drops the corner halfway.  `lnav_turn_latch=0`
  restores the old follow-the-FMS behaviour.
- The fly-by arc is closed-loop: a radial error term
  `1.5 * asin(distance-off-circle / radius)` (clamped +-25 deg) adds turn
  when the aircraft falls outside the planned circle, so a bank mismatch
  cannot leave the LNAV bank shallow and overshoot the outbound course.
- Fly-by bank is scheduled with groundspeed: `lnav_turn_bank_deg` (17 deg
  default) at/below `lnav_turn_bank_low_kt`, `lnav_turn_bank_high_deg`
  (18 deg default) at/above `lnav_turn_bank_high_kt`.  This matches the
  FF757's speed-dependent AFDS bank limit instead of using one fixed value.
- CDI course/distance checks are paused inside the corner window (next leg
  differs by more than 5 deg and the fix is within 20 NM): the FMS CDI jumps
  at sequencing exactly when the arc must run, and a sustained-disagreement
  fallback used to drop the turn to GPS CDI (turn=0).
- The intercept magnitude at a leg change is carried for up to 3 s (decayed
  linearly) so the homing angle does not collapse when the distance jumps to
  the next leg.
- The L1 look-ahead correction cap is now `lnav_l1_max_deg` (8 deg default,
  was hard-coded 4 deg).  After a high-speed turn with a 5-6 NM overshoot the
  4 deg term saturated while the 30 deg base capture could not close the
  offset before the next fix; 8 deg gives a firmer recovery without changing
  the small-offset case.
- The `LNAV servo` log line and the status-window LNAV line now print the
  actual bank (`bank=`, from `roll_AHARS_deg_pilot`), so the commanded turn can
  be checked against the bank the aircraft really holds.
- The CDU rescan keeps up to two legs that preceded the new first fix.  A
  rescan during a departure turn used to drop the inbound leg (live: the SUPAR
  scan returned active=0 with SUPAR as wpt[0]), leaving the leg latch without
  the geometry for its fly-by arc.
- First-leg placeholder fixes (`(500)` / `(520)` from the private route
  arrays) are rejected as a leg origin; the synthetic inbound line is used
  instead, avoiding a false CDI disagreement on the first departure leg.
- Tests: guidance 222 (was 203), CDU 48, CIFP 21.

## 1.2.36+vnav-profile — 2026-11-10

Zibo-style VNAV vertical profile (opt-in build).

- Adds `vnav_path_profile`, `vnav_path_angle_deg` and `vnav_path_dev_gain`.
  The profile is built backwards from the last altitude constraint (E/D) as a
  piecewise idle path, with every constrained fix becoming a breakpoint
  (`AT` pins the path, `A` is a floor, `B` is a ceiling).  Pitch follows the
  local gradient plus a path-deviation term instead of a chord to the next
  altitude.
- Keeps the last passed exact constraint as a negative-distance anchor so
  waypoint sequencing does not restart the path on a 3 deg line and force a
  shallow re-capture.
- MCP altitude remains a descent floor; TOD is detected from the real path
  (`ROUTE HOLD` before it); the E/D holds the last constraint altitude.
- The legacy target logic is untouched and is used whenever the profile is
  disabled, the route is climbing, has no constraints, or the path gradient
  is implausible (>1000 ft/NM).
- Tests: guidance 203 (was 188), CDU 48, CIFP 21.
- Base note: this tree is the 1.2.36 source.  The 1.2.37–1.2.50 changes are
  not present in this workspace.

## 1.2.36 — 2026-11-08

Hold detection matches the real FF757 display.

- The FF757 puts the hold direction on the course line (`HOLD LEFT` /
  `HOLD RIGHT`) with the fix on the next row.  1.2.35 looked for `WX205 LEFT`
  plus a standalone `HOLD` line, so this format was not detected.  The parser
  now marks any leg whose course line contains `HOLD` (either direction), and
  still handles a standalone `HOLD` continuation line without creating a
  duplicate waypoint.
- Tests unchanged: guidance 188, CDU 48, CIFP 21.

## 1.2.35 — 2026-11-08

Explicit HOLD handover to the FF757.

- The CDU parser recognises the FF757 hold format: the waypoint line carries
  `LEFT`/`RIGHT` and a standalone `HOLD` line repeats the fix
  (`WX205  LEFT` / `HOLD` / `WX205`).  The leg is marked as a hold and the
  continuation line no longer becomes a bogus duplicate waypoint.
- `RouteLeg::hold` is carried into the route snapshot.  Guidance reports
  `HOLD PASS` and `HOLD at <fix>: FF757 owns the hold`, stays inactive, so the
  flight loop clears `override_nav_heading` and the roll augmentation and the
  FF757 flies the hold.  A one-shot `LNAV HOLD handover: ...` log line marks
  the transition.
- Tests: guidance 188 (was 185; three hold checks), CDU 48 (was 42; six hold
  format checks), CIFP 21.

## 1.2.34 — 2026-11-08

Adds reqVS audit fields to the VNAV note.

- The VNAV profile note now prints the current altitude, groundspeed and
  target delta next to the target and distance, e.g.
  `VNAV profile to FF24, 43.9 NM, 1970 ft | alt=9020 gs=327 delta=-7050`.
  Every reqVS can now be checked directly in the status window and log
  (`reqVS ≈ delta / (NM / GS)`), which makes an incorrect profile model
  obvious instead of having to guess from a screenshot.
- Tests unchanged: guidance 185, CDU 42, CIFP 21.

## 1.2.33 — 2026-11-08

Stops the VNAV dive after selecting a low MCP altitude.

- The MCP clamp took a descent target above the aircraft and capped it with
  `min(target, MCP)`.  Live ZSNJ: at ~8300 ft descending, with ESBAG 8625 ft
  ahead and 3000 ft selected, the effective target became 3000 ft and the
  plugin commanded `reqVs=-1838` fpm - a dive straight through the 8625 ft
  crossing altitude.  The MCP now caps a climb only when the MCP is also above
  the current altitude; when the MCP is below the aircraft, the plugin holds
  the current altitude until the profile drops below.  Constraints below the
  aircraft (NJ215 5910, NJ210 3940) are still targeted normally before 3000.
- Tests: guidance 185 (was 181; four MCP-below checks), CDU 42, CIFP 21.

## 1.2.32 — 2026-11-08

Stops the periodic CDU rescan hitch.

- `PageSignature` hashed the FF757's continuously changing estimated altitude
  and printed leg distance, so every poll looked like a page edit: the scanner
  re-paged the CDU and rebuilt the route every few seconds (live 1.2.31 log:
  scans every ~1–3 s) and the sim visibly hitched.  The signature now hashes
  structural content only (idents, hard altitude/speed constraints, holds,
  discontinuities, page and route name); estimated values no longer trigger a
  scan, hard constraints still do.
- Tests unchanged: guidance 181, CDU 42, CIFP 21.

## 1.2.31 — 2026-11-08

Releases LNAV when the FF757 autopilot CMD is not actually engaged.

- The engagement check ORed X-Plane's `autopilot_on` with the FF757 AP mode.
  `autopilot_on` stays 1 with the FD switch on, so with `apMode=0` (CMD not
  engaged) the plugin kept LNAV active.  Live ZSNJ arrival: `fdRoll=-20` matched
  our nav_steer command, but the aircraft never rolled and drifted 12 NM off
  course with the CDI pegged.  When the FF757 AP mode is available it is now the
  sole source of truth; LNAV releases and the nav override is cleared.
- Tests unchanged: guidance 181, CDU 42, CIFP 21.

## 1.2.30 — 2026-11-08

Stops the active-waypoint tug-of-war between Airnav and geometric sequencing.

- `advanceActiveIfNeeded` ran the geometric fallback before reading Airnav.
  On the ZSNJ arrival it advanced past ESBAG while the FF757 still reported
  ESBAG as active (12.7 NM), then `syncActiveFromAirnav` pulled the index back:
  `CDU active sync: 2 (NJ215) -> 1 (ESBAG)` every ~3 s with the route rebuilding
  each time.  Geometry now runs only when Airnav distance/fromTo is
  unavailable; the FMS's own active leg wins while it is published.
- Tests unchanged: guidance 181, CDU 42, CIFP 21.

## 1.2.29 — 2026-11-08

Fixes the constant ROUTE-mode cross-track offset on long legs.

- When the route and the FMS agree on a leg's course, the FMS CDI course was
  treated as the leg's initial bearing and the course line was rebuilt behind
  the fix.  On long legs the CDI course is the LOCAL great-circle track at the
  aircraft, so the rebuild rotated the leg by its convergence: LH -> GYA
  (130 NM) showed `xtk=-1.12` to `-1.36` NM in ROUTE while the CDI stayed at
  ~0.05 NM, and the phantom offset commanded an unnecessary correction.
  Legs longer than 30 NM now use the FMS cross-track directly (the course
  still comes from the FMS); shorter legs keep the line rebuild.
- Tests: guidance 181 (was 177; 130 NM regression), CDU 42, CIFP 21.

## 1.2.28 — 2026-11-08

Reduces fly-by corner cutting and rollout overshoot.

- Added `lnav_turn_bank_deg` (default 16°, range 5–35).  Fly-by turn
  anticipation now computes its radius from this bank instead of
  `lnav_max_bank_deg` (25°), which remains the bank-limit value used by RF
  arcs.  Live Haikou SID: a 54° right turn at 408 KT cut 0.36 NM inside the
  new course and overshot the following corner by 0.75 NM; the observed bank
  was about 15° (radius ~9 NM) while the plugin assumed 25° (5.6 NM) and
  started the turn ~1.7 NM early.
- `lnav_rollout_lead_deg` default raised 3° -> 4° so the target freezes on the
  outbound course slightly earlier.
- Tests: guidance 177, CDU 42, CIFP 21.

## 1.2.27 — 2026-11-08

Fixes route geometry for legs whose fixes are not in the nav database.

- The CDU LEGS page course line (` 336     14NM`) is now parsed into
  `CduLeg::legCourseDeg`; previously only the distance was kept.
- When a waypoint cannot be resolved in the nav database (DME-arc and altitude
  pseudo-fixes such as `D323P`, `D331W` or `(500)`), the route snapshot now
  synthesises its position from that leg's own CDU course and distance instead
  of the single active desired track.  All unresolved fixes used to be placed
  on one line through the aircraft; each rescan rotated that line, the Airnav
  sync matched a later leg, and guidance fell back to GPS CDI with
  `route course disagrees with CDI (sustained)` on the Haikou SID.
- CDU courses are magnetic; the synthesis converts them to true with the sim
  magnetic variation.
- Tests: guidance 177, CDU 42 (was 39; three course checks), CIFP 21.

## 1.2.26 — 2026-11-08

Fixes the startup crash in the FF757 procedure parser.

- `ParseFfProcLines` crashed with 0xc0000005 inside `Trim` (resolved from
  `win.xpl` fault offset 0x2b445, `cifp_parser.cpp:21`).  `SplitComma` never
  returns an empty vector, so a blank line or a bare `RF` row gives a
  one-element vector, and the unconditional `prevIdent = Trim(p[1])` read past
  the end of it.  This is the same crash class fixed in 1.2.22; the guard had
  been lost when the source was rebuilt.  The parser now requires `p.size() >= 2`
  before touching `p[1]`.
- Verified against all 7,321 `Custom Data/STSFF/navdata/Proc/*.txt` files
  (3,625 RF arcs parsed, 0 unreadable).
- Tests: guidance 177, CDU 39, CIFP 21 (was 18; three checks cover the
  one-field-row chain reset).

## 1.2.25 — 2026-11-08

Stops the active-waypoint tug-of-war around dynamic pseudo-fixes.

- The CDU LEGS page 1 waypoint is the highest-priority active-index source
  while that page is displayed.  Every rescan used to reset the active index to
  0, the geometric sequencing fallback then advanced it through `(INTC)` to
  `DM`, and page 1 pulled it back: the 1.2.24 log repeated `CDU active from
  page 1: 2 (DM) -> 0 (LXA)` every few seconds and kept logging `route distance
  disagrees with CDI (sustained)` with GPS CDI fallbacks.  Rescans now keep the
  page waypoint (or the current waypoint by ident), and the geometric fallback
  and the Airnav distance heuristic may catch up to the page index but not run
  ahead of it.
- A CDU page that still shows a waypoint the aircraft has already passed is
  treated as stale and may not rewind the index.  This keeps sequencing
  physical when the FF757 page lags through a course reversal.
- No guidance-law change.  Tests unchanged: guidance 177, CDU 39, CIFP 18.

## 1.2.24 — 2026-11-08

Fixes the straight-leg fly-off after a CDU route re-sync.

- CDU active-waypoint sync no longer rewinds across coincident fixes.  The
  FF757 computes pseudo-fixes such as `(INTC)` on top of an existing waypoint,
  so two route entries share the same coordinates; distance/bearing matching
  picked the lowest index and moved the active leg from `UGOVA` (index 2) back
  to `(INTC)` (index 0) (live `CDU active sync: 2 (UGOVA) -> 0 ((INTC))`).
  Near-tied candidates now keep the one closest to the current active index.
- Exit-only CIFP RF matching is restricted to procedures whose airport is
  within 40 NM of the exit fix.  The rewind let the plugin borrow the ZULS RF
  arc `LS987 -> (INTC)` for an enroute leg 67 NM away; the arc's 145.7 deg
  entry tangent replaced the 091.6 deg leg and produced a 12.8 NM phantom
  cross-track with the intercept saturated at 30 deg while the FF757 CDI was
  centered (`fmsDot=+0.004`).
- Second guard: an RF lead-in whose entry fix is missing from the route cache
  now requires the FMS course to agree with the arc entry tangent within 30 deg.
  A genuine pair match with the entry fix in the route stays purely geometric,
  so RNP segments are unaffected.
- The GPS CDI dot-sign bootstrap is frozen once a trusted route cross-track has
  confirmed it, and is disabled while `lnav_force_cdi` is on.  It also requires
  the track to be aligned with the CDI course and ~2 s of continuous
  disagreement.  Live: during the recovery turn `fmsDot` stayed around -1.1
  (right of course) while `xtk` flipped +0.97 -> -0.89 and `corr` -3.46 ->
  +3.41, so the plugin steered away from the course for the rest of the
  segment.
- Tests: guidance 177 (was 171), CDU 39, CIFP 18.

## 1.2.23 — 2026-11-08

LNAV source switch and diagnostics.

- Added **LNAV source: GPS CDI** (menu `Plugins -> 757 LNAV/VNAV Plus`, config
  `lnav_force_cdi=1`, command `757lvnv/toggle_cdi_source`).  While enabled the
  plugin ignores the parsed route and tracks the FF757 GPS CDI directly, using
  the same path as the automatic fallback; the status window shows
  `src=GPS CDI` and the note `GPS CDI source (forced)`.  Useful when the CDU
  route geometry is suspect.
- Added a throttled `LNAV servo` diagnostic (every 5 s): route `xtk`, base and
  desired course, `fmsDot`, commanded `nav_steer`, previous-frame readback,
  damping and L1 terms, and the override flag.  It distinguishes a geometry
  problem from the FF757 overwriting `nav_steer`.
- No VNAV behaviour change in this build.

## 1.2.22 — 2026-11-07

Fixes VNAV descent fighting the FMC profile.

- Altitude constraints are now read with their CDU qualifier.  `FL157A` means
  "at or above" and `6890B` means "at or below"; previously both were treated
  as exact crossing restrictions.  A live route (`AA146 FL157A` 43 NM ahead at
  FL340) was therefore demanding ~4000 fpm - a descent the aircraft can
  neither fly nor needs to fly - and the plugin pulled the aircraft off the
  FMC's idle path.  A satisfied "at or above" floor is now skipped and the
  next exact/at-or-below constraint becomes the path target, giving a
  flyable gradient.
- The automatic 250 KT / 10000 ft limit is armed only once the aircraft is
  within its braking lead of passing 10000 ft.  It used to point at the first
  below-10000 ft waypoint regardless of distance, so the status showed
  "250 kt @ 106 NM" during cruise.
- The qualifier is parsed from both route sources: the CDU LEGS fallback and
  the private `rteData` altitude strings.
- A skipped "at or above" floor still limits the descent gradient.  The
  straight line to the next hard target no longer crosses the floor fix below
  its published minimum (the status note says "at-or-above floor kept" when
  this limit is active).
- VNAV pitch authority now uses hysteresis and an integrated path deviation.
  The old logic released at `|vsError| < 150 fpm`, so the FF757 took pitch
  back on the first small-error frame, descended at its own shallower rate,
  and the plugin re-engaged; the aircraft stayed above the FMC profile (live
  report: 1630 ft high while `PTH ACTIVE`, `reqVS=-3078`, `vs=-1920`).
  Engage now needs 200 fpm or 250 ft of deviation, release needs 80 fpm AND
  120 ft.  A throttled `VNAV servo` diagnostic line (corr, FD write readback,
  AP/servo state, artstab override, path error) is logged every 5 s to show
  which controller actually owns pitch.
- The pre-TOD hold now applies only while the aircraft is level.  A live VNAV PTH
  descent (vs=-1619, next constraint 31 NM away) was held in `ROUTE HOLD` /
  `PTH STBY` with `written=0` because the 3-degree TOD estimate said the fix was
  still 8 NM beyond TOD; once the FF757 has started down, the plugin now follows
  the path instead of standing by.
- Pitch authority is released when X-Plane's AP servos are off or
  `override_artstab=1` for about 1 s.  The `VNAV servo` log showed
  `servos=0 ovrArtstab=1` near approach while the plugin still held priority
  and wrote 8.8 deg of FD pitch into an axis the FF757 had taken back.
- Faster VNAV response: the default `vnav_vs_gain` is now 1.2 (was 0.8) and
  `vnav_smoothing_tau_s` 0.10 (was 0.12).  Live report: `vsError=945 fpm`
  commanded only `+0.75°` (~450 fpm at 343 KT), about half of the physical
  inverse model (1° ~ 707 fpm at 400 KT).  The new gain is ~85% of that model.
- Reject implausible route geometry before it reaches VNAV.  A mis-resolved
  fix produced `FI07` 2241.8 NM ahead and a fake `targetAlt=3000 ft`, so the
  plugin computed `reqVS=-43 fpm`.  Altitude/speed targets beyond 500 NM are
  now ignored, and `NavDatabase::resolve` leaves a same-ident fix more than
  500 NM from the running route unresolved (the CDU reader then synthesises
  the leg from the printed course and distance).
- Fixes a crash while reading the FF757 procedure database
  (`Custom Data/STSFF/navdata/Proc/<ICAO>.txt`).  Those files separate
  procedure blocks with blank lines, and `ParseFfProcLines` read field 1 of
  a one-field line out of bounds; the resulting corrupt `std::string` crashed
  inside `Trim` (live ZSPD route, fault offset resolved to `Trim +0xa5`).
  Blank and short lines now reset the block instead of being indexed.
- No change to LNAV or RF guidance.

## 1.2.21 — 2026-11-07

Fixes a load failure on some machines and a CDU-scan crash.

- The CDU reader constructor is a global/static initializer, so it ran inside
  DllMain during `LoadLibrary`.  It called `XPLMFindDataRef` and
  `XPLMGetSystemPath`, which is undefined from DllMain; X-Plane reported it as
  `Error Code = 1114 : DLL initialization routine failed` on a user's machine.
  The constructor no longer touches XPLM - refs bind lazily on the first flight-loop
  tick.
- The CDU screen buffer is always allocated for a full 32x64 screen instead of
  the currently reported line/width size.  A custom CDU display accessor that
  writes past `inMaxLength` right after a page change can no longer corrupt the
  heap; the local crash resolved to a string helper during the route rebuild.
- No behaviour change in guidance.

## 1.2.20 — 2026-11-07

Softer L1 cross-track term.

- 1.2.19's `lnav_l1_factor=0.8` put L1 near 4 NM at cruise, so a 0.15 NM
  offset commanded about 1.7°.  The default factor is now **1.6**, which
  reaches the 8 NM L1 cap above ~400 KT: the same offset commands about 1°
  (0.3° base homing + ~0.7° L1 term), which still closes it in well under a
  minute without a visible swing.
- `lnav_l1_factor` remains configurable; lower it (e.g. 0.8) for a stronger
  correction, or set 0 to disable.

## 1.2.19 — 2026-11-07

Closes the small steady cross-track offset on long straight legs.

- With heading-direct guidance a 0.15 NM offset on a 28 NM leg commanded only
  `atan(0.15 / 28.6) ≈ 0.3°`, so closing it took minutes and any residual wind
  error left it standing.
- Added an L1 look-ahead term on straight legs (787 reference): the correction
  uses `L1 = factor × turn radius` (0.5–8 NM) and adds the difference to the
  base homing angle, clamped to ±4°. RF arcs are excluded (they already use the
  radial correction).
- New `lnav_l1_factor` (default 0.8; 0 disables). Large offsets still use the
  existing 30° / 2.5 NM Boeing capture.

## 1.2.18 — 2026-11-07

Heading-direct guidance now covers every LNAV leg, not just RF arcs.

- On straight legs the plugin previously only wrote `nav_steer_deg_mag` while
  `override_nav_heading` stayed 0, so X-Plane's nav controller ignored the
  target and the aircraft flew the FF757's own LNAV (a small wind-induced
  track offset was visible: TRK 327 vs a 331.8 target with the CDI at 0.14 dot).
- New `lnav_heading_direct` (default **1**): on every LNAV leg the plugin holds
  `override_nav_heading=1`, writes `nav_steer_deg_mag` as a **heading**
  (desired track + wind-correction angle + track damping), and skips FD roll so
  only one lateral controller commands roll. Released when LNAV drops out, the
  AP disengages, the sim pauses or the plugin is disabled.
- `lnav_heading_direct=0` restores the previous behaviour (straight legs pass
  through to the FF757; the override remains RF-only via
  `lnav_rf_nav_override`).
- Status note on straight legs reads `heading direct (override=1)`; the
  status window's `navOverride` reflects the plugin-held flag.

## 1.2.17 — 2026-11-07

Fixed straight legs being mistaken for RF arcs (ZULS "越飞越偏 / 误识别为RF").

- The exit-only RF fallback (added for snapshots that start at the active fix)
  matched any arc in the airport's procedure database whose exit fix happened
  to equal the leg's end fix.  On ZULS, LS428 and LS819 are RF exits in **other**
  SIDs, so straight legs such as LS516→LS428 and LS612→LS819 were annotated as
  arcs.  The aircraft then flew another procedure's circle and drifted away
  (`src=RF ARC` on a leg that the CDU shows as a plain TF leg).
- The fallback now runs **only when the snapshot has no usable entry fix**.
  If a valid entry fix exists but the pair is not an RF leg, the leg is left as
  a normal straight leg.

## 1.2.15 — 2026-11-07

RF arcs now use heading-direct guidance modelled on the 787 reference script.

- On RF arcs the plugin holds `sim/operation/override/override_nav_heading=1`
  every frame (the model clearing it each frame is normal; it is re-asserted)
  and writes `nav_steer_deg_mag` with a **heading**, not a track:
  `desired track + damp + WCA`, where `WCA = hdg - trk` and
  `damp = -0.35 x (trk - desired track)` clamped to ±10°.
- FD roll is not written while this mode is live.  1.2.12 wrote the override
  **and** FD roll (`override_flightdir_roll`) at the same time, replacing the
  nav controller's own roll loop with a ±4° nudge; that broken loop, plus the
  track-as-heading error, produced the abnormal circling.
- New `lnav_track_damp_gain` (0.35) and `lnav_track_damp_max_deg` (10) tune the
  damping.  `lnav_rf_nav_override=0` falls back to the ±4° FD roll path.
- Status note reads `RF arc: heading direct (override=1)`; the status window's
  `navOverride` now also reflects the plugin-held flag.

## 1.2.14 — 2026-11-07

Stopped the RF nav-override tug-of-war that produced abnormal circling.

- Log evidence from the reported flight: `RF arc: override_nav_heading=1`
  appeared **once per frame** while the status window still read
  `navOverride=0`, meaning the FF757 clears the flag every frame.  The plugin
  re-asserted it at 20 Hz, so X-Plane's nav controller and the model's own nav
  logic alternated - the aircraft rolled into a continuous turn.
- `lnav_rf_nav_override` now defaults to **0**.  Forcing the override is opt-in
  only; the ±4° RF FD-roll path (1.2.11 behaviour) is the default.
- When it is enabled, the plugin now watches whether its write survives.  If
  the model resets it three frames in a row, the plugin stops forcing it for
  that arc, restores the flag to 0 and logs "FD roll only" instead of fighting.
- While the override is actually live, the FD roll nudge is skipped so only one
  lateral controller is in command.

## 1.2.13 — 2026-11-07

Active-waypoint recognition follows CDU LEGS page 1 exactly.

- On the FF757 the **first line of LEGS page 1 is the next waypoint** (the one
  being flown to).  The reader now treats that row as authoritative in both
  directions, so an over-sequenced index is pulled back immediately instead of
  sticking until the FMS sequences again.  MOD/reference pages are ignored.
- The geometric sequencing fallback was over-advancing on short, tightly
  turning departures: "bearing to the fix opposes the leg course" flagged
  several nearby fixes as behind during the initial climb, which pushed the
  active index past LS606 (it reported LS612 while the CDU still showed
  LS606/2 NM).  It now only advances when the aircraft is genuinely **past the
  fix along the outbound leg**, measured as an along-track projection, and it
  still requires > 0.3 NM from the fix.

## 1.2.12 — 2026-11-07

RF arcs now take over the nav controller instead of only nudging roll.

- While an RF arc is tracked the plugin forces
  `sim/operation/override/override_nav_heading=1`.  Per X-Plane's own
  description ("override raw heading flown by nav (for GPS that fly arcs)"),
  the nav controller then flies the plugin's `nav_steer_deg_mag` target rather
  than the model's course, so the arc no longer depends on the ±4° roll nudge
  alone.  The flag is only taken when `nav_steer` was actually written, so the
  controller can never chase a stale target.
- The override is released the moment the arc ends or LNAV drops out, and is
  restored to 0 only if the plugin was the one that set it.  Pause, disable,
  stop, exception handling and menu toggles all release it too.
- New `lnav_rf_nav_override` (default 1) controls it.  Set 0 to leave the nav
  controller entirely to the model.
- Status note reads `RF arc: nav override=1` (or `RF arc: nav override + FD
  roll (max 4 deg)` when both are active).

## 1.2.11 — 2026-11-07

RF arcs get a small FD roll correction of their own.

- The FF757 leaves `override_nav_heading` at 0, so the nav target alone cannot
  hold a published RF radius and the model flies its polygonal version.  While
  the plugin is tracking an RF arc it now adds a roll correction to the FD roll
  baseline it already reads, limited to **±4°** and applied only on that leg.
- New `lnav_rf_fd_roll` (default 1) controls it; set 0 to leave roll entirely to
  the FF757.  The global `lnav_fd_roll` stays off by default, so no other leg is
  affected.
- Status note reads `RF arc FD roll (max 4 deg)` when the nudge is active.

## 1.2.10 — 2026-11-07

Fixes RF legs never activating because the CDU snapshot stayed on waypoint 0.

- The snapshot's active index now has a **geometric sequencing fallback**: while
  the active fix is clearly behind the aircraft (bearing to it opposes the leg
  course, and it is more than 0.3 NM away), the index advances.  Previously
  sequencing relied on Airnav distance/bearing or the visible LEGS page, so a
  CDU left on another page could leave the route pointing at the departure
  runway while the FMS had already reached LS608 — and an RF leg could never be
  reached.
- Applies only to CDU-derived routes and advances monotonically, so it cannot
  jump backwards or skip an active fix.

## 1.2.9 — 2026-11-07

RF geometry now comes from the FF757's own procedure database first.

- `Custom Data/STSFF/navdata/Proc/<ICAO>.txt` is parsed for RF rows:
  `RF,<fix>,<lat>,<lon>,<dir>,<centre>,<course>,<radius>`.  The direction field
  is the value behind the CDU's ARC LEFT (1) / ARC RIGHT (2), so the traced
  circle now matches the magenta path the FMS draws, including direction.
- FF757 data is preferred; X-Plane's CIFP remains the fallback for airports or
  cycles where the model has no procedure file.  Verified at ZULS: LS608 →
  R = 2.70 NM, right arc, 130.1°, centre LS016 from both sources.
- Parser unit tests cover the FF row format, block resets and the
  1 = left / 2 = right mapping.

## 1.2.8 — 2026-11-07

Stops LNAV from dropping to GPS CDI steering over transient events.

- The CDI cross-check now needs a **sustained** disagreement (~2 s / 40
  frames) before the route is rejected.  A single frame during a CDU rescan,
  a sequencing step, or a lagging FMS course no longer takes the route away.
  The note reports `route course differs from CDI; holding route`.
- FMS course anchoring only applies to differences of 8° or less.  A larger
  difference means the FMS is on another leg or procedure, and its course no
  longer overrides our own geometry.
- New `ROUTE HOLD`: when the route snapshot is momentarily unusable, the last
  route-based command (course, cross-track, distance) is held for ~1 s before
  the CDI fallback is allowed, so the aircraft keeps flying our path instead
  of switching sources several times a minute.

## 1.2.7 — 2026-11-07

Fixes RF arcs that were missed when their entry fix was absent from the
route snapshot (ZULS DEP28R, LS606 → LS608).

- The CDU LEGS cache starts at the active waypoint, so an RF leg can be
  active while the fix before it is missing.  `AnnotateRfArcs` now falls back
  to an **exit-only CIFP match** and recovers the entry coordinates and the
  centre from the CIFP row.  Verified offline with the real ZULS CIFP:
  LS608 active → R = 2.70 NM, right turn, 130.1°, centre LS016.
- `RouteLeg` carries the entry fix coordinates (`rfEntryId`, `rfEntryLat/Lon`,
  `rfEntryValid`), so guidance no longer needs the entry waypoint in the
  snapshot.
- The RF lead-in now targets the CIFP entry point and builds its inbound line
  from the arc's own entry tangent when no start fix exists, instead of
  falling back to a synthetic FMS course.  This removes the `ROUTE/SYNTH`
  path that produced the 4.25 NM phantom cross-track and the false
  `NAV UNABLE RNP`.

## 1.2.6 — 2026-11-07

Corrects the RF capture gate from 1.2.5: the FF757 cannot fly RF legs (its
LNAV chains straight segments), so 1.2.5's "hand the leg back until capture"
was wrong - it would just fly the arc as a polygon.

- The plugin now flies the **lead-in** itself: the inbound course to the arc
  entry fix, with no fly-by anticipation (the arc is tangent to the inbound
  course). The status note reads `RF arc lead-in to <fix>`.
- **The RF segment no longer references the FF757 FMS route at all.** On RNP
  legs the model's own route computation is unreliable, so neither the course
  anchoring nor the CDI course/distance validation runs on the lead-in, and
  the arc is captured from CIFP geometry alone (on the circle, at or past the
  entry radial). ANP(trk) therefore reflects our own path, not the model's.
- The arc is picked up at the entry radial when the aircraft is on the circle
  (1.5 NM band, 3 NM once tracking).
- Hand-back only remains for the genuine cases: RF disabled, or an arc whose
  geometry cannot be captured (off the circle past the entry).

## 1.2.5 — 2026-11-07

Fixes RF arcs being hijacked far before their entry, reported at ZULS
(EO28R RNAV departure).

- An RF leg becomes active many miles before its arc entry.  The plugin used
  to start tracking the tangent immediately, commanding a course 50-60 deg off
  the inbound leg (observed: 82 deg vs the FMS course of 33 deg), which looked
  like a turn deviation and inflated the cross-track to ~7 NM.
- RF tracking now only engages when the aircraft is actually on the circle
  (within 1.5 NM, 3 NM once tracking), at or past the entry radial.
- The arc's entry tangent must agree with the FMS/CDI course within 30 deg,
  so a CIFP row matched to the wrong procedure can no longer take over.
- The false `NAV UNABLE RNP` at that moment came from the bogus 6.92 NM
  cross-track feeding the ANP estimate; with the gate it is no longer sampled.

## 1.2.4 — 2026-11-06

Fixes the VNAV pitch tug-of-war during descent.

- The FF757's VNAV and the plugin write the same FD pitch dataref.  Because
  the plugin dropped to pass-through whenever a single frame looked level or
  the FD baseline read near zero, the two controllers alternated authority
  frame by frame (visible pitch oscillation in DES).
- New `vnav_priority` (default 1): the plugin latches pitch authority on the
  first frame with a valid vertical path and holds it until the path has been
  inactive for ~2 s.  The log records `VNAV pitch priority latched/released`,
  and the status notes show `plugin pitch priority`.
- While priority is held the plugin no longer chases the FF757's moving FD
  command: it keeps the reference captured at takeover and only re-centres it
  while its own correction is below 0.5 deg.  The near-zero-baseline
  pass-through guard is skipped in this state, since the zero is the plugin's
  own read-back.
- Set `vnav_priority=0` to restore FF757 priority.

## 1.2.3 — 2026-11-06

Fixes the remaining turn problem: a long leg with a small offset used to
command a large intercept and swing the aircraft.

- The leg course is now anchored on the **FMS/CDI course** when the two agree
  within 15°.  Our course is derived from resolved coordinates and can sit a
  degree off; over a 60 NM leg one degree became a ~1 NM phantom cross-track,
  which turned into a 21° intercept at 400 kt.  Re-anchoring the line through
  the fix removes both the phantom XTK and the false `NAV UNABLE RNP`.
- Direct homing at small offsets now uses the real distance to the fix
  (`atan(xtk / distance)`) instead of a 6 NM-clamped denominator, so the angle
  decays as the offset closes instead of holding ~12° 50 NM out.  The
  constant 30° capture now hands over only beyond `lnav_xtk_blend_nm`
  (blended over ±0.4× that value).
- The unused `lnav_intercept_distance_nm` / `lnav_capture_distance_nm` knobs
  are removed; `lnav_xtk_blend_nm` is now the single tuning point.
- New regression tests replay the reported leg (UU402→BOKIR, 305 KT IAS /
  400 KT GS): correction stays under 5° and the cross-track no longer inflates.

## 1.2.2 — 2026-11-06

Removes the last navdata file scan from the flight loop.

- The FF757 navdata is now read **once** per session into an in-memory index
  (~390,000 fixes, 16-byte records, about 6.3 MB), then every ident lookup is
  a binary search.  Measuring: index build 362 ms once at route load, 8 real
  fixes resolved in 0.001 ms afterwards, 0.000 ms per repeated lookup.
- `earth_fix.dat` stays lazy: it is opened only when a fix genuinely cannot be
  found in the FF757 navdata, and each such ident is searched at most once.
- Index size is hard-capped at 600,000 records (~9.6 MB) so memory stays well
  below the 10 MB budget.
- Status window label changed from `ANP=` to `ANP(trk)=`: the plugin measures
  track-keeping error against the active path, not the real ANP (the FMS's
  95% position-error estimate from GPS/IRS).

## 1.2.1 — 2026-11-06

Performance fix for the frame-rate drop reported with 1.2.0.

- `NavDatabase::resolve` now remembers every ident it has already searched
  (found or not).  Before, one unresolved ident made each route rebuild
  re-read the whole navdata set: Waypoints.txt 9.3 MB, Airports.txt 3.5 MB,
  Navaids.txt 0.8 MB and earth_fix.dat 14 MB.  Measured 340 ms per rebuild
  with the files cold, i.e. a guaranteed frame hitch every second; now
  0.0001 ms per call.
- The navdata scans now stop as soon as every requested ident has a
  candidate, so `earth_fix.dat` is only opened when the FF757 navdata really
  cannot resolve a fix.
- CIFP RF lookups cache "no arc for this fix pair" per session, and the six
  nearest airports are selected in one pass instead of sorting the whole
  airport list on every leg.
- `computeVnav` builds its status note with plain `snprintf`; the previous
  `std::to_string` concatenation allocated on every flight-loop frame.

## 1.2.0 — 2026-11-06

RF (constant-radius-to-fix) leg tracking.  The FF757 flies RF legs as a
polygon chain; the plugin now resolves the real arc from X-Plane's CIFP
procedure database and tracks the circle itself.

- New CIFP parser: RF rows (entry/exit fix, turn direction, radius, centre
  fix) are read from `Resources/default data/CIFP/<ICAO>.dat` (with
  `Custom Data/CIFP` overrides) for the airports nearest each route leg.
- Route legs matching an RF row are annotated with the arc geometry.  The
  centre fix (e.g. CFBRK) is resolved via the nav database, now extended with
  an `earth_fix.dat` fallback for computed procedure fixes; if that fails the
  centre is reconstructed from the entry fix, inbound course and radius.
- Guidance tracks the arc: desired course follows the tangent at the current
  radial plus a bounded radial correction back onto the circle; progress is
  unwrapped so arcs beyond 180 deg cannot wrap; the roll-out lead freezes the
  target on the outbound tangent exactly like fly-by turns.  Works for both
  rteData complex legs and CDU-synthesised straight legs.
- The status window shows RF progress (`RFarc=%`), and the log note reports
  radius, turn direction, degrees remaining and the bank angle the published
  radius needs at the current groundspeed (flagged when it exceeds
  `lnav_max_bank_deg`).
- RNP/ANP monitoring now also runs on RF legs, using the radial error as the
  lateral deviation (approach RNP 0.3 applies on final RF segments).
- New config key `lnav_rf_enabled` (default 1); set 0 to pass RF legs through
  to the FF757 like any other complex leg.
- VNAV speed-limit handling (FAR 250 KT / 10000 ft auto-enforcement +
  CDU-declared DECEL points).  Uses the Boeing 777 "1 NM per 10 KT slowdown"
  deceleration lead: when a speed target coincides with the next altitude
  target the descent VS is softened so the aircraft reaches the fix at the
  right speed instead of having to brake hard.  New config keys:
  `vnav_speed_limits_enabled` (default 1),
  `vnav_speed_decel_factor_nm_per_10kt` (default 1.0),
  `vnav_hard_250_below_ft` (default 10000).  DECEL also disables the 150 fpm
  FD-pass deadband (the softened VS IS the plan, not a residual error).
- Status window now shows the next speed limit, its distance, and the
  deceleration lead.

## 1.1.4 — 2026-11-06

Boeing-style course capture replaces the gain-based intercept, which was the
source of the "wild swing when cutting the course" complaints.

- |XTK| beyond `lnav_xtk_blend_nm` (default 2.5 NM) commands a constant
  intercept back to the course line - `lnav_max_intercept_deg` now defaults
  to 30 deg, the 777 value (config files holding the old 25 are migrated).
- Small offsets home direct to the fix, allowed up to
  `lnav_direct_intercept_deg` (default 45 deg).
- The two modes blend smoothly on |XTK| (smoothstep), so the capture
  transitions to 0 deg at the course without snapping.  The near-fix
  distance floor and the far-field capture-distance cap still apply to the
  homing angle.
- `lnav_gain` now only affects the CDI-only fallback path.

## 1.1.3 — 2026-11-06

LNAV overshoot fixes (observed in flight: the aircraft rolled out ~0.3 NM
right of the new course and the offset never converged).

- Roll-out lead: the target course is frozen on the outbound leg a few
  degrees before the tangent arc ends (default 3 deg,
  `lnav_rollout_lead_deg`).  The autopilot's own capture lag then levels the
  wings on course instead of carrying the turn past it.
- Long-range capture: the intercept denominator is now clamped to
  [interceptDistance, captureDistance] instead of growing with the distance
  to the fix.  A 0.3 NM offset 50 NM out used to command 0.2 deg and never
  closed; with `lnav_capture_distance_nm=6` it commands a real intercept and
  converges within roughly 10 NM.  Near-fix behaviour is unchanged (the 1.5
  NM floor still prevents last-second turns).

## 1.1.2 — 2026-11-06

RNP / ANP monitoring (Boeing 777 FMC logic).

- The plugin now estimates ANP (actual navigation performance) as a 95%
  containment proxy: twice the low-passed mean |cross-track| while route-based
  LNAV is active.
- RNP is selected automatically by flight phase: enroute 2.0 NM, terminal
  1.0 NM within 30 NM of the destination (the AC 91-006 alerting boundary),
  approach 0.3 NM on the final segment. `rnp_nm` overrides it for a specific
  procedure; `rnp_enabled=0` turns the feature off.
- When ANP exceeds RNP for ~2 s, the status window shows `NAV UNABLE RNP` in
  amber/red and the event is written to Log.txt; the alert clears only after
  ANP is back below 80 % of RNP (hysteresis), mirroring the 777 FMC caution.
  The alert is advisory only - steering is never degraded by it.

## 1.1.1 — 2026-11-05

LNAV turn-geometry fixes after flight testing (overshoot and corner cutting).

- Turn anticipation now starts at the exact tangent point by default
  (`lnav_turn_lead_factor=1.0`, was 1.35). The old default rolled in 35 %
  early, cut the corner and forced a longer bank on roll-out, which showed up
  as an overshoot. Existing configs holding the legacy 1.35 value are migrated
  once to 1.0.
- The cross-track intercept is now computed per leg: the next leg's cross-track
  is divided by the distance to *its* fix (new `lnav_intercept_distance_nm`,
  default 1.5 NM), not by the distance to the current fix. That removed the
  25°-clamped last-second turn at the corner.
- Intercept angles near a fix are floored by `lnav_intercept_distance_nm`, so
  the `atan2` term can no longer explode in the last mile.
- LNAV now flies the fly-by turn as a real tangent arc, the way a 757/767 FMC
  does: radius `R = V²/(g·tan φ)` (400 kt at 25° ≈ 5 NM), turn starts
  `R·tan(Δ/2)` before the fix, and the arc centre sits `R` inside the inbound
  course measured from that tangent point. The previous ramp used the straight
  distance to the fix, which shrinks and then grows again inside a fly-by turn:
  that is what un-turned the target on roll-out and overshot.
- Corner cutting fix: the arc centre was placed `R` inside the *fix*, which
  makes the circle tangent to the inbound leg at the fix. The aircraft then
  reached "the end of the arc" while still `R·tan(Δ/2)` miles short, so LNAV
  rolled onto the outbound course at the tangent point and cut the corner.
  The centre is now built from the tangent point, and the arc is measured by
  the bearing seen from that centre instead of a chord, so a lateral offset no
  longer reads as a turn already half flown.
- The turn now starts on the remaining distance *along the leg*, not on the
  straight distance to the fix, so a cross-track offset cannot trigger it early.
  The arc stays tangent-course only, without stacking a cross-track intercept
  on top of the turn command.
- Passing a fix without a sequence no longer un-turns the target (a bearing test
  detects that the fix is behind the aircraft, also for synthetic inbound legs).
- The status window now names the detected VNAV submode (`SPD` / `PTH`, matching
  the PFD FMA) and labels hands-off states `STBY` instead of `PASS`, so a VNAV
  PTH hold at the MCP altitude no longer looks like a detection failure.

## 1.1.0 — 2026-11-01

Route-scanning and VNAV correctness fixes found in live flight testing.

- Fixed the CDU LEGS-page altitude parser. The FF757 prints course/distance on
  the line above a waypoint and the speed/altitude estimate on the waypoint
  line itself (`EKIMU  .806/FL315`). The old parser read the course as an
  altitude (`336` → 33600 ft, `010` → 1000 ft) and swapped speed/altitude in
  constraints. Route altitudes now match the CDU (FL315, FL329, FL197, FL341).
- VNAV SPD/climb now passes the FF757 pitch command through unchanged by
  default (`vnav_augment_speed_mode=0`); injecting a vertical-path correction
  into a mode that holds speed with pitch broke speed hold.
- The MCP selected altitude is read from `757Avionics/ap/alt_act` (falling
  back to `sim/cockpit/autopilot/altitude`) and respected as a climb ceiling /
  descent floor. A route constraint below the selected altitude no longer
  commands a descent during a level-off (`MCP HOLD`).
- VNAV never initiates a vertical path while the aircraft is level, and never
  fights an existing vertical direction; it only assists a path already being
  flown (`FF757 OWNS VS`). Level-off, MCP hold, VNAV SPD and no-path cases all
  pass the FF757 pitch command through instead of writing a smoothed value.
- Added a 150 fpm vertical-speed-error deadband: small corrections no longer
  write FD pitch, removing a feedback path that produced a visible pitch/AoA
  porpoising oscillation and let speed run away.
- Any established climb (VS > +300 fpm) is treated as VNAV SPD speed mode even
  if the FF757 phase label lags, so no path correction is injected into the
  speed loop.
- CDU scans now run periodically in the air as well as on the ground
  (`cdu_rescan_interval_s=45` default). The visible LEGS page is compared with
  the cache every 0.5 s, so an altitude/leg edit triggers an early rescan.
- Fixed a scanner deadlock: after the 20 s timeout in `Restore`, the state
  machine could stay in `Restore` forever and the CDU cache never refreshed.
  There is now a 25 s overall limit plus an 8 s restore limit, page stalls are
  detected after eight key presses, and a partial scan never overwrites a
  complete cache.
- Active waypoint is now synchronised from the FF757's own `AirnavDis` +
  `AirnavBrg` every 0.5 s. Matching distance and bearing against the cached
  route can jump several legs and works while the CDU is left on a page other
  than LEGS page 1. This fixes LNAV falling back to GPS-CDI steering after
  passing a fix (for example after PIKAS).
- Added `LNAV authority` / `VNAV authority` log lines that fire only when the
  guidance source changes, so a CDI fallback or a pitch pass-through is visible
  without dumping every frame.
- Diagnostics now report the CDU scan state, cached leg/page counts, VNAV
  speed mode and the selected MCP altitude.

## 1.0.0 — 2026-11-01

Initial experimental release.

- Separate XPLM plugin; no SASL or aircraft-file modifications.
- FF757 route reader with best-effort undocumented dataref binding.
- CDU LEGS-page route fallback for builds that do not expose the private
  `rteData` tree: the right CDU is preferred, pages are read through the
  `1-sim/cduL|R/display/*` character grids, waypoint coordinates are resolved
  from the FF757 navdata, and the CDU is returned to its original page.
- Published `757lvnv/route_source` (0 none, 1 `rteData`, 2 CDU LEGS).
- LNAV geometry is now computed from the scanned route when a CDU rescan
  starts at the active waypoint: the previous scan's inbound fix is preserved,
  and otherwise a synthetic inbound course is derived from the FF757 desired
  track so cross-track/turn anticipation stay route-based.
- CDU scanning is driven by **visible page-content changes** (default) with no
  periodic timer (`cdu_periodic_rescan=0`, `cdu_rescan_interval_s=0`). The same
  page content is never rescanned twice; edits on a MOD page are scanned once
  but the previous ACT cache is kept until EXEC makes the route active.
- Optional `cdu_scan_on_exec_only=1` keeps the MOD → ACT (EXEC) gate for users
  who do not want MOD-page content scans. The FF757's CDU EXEC input dataref is
  not updated by physical CDU clicks, so the page title is the usable signal.
- `Dump diagnostics` no longer starts a route scan; `Rescan CDU route` remains
  the explicit manual trigger.
- VNAV SPD/PTH detection no longer treats pitch mode 5 as unconditionally
  `VNAV SPD`. Mode 5 is observed with both `VNAV SPD` and `VNAV PTH`; SPD is now
  inferred from `vnav_phase` 0–2 and actual climbing vertical speed. This fixes
  the status staying at `VNAV SPD PASS` after the FMA changed to `VNAV PTH`.
- Route snapshots are re-written to the log whenever a rescan changes the
  route shape.
- Fixed the legacy config migration, which disabled the observed VNAV pitch
  mode 6 (`vnav_pitch_mode_b=-1`); it now migrates to `6`.
- Added a third VNAV pitch-mode slot (`vnav_pitch_mode_c=5`) for the observed
  `VNAV SPD` mode, alongside `0` (early climb) and `6` (`VNAV PTH`).
- Route validation against the FF757 GPS CDI.
- LNAV course tracking, cross-track interception, and fly-by turn anticipation
  written through `sim/cockpit/autopilot/nav_steer_deg_mag`.
- VNAV vertical-path correction from route altitude constraints / `vtk`,
  blended into the legacy FD pitch with `override_flightdir_ptch`.
- FD pitch low-pass smoothing and rate limiting.
- Mode detection and safety gating for AP, LNAV, VNAV, ground, pause, and
  invalid data.
- Status window, menu, commands, published datarefs, persistent config.
- Windows/macOS/Linux CMake build and GitHub Actions workflow.
- Unit tests for geodesy, LNAV, turn anticipation, CDI fallback, and VNAV.
