# Configuration

The config file is created at:

```
X-Plane 12/Output/preferences/757LVNAVPlus.cfg
```

Delete it to restore defaults. After editing, use **Plugins → 757 LNAV/VNAV
Plus → Reload config** (or restart X-Plane).

## Custom navdata paths (1.2.113 `+navpaths`)

The GNS430 text data may be installed in either location; the first complete set
is used as one unit (Waypoints, Navaids, Airports, Proc, cycle_info):

```
Custom Data/STSFF/navdata/    (FF757, preferred)
Custom Data/GNS430/navdata/   (standard X-Plane GNS430 fallback)
```

Native X-Plane data is read from `Custom Data/CIFP/<ICAO>.dat` (default
fallback `Resources/default data/CIFP`) and from `Custom Data/earth_fix.dat`
(fallback `Resources/default data/earth_fix.dat`).  CIFP procedure airport
matching also falls back to the selected GNS430 `Airports.txt`.
At startup the log shows both the selected cycle source (`[FF757 STSFF]`,
`[GNS430]`, `[Custom Data]` or `[default]`) and
`navdata paths: STSFF=… GNS430=… custom_earth_fix=… CIFP=…`.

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
lnav_turn_lead_factor=1.0
lnav_turn_mode=1
lnav_turn_fd_k_track=1.6
lnav_turn_fd_k_track_entry=0.5
lnav_turn_fd_tight_radius_nm=1.8
lnav_turn_fd_tight_lead_bank_deg=12
lnav_turn_fd_radial_lookahead_nm=2.0
lnav_turn_fd_roll_in_lead_sec=12.0
lnav_turn_fd_max_lead_deg=8.0
lnav_turn_fd_roll_in_sec=2.0
lnav_turn_fd_roll_in_lag_sec=3.0
lnav_turn_shallow_lead_factor=1.0
lnav_turn_fd_roll_out_err_deg=8.0
lnav_max_bank_deg=25
lnav_turn_bank_deg=22
lnav_turn_bank_low_kt=180
lnav_turn_bank_high_kt=260
lnav_turn_bank_high_deg=22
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
lnav_bank_rate_deg_s=3
lnav_bank_deadband_deg=0.5
lnav_bank_deadband_nm=0.02
lnav_bank_filter_tau_s=0.08
lnav_bank_track_rate_damp=0.5
enable_rudder_coord=0
rudder_coord_max=0.25
rudder_coord_slew_per_s=0.4
rudder_coord_k_bank=0.0096
rudder_coord_k_beta=0.048
rudder_coord_k_roll=0.0192
rudder_coord_arc_k=0.25
rudder_coord_arc_max=0.08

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
vnav_des_takeover=1
vnav_takeover_kp=0.6
vnav_takeover_kd_sec=1
vnav_takeover_bias_tau_sec=20
vnav_takeover_max_pitch_deg=12
vnav_takeover_alpha_ff=1
vnav_takeover_ki=4e-05
vnav_takeover_i_max_deg=2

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
| `lnav_turn_lead_factor` | Scales the fly-by arc radius (turn start lead) | **1.0 default** (was 1.4 before the `tolix-turn` branch). 1.0 = steady arc at the planned fly-by bank, tangent to both legs — exactly the arc the ND draws. >1 flies a wider, shallower arc that starts earlier; <1 flies a tighter, steeper arc that starts later |
| `lnav_turn_mode` | Fly-by turn law selector | **1 default = FD-led path turn (ToLiss style)**. The FD target is a continuous function of the aircraft's position on the planned path: the curvature feed-forward fades in (starting `lnav_turn_fd_roll_in_lead_sec` before the tangent point) and out over a roll-out window, and track error against the arc tangent drives the rest. The FD bar leads the aircraft and the aircraft follows it, so roll timing comes from the path, not from the moment a turn zone is entered. **0 = legacy feed-forward** (the bank steps to the full arc bank at zone entry and the course target jumps by ~8°; the pre-branch law with `lnav_turn_bank_deg=17 / high=20` and lead factor 1.4) |
| `lnav_turn_fd_k_track` | FD-led turn: bank per degree of track error against the arc tangent (**mid-arc main gain**) | **2.5 default**; the live cfg is **1.6** (tuned 12-11 after the NJ112 flight; 1.4 was the 1.2.86 value). Trims the roll-in lag within ~2 s of arc; 4.0 is no better. The mid-arc gain is segmented: `lnav_turn_fd_k_track_entry` for the first ~22 % of the arc, smoothstep to this value by ~44 % (the roll-in lead turns the aircraft ahead of the tangent; the full gain there commanded a reverse bank and the NJ112 S-turn). The lead intercept and roll-out windows still use this value; they do not use the entry gain |
| `lnav_turn_fd_k_track_entry` | FD-led turn: entry-segment track-error gain for the first ~22 % of the arc | **0.5 default** (0–4). At the NJ112 90° corner the track was 19° past the tangent at arc entry; 0.5 keeps `22 + 0.5×(−19)` near the FD 8° lower bound instead of commanding −7° (1.5) or −26° (2.5). Raise to 0.8–1.0 if the arc drifts outside at the entry; lower to 0.3–0.4 if a small left correction is still visible |
| `lnav_turn_fd_tight_radius_nm` | Radius below which the lead bank is capped on large-angle corners | **1.8 default** (0–5; 0 disables). A 1.5 NM / 90° corner cannot roll to 22° before the tangent; the lead bank cap keeps the aircraft from entering the arc 24° pre-turned (live NJ112 2026-12-11) |
| `lnav_turn_fd_tight_lead_bank_deg` | Lead-window bank cap for tight, large-angle corners | **12 default** (0–25; 0 disables). Applies only when `turnRadiusNm < lnav_turn_fd_tight_radius_nm` and the turn is ≥ 75°; the mid-arc law still uses the full planned bank. 10–15 is the useful range; RF and wide 90° corners are unchanged |
| `lnav_turn_fd_radial_lookahead_nm` | FD-led turn: look-ahead for `atan2(radialErr, L)` in the arc-tangent target | **2.0 NM default**. Keeps a 0.15 NM radial error at ~4° instead of the 8° step the 1 NM RF look-ahead produced at zone entry |
| `lnav_turn_fd_roll_in_lead_sec` | FD-led turn: seconds before the tangent point at which the turn zone opens and the feed-forward starts to fade in | **12.0 default = floor only**. Since 1.2.75 the effective lead is `max(this, |arc bank| / roll rate the FD lead limit sustains + lnav_turn_fd_roll_in_lag_sec)` (22° / 1.6°/s + 3 s ≈ 16.75 s): 12 s alone is shorter than the 13.75 s roll-in and left the wings at -2.8° at the tangent point (12-05 21:5x flight). The first branch build used 3 s (~1° at the tangent point, 0.33 NM outside the arc in the 06:2x flight) |
| `lnav_turn_fd_roll_in_sec` | FD-led turn: seconds of arc over which the feed-forward fades in | **2.0 default = floor**. Since 1.2.75 the fade-in window is `max(this, leadSec - lnav_turn_fd_roll_in_lag_sec)`, so the weight reaches 1 before the tangent point instead of only at its end. With the FD bar limited to 3°/s a 22° bank takes ~7 s anyway, so this only shapes the first degrees |
| `lnav_turn_fd_roll_in_lag_sec` | FD-led turn: AP lag margin (seconds) added to the roll-in lead; the feed-forward weight reaches 1 this many seconds before the tangent point and the bar holds the full arc bank over the last lag seconds | **3.0 default** (1.2.75, clamp 0-10). Makes the wings arrive at the planned arc bank at the cut (live 12-05: without it the wings were -2.8° at the tangent point of a 22° turn and the mid-arc bank pinned at the limit). Raise to 4-5 if the wings are still short of the arc bank at the cut; 0 removes the margin |
| `lnav_turn_shallow_lead_factor` | Shallow-corner (`<= 45°`) roll-in lead cap, as a multiple of the planned tangent distance | **1.0 default** = the nominal lead ends at the tangent; 0 restores the pre-1.2.84 full lead. A 30° corner's tangent is shorter than the ~17 s needed to roll to 22°, so the full lead put the aircraft 14° into the turn at the tangent (live PD302 2026-12-10). The cap only reduces the nominal lead: a reversal keeps its own lead, and an entry intercept can still extend it (up to 2× the capped base). 90° corners are untouched (their tangent is longer than the full lead). Raise to 1.2–1.5 if the bank is too shallow at the cut; lower to 0.8 if it still cuts in |
| `lnav_turn_fd_max_lead_deg` | FD-led turn (and 1.2.96 RF pre-roll): the most the FD bar may lead the wings (either direction) | **8° default**. The FF757 autopilot rolls at about 0.2°/s per degree of gap between FD bar and bank; without the limit the bar ran 12–15° ahead of the roll and pinned itself at the 25° limit (2026-12-02 flight). 8° gives a steady ~1.6°/s roll with the bar just ahead, like ToLiss (5–7°). Smaller = tighter follow but a slower roll-in and an earlier turn; **0 disables the limit** |
| `lnav_turn_fd_roll_out_err_deg` | FD-led turn: degrees of turn still to be flown when the feed-forward starts to fade out | **8.0 default**. Roll-out follows the remaining turn, not the clock: the weight stays 1 until the outbound course is this close, then falls in proportion to the remainder. The FF757 unloads at ~1.0–1.2°/s, half the FD bar's rate, so an arc-position window (1.2.70–1.2.78) opened with ~25° still to fly and levelled the wings 9° short. Clamped to half the turn, so a shallow corner still carries its full bank. Raise it if the wings still level early, lower it if the turn overshoots the outbound |
| `lnav_flyby_rf_lookahead_nm` | **EXPERIMENTAL** — use the RF ARC closed-loop tangent law on ordinary fly-by arcs (**legacy turn law, `lnav_turn_mode=0`, only**) | **1.0 NM default**. Steers `radialNow + dir*(90 + clamp(atan2(radialErr, L), ±30°))`, the same law the `RF ARC` branch uses; the legacy fly-by law is a fixed time-table (`inbound + swept angle`) that is open loop once the aircraft drifts off the circle. **The law itself is kept exactly as flight-tested** (smooth, well-tracked arcs); the one defect — a full-bank right roll on a left arc when the feed-forward direction check drops out — is fixed on the bank side: `ComputeBankTarget()` keeps the planned turn direction instead of falling through to the cross-track controller, and `BankLegHold` freezes the target on that transition. RF ARC legs are unaffected. Set **0** to restore the legacy law without rebuilding. The target course is clamped at the outbound course so the arc cannot over-turn (live 2026-11-29: a 90 deg turn commanded 108 deg and caused severe oscillation). Pre-experiment state is in `backup-v1.2.54/` |
| `lnav_rf_radial_lookahead_nm` | **RF ARC radial steering sensitivity only** (1.2.96 `+rftight`; default set in 1.3.0) | **0.8 NM default**, clamp 0.05–2.0. RF target rotation is `atan2(radialErr, L)` clamped ±30°. At 0.8 NM a 0.05 / 0.07 / 0.15 NM radial error rotates the target about 3.6° / 5.0° / 10.6°, and the ±30° clamp is not reached until 0.46 NM, so the correction stays proportional to the error instead of saturating. Independent of `lnav_flyby_rf_lookahead_nm` (ordinary fly-by experiment). Smaller = more aggressive radial capture; too small can over-react to GPS/geometry jitter. See HANDOFF §8.0be |
| `lnav_rf_roll_lead_sec` | **RF entry pre-roll** (1.2.96 `+rftight`) | **8.0 s of arc default**, clamp 0–20; 0 disables. During `rfLeadIn` for an active RF leg, guidance starts a linear 0→1 weight `leadDeg = clamp(omega × seconds, 0, total/2)` and publishes signed `rfPreRollBankDeg`; the plugin uses `FdTurnLeadBankDeg` (same-sign hold, ≤6° same-sign intercept) plus `FdTurnLeadLimitDeg` before RF capture. Log weight is `rfp=%.2f`. A longer lead banks earlier but turns inside the tangent line; an 8 s host model at the 1.3.0 default look-ahead (0.8 NM) gives 0.058 NM max vs 0.083 NM with no pre-roll for R6/375 kt. Chained arcs switching only at the previous exit radial may not get a full 8 s lead — flight check per HANDOFF §8.0av |
| `lnav_max_bank_deg` | Bank used to compute turn radius | Match your normal LNAV bank limit (25° default) |
| `lnav_turn_bank_deg` | Bank assumed for the fly-by arc (radius = V²/(g·tan φ)) | **22° default** (`tolix-turn` branch; was 17°). 22° is the ToLiss steady bank measured on the TLS A346 (ZSHC HC604 → HC307, 75° left turn at 265 KT GS, 2026-12-02: R ≈ 2.1–2.2 NM). It must stay **below** `lnav_bank_max_deg` (25°): the roll-in lag can only be recovered with bank margin, and with 25° the aircraft flies 0.1–0.2 NM outside the planned circle. The value is scheduled towards `lnav_turn_bank_high_deg` as speed rises |
| `lnav_turn_bank_low_kt` | Groundspeed at/below which `lnav_turn_bank_deg` is used | 180 kt default |
| `lnav_turn_bank_high_kt` | Groundspeed at/above which `lnav_turn_bank_high_deg` is used | 260 kt default |
| `lnav_turn_bank_high_deg` | Bank assumed at high speed | **22° default** (flat schedule; was 20°). The AFDS reduces its bank limit with airspeed (AUTO 15–25° by TAS) — do not set this above the bank the aircraft actually holds in LNAV, or the arc is flown wide |
| `lnav_turn_latch` | Hold the previous leg while the FMS has sequenced early | **1 default**. The FF757 sequences to the next leg up to a minute before the fix at high speed. Following the new leg at once made the plugin start the turn many miles early and cut the corner. The latch keeps the previous leg's fly-by arc in charge until the shared fix is passed; the latch is sticky across a second early sequence. **RF legs bypass the latch entirely**: no RF leg is latched, and a pre-RF latch is dropped when an RF leg is between it and the active leg. Set 0 to follow the FMS-active leg immediately (old behaviour) |
| `lnav_max_course_error_deg` | Hard course-error clamp | 60° default; prevents extreme commands |
| `lnav_rollout_lead_deg` | Legacy turn law only: degrees of arc completed early before the target freezes on the outbound course | **4.0° default**. If roll-out still overshoots, raise it; if the aircraft straightens visibly early and drifts outside, lower it. Unused with `lnav_turn_mode=1` (the FD-led roll-out window replaces it) |
| `lnav_rf_enabled` | RF (constant-radius-to-fix) leg tracking from the X-Plane CIFP database | 1 default. RF legs (e.g. ZULS RNAV RNP departures) are flown as true arcs instead of the FF757's polygonal approximation. Coordinates come from CIFP + the nav database; the FF757 `Proc` file is not used for RF. A straight leg ending at a following RF arc no longer uses the exit chord as a fly-by corner; RF bank uses the dedicated bounded law and physical-arc exit bridge (HANDOFF §8.0as).  **1.2.95 `+rfseq`**: once the FMS page/anchor sequences to the next RF leg, `ActiveFixReached` releases the entry fix immediately instead of holding it for the ordinary 1.5 NM overflight; guidance's `rfLeadIn` flies the tangent until the existing RF capture gate engages (HANDOFF §8.0au). **1.2.96 `+rftight`**: that entry release applies only when the current leg is not itself RF; an active RF arc is held until its exit radial, geometric fallback is RF-clamped, radial look-ahead is 0.8 NM (1.3.0), and an 8 s pre-roll gets bank established before capture (HANDOFF §8.0av). Set 0 to pass RF legs through like any other complex leg |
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
| `lnav_bank_direct` | Direct FD bank command (RNAV1) | **1 default**. Writes an absolute FD roll target from track error + cross-track instead of a nav_steer heading. This keeps the bank up through a turn instead of rolling out early. Fly-by feed-forward is used only when its sign agrees with the current target-course error and course trend (`ff=1` in `LNAV servo`; `ff=0` means it was rejected). RF arcs take the dedicated `rf_bank.h` law before that gate: its feed-forward and radial loop are never disabled, track trim is bounded ±10°, and total reverse bank is capped at 8°. Requires the legacy FD roll dataref to be writable; otherwise it falls back to heading-direct. Toggle with **LNAV bank direct (RNAV1)** |
| `lnav_bank_k_track` | Bank per degree of track error (straight legs; since 1.2.76 no longer used in the FD-led roll-out window) | 1.4 default. Raise for a more aggressive turn (25° cap), lower if the aircraft S-turns. The dedicated RF law uses `0.3*kTrack` for outside track trim and blends smoothly to full `kTrack` for inside error by 0.15 NM; both are bounded ±10° |
| `lnav_bank_k_xtk` | Bank per degree of cross-track look-ahead angle | 0.8 default. Look-ahead is `0.5 × distance` clamped 1.5–5 NM |
| `lnav_xtk_control_enable` | Master switch for cross-track in the CONTROL chain | **0 = disabled by default** (set 1 to restore the legacy behaviour). With 0, `xtk` is removed from the desired-course intercept angle, the L1 look-ahead correction and the bank command; steering uses the leg course and the RF arc radial correction only. `xtk` is still reported in logs, datarefs and RNP/ANP monitoring, and the GPS CDI source is unaffected. Note: on a long straight leg the aircraft will no longer actively converge back onto the course line — it will hold the correct HEADING with a constant lateral offset |\n| `lnav_bank_max_deg` | Direct-bank command limit | 25° default; the FF757 AP's own bank limiter still applies |
| `lnav_cdi_converge_enable` | Straight-leg course-line convergence from the FF757 / X-Plane GPS CDI | **1 (enabled) by default**, only while `lnav_xtk_control_enable=0`. Steers `lnav_cdi_converge_gain_deg_per_nm` per NM of CDI deviation (see that key) with the dot sign calibrated by `cdiSign_`, capped at `lnav_cdi_converge_max_deg`. Applied ONLY on straight legs (no fly-by arc, no turn zone) and only when the FMS CDI course agrees with our leg within 10 deg, so a sequencing jump onto another leg cannot inject a wrong correction. Set **0** for pure heading hold with a persistent lateral offset |\n| `lnav_cdi_converge_max_deg` | Cap on that CDI convergence angle | **6 deg default** (0..20). Much tighter than `lnav_max_intercept_deg=30`, so a large deviation cannot produce an abrupt S-turn |\n| `lnav_cdi_converge_gain_deg_per_nm` | Convergence gain of that CDI correction, per NM of deviation | **10 deg/NM default** (0..40). The correction is proportional to the deviation and does not depend on the distance to the fix, so the offset decays exponentially with a fixed e-fold distance of 57.3/gain NM (5.7 NM at 10) on a 50 NM leg as well as a 5 NM one. 0.2 NM -> 2 deg, 0.6 NM and beyond -> the 6 deg cap. **0 restores the earlier `atan2(lnav_gain * cdi / cdiDistance)` law**, which aims the aircraft at the fix: live 2026-11-29 it commanded only 0.1-0.4 deg at 20-50 NM and a 0.2-0.5 NM parallel offset persisted for 30+ NM. Raise to 15-20 for a firmer recapture, lower to 5 if the aircraft hunts about the line |\n| `lnav_cdi_converge_min_nm` | Deviation at which the CDI convergence law switches off | **0.015 NM default** (0..0.2). Was a hard-coded 0.05 NM inside the law, which is exactly the accuracy being asked for: at 0.05 NM the correction became 0 and the offset parked there. With the FMS `cdi` reading 0-0.03 NM while the true offset was 0.13 NM (live 2026-12-03, 40% of straight-leg frames) the parking point showed up as 0.1-0.2 NM. 0.015 NM keeps a 0.15 deg bias alive at 0.05 NM. The direct-bank deadband is also bypassed while a bias >= 0.2 deg is commanded, otherwise it levelled the wings and froze the offset |
| `lnav_bank_leg_hold_sec` | Freeze the direct-bank target briefly when the guidance leg changes | **0.2 s default** (0 in 1.2.55-hold0, 0.5 in 1.2.54, 1.0 in 1.2.53). On a leg change the cross-track is re-measured against the new leg and a large `xtk` can briefly out-vote the track error, flipping the bank command for a frame — the aircraft rolls the wrong way and then resumes the turn (live 2026-11-29: `bankCmd` -17.0 -> +15.6, actual roll +3.3, next frame -25.0). The hold also fires when the arc feed-forward is dropped mid-leg with no leg or base change (the right-roll case above). On a fly-by arc the controller additionally refuses to fall through to the cross-track law, so the command can never reverse the planned turn. A short 0.2 s window smooths the switch itself; the separate post-arc xtk gate below prevents the opposite-bank over-correction for the rest of the roll-out; steady-state guidance is unchanged |
| `lnav_bank_post_arc_xtk_suppress_sec` | Ignore cross-track in the bank command for a short window after leaving a fly-by arc | **0 (disabled) by default**. Kept as an experiment only. The leg-change opposite-bank command actually came from the 25 deg INTERCEPT angle applied to `desiredCourse`, not from the bank controller's `xtk` term, so this gate could not stop it; the real cause was the RF tangent law over-turning past the outbound course, now fixed by the roll-out clamp in `FlybyArcDesiredTrueDeg`. RF ARC legs never arm the gate |\n| `lnav_bank_arc_radial_gain` | Rate-damped bank feedback for planned fly-by arcs and the dedicated RF law, per NM of radial error | **8 deg/NM default** (shipped in cfg since 1.2.66). On RF it runs inside and outside the circle but is bounded to `|turnBankDeg|-0.5` and cannot reverse by itself. Set **0** to disable |
| `lnav_bank_arc_radial_damp` | Rate damping on that feedback (deg per NM/s of radial-error change) | **8 default**. Backs the correction off as the radial error closes, preventing overshoot |
| `lnav_bank_arc_radial_max_deg` | Hard cap on that feedback | **6 deg default** (shipped since 1.2.66). The correction is also clamped to `|turnBankDeg| - 0.5`, so the radial term alone can never reverse the planned turn. On RF, the dedicated law's smooth inside-gain ramp and ±10° trim give additional capture, with total reverse bank capped at 8° |
| `lnav_bank_rate_deg_s` | Direct-bank command slew rate (the FD bar) | **3°/s default** (`tolix-turn` branch; was 6°/s). 3°/s is the ToLiss roll rate (0 → 22° in ~8 s). Raise if the FD roll target lags the turn (the AP's own roll rate is the final limit); lower if the roll is too abrupt |
| `lnav_bank_deadband_deg` | Track-error deadband | 0.5° default; below this, and within the cross-track deadband, the bank target is zero to avoid chasing turbulence |
| `lnav_bank_deadband_nm` | Cross-track deadband | 0.02 NM default |
| `lnav_bank_filter_tau_s` | Direct-bank command low-pass | 0.08 s default; raise to 0.15–0.3 for smoother tracking in continuous turbulence, lower to 0.05 for crisper response |
| `lnav_bank_track_rate_damp` | Track-rate damping | 0.5 default (degrees of bank per deg/s of track rate, capped at 6°). Trims bank as the turn rate develops so a large capture does not hold 25° past the course; raise to 1.2–1.5 for more damping, 0 to disable |

### Rudder turn coordination (ruddercoord)

Opt-in, **default off**.  Adds a small additive bias to `sim/cockpit2/controls/rudder_trim` during LNAV turns to drive sideslip (beta) to ~0 so the ND trend line hugs the magenta arc.  No override flag is set; the FF757 AP roll/pitch, the yaw damper and the VNAV pitch-authority guard are untouched.  Command = `k_bank*bank + k_beta*beta + k_roll*rollRate` (right bank / right slip / right roll rate -> right rudder), deadbanded, clamped and slew-limited.  Releases on trim-base drift, on the model fighting the write, on beta divergence, or when the AP/LNAV/airborne guards fail.  Trim is assumed to be a ratio [-1,1]; the start-up probe logs its native type/value.  **1.2.95 `+rudauth`**: the three coordination gains are 1.6x the earlier values so a steep turn can actually use the existing 0.25 cap; in the 1.2.93 flight log the old gains peaked at |out| 0.163. The cap stays 0.25 and slew stays 0.4/s.

| Key | Meaning | Tuning |
| --- | --- | --- |
| `enable_rudder_coord` | Master switch for rudder turn coordination | **0 (off) default**. Set 1 to enable; with 0 the plugin writes no trim and behaves exactly as before |
| `rudder_coord_max` | Hard cap on the trim bias (ratio) | 0.25 default (25% of trim authority), unchanged in 1.2.95. With the new gains a steep turn (about 25-26° bank) reaches this cap; moderate bank stays below it. Raise only after checking the RUDDER log; lower if the rudder feels abrupt |
| `rudder_coord_slew_per_s` | Trim bias slew rate (ratio/s) | 0.4 default; limits how fast the bias moves so the trim never jumps |
| `rudder_coord_k_bank` | Bank feedforward gain (trim ratio per deg of bank) | **0.0096 default** (was 0.006; about 0.246 trim at 25.6° bank before beta/roll). The steady-turn coordination term |
| `rudder_coord_k_beta` | Sideslip feedback gain (trim ratio per deg of beta) | **0.048 default** (was 0.03; 5° slip -> 0.24). Drives beta toward zero; raise for tighter coordination |
| `rudder_coord_k_roll` | Roll-rate feedforward gain (trim ratio per deg/s) | **0.0192 default** (was 0.012). Counters adverse yaw during roll-in; roll rate is an EMA of d(bank)/dt |
| `rudder_coord_arc_k` | Arc-tracking assist gain (trim ratio per NM of radial error), since 1.2.77 `+arcrudder` | 0.25 default. Rudder into the turn when outside the planned fly-by circle, out of it when inside; faded by the turn feed-forward weight, 0.05 NM deadband. Raise (0.1-0.5) if the arc still bulges, lower if the rudder feels busy |
| `rudder_coord_arc_max` | Hard cap on the arc assist alone (trim ratio) | 0.08 default (about a third of the 0.25 total bias budget). The assist still passes the shared `rudder_coord_max` clamp and slew |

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
| `vnav_path_angle_deg` | Base idle path angle between constraints | **3.0° default** (≈318 ft/NM). Range 1–6°. The angle actually used follows live groundspeed: `base + (GS − 300 kt) × 0.004`, clamped to 2.8–3.2°, low-passed over 15 s. 400 kt → 3.2°, 280 kt → 2.92°, 250 kt and below → 2.8° |
| `vnav_path_dev_gain` | Legacy extra fpm per foot of path deviation | **0.6 default**, used only when `vnav_path_tau_min` is 0. Positive deviation (above path) adds descent; negative (below) reduces it |
| `vnav_path_tau_min` | Path re-capture time constant τ | **1.5 min default**. Implements `ROD_cmd = ROD_path + (h_actual − h_path) / τ`, matching the original descent-rate study (1.5 min gives 0.667 fpm per foot); Use 1.0–2.0 for a firmer/gentler capture; 0 falls back to the legacy gain |
| `vnav_des_takeover` | Full-DES takeover: the plugin owns pitch for the whole VNAV PTH descent with an absolute command | **1 default since 1.2.63** (set 0 to restore the legacy augmenter). Forces the continuous profile backbone (even when `vnav_path_profile=0`). Engages only once the aircraft is established in the descent (VS < −200 fpm); never initiates a descent from cruise level. Holds pitch continuously (no small-error FD PASS release), so no tug-of-war. VNAV SPD segments still pass through. Releases at before-TOD, MCP/past-E/D level-off (~1 s), climb, or approach (FF757 servos/artstab). The absolute target is `theta = gamma_req + alpha + Kp*vsError/vsPerDeg (+ integral)`, where `gamma_req = asin(reqVS/(GS*1.68781*60))` and alpha is the measured AoA (frozen level-flight pitch bias as fallback, see `vnav_takeover_alpha_ff`). Set 0 to restore the legacy augmenter exactly |
| `vnav_takeover_kp` | Takeover VS-error proportional feedback (inverse-model units) | **0.6 default** (0–2). The online pitch bias carries the trim/integral role; Kp only shapes the transient. Raise for a firmer VS capture, lower if it porpoises |
| `vnav_takeover_kd_sec` | Takeover vertical-acceleration damping (seconds) | **1.0 default** (0–3). Opposes a developing VS rate to smooth the capture |
| `vnav_takeover_bias_tau_sec` | Takeover level-flight pitch bias estimator low-pass τ (seconds) | **20 default** (2–120). The bias ≈ AoA is a gated measurement filter (`theta − VS/(1.767×GS)`), not an error integrator, so it cannot wind up. Lower to track speed/weight changes faster, higher for a steadier bias |
| `vnav_takeover_max_pitch_deg` | Takeover absolute pitch soft clamp | **12° default** (3–20). The command is also hard-clamped to [−20, 25] and slew-limited by `vnav_rate_limit_deg_s` |
| `vnav_takeover_alpha_ff` | Use the measured AoA for the takeover feed-forward | **1 default**. `theta = gamma_req + alpha`, alpha from `sim/flightmodel/position/alpha`. 0 restores the pre-1.2.81 law (`bias + reqVS/(1.767×GS)`), which is the A/B switch for the same leg: the frozen level-flight bias is ~1° high in a descent, worth ~850 fpm of model error and ~530 fpm of standing VS offset |
| `vnav_takeover_ki` | Takeover VS-error integral gain | **4e-5 default** (0–2e-4), deg of pitch per fpm per second. 600 fpm of error trims 1° in ~42 s. 0 disables the integrator (P-only again). Frozen while the VS error exceeds 1200 fpm, cleared on engage, level-off and release |
| `vnav_takeover_i_max_deg` | Takeover integral clamp | **2.0° default** (0–6), symmetric. Bounds how much authority a stuck axis or a mis-modelled airframe can accumulate |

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
| Cuts the turn / rolls in too early | FD-led mode: lower `lnav_turn_shallow_lead_factor` (1.0 already caps shallow corners at the tangent; 0.8 pulls the lead further in) before touching `lnav_turn_fd_roll_in_lead_sec` globally — shortening the global lead makes 90° corners fly wide (bank not established at the tangent, radial loop pins at the limit). Check that the aircraft really holds `lnav_turn_bank_deg`; legacy mode: lower `lnav_turn_lead_factor` (1.0 is the tangent point; 0.9 rolls in slightly later). Check that `lnav_max_bank_deg` matches the aircraft's bank limit. |
| Flies wide of the arc / rolls in late | FD-led mode: since 1.2.76 the lead and roll-out windows are pure feed-forward schedules (no track-error term); since 1.2.75 the lead auto-extends by `lnav_turn_fd_roll_in_lag_sec` (raise 3→4-5 if the wings are still short of the arc bank at the tangent point); otherwise raise `lnav_turn_fd_roll_in_lead_sec` (14–16) or `lnav_turn_fd_max_lead_deg` (10); the arc bank must stay below `lnav_bank_max_deg`. Legacy mode: raise `lnav_turn_lead_factor` slightly (1.0–1.2). |
| FD bar runs far ahead of the roll (roll does not follow the FD) | FD-led mode: lower `lnav_turn_fd_max_lead_deg` (6); the bar then leads by at most that many degrees and the aircraft follows it. The roll-in becomes slower, so raise `lnav_turn_fd_roll_in_lead_sec` if the turn starts late. |
| Overshoots the new course after the turn | FD-led mode: lower `lnav_turn_fd_roll_out_err_deg` (roll-out starts earlier); legacy mode: raise `lnav_rollout_lead_deg`. |
| Rolls the wings level before the corner is finished | FD-led mode: raise `lnav_turn_fd_roll_out_err_deg` (10–12); the weight then holds the arc bank until the outbound course is that close. Check the servo line: `w` must stay 1.00 until `rt` (remaining turn) is about the configured value |
| Swings early on a long straight leg | Check the status note for `course from FMS`; if absent, the FMS course disagrees by more than 15° and the leg geometry is used. Raise `lnav_xtk_blend_nm` to delay the 30° capture further. |
| S-turns on a straight leg | Decrease `lnav_max_intercept_deg` (CDI-only: decrease `lnav_gain`). |
| VNAV porpoises | Increase `vnav_accel_gain`, decrease `vnav_vs_gain`, or increase `vnav_smoothing_tau_s`. |
| VNAV never engages | Look at the raw `pitch_mode` in the status window and add it to `vnav_pitch_mode_a/b/c` (observed VNAV values: 0, 5, 6). |

When reporting an issue, include:

1. the full status-window text;
2. the `[757LVNAV+]` lines from `Output/Log.txt`;
3. `Output/757LVNAVPlus.log`;
4. the FF757 variant and X-Plane version.
