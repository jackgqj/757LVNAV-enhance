// ===================================================================
// LNAV MODULE — AI WARNING
// 致AI的一个警告：如果用户给你的指令是搞VNAV，请不要动LNAV。
// If the user's instruction is about VNAV, do not modify LNAV.
// ===================================================================

#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>

#include "config.h"
#include "geo.h"
#include "route_model.h"

namespace lvnv {

// Bank used to predict a fly-by turn radius.  Scheduled from lnavTurnBankDeg
// at/below lnavTurnBankLowKts to lnavTurnBankHighDeg (22 by default, the
// ToLiss steady bank) at/above lnavTurnBankHighKts.  An operator who finds the
// AFDS holds less bank at high speed can lower the high-speed value again.
// 22 deg, not 25: the arc bank must leave margin below lnavBankMaxDeg, or
// the bank lag of the roll-in can never be recovered and the aircraft flies
// 0.1-0.2 NM outside the planned circle (closed-loop simulation, 2026-12-02).
constexpr double kFlyByBankHighDeg = 22.0;

inline double flyByBankDeg(const Config& cfg, double gsKts) {
    const double lo = std::min(cfg.lnavTurnBankLowKts, cfg.lnavTurnBankHighKts);
    const double hi = std::max(cfg.lnavTurnBankLowKts, cfg.lnavTurnBankHighKts);
    if (hi - lo < 1.0) return cfg.lnavTurnBankHighDeg;
    const double t = clampd((gsKts - lo) / (hi - lo), 0.0, 1.0);
    return cfg.lnavTurnBankDeg +
           (cfg.lnavTurnBankHighDeg - cfg.lnavTurnBankDeg) * t;
}

// Extra bank needed to pull the aircraft back onto a planned fly-by circle.
// Kept deliberately small and damped: guidance.cpp already feeds the same
// radial error into the target course via radialCorrDeg, so this term must not
// double-correct it.  1.2.49 used gain 8 / cap 8 with no damping and drove the
// command to the 25 deg bank limit, pushing the aircraft through the circle.
// The rate term backs the correction off as the error closes, and the result
// is bounded so the total bank can never reverse the planned turn.
inline double ArcRadialBankCorrectionDeg(double radialErrNm,
                                         double radialRateNmPerSec,
                                         double turnBankDeg,
                                         double gainDegPerNm,
                                         double dampDegPerNmPerSec,
                                         double maxDeg) {
    if (gainDegPerNm <= 0.0 || maxDeg <= 0.0 ||
        !std::isfinite(radialErrNm) || std::abs(radialErrNm) <= 0.1) {
        return 0.0;
    }
    const double rate = std::isfinite(radialRateNmPerSec)
                            ? radialRateNmPerSec : 0.0;
    const double raw = gainDegPerNm * radialErrNm +
                       dampDegPerNmPerSec * rate;
    const double capped = std::clamp(raw, -maxDeg, maxDeg);
    const double limit = std::max(0.0, std::abs(turnBankDeg) - 0.5);
    const double sign = turnBankDeg >= 0.0 ? 1.0 : -1.0;
    return sign * std::clamp(capped, -limit, limit);
}

// RF-style guidance for an ordinary fly-by arc (experimental).
// The RF ARC branch steers the tangent at the aircraft's CURRENT radial plus a
// look-ahead correction that turns it back onto the circle:
//   desired = radialNow + dir*(90 + clamp(atan2(radialErr, L), +/-30))
// The legacy fly-by law instead used a fixed time-table (inbound course +
// already-swept angle), which is open loop once the aircraft is off the circle.
// lookaheadNm <= 0 keeps that legacy law (see guidance.cpp).
//
// KEPT EXACTLY AS TESTED: the user confirmed the resulting arc is smooth and
// well-tracked.  The one defect (a sudden full-bank roll to the right on a left
// arc) is a bank-controller transient, not a guidance-geometry problem, and is
// fixed in ComputeBankTarget()/BankLegHold instead of by weakening this law.
inline double FlybyArcDesiredTrueDeg(double radialNowDeg, double radialErrNm,
                                     double sign, double lookaheadNm,
                                     double nextCourseDeg) {
    const double la = std::max(0.1, lookaheadNm);
    const double corr = std::clamp(
        rad2deg(std::atan2(radialErrNm, la)), -30.0, 30.0);
    const double wanted = normalize360(radialNowDeg + sign * (90.0 + corr));
    // The RF tangent law has no inherent roll-out: once the aircraft drifts
    // off the synthetic fly-by circle the radial keeps advancing and the
    // target course can sail PAST the outbound course.  Live 2026-11-29: a
    // 90 deg left turn (159 -> 68.8) commanded 50.9 deg, over-turning by 18
    // deg; the leg change then applied a full opposite-bank intercept and the
    // aircraft oscillated (ANP 7.99 NM).  Clamp the target to the outbound
    // course while keeping the RF correction law itself unchanged.
    if (std::isfinite(nextCourseDeg) &&
        sign * normalize180(nextCourseDeg - wanted) < 0.0) {
        return normalize360(nextCourseDeg);
    }
    return wanted;
}
// Four-argument form (unit tests / callers without roll-out information):
// NaN disables the clamp.
inline double FlybyArcDesiredTrueDeg(double radialNowDeg, double radialErrNm,
                                     double sign, double lookaheadNm) {
    return FlybyArcDesiredTrueDeg(radialNowDeg, radialErrNm, sign, lookaheadNm,
                                  std::numeric_limits<double>::quiet_NaN());
}

// --- FD-led path turn (lnav_turn_mode=1, ToLiss style) ---------------------
// How the FF757 autopilot follows the FD bar (flight log 2026-12-02, ZSHC
// HC306 -> HC606 and the early HC604 turn): roll rate is roughly proportional
// to the gap between FD bar and bank, about 0.2 deg/s per degree of gap,
// capped near 3 deg/s, with ~1.5 s of transport delay.  ToLiss rolls at
// ~3 deg/s with the FD bar only 5-7 deg ahead; the FF757 needs a 12-15 deg
// gap for the same rate, which is what "the roll does not follow the FD bar"
// looked like.  So the plugin never lets the FD bar run more than
// lnavTurnFdMaxLeadDeg ahead of the wings, and starts the roll early enough
// (lnavTurnFdRollInLeadSec) that the bank is established at the tangent point.
constexpr double kFdTurnApRollGain = 0.2;   // deg/s of roll per deg of FD lead
constexpr double kFdTurnFullBankDeltaDeg = 25.0;  // turn size that earns full bank
constexpr double kFdTurnMinBankScale = 0.15;      // floor for near-straight corners

// Corner hold across an FMS sequence (see TurnHoldStillNeeded below).  The
// wings are treated as "on the outbound course" within 2 deg, which is the
// same tolerance the roll-out window aims for; the distance guard is just
// above the largest planned fly-by radius (~2 NM at 25 deg of bank), so the
// hold can never run past the corner it belongs to.
// Bank scale for shallow corners.  The planned fly-by radius comes from the
// bank limit, so a corner of a few degrees still asked for the full 22 deg:
// at 460 kt the 12 s lead window is then several times the corner's own arc,
// the wings reach ~15 deg of bank and the aircraft swings 6-7 deg past the
// outbound course before the FD can roll out and pull it back (live 2026-12-03
// 06:4x, AND: a 3.4 deg corner banked +19, track 59.3 -> 66.1, then -5 to
// recover).  A transport rolls into a 3 deg course change with a couple of
// degrees of bank, so scale the arc bank by the turn size: full bank from
// kFdTurnFullBankDeltaDeg up, proportional below, never under the floor.
inline double FdTurnArcBankScale(double absDeltaDeg) {
    if (!std::isfinite(absDeltaDeg)) return 1.0;
    return std::clamp(absDeltaDeg / kFdTurnFullBankDeltaDeg,
                      kFdTurnMinBankScale, 1.0);
}

constexpr double kTurnHoldReleaseDeg = 2.0;
constexpr double kTurnHoldMaxDistNm = 3.0;
// The guard is the larger of that floor and this many turn radii: at 400 kt
// and 22 deg of bank the planned circle is already 5.8 NM across, so a fixed
// few miles would cut the hold short on a wide, high-speed corner.
constexpr double kTurnHoldMaxRadiusFactor = 2.5;

// Turn rate of the planned arc (deg/s) from groundspeed and radius.
inline double ArcTurnRateDegPerSec(double gsKts, double radiusNm) {
    return rad2deg((gsKts * kMpsPerKt) /
                   (std::max(radiusNm, 0.05) * kMetersPerNm));
}

// Roll rate the autopilot can actually sustain under the lead limit:
// gain x limit, never more than the FD slew rate.  0 (no limit) = slew rate.
inline double FdTurnEffectiveRollRateDegPerSec(double slewDegPerSec,
                                               double maxLeadDeg) {
    if (maxLeadDeg <= 0.0) return std::max(slewDegPerSec, 0.5);
    return std::max(std::min(slewDegPerSec, kFdTurnApRollGain * maxLeadDeg), 0.5);
}

// The FD bar may lead the wings by at most maxLeadDeg in either direction.
inline double FdTurnLeadLimitDeg(double targetDeg, double rollDeg,
                                 double maxLeadDeg) {
    if (!(maxLeadDeg > 0.0) || !std::isfinite(rollDeg)) return targetDeg;
    return std::clamp(targetDeg, rollDeg - maxLeadDeg, rollDeg + maxLeadDeg);
}

// Degrees of arc over which the curvature feed-forward fades IN.  With the
// FD rate limit at 3 deg/s a 22 deg bank needs ~7 s anyway, so this only
// guards the very first degrees of the arc; it never exceeds half the turn.
inline double FdTurnRollInDeg(double omegaDegPerSec, double rollInSec,
                              double totalDeg) {
    const double half = std::max(totalDeg * 0.5, 1.0);
    return std::clamp(std::max(omegaDegPerSec * rollInSec, 1.0), 1.0, half);
}

// Degrees of arc before the tangent point at which the feed-forward starts
// fading in (turn rate x lead seconds).  The aircraft needs the bank already
// established when it reaches the circle: starting from zero AT the tangent
// point leaves it ~0.15 NM outside the arc while it rolls (closed-loop
// simulation, 2026-12-02).  The ToLiss FD bar likewise moves 2-3 deg of
// heading before the tangent point.  With the FF757's slow roll (0.2 deg/s per
// degree of lead, 8 deg lead) the roll-in to 22 deg takes ~14 s, hence the
// 12 s default: bank at the tangent point ~12 deg instead of ~1 deg.
inline double FdTurnRollInLeadDeg(double omegaDegPerSec, double leadSec) {
    return std::max(0.0, omegaDegPerSec) * std::max(0.0, leadSec);
}

// Degrees of arc BEFORE the arc end at which the feed-forward has faded to
// zero (turn rate x tail seconds).  The bank lags the FD bar by ~5 s, so the
// FD bar must be level before the arc ends or the aircraft rolls out late.
// Never more than a quarter of the turn.
inline double FdTurnRollOutTailDeg(double omegaDegPerSec, double tailSec,
                                   double totalDeg) {
    return std::clamp(std::max(0.0, omegaDegPerSec) * std::max(0.0, tailSec),
                      0.0, std::max(totalDeg * 0.25, 0.0));
}

// Length (degrees of arc) of the window over which the feed-forward fades
// OUT: turn rate x (arc bank / roll rate the autopilot can sustain), plus a
// margin for the autopilot's own lag.  Never more than half the turn.
inline double FdTurnRollOutDeg(double omegaDegPerSec, double arcBankDeg,
                                double rollRateDegPerSec, double marginDeg,
                                double totalDeg) {
    const double half = std::max(totalDeg * 0.5, 2.0);
    const double tRoll = std::abs(arcBankDeg) / std::max(rollRateDegPerSec, 0.5);
    return std::clamp(omegaDegPerSec * tRoll + marginDeg, 2.0, half);
}

// --- Holding the flying corner across an FMS sequence ----------------------
// The FMS sequences to the next leg at its own turn-anticipation point, which
// on a fly-by corner lies ON the arc: the aircraft's along-track has passed
// the fix while 15-20 deg of turn are still to be flown.  legStillAhead()
// then releases the corner latch, turnFeedForwardWeight steps to 0 and the
// straight-leg law takes over with a bank command proportional to the
// remaining track error.  That command only asymptotes to zero, it never runs
// out to level at the outbound course, so the wings stay banked after the
// course and the track crosses it (live 2026-12-02 21:5x, SUPAR->OKTUG at
// 461 kt: sequence at arc 42 of 58.8 deg, command -25 -> -13.6 deg, track
// crossed the course by 1.2 deg / 0.19 NM and then had to be pulled back).
// While the hold applies the corner keeps its own geometry, so its feed-
// forward weight keeps fading on schedule and the wings arrive level.
//
// Release when the wings are within releaseDeg of the outbound course (or
// already past it), and in any case once the corner fix is further than
// maxDistNm away - a wide arc never needs the hold beyond that, and a stuck
// latch would otherwise freeze the route.
inline bool TurnHoldStillNeeded(double outboundMagDeg, double trackMagDeg,
                                double distToCornerNm, double releaseDeg,
                                double maxDistNm) {
    if (!(maxDistNm > 0.0)) return false;
    if (!std::isfinite(outboundMagDeg) || !std::isfinite(trackMagDeg) ||
        !std::isfinite(distToCornerNm)) {
        return false;
    }
    if (!(distToCornerNm <= maxDistNm)) return false;
    return std::abs(normalize180(outboundMagDeg - trackMagDeg)) > releaseDeg;
}

// Feed-forward weight on the arc: ramps 0 -> 1 over the roll-in window (which
// begins at arcDeg = -leadDeg, before the tangent point) and 1 -> 0 over the
// roll-out window [fadeEndDeg - rollOutDeg, fadeEndDeg], 1 in between.
// fadeEndDeg is the arc angle at which the weight reaches 0 (the arc end
// minus the roll-out tail).  Continuous everywhere, so the FD target never
// steps (the legacy law jumped to the full arc bank the moment the turn zone
// was entered).  arcDeg is negative before the tangent point.
inline double FdTurnFeedForwardWeight(double arcDeg, double fadeEndDeg,
                                      double rollInDeg, double rollOutDeg,
                                      double leadDeg = 0.0) {
    const double wIn = std::clamp((arcDeg + leadDeg) / std::max(rollInDeg, 0.5),
                                  0.0, 1.0);
    const double wOut =
        std::clamp((fadeEndDeg - arcDeg) / std::max(rollOutDeg, 0.5), 0.0, 1.0);
    return std::min(wIn, wOut);
}

// Mid-arc bank command: faded curvature feed-forward plus track error against
// the arc tangent (which already carries the radial look-ahead correction).
inline double FdTurnArcBankDeg(double weight, double arcBankDeg,
                               double desiredCourseDeg, double trackDeg,
                               double kTrack, double maxBankDeg) {
    const double trackErr = normalize180(desiredCourseDeg - trackDeg);
    return std::clamp(weight * arcBankDeg + kTrack * trackErr,
                      -maxBankDeg, maxBankDeg);
}

// Gentle course-line convergence from the FF757 / X-Plane GPS CDI on straight
// legs.  With lnav_xtk_control_enable=0 the route xtk no longer steers, so a
// lateral offset would persist.  The CDI deviation is a better source than our
// reconstructed route xtk: it is what the FMS actually displays, its dot sign
// is calibrated (cdiSign_), and it saturates.  Two laws, selected by degPerNm:
//   degPerNm > 0 : angle = degPerNm * correction   (fixed e-fold distance
//                  57.3/degPerNm NM, independent of the distance to the fix);
//   degPerNm = 0 : the legacy cdiFallback law atan2(gain*correction, distance),
//                  which aims the aircraft at the fix and so only reaches the
//                  line there.  Live 2026-11-29 12:4x: 0.2-0.5 NM offset,
//                  0.1-0.4 deg correction for 30+ NM, the offset never
//                  decayed - reported by the user as "cannot correct".
// The result is proportional to the deviation and acts on the ground track,
// so a steady crosswind is rejected and the offset decays exponentially
// without crossing to the other side.  Only valid when the FMS course agrees
// with our leg (otherwise the FMS is on another leg after a sequencing jump)
// and the caller has excluded arcs / turn zones.
inline double GpsCdiConvergeDeg(double correctionNm, double distanceNm,
                                double gain, double maxDeg,
                                double courseDiffDeg, bool enabled,
                                double degPerNm = 0.0,
                                double minNm = 0.05) {
    if (!enabled || !std::isfinite(correctionNm) ||
        std::abs(correctionNm) <= minNm || !std::isfinite(courseDiffDeg) ||
        std::abs(courseDiffDeg) > 10.0) {
        return 0.0;
    }
    double raw;
    if (degPerNm > 0.0) {
        raw = degPerNm * correctionNm;
    } else {
        const double dist = std::max(0.2, distanceNm);
        raw = rad2deg(std::atan2(gain * correctionNm, dist));
    }
    return std::clamp(raw, -maxDeg, maxDeg);
}

// Master gate for cross-track in the control chain (see
// lnav_xtk_control_enable).  Disabled by default: xtk caused the repeated
// opposite-bank twitches and S-turns; the RF arc radial correction and the
// leg course are sufficient to steer.  Reporting/monitoring still uses xtk.
inline double ControlXtkNm(double xtkNm, bool enabled) {
    return enabled ? xtkNm : 0.0;
}

// The direct-bank deadband exists to ignore sub-degree track jitter.  With
// lnav_xtk_control_enable=0 the cross-track term is identically zero, so the
// old test "track error < deadband => level the wings" also killed the standing
// CDI convergence bias: at 0.1 NM the bias is 1 deg, the wings were levelled as
// soon as the track came within 0.5 deg of the biased target, and the offset
// parked there (live 2026-12-03: 0.11-0.16 NM that never closed).  The deadband
// is therefore only applied while no convergence bias is being asked for.
constexpr double kBankDeadbandBiasDeg = 0.2;   // 0.02 NM at the 10 deg/NM law

inline bool BankDeadbandApplies(double trackErrDeg, double convergeBiasDeg,
                                double deadbandDeg) {
    if (!std::isfinite(trackErrDeg) || !std::isfinite(convergeBiasDeg)) {
        return false;
    }
    if (std::abs(convergeBiasDeg) >= kBankDeadbandBiasDeg) return false;
    return std::abs(trackErrDeg) < deadbandDeg;
}

// Suppress cross-track in the bank command briefly after leaving a fly-by arc.
// On the leg change xtk is re-measured against the outbound leg while the
// aircraft still has 10-20 deg of roll-out left; even -0.5 NM then produces a
// right-bank command in the middle of a left turn.  The bank leg hold is too
// short (0.2 s) to cover the whole transient, and a longer freeze feels laggy.
// Track-error control is untouched, so the aircraft keeps turning smoothly.
struct PostArcXtkSuppress {
    double remainSec = 0.0;

    void update(bool onArc, double dt, double windowSec) {
        if (onArc) remainSec = std::max(0.0, windowSec);
        else remainSec = std::max(0.0, remainSec - std::max(dt, 0.0));
    }
    double xtk(double xtkNm, bool onArc) const {
        return (!onArc && remainSec > 0.0) ? 0.0 : xtkNm;
    }
};

// Synthetic inbound course for a single-point first leg.  The FF757 LEGS
// page starts at the active waypoint, so the first real fix of a mid-route
// scan has no start fix and its inbound line is rebuilt from the FMS CDI
// course on every frame.  The FMS sequences to the next leg at ITS turn
// initiation point - the moment the plugin's own fly-by arc at that fix
// starts - and the CDI course steps to the next leg.  Followed blindly, the
// synthetic inbound rotates with it, the corner vanishes from the geometry
// and guidance homes the new line from 60 deg of track error at full bank
// (live ZSHC SUPA8D HC604, 2026-11-29: ANP 2.94 NM, bankCmd -25).
//
// A course step larger than kStableDeg is adopted only after it has
// persisted ~2 s, and never once the turn zone has frozen the leg, so the
// FMS sequencing step cannot rotate the inbound under an arc that has
// already begun.  Slow or small course changes are followed directly.  The
// state is re-initialised whenever the guidance leg changes.
struct SyntheticInboundCourse {
    static constexpr int kAdoptFrames = 40;    // ~2 s at the 20 Hz flight loop
    static constexpr double kStableDeg = 3.0;

    int leg = -1;
    double courseTrue = 0.0;
    double candTrue = 0.0;
    int candFrames = 0;
    bool frozen = false;

    void reset() { *this = SyntheticInboundCourse(); }

    void freeze() { frozen = true; }

    double update(int guideLeg, double cdiCourseTrue) {
        if (guideLeg != leg) {
            leg = guideLeg;
            courseTrue = cdiCourseTrue;
            candTrue = cdiCourseTrue;
            candFrames = 0;
            frozen = false;
            return courseTrue;
        }
        if (frozen) return courseTrue;
        if (std::abs(normalize180(cdiCourseTrue - courseTrue)) <= kStableDeg) {
            courseTrue = cdiCourseTrue;
            candFrames = 0;
        } else if (std::abs(normalize180(cdiCourseTrue - candTrue)) <= kStableDeg) {
            if (++candFrames >= kAdoptFrames) {
                courseTrue = cdiCourseTrue;
                candFrames = 0;
            }
        } else {
            candTrue = cdiCourseTrue;
            candFrames = 0;
        }
        return courseTrue;
    }
};

// Hold the previous direct-bank target briefly when the guidance leg changes.
// On a leg change cross-track is re-measured against the NEW leg, so a large
// xtk can briefly out-vote the track error and produce a bank command of the
// opposite sign: the aircraft rolls the wrong way for a second and then
// resumes the turn (live 2026-11-29: bankCmd -17.0 -> +15.6 at a leg change,
// actual roll +3.3, next frame -25.0).  Freezing the target across that
// transient removes the twitch without changing steady-state guidance.
// Bank command to use when ComputeBankTarget() drops the arc feed-forward on
// its direction-consistency checks but the aircraft is STILL on a planned
// fly-by arc.  Falling through to the normal cross-track controller is wrong
// there: xtk is measured against a straight leg, so on an arc it can command
// full bank of the opposite sign (live 2026-11-29: -15.4 -> +25.0 on a left
// arc, the aircraft rolled right mid-turn).  Keep the planned turn direction,
// allow only the same +/-4 deg track trim the feed-forward branch allows, and
// never let that trim reverse the turn.
inline double ArcFeedForwardFallbackDeg(double turnBankDeg, double trackErrDeg,
                                        double kTrack, double maxBankDeg) {
    const double corr = std::clamp(0.3 * kTrack * trackErrDeg, -4.0, 4.0);
    const double cmd = turnBankDeg + corr;
    if (cmd * turnBankDeg < 0.0) return turnBankDeg;
    return std::clamp(cmd, -maxBankDeg, maxBankDeg);
}

struct BankLegHold {
    int lastLeg = -1;
    double lastBase = 0.0;
    bool haveBase = false;
    double holdSec = 0.0;
    double lastBank = 0.0;
    bool haveBank = false;
    bool lastFeedForward = true;
    bool haveFeedForward = false;

    double apply(double target, double dt, int activeLeg, double baseDeg,
                 double holdSeconds, bool feedForward = true) {
        const bool baseChanged =
            !haveBase || (std::isfinite(baseDeg) && std::isfinite(lastBase) &&
                          std::abs(normalize180(baseDeg - lastBase)) > 2.0);
        // ComputeBankTarget() can drop the arc feed-forward mid-leg when the
        // target-course trend disagrees with the planned bank direction.
        // That path also re-measures xtk and can flip the command sign, with
        // no leg or base change to trigger the hold (live 2026-11-29: ff 1->0,
        // bankCmd -15.4 -> +25.0 on an unchanged left arc).
        const bool ffLost = haveFeedForward && lastFeedForward && !feedForward;
        lastFeedForward = feedForward;
        haveFeedForward = true;
        const bool changed = activeLeg != lastLeg || baseChanged || ffLost;
        if (changed) {
            if (haveBank) holdSec = std::max(0.0, holdSeconds);
            lastLeg = activeLeg;
            lastBase = baseDeg;
            haveBase = std::isfinite(baseDeg);
        }
        if (!haveBank) {
            haveBank = true;
            lastBank = target;
            return target;
        }
        if (holdSec > 0.0) {
            holdSec = std::max(0.0, holdSec - std::max(dt, 0.0));
            if (holdSec > 0.0) return lastBank;
        }
        lastBank = target;
        return target;
    }
};

struct AircraftState {
    bool valid = false;
    bool onGround = true;
    bool apEngaged = false;
    bool lnavOverride = false;
    bool lnavModeDetected = false;
    bool vnavMode = false;
    bool vnavSpeedMode = false;  // VNAV SPD: pitch is used to hold speed

    double lat = 0.0;
    double lon = 0.0;
    double trackTrueDeg = 0.0;
    double magVarDeg = 0.0;
    double gsKts = 0.0;
    double altFt = 0.0;
    double vsFpm = 0.0;
    double vsAccelFpmPerSec = 0.0;
    double iasKts = 0.0;
    double selectedAltFt = 0.0;  // MCP altitude (0 when unavailable)
    double fdRollDeg = 0.0;      // FF757-owned FD roll (positive right)
};

struct CdiInput {
    bool valid = false;
    bool xtkValid = false;
    double courseMagDeg = 0.0;
    double distanceNm = 0.0;
    double xtkNm = 0.0;          // CDI dot sign, or correction sign when signIsCorrection
    bool signIsCorrection = false;
    int fromTo = 0;
};

struct LnavResult {
    bool active = false;
    bool routeBased = false;
    bool cdiFallback = false;
    int activeWpt = -1;
    int activeLeg = -1;
    int nextLeg = -1;
    double xtkNm = 0.0;          // positive = right of course (route convention)
    double distanceNm = 0.0;
    double baseCourseMagDeg = 0.0;
    double desiredCourseMagDeg = 0.0;
    double correctionDeg = 0.0;
    double rollCorrectionDeg = 0.0;
    double turnProgress = 0.0;
    // Feed-forward bank for the planned turn (RF or fly-by arc).  The direct
    // bank mode uses this so the aircraft rolls to the arc's bank immediately
    // instead of waiting for track error to build up.
    double turnBankDeg = 0.0;
    bool turnBankValid = false;
    // Radial error against the planned fly-by circle (+ = outside).
    // Zero on RF arcs and outside a turn-anticipation block.
    double turnRadialErrNm = 0.0;
    // True only while the EXPERIMENTAL RF-style fly-by arc owns the bank.
    // RF ARC legs leave this false, so their bank controller is untouched.
    bool flybyArcActive = false;
    // Fly-by diagnostics (0 / -1 when not in a turn-anticipation block).
    double turnRemainNm = 0.0;
    double turnTangentNm = 0.0;
    double turnArcDeg = 0.0;
    int turnZone = 0;
    // FD-led path turn (lnav_turn_mode=1).  Total turn angle and planned
    // radius of the fly-by arc (0 outside a turn-anticipation block), the
    // feed-forward weight in effect (0 at the tangent point, 1 mid-arc, 0 at
    // roll-out), and whether the reference is the outbound course (roll-out
    // window) rather than the arc tangent.
    double turnArcTotalDeg = 0.0;
    double turnRadiusNm = 0.0;
    double turnFeedForwardWeight = 0.0;
    bool turnRollOut = false;
    // Straight-leg GPS CDI deviation used for convergence (+ = correction to
    // the right, i.e. aircraft left of the FMS course line), 0 when not in use.
    double cdiCorrectionNm = 0.0;
    // RNP / ANP monitoring (777 FMC style).  rnpNm = 0 when monitoring is off.
    double rnpNm = 0.0;              // required navigation performance in effect
    double anpNm = 0.0;              // actual navigation performance estimate
    bool rnpUnable = false;          // ANP exceeded RNP, sustained (hysteresis)
    std::string source;
    std::string note;
};

struct VnavResult {
    bool active = false;
    bool pathBased = false;
    bool passThrough = false;    // true = do not write FD pitch at all
    double targetAltFt = 0.0;
    double requiredVsFpm = 0.0;
    double vsErrorFpm = 0.0;
    double correctionDeg = 0.0;
    // Integrated vertical-path deviation (ft, negative = above the profile).
    // Used to hold pitch authority while the aircraft is genuinely off path
    // instead of releasing into the FD deadband and handing pitch back to the
    // FF757 on the first small VS-error frame.
    double pathErrorFt = 0.0;
    bool pathHeld = false;
    // Speed-limit summary (FAR 250 KT below 10000 ft or DECEL point).  Used
    // for the status window and for pitch softening so the path ends at the
    // constraint at the right speed instead of forcing a hard brake at the
    // fix.  targetSpdKt = 0 means no speed constraint ahead.
    double targetSpdKt = 0.0;
    double targetSpdDistNm = 0.0;  // distance along the route to the fix
    double targetSpdLeadNm = 0.0;  // deceleration lead distance, 0 when none
    std::string source;
    std::string note;
};

class Guidance {
public:
    LnavResult computeLnav(const AircraftState& state,
                           const RouteSnapshot& route,
                           const CdiInput& cdi,
                           const Config& cfg);

    VnavResult computeVnav(const AircraftState& state,
                           const RouteSnapshot& route,
                           const Config& cfg,
                           double dtSec = 0.0);

    void reset();

    int cdiSign() const { return cdiSign_; }

private:
    int cdiSign_ = 1;   // +1: positive CDI dot means "turn right"
    int cdiDisagreeCount_ = 0;
    int fdRollDisagreeCount_ = 0;
    // Set once a trusted route cross-track has confirmed the dot sign.  The
    // FD-roll bootstrap must not flip it afterwards: during a recovery turn
    // the FF757 banks towards its own course while the aircraft is still off
    // the CDI, which reads as the opposite sign.
    bool cdiSignVerified_ = false;

    // CDI cross-check hysteresis.  A single frame of disagreement (route
    // rescan, sequencing, a lagging FMS course) must not drop LNAV to GPS CDI
    // steering; both checks need ~2 s of continuous disagreement.
    int cdiCourseRejectCount_ = 0;
    int cdiDistRejectCount_ = 0;

    // Short route gap: hold the last route-based command for ~1 s when the
    // snapshot is momentarily unusable instead of falling back to CDI dots.
    bool holdValid_ = false;
    int holdFrames_ = 0;
    double holdCourseMagDeg_ = 0.0;
    double holdXtkNm_ = 0.0;
    double holdDistNm_ = 0.0;

    // ANP estimator: low-passed mean |cross-track|, doubled for a ~95%
    // containment proxy.  The alert uses hysteresis so a noisy edge does not
    // flash the message.
    double anpMeanAbsXtk_ = 0.0;
    bool anpInit_ = false;
    int rnpExceedCount_ = 0;
    int rnpRecoverCount_ = 0;
    bool rnpUnable_ = false;

    // RF arc tracking state.  Arc progress is unwrapped incrementally so arcs
    // longer than 180 deg do not wrap; the state is re-initialised whenever a
    // different leg becomes active.
    int rfLegIdx_ = -1;
    double rfLastRadialDeg_ = 0.0;
    double rfProgressDeg_ = 0.0;

    // LNAV turn-transition state.  The FF757 FMS sequences to the next leg
    // several miles before the fix at high speed.  Following that immediately
    // makes the plugin chase the new leg's line with a 30 deg intercept,
    // starting the turn far too early.  The compromise latch keeps steering
    // the previous leg until the aircraft has passed the shared fix (the
    // projection onto the inbound leg passes the fix while the fly-by arc is
    // still being flown), then hands over to the FMS-active leg.
    //
    // The intercept magnitude in use at the sequencing frame is carried for a
    // few seconds and decayed linearly; it is tied to one leg change only so a
    // later leg cannot inherit a stale turn command.
    int lastGuideLeg_ = -1;
    double lastInterceptDeg_ = 0.0;
    double cornerCarryDeg_ = 0.0;
    int cornerCarryFrames_ = 0;
    // Inbound course in use for a single-point (no start fix) guide leg.
    SyntheticInboundCourse synthCourse_;
    // Sticky leg latch.  The FMS can sequence two or more legs within one
    // high-speed turn (HC306 -> HC606 -> SUPAR in the live departure), so a
    // latch that is recomputed from route.activeLeg every frame would abandon
    // the turn when the second sequence arrives.  Hold this leg until the
    // aircraft passes its end fix.
    int latchedLeg_ = -1;

    // Corner hold.  Set while a fly-by arc is being flown, so that a sequence
    // arriving before the arc is finished keeps the corner geometry instead
    // of dropping it; cleared when the arc ends.  See TurnHoldStillNeeded().
    bool turnHoldValid_ = false;
    int turnHoldLeg_ = -1;
    double turnHoldOutboundMag_ = 0.0;
    double turnHoldRadiusNm_ = 0.0;

    // VNAV pitch-authority state.  vnavPathHeld_ keeps the plugin on pitch
    // after a correction starts, with hysteresis, until both the VS error and
    // the integrated path deviation are small.  vnavPathErrorFt_ integrates
    // vsError (ft, negative = above profile) so a small instantaneous error
    // cannot hide a persistent altitude deviation.
    bool vnavPathHeld_ = false;
    double vnavPathErrorFt_ = 0.0;
    int vnavTargetIndex_ = -1;
    // Last E/D waypoint of the profile-mode path.  Kept separate from
    // vnavTargetIndex_ because the legacy target is the first differing
    // altitude while the profile is anchored on the last one; sharing the
    // index would reset the pitch latch on every frame.
    int vnavProfileEndWpt_ = -1;

    // Shared RNP/ANP monitor: phase RNP selection, ANP low-pass and the
    // hysteresis alert.  absLateralErrNm is |cross-track| on straight legs,
    // |radial error| on RF arcs and planned fly-by arcs, and the outbound
    // cross-track once a fly-by arc has been completed (the path being flown).
    void updateRnp(const Config& cfg, double absLateralErrNm,
                   double distToDestNm, LnavResult& out);
};

} // namespace lvnv
