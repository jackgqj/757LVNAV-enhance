#include <cstdio>

#include "route_book_merge.h"
#include "shadow_route.h"

namespace {
int failures = 0;
void Check(bool c, const char* m) {
    if (!c) { std::fprintf(stderr, "FAIL: %s\n", m); ++failures; }
}
}  // namespace

int main() {
    lvnv::RouteSnapshot r;
    r.valid = true;
    r.wpts.resize(3);
    r.wpts[0].id = "A"; r.wpts[1].id = "B"; r.wpts[2].id = "C";
    for (auto& w : r.wpts) w.posValid = true;
    r.legs.resize(2);
    r.legs[0].firstWpt = 0; r.legs[0].lastWpt = 1;
    r.legs[1].firstWpt = 1; r.legs[1].lastWpt = 2;
    r.legs[1].rfArc = true; r.legs[1].rfTurn = 1; r.legs[1].rfRadiusNm = 2.7;
    r.activeWpt = 1; r.activeLeg = 1; r.nextLeg = -1;

    const a333::ShadowRoute s = a333::BuildShadowRoute(r);
    Check(s.usable && s.rows.size() == 5, "two legs become waypoint/leg/waypoint/leg/waypoint rows");
    Check(!s.rows[0].leg && s.rows[0].ident == "A" &&
              s.rows[1].leg && s.rows[3].leg && s.rows[3].arc &&
              !s.rows[4].leg && s.rows[4].ident == "C",
          "alternating rows preserve the RF leg flag and endpoint");
    Check(s.activeWptRow == 2 && s.activeLegRow == 3 &&
              s.activeLegRf && !s.nextLegRf,
          "active waypoint/leg mapping matches the FF757 snapshot");
    Check(s.rows[3].arcRadiusNm == 2.7, "RF radius is carried into the LR330-style row");

    const std::vector<a333::ShadowRow> partial = {s.rows[2], s.rows[3], s.rows[4]};
    const a333::RouteBookMergePlan plan =
        a333::PlanRouteBookMerge(s.rows, partial, "B");
    Check(plan.action == a333::RouteBookMergeAction::KeepOld,
          "shadow route rows drive the LR330 merge guard (active subset keeps old book)");
    if (failures) { std::fprintf(stderr, "shadow route: %d failure(s)\n", failures); return 1; }
    std::puts("lr330 shadow route: PASS");
    return 0;
}
