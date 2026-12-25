// FF757 RF (radius-to-fix) bank control and end-of-arc bridge.
//
// Reference: LR330's RF stack (rf_bank.h / rf_entry_test).  The parts that
// transfer directly are:
//   * an RF leg gets its own bank law, so the generic direction/trend gate can
//     never disable radial capture and send the arc to a bank-only fallback;
//   * the arc's physical identity (exit fix + radius + successor) survives a
//     CDU rescan and keeps the exit bridge alive until sequencing advances;
//   * adjacent same-direction RF arcs continue the turn instead of unloading.
//
// The RF law is NOT a bit-for-bit copy of LR330's.  On FF757 the autopilot
// has a much slower roll response (about 0.2 deg/s of roll per degree of FD
// lead, plus slew/lag), and the first direct port (1.2.92 +rffix) did this on
// the live 2026-12-17 flight:
//     nominal +8.4 deg, inside error only -0.01 NM, track 127.8 vs target
//     115.4: rtc=-17.4 from the unbounded kTrack*trackErr inside branch,
//     bankCmd=-9.0, then -13.7.  The aircraft rolled through level and the
//     next frames reversed again, leaving a growing S-turn.
// The live 1.2.92 log also started that arc 0.44 NM inside with 21.7 deg of
// excess track because guidance had treated the following RF arc's exit chord
// as an ordinary fly-by corner; that entry defect is fixed separately in
// guidance.cpp (rf_entry_test).
//
// FF757 adaptation in RfBankTargetDeg():
//   * track trim is bounded (default 10 deg) both inside and outside;
//   * the inside capture gain ramps in only as the radial error grows, instead
//     of jumping from 0.3*kTrack to kTrack at the zero crossing;
//   * the damped radial term runs both inside and outside, with the same sign
//     convention as the existing arc helper, but can never reverse the turn by
//     itself (limit |turnBank|-0.5);
//   * total bank against the planned turn is capped at maxReverseBankDeg
//     (default 8 deg), so a large error can widen the path without commanding
//     a full opposite-bank reversal.
// Header-only and free of XPLM so it can be host-tested without X-Plane.
#pragma once

#include <algorithm>
#include <cmath>
#include <string>

#include "guidance.h"

namespace lvnv {

struct RfBankTuning {
    double captureTrimMaxDeg = 10.0;      // bound on heading-error trim
    double radialGainDegPerNm = 8.0;       // radial-error capture
    double radialDampDegPerNmPerSec = 8.0; // radial-rate damping
    double radialMaxDeg = 6.0;             // radial-term bound
    double maxReverseBankDeg = 8.0;        // bound on bank against arc turn
    double insideFullGainErrorNm = 0.15;   // |inside error| where full gain starts
    // +rfswing+rfentryidx+rfinsidefloor: an inside error may shallow the bank, but never below this
    // fraction of the nominal arc bank and never across zero -- while the
    // error stays inside the band the radial capture is sized for.  The floor
    // holds up to insideFloorFullNm and fades linearly to nothing at
    // insideFloorFadeEndNm; beyond that the bounded reverse bank is back.
    double insideBankFloorFrac = 0.35;
    double insideFloorFullNm = 0.15;
    double insideFloorFadeEndNm = 0.35;
};

struct RfBankRuntime {
    // Previous commanded-bank direction / course trend are kept only for
    // diagnostics; the RF law does not drop its feed-forward when gated.
    bool feedForwardUsed = true;
    bool trendInit = false;
    double lastDesiredMagDeg = 0.0;
    bool radialRateInit = false;
    double lastRadialErrNm = 0.0;

    void reset() { *this = RfBankRuntime{}; }
};

struct RfBankDebug {
    bool feedForwardUsed = true;
    bool outsideCircle = false;
    bool directionWouldDrop = false;
    bool trendWouldDrop = false;
    double gateErrDeg = 0.0;
    double courseDeltaDeg = 0.0;
    double trackTrimDeg = 0.0;
    double radialTrimDeg = 0.0;
};

// Dedicated RF bank target (degrees, positive = right bank).
//
// Inputs are the current guidance result (nominal arc bank, desired course,
// radial error and tangent), the aircraft's magnetic ground track and the
// configured track gain.  `dt` is used only for the radial-rate estimate.
inline double RfBankTargetDeg(const LnavResult& l, double trackMagDeg,
                              double kTrack, double maxBankDeg, double dt,
                              const RfBankTuning& tuning, RfBankRuntime& runtime,
                              RfBankDebug* debug = nullptr) {
    if (!(maxBankDeg > 0.0) || !std::isfinite(maxBankDeg)) return 0.0;
    if (!std::isfinite(l.turnBankDeg) || !std::isfinite(trackMagDeg) ||
        !std::isfinite(l.desiredCourseMagDeg) || !std::isfinite(l.turnRadialErrNm)) {
        return clampd(l.turnBankDeg, -maxBankDeg, maxBankDeg);
    }
    const double nominalSigned = clampd(l.turnBankDeg, -maxBankDeg, maxBankDeg);
    const double trackErr = normalize180(l.desiredCourseMagDeg - trackMagDeg);
    const double gateErr = l.arcTangentValid
                               ? normalize180(l.arcTangentMagDeg - trackMagDeg)
                               : trackErr;

    // Diagnostics only.  LR330's RF law keeps its feed-forward even when the
    // generic direction/trend check would have rejected it; the straight
    // fly-by fallback drops radial capture and loses an inside arc.
    const double dropDeg = runtime.feedForwardUsed ? 2.0 : 0.5;
    const bool directionWouldDrop =
        std::abs(gateErr) > dropDeg && gateErr * nominalSigned < 0.0;
    const double courseDelta =
        normalize180(l.desiredCourseMagDeg - runtime.lastDesiredMagDeg);
    const bool trendWouldDrop =
        runtime.trendInit && std::abs(courseDelta) > 0.12 &&
        courseDelta * nominalSigned < 0.0;
    runtime.trendInit = true;
    runtime.lastDesiredMagDeg = l.desiredCourseMagDeg;
    runtime.feedForwardUsed = true;   // dedicated RF law always owns the arc

    double radialRate = 0.0;
    if (runtime.radialRateInit && dt > 1.0e-3) {
        radialRate = clampd(
            (l.turnRadialErrNm - runtime.lastRadialErrNm) / dt, -2.0, 2.0);
    }
    runtime.lastRadialErrNm = l.turnRadialErrNm;
    runtime.radialRateInit = true;

    // --- bounded track-error trim -----------------------------------------
    // Ordinary fly-by/RF trim uses 0.3*kTrack.  LR330 lets it grow to the full
    // kTrack and does not clamp it inside the circle; on FF757 that is the
    // unstable term.  Ramp from the ordinary 0.3*kTrack only after the inside
    // error grows beyond the noise band, and cap the result.
    const bool inside = l.turnRadialErrNm < 0.0;
    const double baseGain = 0.3 * std::max(kTrack, 0.0);
    double gain = baseGain;
    if (inside && kTrack > baseGain) {
        const double width = std::max(tuning.insideFullGainErrorNm, 1.0e-3);
        const double t = clampd(-l.turnRadialErrNm / width, 0.0, 1.0);
        const double smooth = t * t * (3.0 - 2.0 * t);
        gain = baseGain + (kTrack - baseGain) * smooth;
    }
    const double trimCap = std::max(0.0, tuning.captureTrimMaxDeg);
    const double trackTrim = clampd(gain * trackErr, -trimCap, trimCap);

    // --- damped radial capture --------------------------------------------
    // Same sign convention as ArcRadialBankCorrectionDeg: a positive raw term
    // adds bank in the planned turn direction (right arc = +, left arc = -).
    // Unlike that helper there is no 0.1 NM deadband (the smooth inside gain
    // already avoids a mode switch at zero) and the correction may shallow an
    // inside arc but cannot reverse it on its own.
    const double radialCap = std::max(0.0, tuning.radialMaxDeg);
    const double rawRadial =
        tuning.radialGainDegPerNm * l.turnRadialErrNm +
        tuning.radialDampDegPerNmPerSec * radialRate;
    const double radialLimit =
        std::max(0.0, std::abs(nominalSigned) - 0.5);
    double radialTrim = 0.0;
    if (radialCap > 0.0 && nominalSigned != 0.0) {
        const double capped =
            clampd(rawRadial, -radialCap, radialCap);
        const double limited = clampd(capped, -radialLimit, radialLimit);
        radialTrim = nominalSigned > 0.0 ? limited : -limited;
    }

    double command = nominalSigned + trackTrim + radialTrim;
    // No full opposite-bank reversal for FF757.  Widening an inside path is
    // allowed, but bounded: the 1.2.92 flight saw a commanded -25 deg against
    // a +8.4 deg planned turn; that is far beyond what this roll response can
    // use without overshooting the other way.
    const double reverseCap = std::max(0.0, tuning.maxReverseBankDeg);
    if (command * nominalSigned < 0.0) {
        if (nominalSigned > 0.0) command = std::max(command, -reverseCap);
        else command = std::min(command, reverseCap);
    }
    // +rfswing+rfentryidx+rfinsidefloor: inside-correction floor.  Live 2026-12-25 leg 1 (R4.70 left,
    // nominal -11.0, rerr -0.12 NM): the track trim saturated at +10 and the
    // radial term added +1.7, so the command was +0.7 -- the aircraft flew
    // straight through 10 deg of arc and fell 20 deg behind the tangent, which
    // then inflated the reversal swing at the junction.  Inside the RNP-sized
    // band an inside error must shallow the bank, never cancel or reverse it:
    // the FF757's slow roll turns a reversal into an S-turn (1.2.92 flight,
    // bankCmd -9.0 -> -13.7).
    //
    // The floor is band-limited.  An absolute one could not recover a gross
    // entry error: the closed-loop model of the logged 1.2.92 frame (R12,
    // 0.44 NM inside with 21.75 deg of excess track) peaked 1.70 NM inside and
    // ended at +0.094 NM, because the aircraft has to bank AGAINST the arc to
    // widen its path.  Beyond insideFloorFadeEndNm the reverse cap above is
    // the only limiter again.
    double floorFrac = 0.0;
    if (l.turnRadialErrNm < 0.0 &&
        tuning.insideFloorFadeEndNm > tuning.insideFloorFullNm) {
        floorFrac =
            clampd((tuning.insideFloorFadeEndNm + l.turnRadialErrNm) /
                       (tuning.insideFloorFadeEndNm -
                        tuning.insideFloorFullNm),
                   0.0, 1.0) *
            clampd(tuning.insideBankFloorFrac, 0.0, 1.0);
    }
    //
    // The floor only exists inside its band.  Applied unconditionally it is a
    // max(command, 0) once floorFrac reaches zero, which cancels the bounded
    // reverse bank above and leaves a gross entry error unrecoverable (the
    // closed-loop model of the 1.2.92 frame then never commands a reverse and
    // peaks 1.32 NM inside).  Outside the band the reverse cap is in charge.
    if (floorFrac > 0.0) {
        if (nominalSigned > 0.0) {
            command = std::max(command, floorFrac * nominalSigned);
        } else if (nominalSigned < 0.0) {
            command = std::min(command, floorFrac * nominalSigned);
        }
    }
    command = clampd(command, -maxBankDeg, maxBankDeg);

    if (debug) {
        debug->feedForwardUsed = true;
        debug->outsideCircle = l.turnRadialErrNm > 0.0;
        debug->directionWouldDrop = directionWouldDrop;
        debug->trendWouldDrop = trendWouldDrop;
        debug->gateErrDeg = gateErr;
        debug->courseDeltaDeg = courseDelta;
        debug->trackTrimDeg = trackTrim;
        debug->radialTrimDeg = radialTrim;
    }
    return command;
}

// Physical identity of an RF arc leg.  Leg / waypoint indices are NOT a stable
// identity: every CDU rescan renumbers the cache.  Ported from LR330's RF
// bridge so the end-of-arc guard survives that renumbering.
struct RfArcIdentity {
    std::string fixId;       // exit fix of the arc leg
    double radiusNm = 0.0;   // arc radius of that leg
    std::string nextId;      // fix after the arc; separates repeated exit fixes
};

inline bool RfArcIdentityValid(const RfArcIdentity& id) {
    return !id.fixId.empty() && id.radiusNm >= 0.3 &&
           std::isfinite(id.radiusNm);
}

// Same physical arc?  The radius is printed as a whole NM while CIFP carries
// 0.001 NM, hence the 0.25 NM tolerance.  A missing nextId on either side (the
// route tail has not been scanned yet) must NOT release the bridge: rolling
// out of a live arc is worse than holding a bounded exit command a bit longer.
inline bool RfArcIdentitySame(const RfArcIdentity& a, const RfArcIdentity& b) {
    if (!RfArcIdentityValid(a) || !RfArcIdentityValid(b)) return false;
    if (a.fixId != b.fixId) return false;
    if (std::abs(a.radiusNm - b.radiusNm) > 0.25) return false;
    if (!a.nextId.empty() && !b.nextId.empty() && a.nextId != b.nextId) {
        return false;
    }
    return true;
}

// Identity of the RF arc leg `legIdx` in the current route snapshot.  An
// invalid identity means "this leg is not a usable RF arc".
inline RfArcIdentity RfArcIdentityFromLeg(const RouteSnapshot& route,
                                          int legIdx) {
    RfArcIdentity id;
    const RouteLeg* leg = route.leg(legIdx);
    if (!leg || !leg->rfArc || leg->rfTurn == 0) return id;
    const RouteWaypoint* exitW = route.waypoint(leg->lastWpt);
    if (!exitW || exitW->id.empty()) return id;
    id.fixId = exitW->id;
    id.radiusNm = leg->rfRadiusNm;
    const RouteWaypoint* nextW = route.waypoint(leg->lastWpt + 1);
    if (nextW) id.nextId = nextW->id;
    return id;
}

// Exit tangent of the arc (true): the course the aircraft must roll out on.
inline double RfLegExitTangentTrueDeg(const RouteLeg& leg) {
    return normalize360(leg.rfRadialEndDeg +
                        static_cast<double>(leg.rfTurn) * 90.0);
}

// Tangent of the arc at the aircraft (true): the path the arc itself is still
// steering to at the aircraft's current radial.
inline double RfLegTangentTrueDegAt(const RouteLeg& leg, double acLat,
                                    double acLon) {
    const double radial =
        bearingTrue(leg.rfCenterLat, leg.rfCenterLon, acLat, acLon);
    return normalize360(radial + static_cast<double>(leg.rfTurn) * 90.0);
}

// Does the leg after this arc continue the same turn as another RF arc?
// (Chained arcs, e.g. the ZULS departure.)  Freezing the exit tangent there
// would roll the aircraft out of a turn that has to keep going.
inline bool NextLegContinuesArc(const RouteSnapshot& route, int legIdx) {
    const RouteLeg* leg = route.leg(legIdx);
    if (!leg || !leg->rfArc || leg->rfTurn == 0) return false;
    const RouteLeg* after = route.leg(legIdx + 1);
    return after && after->rfArc && after->rfTurn == leg->rfTurn &&
           after->rfTurn != 0;
}

// An RF leg can reach its computed radial end before sequencing advances.
// While the tracked leg is the SAME PHYSICAL ARC, hold its exit tangent with a
// bounded course-only command instead of letting the straight-leg law rebuild
// a synthetic turn and demand full opposite bank.  A real leg advance changes
// the identity and releases this bridge immediately.
inline bool RfExitBridgeActive(const std::string& source, bool rememberedRf,
                               bool trackedArc, const RfArcIdentity& remembered,
                               const RfArcIdentity& tracked) {
    return source != "RF ARC" && rememberedRf && trackedArc &&
           RfArcIdentitySame(remembered, tracked);
}

// Which course the bridge steers to: the frozen exit tangent, or the arc's own
// tangent at the aircraft when the next leg continues the same turn.
inline double RfExitBridgeRefCourseMagDeg(double exitCourseMagDeg,
                                          double liveArcTangentMagDeg,
                                          bool followArc) {
    return followArc ? liveArcTangentMagDeg : exitCourseMagDeg;
}

// Bounded exit-bridge bank.  Holding a FIXED exit tangent is a soft course-only
// law; following a live arc tangent (same-direction chained arcs) is path
// tracking and uses the normal track gain.  Either way the result is capped.
inline double RfExitBridgeBankDeg(double refCourseMagDeg, double trackMagDeg,
                                  double kTrack, double trimMaxDeg = 10.0,
                                  bool followArc = false) {
    const double gain = followArc ? kTrack : 0.3 * kTrack;
    return clampd(gain * normalize180(refCourseMagDeg - trackMagDeg),
                  -std::max(0.0, trimMaxDeg), std::max(0.0, trimMaxDeg));
}

} // namespace lvnv
