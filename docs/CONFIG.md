# Configuration

The config file is created at:

```
X-Plane 12/Output/preferences/757LVNAVPlus.cfg
```

Delete it to restore defaults. After editing, use **Plugins → 757 LNAV/VNAV
Plus → Reload config** (or restart X-Plane).

## Full default file

```ini
# 757 LNAV/VNAV Plus configuration
# Delete this file to restore defaults.

enabled=1
enable_lnav=1
enable_vnav=1
enable_vnav_smoothing=1
enable_lnav_fd_roll=0

lnav_gain=0.65
lnav_max_intercept_deg=30
lnav_direct_intercept_deg=45
lnav_xtk_blend_nm=2.5
lnav_turn_lead_factor=1.4
lnav_max_bank_deg=25
lnav_turn_bank_deg=17
lnav_turn_bank_low_kt=180
lnav_turn_bank_high_kt=260
lnav_turn_bank_high_deg=18
lnav_turn_latch=1
lnav_max_course_error_deg=60
lnav_rollout_lead_deg=4.0
lnav_rf_enabled=1
lnav_rf_fd_roll=1
lnav_rf_nav_override=1
lnav_heading_direct=1
lnav_force_cdi=0
lnav_l1_factor=1.6
lnav_l1_max_deg=8
lnav_track_damp_gain=0.35
lnav_track_damp_max_deg=10
rnp_enabled=1
rnp_nm=0
lnav_min_speed_kts=60
lnav_min_distance_nm=0.05
lnav_roll_gain=0.25
lnav_max_roll_correction_deg=4
lnav_roll_rate_limit_deg_s=3
lnav_roll_smoothing_tau_s=0.1
lnav_bank_direct=1
lnav_bank_k_track=1.4
lnav_bank_k_xtk=0.8
lnav_bank_max_deg=25
lnav_bank_rate_deg_s=6
lnav_bank_deadband_deg=0.5
lnav_bank_deadband_nm=0.02
lnav_bank_filter_tau_s=0.08
lnav_bank_track_rate_damp=0.5

vnav_vs_gain=1.2
vnav_accel_gain=0.0015
vnav_max_correction_deg=2.5
vnav_rate_limit_deg_s=3
vnav_smoothing_tau_s=0.1
vnav_max_vs_fpm=4000
vnav_min_distance_nm=0.3
vnav_max_alt_delta_ft=50000
vnav_augment_speed_mode=0
vnav_respect_selected_alt=1
vnav_priority=1
vnav_speed_limits_enabled=1
vnav_speed_decel_factor_nm_per_10kt=1
vnav_hard_250_below_ft=10000
vnav_path_profile=0
vnav_path_angle_deg=3
vnav_path_dev_gain=0.6
vnav_path_tau_min=1.5

cdu_rescan_interval_s=0
cdu_periodic_rescan=0
cdu_scan_on_exec_only=0
cifp_procedure_route=1

lnav_roll_mode=2
vnav_pitch_mode_a=0
vnav_pitch_mode_b=6
vnav_pitch_mode_c=5
ap_cmd_mode=1
lnav_wide_mode=0
force_lnav=0
force_vnav=0
debug=0
```

## Tuning guide

### LNAV

| Key | Meaning | Tuning |
| --- | --- | --- |
| `lnav_gain` | Cross-track gain, CDI-only fallback only | Route mode uses the Boeing capture model below |
| `lnav_max_intercept_deg` | Constant intercept while well off course | 30° default (777 value). Applies when |XTK| ≥ `lnav_xtk_blend_nm` |
| `lnav_direct_intercept_deg` | Cap for direct-to-fix homing at small |XTK| | 45° default. Small offsets home to the fix instead of re-intercepting the line |
| `lnav_xtk_blend_nm` | Cross-track at which the small-offset homing hands over to the constant 30° capture | 2.5 nm default. Below it the aircraft flies at the fix (angle = atan(offset/distance), decaying as the offset closes); above it the constant capture applies, blended over ±0.4× this value. Raise it if long legs still show an early swing |
| `lnav_turn_lead_factor` | Scales the fly-by arc radius (turn start lead) | **1.4 default**. 1.0 = steady arc at the scheduled fly-by bank, tangent to both legs. >1 flies a wider, shallower arc that starts earlier but still rolls out tangent (no built-in cross-track, no post-turn over-correction); <1 flies a tighter, steeper arc that starts later |
| `lnav_max_bank_deg` | Bank used to compute turn radius | Match your normal LNAV bank limit (25° default) |
| `lnav_turn_bank_deg` | Bank assumed for fly-by corner anticipation only | **17° default**. The FF757's LNAV usually rolls to about 15–18° at cruise speed while `lnav_max_bank_deg` (25°) remains the bank-limit value used by RF arcs. Using 25° for the fly-by radius started the turn ~1.7 NM early at 400 KT, so the aircraft cut inside the new course and then overshot the following corner. The value is scheduled towards `lnav_turn_bank_high_deg` as speed rises |
| `lnav_turn_bank_low_kt` | Groundspeed at/below which `lnav_turn_bank_deg` is used | 180 kt default |
| `lnav_turn_bank_high_kt` | Groundspeed at/above which `lnav_turn_bank_high_deg` is used | 260 kt default |
| `lnav_turn_bank_high_deg` | Bank assumed at high speed | **18° default**. The AFDS reduces its bank limit with airspeed (AUTO 15–25° by TAS). Raise only if your aircraft is observed holding a steeper LNAV bank at cruise speed; a value above the real limit makes the fly-by lead too short and the turn overshoot |
| `lnav_turn_latch` | Hold the previous leg while the FMS has sequenced early | **1 default**. The FF757 sequences to the next leg up to a minute before the fix at high speed. Following the new leg at once made the plugin start the turn many miles early and cut the corner. The latch keeps the previous leg's fly-by arc in charge until the shared fix is passed; the latch is sticky across a second early sequence. **RF legs bypass the latch entirely**: no RF leg is latched, and a pre-RF latch is dropped when an RF leg is between it and the active leg. Set 0 to follow the FMS-active leg immediately (old behaviour) |
| `lnav_max_course_error_deg` | Hard course-error clamp | 60° default; prevents extreme commands |
| `lnav_rollout_lead_deg` | Degrees of arc completed early before the target freezes on the outbound course | **4.0° default**. If roll-out still overshoots, raise it; if the aircraft straightens visibly early and drifts outside, lower it |
| `lnav_rf_enabled` | RF (constant-radius-to-fix) leg tracking from the X-Plane CIFP database | 1 default. RF legs (e.g. ZULS RNAV RNP departures) are flown as true arcs instead of the FF757's polygonal approximation. Coordinates come from CIFP + the nav database; the FF757 `Proc` file is not used for RF. Set 0 to pass RF legs through like any other complex leg |
| `lnav_rf_fd_roll` | Small FD roll correction on RF arcs only | **1 default**. The FF757 often keeps `override_nav_heading=0`, so the nav target cannot hold the radius; this adds up to ±4° of roll while an RF arc is tracked. No other leg is affected (global `lnav_fd_roll` stays 0). Set 0 to leave roll fully to the model |
| `lnav_rf_nav_override` | Heading-direct RF guidance: hold `sim/operation/override/override_nav_heading=1` on RF arcs | **1 default**. The nav controller flies the plugin's `nav_steer_deg_mag`, converted from desired track to heading with the wind-correction angle (`hdg - trk`) plus track damping - the same command shape as the 787 reference script. The FF757 clears the flag every frame, so the plugin re-asserts it each frame (normal, not a failure). FD roll is skipped while this is live, so only one lateral controller commands roll. Set 0 to use the `±4°` FD roll nudge instead (when `lnav_heading_direct=0`) |
| `lnav_heading_direct` | Heading-direct guidance on **all** LNAV legs | **1 default**. Every active LNAV leg holds `override_nav_heading=1` and writes `nav_steer_deg_mag` as a heading (track + WCA + damping), so straight legs are actively flown instead of only monitored; FD roll is skipped while live. Released when LNAV drops out, AP disengages, the sim pauses or the plugin is disabled. Set 0 to hand straight legs back to the FF757 and keep the override RF-only |
| `lnav_force_cdi` | Force the GPS CDI as the LNAV source | 0 default. When 1 the parsed route is ignored and the plugin tracks the FF757 GPS CDI (same math as the automatic fallback). The status window shows `src=GPS CDI` and the note `GPS CDI source (forced)`. Toggle in flight with the menu item **LNAV source: GPS CDI** or the command `757lvnv/toggle_cdi_source` |
| `lnav_l1_factor` | L1 look-ahead cross-track term on straight legs | 1.6 default. Adds the difference between `atan(xtk / L1)` (L1 = factor × turn radius, 0.5–8 NM) and the base `atan(xtk / distance-to-fix)`, clamped to ±`lnav_l1_max_deg`, so a small steady offset (0.15 NM on a 28 NM leg) closes in under a minute. At 1.6 the L1 cap is reached above ~400 KT, giving about 1° for a 0.15 NM offset; lower values correct harder, 0 disables. RF arcs are excluded. Large offsets still use the 30° Boeing capture |
| `lnav_l1_max_deg` | Cap on the extra L1 correction | **8° default**. 4° saturated after a high-speed turn with a 5–6 NM overshoot while the 30° base intercept could not close it before the next fix; 8° gives a firmer post-turn capture without affecting small offsets (where the term is far below the cap). Lower it if straight legs S-turn |
| `lnav_track_damp_gain` | Track-error damping gain in heading-direct RF mode | 0.35 default. `damp = -gain × (actual track - desired track)`; damps the overshoot/oscillation of the arc capture |
| `lnav_track_damp_max_deg` | Damping limit | 10° default. Raise only if the arc capture still oscillates; too high makes the turn sluggish |
| `rnp_enabled` | RNP/ANP monitoring (777-style) | 1 default. The status window shows RNP/ANP and raises `NAV UNABLE RNP` when the estimate exceeds the requirement |
| `rnp_nm` | Manual RNP override | 0 = automatic by phase (enroute 2.0, terminal 1.0 within 30 NM of the destination, approach 0.3 on final). Set e.g. 0.3 for an RNP AR procedure |
| `lnav_min_speed_kts` | Below this, LNAV is idle | Avoid taxi/ground guidance |
| `lnav_min_distance_nm` | CDI-only minimum distance | Prevents chasing a sequenced fix |
| `enable_lnav_fd_roll` | Enable the experimental FD-roll bridge | 0 default; can also be toggled from the menu `LNAV FD roll (experimental)`. Turn on only after a controlled flight test |
| `lnav_roll_gain` | Bank correction per degree of improved-course error | 0.25 default; lower for gentler FD roll blending |
| `lnav_max_roll_correction_deg` | Hard bank-correction limit | 4° default; do not exceed 6° without flight testing |
| `lnav_roll_rate_limit_deg_s` | FD roll correction slew rate | 3°/s default |
| `lnav_roll_smoothing_tau_s` | FD roll baseline low-pass | 0.10 s default |
| `lnav_bank_direct` | Direct FD bank command (RNAV1) | **1 default**. Writes an absolute FD roll target from track error + cross-track instead of a nav_steer heading. This keeps the bank up through a turn instead of rolling out early. Fly-by/RF feed-forward is used only when its sign agrees with the current target-course error and course trend (`ff=1` in `LNAV servo`; `ff=0` means it was rejected). Requires the legacy FD roll dataref to be writable; otherwise it falls back to heading-direct. Toggle with **LNAV bank direct (RNAV1)** |
| `lnav_bank_k_track` | Bank per degree of track error | 1.4 default. Raise for a more aggressive turn (25° cap), lower if the aircraft S-turns |
| `lnav_bank_k_xtk` | Bank per degree of cross-track look-ahead angle | 0.8 default. Look-ahead is `0.5 × distance` clamped 1.5–5 NM |
| `lnav_bank_max_deg` | Direct-bank command limit | 25° default; the FF757 AP's own bank limiter still applies |
| `lnav_bank_rate_deg_s` | Direct-bank command slew rate | 6°/s default. Raise if the FD roll target lags the turn (the AP's own roll rate is the final limit); lower if the roll is too abrupt |
| `lnav_bank_deadband_deg` | Track-error deadband | 0.5° default; below this, and within the cross-track deadband, the bank target is zero to avoid chasing turbulence |
| `lnav_bank_deadband_nm` | Cross-track deadband | 0.02 NM default |
| `lnav_bank_filter_tau_s` | Direct-bank command low-pass | 0.08 s default; raise to 0.15–0.3 for smoother tracking in continuous turbulence, lower to 0.05 for crisper response |
| `lnav_bank_track_rate_damp` | Track-rate damping | 0.5 default (degrees of bank per deg/s of track rate, capped at 6°). Trims bank as the turn rate develops so a large capture does not hold 25° past the course; raise to 1.2–1.5 for more damping, 0 to disable |

### VNAV

| Key | Meaning | Tuning |
| --- | --- | --- |
| `vnav_vs_gain` | Pitch correction per 1000 fpm of VS error | 1.2 default; lower to 0.8–1.0 for gentler path capture |
| `vnav_accel_gain` | Vertical-acceleration damping | 0.0015 default; increase to 0.003 if VNAV porpoises |
| `vnav_max_correction_deg` | Hard pitch correction limit | 2.5° default; do not exceed 4–5° without flight testing |
| `vnav_rate_limit_deg_s` | Max correction slew rate | 3°/s default |
| `vnav_smoothing_tau_s` | Baseline FD pitch low-pass time constant | 0.1 s; increase for smoother but laggier response |
| `vnav_max_vs_fpm` | Required-VS clamp | 4000 fpm default |
| `vnav_min_distance_nm` | Do not use path data inside this distance | 0.3 nm default |
| `vnav_max_alt_delta_ft` | Hard cap for implausible altitude constraints | 50000 ft default; also scales with distance to the fix (8000 ft minimum, 1200 ft/nm) |
| `vnav_augment_speed_mode` | Allow path corrections while the FF757 is in VNAV SPD | **0 default**. VNAV SPD holds speed with pitch; a path correction there fights the speed loop. Set to 1 only for flight testing |
| `vnav_respect_selected_alt` | Treat the MCP altitude as a climb ceiling / descent floor | 1 default. Prevents the plugin from descending past a level-off (for example when 34100 ft is selected) |
| `vnav_priority` | Plugin holds VNAV pitch authority while its vertical path is valid | **1 default**. The FF757's VNAV and the plugin write the same FD pitch dataref; without the latch they alternate during DES (pitch tug-of-war). The plugin latches on the first valid path frame and releases only after ~2 s of inactivity. Set 0 to give the FF757 priority |
| `vnav_speed_limits_enabled` | Speed-limit handling (DECEL points + FAR 250/10000) | **1 default**. Set 0 to disable both |
| `vnav_speed_decel_factor_nm_per_10kt` | Deceleration lead: NM per 10 KT of slowdown | **1.0 default** (matches Boeing 777). A heavier aircraft can use 1.1–1.2; 0 disables the lead (forces the speed to be met exactly at the fix) |
| `vnav_hard_250_below_ft` | FAR 250 KT ceiling altitude | **10000 ft default**. 0 disables the auto-enforcement |
| `vnav_path_profile` | Zibo/777-style vertical profile | **0 default (opt-in)**. Builds one continuous idle descent path backwards from the last altitude constraint (E/D), with every constraint as a breakpoint; pitch follows the local gradient plus path deviation. When 0, or when the route has no usable descent (climb, no constraints, implausible gradient), the legacy next-altitude target logic is used unchanged |
| `vnav_path_angle_deg` | Nominal idle path angle between constraints | **3.0° default** (≈318 ft/NM). Range 1–6° |
| `vnav_path_dev_gain` | Legacy extra fpm per foot of path deviation | **0.6 default**, used only when `vnav_path_tau_min` is 0. Positive deviation (above path) adds descent; negative (below) reduces it |
| `vnav_path_tau_min` | Path re-capture time constant τ | **1.5 min default**. Implements `ROD_cmd = ROD_path + (h_actual − h_path) / τ`, matching `b757_vnav_descent.py`; 1.5 min gives 0.667 fpm per foot. Use 1.0–2.0 for a firmer/gentler capture; 0 falls back to the legacy gain |

**A/B altitude qualifiers:** `A` is a ceiling — the aircraft may not go above the displayed altitude +200 ft; `B` is a floor — it may not go below the displayed altitude −200 ft. A satisfied boundary is skipped; otherwise the displayed altitude is the target. The ±200 ft margin is fixed.

### Route cache

| Key | Meaning | Tuning |
| --- | --- | --- |
| `cdu_scan_on_exec_only` | Scan only an executed route | 0 default: scan once whenever the visible LEGS page content changes. Set to 1 to wait for `ACT RTE` (MOD → ACT) and skip MOD-page content changes |
| `cifp_procedure_route` | Merge the detected CIFP departure into the FMS route | **1 default**. The active SID is detected by matching the route's first fixes against the nearest airport's CIFP SIDs (60 NM); a route starting mid-procedure may match with the last two SID fixes. The procedure/RF/resolved-coordinate prefix joins the FMS route at the first common fix. Runway thresholds are not in CIFP, so the first departure leg may start at the first resolved fix. Set 0 to use the raw CDU/rteData route |
| `cdu_periodic_rescan` | Enable the periodic rescan timer | 0 default. The default trigger is page-content changes only; set to 1 with a non-zero interval to add periodic rescans |
| `cdu_rescan_interval_s` | Periodic rescan interval | Only used when `cdu_periodic_rescan=1`. 0 default; set 5–600 |

The scanner never replaces a complete cached route with a partial scan. Every
scan writes one `CDU scan begin` / `CDU scan done` line to
`Output/757LVNAVPlus.log`, so a stalled or periodic scan is visible in the log.

### FF757 mode codes

The FF757 avionics binary exposes these as enums whose numeric values are not
documented. The defaults below are **observed from a live FF757 v2 build**
with the FMA showing `LNAV`, `VNAV SPD`/`VNAV PTH`, `CMD`:

- AP: `CMD=1` (observed)
- lateral: `LNAV=2` (observed)
- vertical: pitch modes `0`, `5`, and `6` observed. The pitch enum only
  indicates that VNAV is engaged; it does not split SPD from PTH. Mode `5` has
  been observed with an FMA showing both `VNAV SPD` (climb phase) and
  `VNAV PTH` (phase 3, level/descent path). The plugin infers the split from
  `vnav_phase` (0–2 = climb/SPD, 3+ = path) and actual vertical speed. All
  three slots are enabled by default (`vnav_pitch_mode_a=0`, `_b=6`, `_c=5`).
  `HDG`/`ALT` values are not required for normal LNAV/VNAV operation.

If the status window shows different raw values on your build, change:

| Key | Default | Meaning |
| --- | --- | --- |
| `lnav_roll_mode` | 2 | Roll-mode enum for LNAV (observed) |
| `vnav_pitch_mode_a` | 0 | First VNAV engagement slot (observed in the initial climb) |
| `vnav_pitch_mode_b` | 6 | Second VNAV engagement slot |
| `vnav_pitch_mode_c` | 5 | Third VNAV engagement slot (observed in both `VNAV SPD` and `VNAV PTH`) |
| `ap_cmd_mode` | 1 | AP mode enum for CMD (observed) |
| `lnav_wide_mode` | 0 | If 1, every non-zero roll mode is treated as LNAV (debug only) |
| `force_lnav` | 0 | Bypass the LNAV mode gate (debug only; writes may be ignored) |
| `force_vnav` | 0 | Bypass the VNAV mode gate (debug only) |
| `debug` | 0 | Write extra lines to `Output/757LVNAVPlus.log` |

Set a VNAV pitch-mode slot to `-1` to disable it if your build uses a
different value.

**LNAV mode gate.** When the FF757 publishes `roll_mode_engaged`, the plugin
requires it to equal `lnav_roll_mode` (default 2, observed LNAV). This prevents
it from fighting a localizer or rollout mode. If your build uses a different
LNAV enum value, change `lnav_roll_mode`; `lnav_wide_mode=1` treats every
non-zero roll mode as LNAV and is a diagnostic fallback, not the recommended
setting.

The FF757 build observed here does **not** set `override_nav_heading` in
LNAV. The plugin therefore has two LNAV output paths:

1. if `override_nav_heading=1`, write the improved `nav_steer_deg_mag`;
2. **only if `enable_lnav_fd_roll=1`**, add a small bank correction to the FD
   roll (`flight_director_roll` legacy + cockpit2 if writable). The FD-roll
   bridge is off by default because some FF757 states report FD roll 0; writing
   a bank there can start an unwanted turn. When enabled, the plugin only
   blends into a bank the FF757 is already commanding (|FD roll| ≥ 2°).

VNAV uses the pitch-mode enum because there is no equivalent public "override"
gate for vertical guidance.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| Status: `FF avionics datarefs: missing` | Is this the FF757? Is `757767Avionics` loaded? Check `Log.txt`. |
| Status: `Route not valid yet` | Load an active FMS route and wait one second. |
| `route datarefs: none` | The private route layout changed; LNAV falls back to GPS CDI. |
| Route never rescans | Check `Output/757LVNAVPlus.log` for `CDU scan begin` / `CDU scan done`. A LEGS page must be visible on one CDU. With `cdu_scan_on_exec_only=1` the scan runs once after EXEC (`MOD RTE` → `ACT RTE`); while the page shows `MOD RTE` it waits. Use the menu `Rescan CDU route` to force one. |
| `Rescan CDU route` does nothing | Look for `CDU scan queued` in the log. If the CDU is not showing a LEGS page, the plugin reports `CDU is not showing a LEGS page`; open LEGS on the right CDU. If the log shows `CDU scan timeout`, the page keys were not accepted; try the menu rescan again or check `757Avionics/CDU2/prev_page`/`next_page`. |
| LNAV falls back to `GPS CDI` after a fix | The active waypoint is resynced from `AirnavDis`/`AirnavBrg` every 0.5 s. Check the `LNAV authority` line; `CDU active sync: old -> new` should appear around sequence. If no sync line appears, `757Avionics/fms/AirnavBrg` may be missing and only the one-step fallback is active. |
| Route cache stays at 24 legs / old altitudes | The log now prints a `FF757 route begin` block whenever the route content changes. If it never updates, check `CDU scan note` in the log. A partial scan is rejected and the complete cache is kept. |
| VNAV SPD does not hold speed | `vnav_augment_speed_mode` must stay `0`; the plugin passes pitch through in VNAV SPD/climb. Check the status note `VNAV SPD holds speed with pitch; path correction suppressed`. |
| Pitch / AoA oscillates after VNAV engages | The status source should be `VNAV SPD PASS`, `MCP HOLD`, `ALT HOLD`, `ROUTE HOLD`, `FF757 OWNS VS`, `FD PASS` or `VNAV PASS`; all of these write **nothing**. Only `ROUTE PROFILE`/`ROUTE/MCP`/`VTK` write FD pitch, and only with a VS error above 150 fpm. If it still oscillates, set `enable_vnav=0` to confirm the FF757 alone is stable. |
| Overspeed in VNAV | Check that the plugin source is not `ROUTE PROFILE` during a level-off. `MCP HOLD`/`ALT HOLD`/`FF757 OWNS VS` mean the plugin is not commanding a descent. If `selAlt=0`, the MCP altitude was not read and the clamp is inactive. |
| Still descending with 34100 ft selected | The MCP clamp should report `MCP HOLD`. Check the VNAV target/source in the status window; `selAlt=0` means the MCP altitude could not be read. |
| LNAV writes but the aircraft does not turn | Check `override_nav_heading` in the status window. If it is 0, the FF757 is not in nav mode. |
| VNAV `written=0` | Check `override_flightdir_ptch` and whether the legacy FD pitch is writable. Some builds may use a different servo path. |
| Status note `cockpit2 FD read-only; legacy FD path` | The probe could not make the cockpit2 FD value stick. Legacy FD pitch is still written; if the aircraft uses only cockpit2, VNAV has no authority on that build. |
| Cuts the turn / rolls in too early | Lower `lnav_turn_lead_factor` (1.0 is the tangent point; 0.9 rolls in slightly later). Check that `lnav_max_bank_deg` matches the aircraft's bank limit. |
| Overshoots the turn or the new course | Raise `lnav_turn_lead_factor` slightly (1.0–1.2) or `lnav_rollout_lead_deg`. |
| Swings early on a long straight leg | Check the status note for `course from FMS`; if absent, the FMS course disagrees by more than 15° and the leg geometry is used. Raise `lnav_xtk_blend_nm` to delay the 30° capture further. |
| S-turns on a straight leg | Decrease `lnav_max_intercept_deg` (CDI-only: decrease `lnav_gain`). |
| VNAV porpoises | Increase `vnav_accel_gain`, decrease `vnav_vs_gain`, or increase `vnav_smoothing_tau_s`. |
| VNAV never engages | Look at the raw `pitch_mode` in the status window and add it to `vnav_pitch_mode_a/b/c` (observed VNAV values: 0, 5, 6). |

When reporting an issue, include:

1. the full status-window text;
2. the `[757LVNAV+]` lines from `Output/Log.txt`;
3. `Output/757LVNAVPlus.log`;
4. the FF757 variant and X-Plane version.
