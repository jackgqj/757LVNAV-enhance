#include <cstdio>
#include <vector>

#include "cdu_book_adapter.h"

namespace {
int failures = 0;
void Check(bool c, const char* m) {
    if (!c) { std::fprintf(stderr, "FAIL: %s\n", m); ++failures; }
}
}  // namespace

int main() {
    lvnv::CduLeg a; a.id = "UU903"; a.legCourseDeg = 0;
    lvnv::CduLeg b; b.id = "HLC";   b.legCourseDeg = 341;
    lvnv::CduLeg c; c.id = "UU905"; c.legCourseDeg = 35;
    lvnv::CduLeg d; d.id = "UU614"; d.legCourseDeg = 350;
    const std::vector<lvnv::CduLeg> oldLegs = {a, b, c, d};
    const auto rows = a333::BuildCduBookRows(oldLegs);
    Check(rows.size() == 7 && !rows[0].leg && rows[0].ident == "UU903" &&
              rows[1].leg && rows[1].course == 341 && rows[2].ident == "HLC" &&
              rows[3].leg && rows[3].course == 35 && !rows[6].leg &&
              rows[6].ident == "UU614",
          "CduLeg destinations become waypoint, leg, waypoint rows");
    Check(a333::ExtractCduLegs(rows).size() == 4 &&
              a333::ExtractCduLegs(rows)[2].id == "UU905",
          "waypoint payload round-trips back to CduLeg");

    const auto oldCtx = a333::ReanchorContextForActive(rows, 2);
    Check(oldCtx.fixId == "UU905" && oldCtx.nextId == "UU614" &&
              oldCtx.legCourse == 35 && oldCtx.wptRow == 4,
          "active context uses the preceding inbound course and successor");

    // A rescan whose page starts at the same active fix and drops the flown
    // history should keep the old book (LR330 merge guard).
    const std::vector<lvnv::CduLeg> partialLegs = {c, d};
    const auto partialRows = a333::BuildCduBookRows(partialLegs);
    const auto plan = a333::PlanRouteBookMerge(rows, partialRows, "UU905");
    Check(plan.action == a333::RouteBookMergeAction::KeepOld,
          "partial active-fix page keeps the old book");

    // Re-anchor the same physical occurrence when the page is extended upstream.
    const std::vector<lvnv::CduLeg> extendedLegs = {a, b, c, d};
    const auto extendedRows = a333::BuildCduBookRows(extendedLegs);
    const auto candidates = a333::BuildReanchorCandidates(extendedRows);
    Check(a333::SelectReanchorWaypoint(candidates, oldCtx) == 4,
          "reanchor selects the same physical active waypoint row");

    if (failures) { std::fprintf(stderr, "cdu book adapter: %d failure(s)\n", failures); return 1; }
    std::puts("lr330 cdu book adapter: PASS");
    return 0;
}
