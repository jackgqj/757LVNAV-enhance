// Ported from LR330's RF entry regression (rf_entry_test.cpp): a straight leg
// ending at an RF arc must not use the arc's exit-fix chord as a fly-by corner.
// It failed 4 checks on FF757 1.2.91 before the guidance.cpp entry fix.
#include <cmath>
#include <cstdio>

#include "geo.h"
#include "guidance.h"

namespace {

int failures = 0;

void Check(bool condition, const char* message) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

bool Near(double actual, double expected, double tolerance) {
    return std::abs(actual - expected) <= tolerance;
}

// Live 2026-12-15 geometry: straight leg IDBON -> LS983, then the RF arc
// LS983 -> LS985 (R=12 NM, 75 deg right, entry tangent north).  Before the fix
// the chord to LS985 read as a 37.5 deg fly-by corner and the aircraft turned
// 1.7 NM early, ending 1.5 NM inside the arc.
lvnv::RouteSnapshot EntryRoute(bool nextIsRfArc) {
    lvnv::RouteSnapshot r;
    r.valid = true;
    r.sourceRoute = true;
    r.activeWpt = 1;
    r.activeLeg = 0;
    r.nextLeg = 1;
    r.activeId = "LS983";

    const double entryLat = 30.0;
    const double entryLon = 100.0;
    double cLat = 0.0;
    double cLon = 0.0;
    lvnv::destinationPoint(entryLat, entryLon, 90.0, 12.0, cLat, cLon);
    double exitLat = 0.0;
    double exitLon = 0.0;
    lvnv::destinationPoint(cLat, cLon, 345.0, 12.0, exitLat, exitLon);

    lvnv::RouteWaypoint prev;
    prev.lat = entryLat - 5.0 / 60.0;
    prev.lon = entryLon;
    prev.posValid = true;
    prev.id = "IDBON";
    lvnv::RouteWaypoint entry;
    entry.lat = entryLat;
    entry.lon = entryLon;
    entry.posValid = true;
    entry.id = "LS983";
    lvnv::RouteWaypoint exit;
    exit.lat = exitLat;
    exit.lon = exitLon;
    exit.posValid = true;
    exit.id = "LS985";
    r.wpts = {prev, entry, exit};
    r.wptCount = 3;

    lvnv::RouteLeg inbound;
    inbound.firstWpt = 0;
    inbound.lastWpt = 1;
    inbound.inboundCourseValid = true;
    inbound.inboundCourseTrueDeg = 0.0;

    lvnv::RouteLeg arc;
    arc.firstWpt = 1;
    arc.lastWpt = 2;
    if (nextIsRfArc) {
        arc.rfArc = true;
        arc.rfTurn = 1;
        arc.rfRadiusNm = 12.0;
        arc.rfCenterLat = cLat;
        arc.rfCenterLon = cLon;
        arc.rfRadialStartDeg = 270.0;
        arc.rfRadialEndDeg = 345.0;
        arc.rfTotalSweptDeg = 75.0;
        arc.rfEntryWpt = 1;
        arc.rfEntryId = "LS983";
        arc.rfEntryLat = entryLat;
        arc.rfEntryLon = entryLon;
        arc.rfEntryValid = true;
    }
    r.legs = {inbound, arc};
    r.legCount = 2;
    return r;
}

lvnv::AircraftState EntryState() {
    lvnv::AircraftState s;
    s.valid = true;
    s.onGround = false;
    s.apEngaged = true;
    s.lnavModeDetected = true;
    s.lat = 30.0 - 1.6 / 60.0;
    s.lon = 100.0;
    s.trackTrueDeg = 0.0;
    s.magVarDeg = 0.0;
    s.gsKts = 450.0;
    s.altFt = 30000.0;
    s.iasKts = 280.0;
    return s;
}

void TestNoFlybyBeforeRfEntry() {
    lvnv::Guidance guidance;
    lvnv::Config cfg;
    const auto state = EntryState();
    lvnv::CdiInput cdi;
    cdi.valid = true;
    cdi.courseMagDeg = 0.0;
    cdi.distanceNm = 1.6;

    const auto out = guidance.computeLnav(state, EntryRoute(true), cdi, cfg);
    Check(out.active && out.source == "ROUTE",
          "straight leg into the RF entry must stay active");
    Check(!out.turnBankValid,
          "RF entry must not open a fly-by turn zone before the entry fix");
    Check(!out.flybyArcActive, "RF entry must not publish a fly-by arc");
    Check(out.turnZone == 0, "RF entry turn zone must stay closed");
    Check(!(std::abs(out.turnArcTotalDeg) > 1.0),
          "RF entry must not plan a phantom fly-by corner");
    Check(out.nextLeg == 1, "RF arc must stay the next leg for entry sequencing");
}

void TestOrdinaryNextLegStillPlansFlyby() {
    lvnv::Guidance guidance;
    lvnv::Config cfg;
    const auto state = EntryState();
    lvnv::CdiInput cdi;
    cdi.valid = true;
    cdi.courseMagDeg = 0.0;
    cdi.distanceNm = 1.6;

    const auto out = guidance.computeLnav(state, EntryRoute(false), cdi, cfg);
    Check(out.turnBankValid,
          "an ordinary next leg must keep its fly-by turn anticipation");
    Check(out.turnZone == 1, "an ordinary corner inside its zone must be flown");
    Check(Near(std::abs(out.turnArcTotalDeg), 37.5, 1.5),
          "an ordinary corner keeps the chord-based turn angle");
}

void TestRfPreRollBuildsBankBeforeEntry() {
    // Once the FMS has sequenced into the RF leg, guidance is on rfLeadIn.
    // 1.2.96 starts rolling into the arc 8 s of arc before the tangent entry.
    // Geometry: entry (30N,100E), inbound true 000, right arc R12.  At 375 kt
    // the arc rate is ~0.52 deg/s, so the 8 s pre-roll window is ~4.2 deg /
    // 0.87 NM before entry.
    auto leadRoute = []() {
        lvnv::RouteSnapshot r = EntryRoute(true);
        r.activeWpt = 2;
        r.activeLeg = 1;
        r.nextLeg = -1;
        r.activeId = "LS985";
        r.nextId.clear();
        return r;
    };
    auto stateBefore = [](double nmBeforeEntry) {
        lvnv::AircraftState s = EntryState();
        s.gsKts = 375.0;
        s.lat = 30.0 - nmBeforeEntry / 60.0;
        s.lon = 100.0;
        s.trackTrueDeg = 0.0;
        return s;
    };
    lvnv::Config cfg;
    lvnv::CdiInput cdi;
    Check(Near(cfg.lnavRfRadialLookaheadNm, 0.8, 1e-9),
          "RF radial look-ahead default is 0.8 NM");
    Check(Near(cfg.lnavRfRollLeadSec, 8.0, 1e-9),
          "RF pre-roll default is 8 seconds of arc");

    // Far before the lead window: straight lead-in, no bank request.
    {
        lvnv::Guidance g;
        const auto out = g.computeLnav(stateBefore(2.0), leadRoute(), cdi, cfg);
        Check(out.active && out.source == "ROUTE", "RF lead-in stays source ROUTE");
        Check(!out.rfPreRollValid, "no RF pre-roll outside its lead window");
        Check(out.note.find("RF arc lead-in") != std::string::npos,
              "RF lead-in note identifies the arc entry");
    }
    // Inside the lead window: valid, positive (right) bank, fractional weight.
    {
        lvnv::Guidance g;
        const auto out = g.computeLnav(stateBefore(0.60), leadRoute(), cdi, cfg);
        Check(out.active && out.source == "ROUTE", "pre-roll still flies the lead-in");
        Check(out.rfPreRollValid, "RF pre-roll becomes valid inside its lead window");
        Check(out.rfPreRollBankDeg > 5.0 && out.rfPreRollBankDeg < 25.0,
              "pre-roll target is the signed RF arc bank");
        Check(out.rfPreRollWeight > 0.20 && out.rfPreRollWeight < 0.80,
              "pre-roll weight ramps through the window");
        Check(out.rfPreRollLeadDeg > 2.0 && out.rfPreRollLeadDeg < 8.0,
              "8 s pre-roll covers a few degrees of arc at 375 kt");
        Check(out.note.find("pre-roll") != std::string::npos,
              "pre-roll is visible in the guidance note");
    }
    // Just before the capture gate (which opens at swept=-1 deg): weight is
    // high, then RF ARC owns.
    {
        lvnv::Guidance g;
        const auto nearEntry = g.computeLnav(stateBefore(0.32), leadRoute(), cdi, cfg);
        Check(nearEntry.source == "ROUTE" && nearEntry.rfPreRollValid &&
                  nearEntry.rfPreRollWeight > 0.55,
              "pre-roll weight is high just before RF capture");
    }
    {
        lvnv::Guidance g;
        const auto atEntry = g.computeLnav(stateBefore(0.005), leadRoute(), cdi, cfg);
        Check(atEntry.active && atEntry.source == "RF ARC",
              "RF ARC takes over at its entry radial");
        Check(!atEntry.rfPreRollValid,
              "pre-roll fields clear once the RF bank law owns the arc");
        Check(!atEntry.flybyArcActive,
              "RF pre-roll must not enable the generic fly-by arc branch");
    }
    // Disabling the lead leaves the old no-preroll entry (weight 0).
    {
        lvnv::Config noLead = cfg;
        noLead.lnavRfRollLeadSec = 0.0;
        lvnv::Guidance g;
        const auto out = g.computeLnav(stateBefore(0.60), leadRoute(), cdi, noLead);
        Check(!out.rfPreRollValid, "lnav_rf_roll_lead_sec=0 disables pre-roll");
    }
}

// 1.2.127: an RF arc followed by an opposite-direction RF arc must start the
// reversal before the junction.  1.2.126 leg 3 -> leg 4 reached the tangent
// point still at +8.0 deg on a -13.4 deg arc, the direct-roll servo saturated
// at -1.000 for ten frames and the radial error grew +0.13 -> +0.16 NM.
// +rfswing+rfentryidx+rfinsidefloor: rfEntryWpt goes stale when the route front is trimmed (live dump
// 2026-12-25: leg[1] first=0 last=1 but entry=LS803(1)).  The lead-in must
// re-resolve the entry by ident, otherwise it steers the arc's own chord and
// the aircraft turns into the arc before the entry fix.
void TestLeadInIgnoresStaleEntryIndex() {
    auto staleRoute = []() {
        lvnv::RouteSnapshot r = EntryRoute(true);
        r.activeWpt = 2;
        r.activeLeg = 1;
        r.nextLeg = -1;
        r.activeId = "LS985";
        r.nextId.clear();
        r.legs[1].rfEntryWpt = 2;   // the exit fix, as in the live dump
        return r;
    };
    lvnv::AircraftState s = EntryState();
    s.gsKts = 375.0;
    s.lat = 30.0 - 1.2 / 60.0;
    s.lon = 100.0;
    s.trackTrueDeg = 0.0;
    lvnv::Config cfg;
    lvnv::CdiInput cdi;

    lvnv::Guidance g;
    const auto out = g.computeLnav(s, staleRoute(), cdi, cfg);
    Check(out.active && out.source == "ROUTE",
          "a stale entry index still flies the lead-in");
    Check(Near(out.baseCourseMagDeg, 0.0, 1.0),
          "lead-in must steer the inbound course, not the arc chord");
    Check(Near(out.distanceNm, 1.2, 0.1),
          "lead-in distance is measured to the entry fix, not the exit fix");
}

void TestRfReversalPreRoll() {
    constexpr double kR1 = 6.0;
    constexpr double kR2 = 6.0;
    constexpr double kSweepA = 60.0;
    constexpr double kSweepB = 40.0;

    // Arc A: right turn, entry at (30N,100E) on a 000 inbound, centre to the
    // east.  Radial start 270, sweeps 60 deg right to radial 330.
    const double entryLat = 30.0;
    const double entryLon = 100.0;
    double c1Lat = 0.0;
    double c1Lon = 0.0;
    lvnv::destinationPoint(entryLat, entryLon, 90.0, kR1, c1Lat, c1Lon);
    double exitALat = 0.0;
    double exitALon = 0.0;
    lvnv::destinationPoint(c1Lat, c1Lon, 330.0, kR1, exitALat, exitALon);
    // Arc B: left turn, tangent-continuous at A's exit (tangent 060), so its
    // centre sits 90 deg left of the direction of travel (bearing 330).
    double c2Lat = 0.0;
    double c2Lon = 0.0;
    lvnv::destinationPoint(exitALat, exitALon, 330.0, kR2, c2Lat, c2Lon);
    double exitBLat = 0.0;
    double exitBLon = 0.0;
    lvnv::destinationPoint(c2Lat, c2Lon, 110.0, kR2, exitBLat, exitBLon);

    auto route = [&]() {
        lvnv::RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.activeWpt = 1;
        r.activeLeg = 0;
        r.nextLeg = 1;
        r.activeId = "LS610";

        lvnv::RouteWaypoint w0;
        w0.id = "LS606";
        w0.lat = entryLat;
        w0.lon = entryLon;
        w0.posValid = true;
        lvnv::RouteWaypoint w1;
        w1.id = "LS610";
        w1.lat = exitALat;
        w1.lon = exitALon;
        w1.posValid = true;
        lvnv::RouteWaypoint w2;
        w2.id = "LS614";
        w2.lat = exitBLat;
        w2.lon = exitBLon;
        w2.posValid = true;
        r.wpts = {w0, w1, w2};
        r.wptCount = 3;

        lvnv::RouteLeg a;
        a.firstWpt = 0;
        a.lastWpt = 1;
        a.rfArc = true;
        a.rfTurn = 1;
        a.rfRadiusNm = kR1;
        a.rfCenterLat = c1Lat;
        a.rfCenterLon = c1Lon;
        a.rfRadialStartDeg = 270.0;
        a.rfRadialEndDeg = 330.0;
        a.rfTotalSweptDeg = kSweepA;
        a.rfEntryWpt = 0;
        a.rfEntryId = "LS606";
        a.rfEntryLat = entryLat;
        a.rfEntryLon = entryLon;
        a.rfEntryValid = true;

        lvnv::RouteLeg b;
        b.firstWpt = 1;
        b.lastWpt = 2;
        b.rfArc = true;
        b.rfTurn = -1;
        b.rfRadiusNm = kR2;
        b.rfCenterLat = c2Lat;
        b.rfCenterLon = c2Lon;
        b.rfRadialStartDeg = 150.0;
        b.rfRadialEndDeg = 110.0;
        b.rfTotalSweptDeg = kSweepB;
        b.rfEntryWpt = 1;
        b.rfEntryId = "LS610";
        b.rfEntryLat = exitALat;
        b.rfEntryLon = exitALon;
        b.rfEntryValid = true;

        r.legs = {a, b};
        r.legCount = 2;
        return r;
    };
    auto stateOnArcA = [&](double radialDeg) {
        lvnv::AircraftState s = EntryState();
        s.gsKts = 375.0;
        lvnv::destinationPoint(c1Lat, c1Lon, radialDeg, kR1, s.lat, s.lon);
        return s;
    };

    lvnv::Config cfg;
    lvnv::CdiInput cdi;

    // Far from the junction: the current arc keeps the bank law.
    {
        lvnv::Guidance g;
        const auto out = g.computeLnav(stateOnArcA(280.0), route(), cdi, cfg);
        Check(out.active && out.source == "RF ARC",
              "reversal route stays on the RF arc");
        Check(!out.rfPreRollValid,
              "no reversal pre-roll while the current arc is still long");
        Check(out.turnBankDeg > 0.0,
              "the right-hand arc keeps a positive nominal bank");
    }
    // +rfswing+rfentryidx+rfinsidefloor: inside the HALF-swing window the successor's bank is published
    // as a blend, so the arc's own law keeps half the command at the junction
    // and the swing is centred on it instead of finishing before it.
    {
        lvnv::Guidance g;
        const auto out = g.computeLnav(stateOnArcA(325.0), route(), cdi, cfg);
        Check(out.active && out.source == "RF ARC",
              "reversal swing runs while the arc is still tracked");
        Check(out.rfPreRollValid, "reversal swing opens before the junction");
        Check(out.rfPreRollBankDeg < -5.0,
              "reversal swing targets the successor's opposite bank");
        Check(out.rfPreRollWeight > 0.20 && out.rfPreRollWeight < 0.90,
              "reversal weight ramps through the window");
        Check(Near(out.rfPreRollBlend, 0.5 * out.rfPreRollWeight, 1e-9),
              "blend weight is half the window progress");
        Check(out.rfPreRollBlend <= 0.5,
              "the arc's own law keeps at least half the command");
        Check(out.rfPreRollLeadDeg > 5.0 &&
                  out.rfPreRollLeadDeg < 0.30 * kSweepA + 1e-6,
              "window covers half the swing and stays under 30% of the arc");
        Check(out.turnBankDeg > 15.0,
              "the current arc must not unload its own bank inside the swing");
        Check(out.note.find("reversal swing") != std::string::npos,
              "reversal swing is visible in the guidance note");
    }
    // +rfswing+rfentryidx+rfinsidefloor: the FMS sequences into the successor before the junction.  Those
    // frames must keep the swing (blend 1) instead of this arc's own entry
    // pre-roll, and steer the junction tangent, not the previous arc's chord.
    {
        auto sequenced = route();
        sequenced.activeWpt = 2;
        sequenced.activeLeg = 1;
        sequenced.nextLeg = -1;
        sequenced.activeId = "LS614";
        sequenced.nextId.clear();
        lvnv::Guidance g;
        const auto out = g.computeLnav(stateOnArcA(325.0), sequenced, cdi, cfg);
        Check(out.active && out.source == "ROUTE",
              "a sequenced reversal junction is flown on the lead-in");
        Check(out.rfPreRollValid && Near(out.rfPreRollBlend, 1.0, 1e-9),
              "the sequenced frames publish the swing itself (blend 1)");
        Check(out.rfPreRollBankDeg > 0.0 && out.rfPreRollBankDeg < 18.0,
              "the swing sits between the predecessor's and successor's bank");
        Check(Near(out.baseCourseMagDeg, 60.0, 2.0),
              "a chained lead-in steers the junction tangent, not a chord");
        Check(out.note.find("reversal swing") != std::string::npos,
              "the sequenced swing is visible in the guidance note");
    }
    // lnav_rf_roll_lead_sec=0 is the kill switch for both entry and reversal.
    {
        lvnv::Config noLead = cfg;
        noLead.lnavRfRollLeadSec = 0.0;
        lvnv::Guidance g;
        const auto out =
            g.computeLnav(stateOnArcA(320.0), route(), cdi, noLead);
        Check(!out.rfPreRollValid,
              "lnav_rf_roll_lead_sec=0 disables the reversal pre-roll");
    }
}

}  // namespace

int main() {
    TestNoFlybyBeforeRfEntry();
    TestOrdinaryNextLegStillPlansFlyby();
    TestRfPreRollBuildsBankBeforeEntry();
    TestLeadInIgnoresStaleEntryIndex();
    TestRfReversalPreRoll();
    if (failures != 0) {
        std::fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    std::printf("rf_entry_test: PASS\n");
    return 0;
}
