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
inline bool ActiveFixReached(const RouteSnapshot& route, int idx, double lat, double lon) {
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

    // Overflown fix: past the perpendicular to the INBOUND course.  This is the
    // deadlock escape, and unlike the outbound chord it works at any turn angle.
    if (std::isfinite(d) && d > kSequenceReachedNm && in.along > 1.0) return true;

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
        if (std::isfinite(d) && d > 6.0 && out.along > 1.0) return true;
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
