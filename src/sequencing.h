#pragma once

// Pure sequencing helpers shared by the CDU route reader's active-index
// sources (LEGS page poll, Airnav anchor, geometric fallback, rescan remap).
// Header-only and free of XPLM so they can be unit-tested; cdu_reader.cpp
// includes this instead of carrying private copies.
//
// Background: the FF757 advances its TO waypoint at the turn-initiation
// point, i.e. several miles BEFORE the fix, so every index source has to be
// gated on "has the aircraft actually been through the corner?" or the
// plugin's own fly-by arc is abandoned the moment it starts.

#include "geo.h"
#include "route_model.h"

#include <algorithm>
#include <cmath>

namespace lvnv {

// Distance from the fix inside which no "overflown" release applies.  On a
// fly-by arc the aircraft passes about R*(1-cos(delta/2)) from the fix at
// half sweep, so a plain "within 1.5 NM" release cut arcs in half.
constexpr double kSequenceReachedNm = 1.5;

// An "overflown" fix must be overflown, not abeam.  The along-track projection
// onto the inbound course is positive for any aircraft in the forward
// half-plane, including one sitting 5 NM off to the side: live ZSPD 16R
// 2026-12-03 19:2x, the aircraft was 6.5 NM short of PD311 but 5.4 NM abeam,
// so the inbound projection read +3.5 NM and the stall escape skipped the
// corner (2 -> 3).  Guidance then flew the PD311 -> PD302 leg from 6 NM off,
// commanded a 40 deg intercept (25 deg of bank) and turned the aircraft 100
// deg six miles early.  Cap the cross-track distance for both escape tests.
constexpr double kOverflownCrossNm = 2.0;

// A turn that has been *completed* looks different from a turn that is merely
// under way: the wings are on the outbound course.  The cross-track gates above
// all assume the aircraft came back to the outbound line, which a wide or early
// turn never does - it rolls out parallel to that line, several miles abeam.
// Live ZSPD 16R 2026-12-03 19:5x: the corner at SS303 (75 deg right, 460 kt,
// planned radius 7.6 NM) was dropped ~2 NM before its tangent point, the
// aircraft was turned from 288 to 356 while still 7 NM west of the fix, and no
// gate released it (the fix was 6 NM abeam, every gate held) so guidance re-armed
// the corner it could no longer fly and held it with `arc` pinned at 75.2/75.2.
// Track alignment with the outbound course is the evidence that the corner is
// behind us, and unlike the cross-track it does not care how wide the turn was.
constexpr double kTurnedOutboundDeg = 15.0;

// Track alignment alone cannot tell "corner flown" from "corner entered" on a
// shallow turn: there the inbound and outbound courses are a few degrees
// apart, so an aircraft still 10 NM before the fix can already look aligned.
// The along-track gate below therefore stays at -1.0 NM unless the aircraft has
// also left the INBOUND course by a wide margin - something a shallow turn, or
// a wind correction, cannot produce.
//
// That second piece of evidence is what makes the gate safe to relax to -4 NM
// on a real corner.  ZSPD 16R 2026-12-03 19:5x was a 75 deg right turn dropped
// ~2 NM before its tangent point: the aircraft rolled out 6 NM abeam of SS303
// with its along-track projection at about -0.85 NM, i.e. 0.15 NM inside the
// old -1.0 NM gate, and the fix was held until the flight ended with `arc`
// pinned at 75.2/75.2.  A few hundred metres earlier and the same corner would
// have deadlocked again.
constexpr double kTurnedFromInboundDeg = 25.0;
constexpr double kTurnedOutboundAheadNm = 4.0;

struct AlongCrossNm {
    double along;
    double cross;
};

inline AlongCrossNm ProjectOnTrack(double lat, double lon,
                                   const RouteWaypoint& origin, double crsDeg) {
    const double midLatRad = deg2rad((lat + origin.lat) * 0.5);
    const double northNm = (lat - origin.lat) * 60.0;
    const double eastNm = (lon - origin.lon) * 60.0 * std::cos(midLatRad);
    const double c = std::cos(deg2rad(crsDeg));
    const double s = std::sin(deg2rad(crsDeg));
    return {northNm * c + eastNm * s, -northNm * s + eastNm * c};
}

// Same test as the reader's ValidLatLon: (0,0) is treated as "no position"
// (the X-Plane default before the aircraft is placed), not as a fix on the
// equator.
inline bool SequencingPositionValid(double lat, double lon) {
    return std::isfinite(lat) && std::isfinite(lon) &&
           std::abs(lat) <= 90.0 && std::abs(lon) <= 180.0 &&
           !(std::abs(lat) < 0.00001 && std::abs(lon) < 0.00001);
}

// True when the aircraft has already passed a waypoint along its outbound
// leg.  Used to tell a genuinely stale CDU page from a page that is merely
// lagging behind the geometric sequencing.
inline bool WaypointBehind(const RouteSnapshot& route, int idx, double lat, double lon) {
    const RouteWaypoint* cur = route.waypoint(idx);
    if (!cur || !cur->posValid) return false;

    // An RF leg is a circle, so the chord projection below is meaningless on
    // it: an aircraft flying the arc sits off the chord and projects *before*
    // the exit for the whole turn, which let a lagging CDU page rewind the
    // active leg mid-arc (ZULS DEP28L DUM28, 2026-11-28).  Use the arc's own
    // radial progress instead.
    const RouteLeg* arc = route.leg(idx);
    if (arc && arc->rfArc && arc->rfTurn != 0 && arc->rfRadiusNm > 0.3 &&
        arc->rfTotalSweptDeg > 5.0) {
        const double radialNow = bearingTrue(arc->rfCenterLat, arc->rfCenterLon,
                                             lat, lon);
        const double swept = normalize180(static_cast<double>(arc->rfTurn) *
                                          (radialNow - arc->rfRadialStartDeg));
        return std::isfinite(swept) &&
               swept > arc->rfTotalSweptDeg - 0.5;
    }

    const RouteWaypoint* nxt = route.waypoint(idx + 1);
    if (!nxt || !nxt->posValid) return false;
    const double crs = bearingTrue(cur->lat, cur->lon, nxt->lat, nxt->lon);
    const double midLatRad = deg2rad((lat + cur->lat) * 0.5);
    const double northNm = (lat - cur->lat) * 60.0;
    const double eastNm = (lon - cur->lon) * 60.0 * std::cos(midLatRad);
    const double alongNm =
        northNm * std::cos(deg2rad(crs)) + eastNm * std::sin(deg2rad(crs));
    return std::isfinite(alongNm) && alongNm > 0.3;
}

// The single gate every index source goes through before moving the active
// fix from `idx` to the next one.  False = hold, the fix has not been reached.
//
// Release only when the aircraft has actually gone through the corner:
//  * past the inbound perpendicular (overflown fix), or
//  * rolled out on the outbound leg (past its perpendicular AND laterally
//    back on that leg), or
//  * the hard escape: far beyond the fix and already tracking outbound.
//
// Three live traces shaped this guard:
//  * 1.2.42 used only WaypointBehind (outbound chord).  At HC307 (153 -> 63,
//    a 90 deg left turn) that projection stays near zero on approach *and*
//    after an overshoot, so the index never sequenced again.
//  * 1.2.43 added an unconditional "within 1.5 NM" release.  On a fly-by arc
//    the aircraft passes less than a NM from the fix halfway through the turn,
//    so that release cut the arc in half.
//  * 1.2.44/1.2.45 released single-point legs and synthetic pseudo-fixes
//    unconditionally, because with no inbound line nothing could be tested.
//    That also released the FIRST REAL waypoint of a mid-route scan
//    unconditionally: live ZSHC SUPA8D 2026-11-29 (LEG L1 at 11:40), the
//    HC604 -> HC307 departure, the active index left HC604 ten degrees into
//    its 81 deg arc as soon as the FMS sequenced, guidance homed the next
//    leg from 60 deg of track error and ANP read 2.94 NM.  When the LEGS row
//    prints the inbound course (RouteLeg::inboundCourseValid) the corner is
//    now protected through a synthetic inbound line, exactly the line the
//    guidance flies for that leg.  Dynamic FF757 pseudo-fixes remain a free
//    release: their coordinates are rebuilt from AirnavDis on every poll, so
//    no geometric test can ever report "passed" on them.
inline bool TurnedOntoOutbound(const RouteSnapshot& route, int idx, double lat,
                               double lon, double trackTrueDeg) {
    const RouteWaypoint* cur = route.waypoint(idx);
    const RouteWaypoint* nxt = route.waypoint(idx + 1);
    if (!cur || !cur->posValid || !nxt || !nxt->posValid) return false;
    if (!std::isfinite(trackTrueDeg)) return false;
    const double crsOut = bearingTrue(cur->lat, cur->lon, nxt->lat, nxt->lon);
    // The wings are on the outbound course ...
    if (std::abs(normalize180(trackTrueDeg - crsOut)) > kTurnedOutboundDeg) {
        return false;
    }
    // ... and the fix is no longer ahead of the wing: at or past its beam.  A
    // turn flown on the planned fly-by arc only meets both halves as the arc
    // ends, so this cannot cut an arc short.
    const AlongCrossNm out = ProjectOnTrack(lat, lon, *cur, crsOut);
    if (!std::isfinite(out.along)) return false;

    // How far the wing has left the inbound course.  On a wide turn this is the
    // difference between "the corner is behind us, we simply rolled out early"
    // and "we have not reached it yet"; on a shallow turn it stays small, which
    // keeps the tight gate below in force (see kTurnedFromInboundDeg).
    bool leftInbound = false;
    if (const RouteLeg* leg = route.leg(idx)) {
        const RouteWaypoint* from = route.waypoint(leg->firstWpt);
        bool haveIn = false;
        double crsIn = 0.0;
        if (from && from->posValid && from != cur) {
            crsIn = bearingTrue(from->lat, from->lon, cur->lat, cur->lon);
            haveIn = true;
        } else if (leg->inboundCourseValid) {
            crsIn = leg->inboundCourseTrueDeg;
            haveIn = true;
        }
        if (haveIn) {
            leftInbound = std::abs(normalize180(trackTrueDeg - crsIn)) >=
                          kTurnedFromInboundDeg;
        }
    }
    const double aheadGate = leftInbound ? -kTurnedOutboundAheadNm : -1.0;
    if (out.along < aheadGate) return false;

    const double d = distanceNm(lat, lon, cur->lat, cur->lon);
    return std::isfinite(d) && d < 20.0;
}

inline bool ActiveFixReached(const RouteSnapshot& route, int idx, double lat, double lon,
                             double trackTrueDeg = std::nan("")) {
    const RouteWaypoint* cur = route.waypoint(idx);
    if (!cur || !cur->posValid) return true;      // nothing to hold on to
    if (!SequencingPositionValid(lat, lon)) return true;
    // FF757 dynamic pseudo-fixes ((500), D323P, D331W ...) are not in the nav
    // database: buildSnapshot() re-projects their position from the CDU's
    // remaining distance on every rebuild, so they move with the aircraft and
    // no chord/radial test can ever report "passed".  Holding on one starves
    // the whole departure of turn anticipation: live ZSHC SUPA8D 2026-11-29,
    // 149 consecutive holds on (500) with base stuck at 249.0 while the real
    // (500)->HC604 leg is 234.2.  Sequence straight onto the next real fix.
    if (cur->synthetic) return true;

    const RouteLeg* leg = route.leg(idx);
    const bool isRf = leg && leg->rfArc && leg->rfTurn != 0 &&
                      leg->rfRadiusNm > 0.3 && leg->rfTotalSweptDeg > 5.0;

    // The current fix is the entry fix of the NEXT RF arc (current leg is
    // not itself an RF arc).  FF757 page 1
    // sequences to that arc as the FMS turns onto it, but for an ordinary
    // fly-by this gate deliberately holds the old fix until the turn is
    // essentially flown (the overflown test below needs > 1.5 NM past the
    // fix).  Applied to an RF entry that is ~20 s too late at 230 kt: the
    // arc's bank has to start AT its tangent entry, and waiting until 1.5 NM
    // past the fix means the aircraft is already ~7 deg around the circle
    // with wings level.  LR330's UpdateTrack advances at its fix (remain <
    // 0.12 NM) and then flies the RF arc from radial 0; its RF entry rule
    // also forbids the generic chord fly-by.  Here the page/anchor source
    // only names the RF exit after the FMS has already sequenced, so release
    // the old entry fix immediately; guidance's own RF capture gate still
    // decides when the circle is actually engaged (and its rfLeadIn keeps
    // the aircraft on the inbound tangent line before that).
    // Live 1.2.93 flight 2026-12-22: the page had LS985 at line 2048, but
    // ActiveFixReached held LS983 until line 2060; the first RF frame was at
    // arc=7.5 deg, already 0.13 NM outside, and rerr grew to 0.41 NM.
    // CRITICAL: do NOT apply this rule when the active leg is itself an RF
    // arc.  There `cur` is the arc's EXIT fix; the active arc must be flown
    // to its exit radial, and only `isRf && WaypointBehind` may release it.
    // Applying the special case unconditionally let 1.2.95 leave the
    // LS608->LS610 arc at arc 13.2/18.4 and switch to LS610->LS614 early
    // (1.2.95 flight line 1203), corrupting the next arc's entry bank.
    const RouteLeg* nextLeg = route.leg(idx + 1);
    if (!isRf && nextLeg && nextLeg->rfArc && nextLeg->rfTurn != 0 &&
        nextLeg->rfRadiusNm > 0.3 && nextLeg->rfTotalSweptDeg > 5.0 &&
        (nextLeg->firstWpt == idx || nextLeg->rfEntryWpt == idx)) {
        return true;
    }

    // An RF arc is a circle, so use its own swept-radial progress (which is
    // what WaypointBehind() does for RF legs) instead of any chord projection.
    if (isRf && WaypointBehind(route, idx, lat, lon)) return true;

    // Inbound line: fix-to-fix when a start fix exists, otherwise the course
    // the LEGS row printed for this (single-point) leg.
    const RouteWaypoint* from = leg ? route.waypoint(leg->firstWpt) : nullptr;
    double crsIn = 0.0;
    if (!from || !from->posValid) return true;
    if (from == cur) {
        if (!leg || !leg->inboundCourseValid) return true;
        crsIn = leg->inboundCourseTrueDeg;
    } else {
        crsIn = bearingTrue(from->lat, from->lon, cur->lat, cur->lon);
    }

    const double d = distanceNm(lat, lon, cur->lat, cur->lon);
    const AlongCrossNm in = ProjectOnTrack(lat, lon, *cur, crsIn);

    // Overflown fix: past the perpendicular to the INBOUND course, and close
    // enough to that line to call it passed.  This is the deadlock escape, and
    // unlike the outbound chord it works at any turn angle - but the projection
    // alone also fires for an aircraft parked several miles abeam (see
    // kOverflownCrossNm).
    if (std::isfinite(d) && d > kSequenceReachedNm && in.along > 1.0 &&
        std::abs(in.cross) < kOverflownCrossNm) {
        return true;
    }

    // Rolled out on the outbound leg.  Neither half of this test is sufficient
    // alone: at a 90 deg left turn the outbound projection turns positive a
    // quarter of the way through the arc, while an overshooting aircraft can be
    // well past the perpendicular but several NM off the outbound track.
    //
    // There is deliberately NO "within 1.5 NM of the fix" release here.  On a
    // 90 deg fly-by with the scheduled bank the aircraft passes only
    // ~2 NM from the fix at half sweep; releasing there cut the arc at 49 of
    // 90 deg and forced a 24 deg bank intercept for the rest of the turn
    // (live ZSHC SUPA8D HC307, 2026-11-29).  Require the aircraft to be well
    // down the outbound leg before sequencing.
    const RouteWaypoint* nxt = route.waypoint(idx + 1);
    if (nxt && nxt->posValid) {
        const double crsOut = bearingTrue(cur->lat, cur->lon, nxt->lat, nxt->lon);
        const AlongCrossNm out = ProjectOnTrack(lat, lon, *cur, crsOut);
        if (out.along > 3.0 && std::abs(out.cross) < 0.5) return true;
        // Hard escape: if the aircraft is already far beyond the fix and still
        // tracking outbound (wind, bank lag, a wider-than-planned arc), never
        // pin the index to it.
        if (std::isfinite(d) && d > 6.0 && out.along > 1.0 &&
            std::abs(out.cross) < kOverflownCrossNm) {
            return true;
        }
        // Wide or early turn, rolled out parallel to the outbound course.  No
        // cross-track gate above can release this (see kTurnedOutboundDeg).
        if (TurnedOntoOutbound(route, idx, lat, lon, trackTrueDeg)) return true;
    }
    return false;
}

// Advancing the active waypoint from `from` to `to` completes legs
// [from, to).  An RF arc in that set may only be sequenced when the aircraft
// is actually past its exit radial: the arc is the path, so skipping it turns
// the turn into a straight chord.  Two consecutive CIFP arcs that share one
// circle make this easy to get wrong, because the FF757's own straight-leg
// sequencing runs a whole arc ahead on that same circle - live ZULS DEP28L 28R
// 2026-11-28, the index went 1 (LS602) -> 3 (LS608) and the R2.70 / 96 deg
// LS602 -> LS606 arc was replaced by the LS602 -> LS606 chord while the FMS
// still thought it was on the arc.
//
// Returns the furthest index that may be activated: `to` when nothing is
// skipped, otherwise the first unflown RF leg (which then becomes active and
// gets flown as an arc).
inline int ClampAdvancePastRfArcs(const RouteSnapshot& route, int from, int to,
                                  double lat, double lon) {
    if (to <= from) return to;
    if (!SequencingPositionValid(lat, lon)) return to;
    const int legCount = static_cast<int>(route.legs.size());
    if (to > legCount) to = legCount;
    for (int i = std::max(0, from); i < to; ++i) {
        const RouteLeg* l = route.leg(i);
        if (!l || !l->rfArc || l->rfTurn == 0) continue;
        if (l->rfRadiusNm < 0.3 || l->rfTotalSweptDeg < 5.0) continue;
        if (!std::isfinite(l->rfCenterLat) || !std::isfinite(l->rfCenterLon) ||
            !std::isfinite(l->rfRadialEndDeg)) {
            continue;
        }
        const double radialNow =
            bearingTrue(l->rfCenterLat, l->rfCenterLon, lat, lon);
        const double sweptPastExit = normalize180(
            static_cast<double>(l->rfTurn) * (radialNow - l->rfRadialEndDeg));
        if (!std::isfinite(sweptPastExit)) continue;
        if (sweptPastExit >= -1.0) continue;   // exit radial already reached
        return std::max(from, i);              // fly this arc, do not skip it
    }
    return to;
}

// Stall escape target.  The FMS airnav anchor and the CDU page can both lag on
// a fix the aircraft has already flown past (live SS304 2026-12-03: airnav and
// page stuck on SS304 while the aircraft was 9 NM beyond it; the geometric
// fallback is gated off whenever airnav is usable, so nothing advanced).  When
// the active fix is genuinely behind, return the next index to activate
// (idx + 1, clamped past unflown RF arcs); otherwise return idx unchanged.
//
// Both the outbound-chord test (WaypointBehind) and the corner guard
// (ActiveFixReached) must agree the fix is behind, so this never fires before
// the corner or mid-arc.  The airnav rewind guard and the page-poll rewind
// guard both refuse to pull the index back onto a passed fix (WaypointBehind),
// so the escape cannot start the old geometry-vs-airnav tug-of-war.
inline int StallEscapeTarget(const RouteSnapshot& route, int idx,
                             double lat, double lon) {
    if (idx < 0 || idx + 1 >= static_cast<int>(route.wpts.size())) return idx;
    if (!SequencingPositionValid(lat, lon)) return idx;
    if (!WaypointBehind(route, idx, lat, lon)) return idx;
    if (!ActiveFixReached(route, idx, lat, lon)) return idx;
    const int allowed = ClampAdvancePastRfArcs(route, idx, idx + 1, lat, lon);
    return allowed > idx ? allowed : idx;
}

// Active index to carry across a LEGS rescan, in OLD-cache numbering.
//
// The rescan renumbers the cache, so the index is remapped by ident
// afterwards; this picks WHICH old index to remap.  Two sources exist: the
// gated `active` (every advance has passed ActiveFixReached) and the raw
// page-1 position `screenIdx`, which is only refreshed by the page poll and
// is NOT refreshed while the scan pages through the CDU.  During those
// seconds the Airnav anchor keeps running and can advance `active`; the page
// value is then stale and BEHIND.  Preferring it unconditionally rewound
// the index on every rescan: live ZSHC SUPA8D 2026-11-29, `scan done
// active=0` put the route back on the single-point HC604 leg ~6 NM after
// the aircraft had passed it, mid-turn toward HC307.
//
// Rule: page 1 may pull the index FORWARD (it is authoritative when it is
// ahead), never back.  A legitimate rewind (route edit, DIR to an earlier
// fix) is applied by the next page poll, which has the RF and
// WaypointBehind guards; the rescan path has none, so it must not rewind.
inline int RescanKeepIndex(int active, int screenIdx, bool screenFresh,
                           int cacheSize) {
    if (cacheSize <= 0) return 0;
    if (active < 0) active = 0;
    if (active >= cacheSize) active = cacheSize - 1;
    if (screenFresh && screenIdx > active && screenIdx < cacheSize) {
        return screenIdx;
    }
    return active;
}

} // namespace lvnv
