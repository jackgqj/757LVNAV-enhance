// Phase 3: bridge FF757's CduLeg list to LR330's alternating waypoint/leg book
// so route_book_merge.h and route_reanchor.h can take over live CDU scan
// ordering.  No XPLM, no text parsing changes.
#pragma once

#include <string>
#include <vector>

#include "cdu_parser.h"
#include "route_book_merge.h"
#include "route_reanchor.h"

namespace a333 {

struct CduBookRow {
    bool leg = false;
    std::string ident;
    int course = 0;
    bool arc = false;
    double arcRadiusNm = 0.0;
    lvnv::CduLeg payload;   // valid on waypoint rows only
};

inline std::vector<CduBookRow> BuildCduBookRows(const std::vector<lvnv::CduLeg>& legs) {
    std::vector<CduBookRow> rows;
    for (size_t i = 0; i < legs.size(); ++i) {
        CduBookRow w;
        w.ident = legs[i].id;
        w.payload = legs[i];
        rows.push_back(w);
        if (i + 1 < legs.size()) {
            CduBookRow l;
            l.leg = true;
            // The FF757 line prints the course INTO the following waypoint.
            l.course = legs[i + 1].legCourseDeg;
            rows.push_back(l);
        }
    }
    return rows;
}

inline std::vector<lvnv::CduLeg> ExtractCduLegs(const std::vector<CduBookRow>& rows) {
    std::vector<lvnv::CduLeg> out;
    for (const CduBookRow& r : rows) if (!r.leg) out.push_back(r.payload);
    return out;
}

inline std::vector<RouteReanchorCandidate> BuildReanchorCandidates(
    const std::vector<CduBookRow>& rows) {
    std::vector<RouteReanchorCandidate> out;
    for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
        if (rows[static_cast<size_t>(i)].leg) continue;
        RouteReanchorCandidate c;
        c.ident = rows[static_cast<size_t>(i)].ident;
        c.wptRow = i;
        for (int j = i - 1; j >= 0; --j) {
            if (rows[static_cast<size_t>(j)].leg) {
                c.legRow = j;
                c.course = rows[static_cast<size_t>(j)].course;
                c.arc = rows[static_cast<size_t>(j)].arc;
                c.arcRadiusNm = rows[static_cast<size_t>(j)].arcRadiusNm;
                break;
            }
        }
        for (int j = i + 1; j < static_cast<int>(rows.size()); ++j) {
            if (!rows[static_cast<size_t>(j)].leg) {
                c.nextId = rows[static_cast<size_t>(j)].ident;
                break;
            }
        }
        out.push_back(c);
    }
    return out;
}

inline RouteReanchorContext ReanchorContextForActive(
    const std::vector<CduBookRow>& oldRows, int oldLegIndex) {
    RouteReanchorContext p;
    const int wi = oldLegIndex * 2;
    if (oldLegIndex < 0 || wi < 0 || wi >= static_cast<int>(oldRows.size()) ||
        oldRows[static_cast<size_t>(wi)].leg) return p;
    p.wptRow = wi;
    p.fixId = oldRows[static_cast<size_t>(wi)].ident;
    for (int j = wi - 1; j >= 0; --j) {
        if (oldRows[static_cast<size_t>(j)].leg) {
            p.legCourse = oldRows[static_cast<size_t>(j)].course;
            p.arc = oldRows[static_cast<size_t>(j)].arc;
            p.arcRadiusNm = oldRows[static_cast<size_t>(j)].arcRadiusNm;
            break;
        }
    }
    for (int j = wi + 1; j < static_cast<int>(oldRows.size()); ++j) {
        if (!oldRows[static_cast<size_t>(j)].leg) {
            p.nextId = oldRows[static_cast<size_t>(j)].ident;
            break;
        }
    }
    return p;
}

}  // namespace a333
