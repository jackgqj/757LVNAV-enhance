// Read-only LR330-style route book view built from an FF757 RouteSnapshot.
// Phase 2 of the LR330 LNAV port: no XPLM, no control output.  It gives the
// pure LR330 merge/re-anchor kernels the same alternating waypoint/leg rows
// without changing CduRouteReader or RouteReader.
#pragma once

#include <string>
#include <vector>

#include "route_model.h"

namespace a333 {

struct ShadowRow {
    bool leg = false;
    std::string ident;
    int course = 0;          // magnetic course printed on a leg row
    bool arc = false;
    double arcRadiusNm = 0.0;
    int sourceWpt = -1;
    int sourceLeg = -1;
};

struct ShadowRoute {
    std::vector<ShadowRow> rows;
    // Row index for each FF757 waypoint / leg source index, -1 if not emitted.
    std::vector<int> wptRow;
    std::vector<int> legRow;
    int activeWptRow = -1;
    int activeLegRow = -1;
    bool activeLegRf = false;
    bool nextLegRf = false;
    bool usable = false;
};

// Build a canonical alternating book: an initial start-fix waypoint (when
// available), then for each usable leg its leg row followed by the end-fix
// waypoint.  Zero-length legs (firstWpt == lastWpt) and legs without a valid
// end waypoint are skipped.  This is deliberately a *separate* view; the live
// FF757 RouteSnapshot is never modified.
inline ShadowRoute BuildShadowRoute(const lvnv::RouteSnapshot& r) {
    ShadowRoute out;
    out.wptRow.assign(r.wpts.size(), -1);
    out.legRow.assign(r.legs.size(), -1);
    if (!r.valid) return out;

    // Seed with the start waypoint of the first usable leg.  If it is absent
    // (CDU cache starts at the active fix), the first leg's end waypoint seeds
    // the book below instead.
    for (size_t li = 0; li < r.legs.size(); ++li) {
        const lvnv::RouteLeg& leg = r.legs[li];
        const int s = leg.firstWpt;
        const int e = leg.lastWpt;
        if (e < 0 || e >= static_cast<int>(r.wpts.size()) || s == e) continue;
        if (s >= 0 && s < static_cast<int>(r.wpts.size()) &&
            out.wptRow[static_cast<size_t>(s)] < 0) {
            const lvnv::RouteWaypoint& w = r.wpts[static_cast<size_t>(s)];
            if (w.posValid && !w.id.empty()) {
                ShadowRow row;
                row.ident = w.id;
                row.sourceWpt = s;
                out.wptRow[static_cast<size_t>(s)] = static_cast<int>(out.rows.size());
                out.rows.push_back(row);
            }
        }
        // The LR330 book carries the leg's printed magnetic course.  FF757
        // snapshots give inbound true course when available; magnetic
        // conversion is intentionally left to the caller's shadow diff, so
        // keep the rounded true course for now and mark its provenance by
        // sourceLeg.
        ShadowRow lr;
        lr.leg = true;
        lr.arc = leg.rfArc && leg.rfTurn != 0;
        lr.arcRadiusNm = lr.arc ? leg.rfRadiusNm : 0.0;
        if (leg.inboundCourseValid)
            lr.course = static_cast<int>(leg.inboundCourseTrueDeg + 0.5);
        lr.sourceLeg = static_cast<int>(li);
        out.legRow[li] = static_cast<int>(out.rows.size());
        out.rows.push_back(lr);

        const lvnv::RouteWaypoint& w = r.wpts[static_cast<size_t>(e)];
        if (!w.id.empty() && out.wptRow[static_cast<size_t>(e)] < 0) {
            ShadowRow row;
            row.ident = w.id;
            row.sourceWpt = e;
            out.wptRow[static_cast<size_t>(e)] = static_cast<int>(out.rows.size());
            out.rows.push_back(row);
        }
    }
    if (r.activeWpt >= 0 && r.activeWpt < static_cast<int>(out.wptRow.size()))
        out.activeWptRow = out.wptRow[static_cast<size_t>(r.activeWpt)];
    if (r.activeLeg >= 0 && r.activeLeg < static_cast<int>(out.legRow.size()))
        out.activeLegRow = out.legRow[static_cast<size_t>(r.activeLeg)];
    out.activeLegRf = r.leg(r.activeLeg) && r.leg(r.activeLeg)->rfArc;
    out.nextLegRf = r.leg(r.nextLeg) && r.leg(r.nextLeg)->rfArc;
    out.usable = out.rows.size() >= 2;
    return out;
}

}  // namespace a333
