// Live adapter for LR330 DecideRfAdvance.  It mirrors lnav.cpp UpdateTrack's
// inputs using FF757 guidance/CDI feedback sampled after computeLnav, rather
// than pretending that a sequence request means the FMS has sequenced.
#pragma once

#include <algorithm>
#include <cmath>

#include "geo.h"
#include "route_model.h"
#include "rf_advance.h"

namespace a333 {

struct RfAdvanceFeedback {
    double cdiDistanceNm = 0.0;
    double cdiCourseMagDeg = 0.0;
    bool haveGuidance = false;
    bool flybyArcActive = false;
    double turnProgress = 0.0;
    std::string source;
};

struct RfAdvanceLatch {
    int leg = -1;
    bool ready = false;
    double lastDistToFix = -1.0;
    double lastCdiDist = -1.0;
    double lastCdiCourse = -1.0;
    bool arcWasBusy = false;
    bool turnMemRfArc = false;
    RfAdvanceDecision last;
    bool observed = false;
};

inline double RfAdapterTurnDelta(double from, double to) {
    double d = std::fmod(to - from, 360.0);
    if (d > 180.0) d -= 360.0;
    if (d < -180.0) d += 360.0;
    return d;
}

// `fmsSequenced` is the CDI jump seen by LR330: distance increases >1 NM or
// course changes >15 deg from the previous sample.
inline RfAdvanceDecision UpdateRfAdvance(const lvnv::RouteSnapshot& route,
                                          int legIndex, double lat, double lon,
                                          const RfAdvanceFeedback& fb,
                                          RfAdvanceLatch& st) {
    if (st.leg != legIndex) {
        st.leg = legIndex;
        st.ready = false;
        st.lastDistToFix = -1.0;
        st.arcWasBusy = false;
        st.turnMemRfArc = false;
        st.last = RfAdvanceDecision{};
    }
    st.observed = true;
    const lvnv::RouteLeg* l = route.leg(legIndex);
    if (!l) {
        st.last = RfAdvanceDecision{};
        return st.last;
    }
    const lvnv::RouteWaypoint* exit = route.waypoint(l->lastWpt);
    if (!exit || !exit->posValid) {
        st.last = RfAdvanceDecision{};
        return st.last;
    }
    double entryLat = l->rfEntryLat, entryLon = l->rfEntryLon;
    if (!l->rfEntryValid) {
        const lvnv::RouteWaypoint* entry = route.waypoint(l->firstWpt);
        if (entry && entry->posValid) {
            entryLat = entry->lat; entryLon = entry->lon;
        }
    }
    const double legLen = lvnv::distanceNm(entryLat, entryLon, exit->lat, exit->lon);
    const double distToFix = lvnv::distanceNm(lat, lon, exit->lat, exit->lon);
    double total = std::abs(l->rfTotalSweptDeg);
    double along = 0.0, remain = 0.0;
    if (l->rfArc && l->rfTurn != 0 && total > 0.0) {
        const double radial = lvnv::bearingTrue(l->rfCenterLat, l->rfCenterLon, lat, lon);
        const double fromEntry = lvnv::normalize180(
            static_cast<double>(l->rfTurn) * (radial - l->rfRadialStartDeg));
        along = std::max(0.0, std::min(total, fromEntry)) * 0.0174532925199433 * l->rfRadiusNm;
        // Signed remaining arc distance: past the exit it goes negative, as
        // LR330's along-track projection does.  DecideRfAdvance's last-resort
        // fallback is `passed && !busy && remainNm < -0.3`.
        remain = (total - fromEntry) * 0.0174532925199433 * l->rfRadiusNm;
    }

    const bool haveGuidance = fb.haveGuidance;
    const bool arcBusyRaw = haveGuidance &&
        (fb.flybyArcActive || (fb.turnProgress > 0.02 && fb.turnProgress < 0.98));
    if (fb.source == "RF ARC") st.turnMemRfArc = true;
    const bool syntheticArcBusy = arcBusyRaw && st.turnMemRfArc &&
                                  fb.source != "RF ARC";
    const bool arcBusy = arcBusyRaw && !syntheticArcBusy;
    const bool arcFinished = st.arcWasBusy && !arcBusy && remain < 1.5 &&
                             legLen > 0.5 && along > 0.5 * legLen;

    RfAdvanceInput in;
    in.nearFix = distToFix <= legLen + 2.0;
    const bool closest = distToFix < 0.6 &&
                         distToFix > st.lastDistToFix + 0.01;
    in.passed = in.nearFix && (remain < 0.12 || closest || arcFinished);
    in.remainNm = remain;
    in.arcBusy = arcBusyRaw;
    in.syntheticArcBusy = syntheticArcBusy;
    in.fmsSequenced =
        (st.lastCdiDist > 0.05 && fb.cdiDistanceNm > st.lastCdiDist + 1.0) ||
        (st.lastCdiCourse > 0.0 &&
         std::abs(RfAdapterTurnDelta(st.lastCdiCourse, fb.cdiCourseMagDeg)) > 15.0);
    in.ready = st.ready;

    const RfAdvanceDecision d = DecideRfAdvance(in);
    st.ready = d.ready;
    st.lastDistToFix = distToFix;
    st.lastCdiDist = fb.cdiDistanceNm;
    st.lastCdiCourse = fb.cdiCourseMagDeg;
    st.arcWasBusy = arcBusy;
    st.last = d;
    return d;
}

}  // namespace a333
