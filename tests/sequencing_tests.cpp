// Unit tests for the active-index sequencing helpers in sequencing.h.
// These used to live as private functions inside cdu_reader.cpp with no
// test coverage at all (HANDOFF.md, biggest engineering debt).  The
// coordinates are the real ZSHC SUPA8D departure fixes from the 2026-11-29
// 11:40 flight log, so the cases reproduce the live geometry.
#include "sequencing.h"

#include <cmath>
#include <cstdio>

using namespace lvnv;

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond, msg) do { \
    ++g_checks; \
    if (!(cond)) { \
        ++g_failures; \
        std::printf("FAIL: %s (%s:%d)\n", msg, __FILE__, __LINE__); \
    } \
} while (0)

#define CHECK_NEAR(a, b, eps, msg) CHECK(std::abs((a) - (b)) <= (eps), msg)

// ---- ZSHC SUPA8D (true coordinates from the route dump) ------------------
static const double kHc604Lat = 30.073889, kHc604Lon = 120.229164;
static const double kHc307Lat = 29.996111, kHc307Lon = 120.275002;
static const double kHc306Lat = 30.125834, kHc306Lon = 120.566391;
static const double kHc606Lat = 30.089722, kHc606Lon = 120.669724;

static void AddFix(RouteSnapshot& r, const char* id, double lat, double lon,
                   bool synthetic = false) {
    RouteWaypoint w;
    w.id = id;
    w.lat = lat;
    w.lon = lon;
    w.posValid = true;
    w.synthetic = synthetic;
    r.wpts.push_back(w);
}

// Route exactly as the first 11:40 scan built it: a single-point leg 0 on
// HC604 (the LEGS page started at the active waypoint), then normal legs.
static RouteSnapshot MakeSupa8D() {
    RouteSnapshot r;
    r.valid = true;
    r.sourceRoute = true;
    r.activeWpt = 0;
    r.activeLeg = 0;
    r.nextLeg = 1;
    AddFix(r, "HC604", kHc604Lat, kHc604Lon);
    AddFix(r, "HC307", kHc307Lat, kHc307Lon);
    AddFix(r, "HC306", kHc306Lat, kHc306Lon);
    AddFix(r, "HC606", kHc606Lat, kHc606Lon);
    RouteLeg l0;
    l0.firstWpt = 0; l0.lastWpt = 0;
    RouteLeg l1;
    l1.firstWpt = 0; l1.lastWpt = 1;
    RouteLeg l2;
    l2.firstWpt = 1; l2.lastWpt = 2;
    RouteLeg l3;
    l3.firstWpt = 2; l3.lastWpt = 3;
    r.legs = {l0, l1, l2, l3};
    r.activeId = "HC604";
    return r;
}

struct Pt { double lat; double lon; };

static Pt Dest(const Pt& p, double brg, double nm) {
    Pt q{0.0, 0.0};
    destinationPoint(p.lat, p.lon, brg, nm, q.lat, q.lon);
    return q;
}

// Point on the planned fly-by arc at fix `f` (inbound course `crsIn`, turn
// `delta` degrees, positive = right) at `sweep` degrees into the turn.
static Pt ArcPoint(const Pt& f, double crsIn, double delta, double radius,
                   double sweep) {
    const double sign = delta > 0.0 ? 1.0 : -1.0;
    const double half = std::abs(delta) * 0.5;
    const Pt t = Dest(f, normalize360(crsIn + 180.0), radius * std::tan(deg2rad(half)));
    const Pt c = Dest(t, normalize360(crsIn + sign * 90.0), radius);
    const double radialStart = normalize360(crsIn - sign * 90.0);
    return Dest(c, normalize360(radialStart + sign * sweep), radius);
}

int main() {
    const double crsIn307 = bearingTrue(kHc604Lat, kHc604Lon, kHc307Lat, kHc307Lon);
    const double crsOut307 = bearingTrue(kHc307Lat, kHc307Lon, kHc306Lat, kHc306Lon);
    CHECK_NEAR(crsIn307, 153.0, 1.5, "HC604 -> HC307 is the 153 deg leg");
    CHECK_NEAR(crsOut307, 63.0, 1.5, "HC307 -> HC306 is the 063 deg leg");
    const double delta307 = normalize180(crsOut307 - crsIn307);   // ~ -90, left
    const double radius = 4.46;   // 282 kt at 20 deg bank (CHANGELOG 1.2.48)

    // ---- Normal leg: HC604 -> HC307, a 90 deg left turn at HC307 ----------
    {
        RouteSnapshot r = MakeSupa8D();
        const Pt hc307{kHc307Lat, kHc307Lon};
        CHECK(!ActiveFixReached(r, 1, Dest(hc307, crsIn307 + 180.0, 8.0).lat,
                                Dest(hc307, crsIn307 + 180.0, 8.0).lon),
              "8 NM before HC307 the fix is not reached");
        // The first three quarters of the fly-by arc are a hold: 1.2.46
        // requirement, re-verified on the real geometry (the arc was cut at
        // 44 of 90 deg before that fix).
        for (double sweep : {10.0, 25.0, 50.0}) {
            const Pt p = ArcPoint(hc307, crsIn307, delta307, radius, sweep);
            CHECK(!ActiveFixReached(r, 1, p.lat, p.lon),
                  "mid-arc on a 90 deg fly-by the fix is not reached");
        }
        // From ~75 deg the planned arc is within 0.5 NM of the outbound line
        // and 3 NM past the fix: rolled out, so the index may advance.  This
        // is the 1.2.46 design ("75..100% releases") and the last quarter of
        // the turn is finished as an intercept on the outbound leg.
        for (double sweep : {75.0, 90.0}) {
            const Pt p = ArcPoint(hc307, crsIn307, delta307, radius, sweep);
            CHECK(ActiveFixReached(r, 1, p.lat, p.lon),
                  "rolled out past 75 deg of the arc releases");
        }
        // Overflown: 2 NM down the inbound extension.
        const Pt past = Dest(hc307, crsIn307, 2.0);
        CHECK(ActiveFixReached(r, 1, past.lat, past.lon),
              "2 NM past the fix on the inbound extension releases");
        // Rolled out on the outbound leg: 3.5 NM along, 0.2 NM right.
        const Pt out = Dest(Dest(hc307, crsOut307, 3.5), normalize360(crsOut307 + 90.0), 0.2);
        CHECK(ActiveFixReached(r, 1, out.lat, out.lon),
              "rolled out on the outbound leg releases");
        // Hard escape: 7 NM from the fix and 2 NM down the outbound.
        const Pt esc = Dest(hc307, crsOut307, 7.0);
        CHECK(ActiveFixReached(r, 1, esc.lat, esc.lon),
              "far beyond the fix and tracking outbound releases");
    }

    // ---- Single-point leg 0 on the first REAL fix (the 11:40 HC604 case) --
    {
        // HC604 corner: (500) -> HC604 inbound 234, HC604 -> HC307 153: a
        // ~81 deg left turn.
        const Pt hc604{kHc604Lat, kHc604Lon};
        const double crsIn604 = 234.0;
        const double delta604 = normalize180(crsIn307 - crsIn604);   // ~ -81
        CHECK(delta604 < -75.0 && delta604 > -85.0, "HC604 is an ~81 deg left turn");

        // Legacy behaviour kept when the row printed no course.
        {
            RouteSnapshot r = MakeSupa8D();
            const Pt before = Dest(hc604, crsIn604 + 180.0, 8.0);
            CHECK(ActiveFixReached(r, 0, before.lat, before.lon),
                  "single-point leg without an inbound course still releases");
        }
        // With the row course the corner is protected like any other leg.
        {
            RouteSnapshot r = MakeSupa8D();
            r.legs[0].inboundCourseValid = true;
            r.legs[0].inboundCourseTrueDeg = crsIn604;
            const Pt before = Dest(hc604, crsIn604 + 180.0, 8.0);
            CHECK(!ActiveFixReached(r, 0, before.lat, before.lon),
                  "single-point leg holds while the first real fix is ahead");
            for (double sweep : {10.0, 25.0, 50.0}) {
                const Pt p = ArcPoint(hc604, crsIn604, delta604, radius, sweep);
                CHECK(!ActiveFixReached(r, 0, p.lat, p.lon),
                      "single-point leg holds through the arc (11:40: released 10 deg in)");
            }
            // At the arc end the aircraft is on the outbound line ~3.8 NM
            // past the fix: rolled out, so the index may advance.
            const Pt end = ArcPoint(hc604, crsIn604, delta604, radius, std::abs(delta604));
            CHECK(ActiveFixReached(r, 0, end.lat, end.lon),
                  "single-point leg releases once rolled out on the outbound");
            // Deadlock escape: well past the fix on the inbound extension.
            const Pt past = Dest(hc604, crsIn604, 2.0);
            CHECK(ActiveFixReached(r, 0, past.lat, past.lon),
                  "single-point leg releases past the inbound perpendicular");
        }
    }

    // ---- Dynamic pseudo-fixes never hold (1.2.45, 149 holds on (500)) -----
    {
        RouteSnapshot r = MakeSupa8D();
        r.wpts[0].id = "(500)";
        r.wpts[0].synthetic = true;
        r.legs[0].inboundCourseValid = true;
        r.legs[0].inboundCourseTrueDeg = 234.0;
        const Pt before = Dest(Pt{kHc604Lat, kHc604Lon}, 54.0, 8.0);
        CHECK(ActiveFixReached(r, 0, before.lat, before.lon),
              "synthetic pseudo-fix releases regardless of the course");
    }

    // ---- WaypointBehind --------------------------------------------------
    {
        RouteSnapshot r = MakeSupa8D();
        const Pt hc307{kHc307Lat, kHc307Lon};
        const Pt before = Dest(hc307, crsIn307 + 180.0, 5.0);
        CHECK(!WaypointBehind(r, 1, before.lat, before.lon),
              "HC307 is not behind an aircraft 5 NM before it");
        const Pt after = Dest(hc307, crsOut307, 1.0);
        CHECK(WaypointBehind(r, 1, after.lat, after.lon),
              "HC307 is behind an aircraft 1 NM down the outbound leg");
    }

    // ---- ClampAdvancePastRfArcs ------------------------------------------
    {
        RouteSnapshot r = MakeSupa8D();
        // Turn leg 2 (HC307 -> HC306) into a 90 deg left RF arc.
        RouteLeg& l = r.legs[2];
        l.rfArc = true;
        l.rfTurn = -1;
        l.rfRadiusNm = 3.0;
        l.rfTotalSweptDeg = 90.0;
        const Pt hc307{kHc307Lat, kHc307Lon};
        // Entry at HC307, tangent to the 153 deg inbound, turning left 90 deg
        // onto the 63 deg outbound: the centre is 3 NM left of the entry.
        const Pt c = Dest(hc307, normalize360(crsIn307 - 90.0), 3.0);
        l.rfCenterLat = c.lat;
        l.rfCenterLon = c.lon;
        l.rfRadialStartDeg = normalize360(crsIn307 + 90.0);   // centre -> entry
        l.rfRadialEndDeg = normalize360(l.rfRadialStartDeg - 90.0);  // left turn
        // A quarter way round the arc: the exit radial is far from reached.
        const Pt q = Dest(c, normalize360(l.rfRadialStartDeg - 22.5), 3.0);
        CHECK(ClampAdvancePastRfArcs(r, 1, 3, q.lat, q.lon) == 2,
              "an unflown RF arc is not sequenced over");
        CHECK(ClampAdvancePastRfArcs(r, 2, 3, q.lat, q.lon) == 2,
              "the active RF leg itself is held until its exit radial");
        // Even when the next leg is ALSO RF, the current RF arc must remain
        // held.  The 1.2.95 entry special case lacked this guard and released
        // LS608->LS610 at arc 13.2/18.4 (1.2.95 flight line 1203).
        r.legs[3].rfArc = true; r.legs[3].rfTurn = -1;
        r.legs[3].rfRadiusNm = 3.0; r.legs[3].rfTotalSweptDeg = 90.0;
        r.legs[3].rfEntryWpt = 2;
        CHECK(!ActiveFixReached(r, 2, q.lat, q.lon),
              "next RF arc must not release the active RF arc early");
        // Past the exit radial: the advance is allowed.
        const Pt e = Dest(c, normalize360(l.rfRadialEndDeg - 5.0), 3.0);
        CHECK(ClampAdvancePastRfArcs(r, 1, 3, e.lat, e.lon) == 3,
              "a flown RF arc does not block the advance");
        CHECK(ClampAdvancePastRfArcs(r, 2, 1, q.lat, q.lon) == 1,
              "a rewind is passed through untouched");
    }

    // ---- RescanKeepIndex (the 11:40 `scan done active=0` rewind) ---------
    {
        // Airnav had advanced the index to 1 (HC307) during the scan; the
        // page-1 value 0 (HC604) was stale.  Must keep 1, not rewind to 0.
        CHECK(RescanKeepIndex(1, 0, true, 29) == 1,
              "rescan does not rewind to a stale page-1 index");
        CHECK(RescanKeepIndex(0, 1, true, 29) == 1,
              "rescan keeps the page-1 index when it is ahead");
        CHECK(RescanKeepIndex(2, 1, true, 28) == 2,
              "gated index ahead of the page is kept");
        CHECK(RescanKeepIndex(1, -1, true, 28) == 1,
              "unknown page index keeps the current index");
        CHECK(RescanKeepIndex(1, 2, false, 28) == 1,
              "stale page (CDU elsewhere) does not move the index");
        CHECK(RescanKeepIndex(-1, -1, false, 29) == 0,
              "negative index clamps to the first leg");
        CHECK(RescanKeepIndex(5, 9, true, 29) == 9,
              "page index inside the cache is used");
        CHECK(RescanKeepIndex(30, -1, false, 29) == 28,
              "index beyond the cache clamps to the last leg");
    }

    // ---- StallEscapeTarget (the SS304 2026-12-03 sequencing stall) --------
    {
        // Real SS303/SS304/SS305 coordinates from the 12-03 log: nearly
        // collinear northbound legs.  The FMS airnav+page stalled on SS304
        // while the aircraft flew 9 NM past it; the escape must catch up.
        RouteSnapshot r;
        r.valid = true; r.sourceRoute = true;
        AddFix(r, "SS303", 31.070278, 121.125832);
        AddFix(r, "SS304", 31.156668, 121.121109);
        AddFix(r, "SS305", 31.279444, 121.114166);
        RouteLeg l0; l0.firstWpt = 0; l0.lastWpt = 1;
        RouteLeg l1; l1.firstWpt = 1; l1.lastWpt = 2;
        r.legs = {l0, l1};
        r.activeWpt = 1; r.activeLeg = 1; r.nextLeg = 2;
        const Pt ss304{31.156668, 121.121109};
        const double crsOut = bearingTrue(31.156668, 121.121109,
                                          31.279444, 121.114166);

        const Pt before = Dest(ss304, normalize360(crsOut + 180.0), 3.0);
        CHECK(StallEscapeTarget(r, 1, before.lat, before.lon) == 1,
              "no escape while the active fix is still ahead");
        const Pt past = Dest(ss304, crsOut, 9.0);
        CHECK(StallEscapeTarget(r, 1, past.lat, past.lon) == 2,
              "stall escape advances past a fix the aircraft has flown by");
        const Pt just = Dest(ss304, crsOut, 2.0);
        CHECK(StallEscapeTarget(r, 1, just.lat, just.lon) == 2,
              "stall escape advances once rolled out on the outbound");
        CHECK(StallEscapeTarget(r, 2, past.lat, past.lon) == 2,
              "no escape past the last waypoint");
        CHECK(StallEscapeTarget(r, 1, 0.0, 0.0) == 1,
              "invalid position does not escape");
    }

    // ---- An abeam fix is not an overflown fix (ZSPD 16R, 2026-12-03 19:2x) --
    {
        // The aircraft was 6.5 NM short of PD311 but 5.4 NM abeam of the
        // (500)->PD311 line.  The inbound projection read +3.5 NM and the
        // outbound +1.8 NM, so both escape tests fired and the corner was
        // skipped six miles early: guidance flew PD311->PD302 from 6 NM off and
        // turned the aircraft 100 deg before the fix.  Both escapes must now
        // require the aircraft to be within kOverflownCrossNm of the line.
        RouteSnapshot r;
        r.valid = true; r.sourceRoute = true;
        AddFix(r, "(500)", 30.968417, 121.885810, true);
        AddFix(r, "PD311", 31.012501, 121.906670);
        AddFix(r, "PD302", 30.961390, 121.719170);
        const double crsIn = bearingTrue(30.968417, 121.885810,
                                         31.012501, 121.906670);
        RouteLeg l0; l0.firstWpt = 0; l0.lastWpt = 1;
        RouteLeg l1; l1.firstWpt = 1; l1.lastWpt = 2;
        l1.inboundCourseValid = true;
        l1.inboundCourseTrueDeg = crsIn;
        r.legs = {l0, l1};
        r.activeWpt = 1; r.activeLeg = 1; r.nextLeg = 2;
        const Pt pd311{31.012501, 121.906670};
        const Pt abeam = Dest(pd311, 326.6, 6.5);
        const AlongCrossNm ap = ProjectOnTrack(abeam.lat, abeam.lon,
                                               r.wpts[1], crsIn);
        CHECK(ap.along > 1.0, "the live inbound projection really is positive");
        CHECK(std::abs(ap.cross) > 2.0,
              "the live geometry really is more than 2 NM abeam");
        CHECK(!ActiveFixReached(r, 1, abeam.lat, abeam.lon),
              "6.5 NM short and 5.4 NM abeam is not an overflown fix");
        CHECK(StallEscapeTarget(r, 1, abeam.lat, abeam.lon) == 1,
              "no stall escape from abeam of the active fix");
        // A genuinely overflown fix (well down the outbound line) still
        // escapes, as in the SS304 stall this helper was added for.
        const double crsOut = bearingTrue(31.012501, 121.906670,
                                          30.961390, 121.719170);
        const Pt past = Dest(pd311, crsOut, 9.0);
        CHECK(ActiveFixReached(r, 1, past.lat, past.lon),
              "9 NM down the outbound line is an overflown fix");
        CHECK(StallEscapeTarget(r, 1, past.lat, past.lon) == 2,
              "a genuinely overflown fix still escapes");
    }

    // ---- A rolled-out wide turn is a flown corner (ZSPD 16R, 2026-12-03 19:5x)
    {
        // SS303 is a 75 deg right turn (288 -> 357).  The corner was dropped
        // ~2 NM before its tangent point, the aircraft was turned onto 356
        // while still 7 NM west of the fix and rolled out parallel to the
        // outbound, 7 NM east of it.  Every cross-track gate held (the fix was
        // 6 NM abeam), so the active fix never advanced, guidance re-armed the
        // corner it could no longer fly and the flight ended with arc pinned at
        // 75.2/75.2 and `dist` growing.  Track alignment with the outbound is
        // the evidence that the corner is behind the aircraft.
        RouteSnapshot r;
        r.valid = true; r.sourceRoute = true;
        AddFix(r, "PD307", 31.006666, 121.473610);
        AddFix(r, "SS303", 31.070278, 121.125832);
        AddFix(r, "SS304", 31.156668, 121.121109);
        // leg[i] ends at wpt[i] (live layout: leg[0] is the single-point leg).
        RouteLeg l0; l0.firstWpt = 0; l0.lastWpt = 0;
        RouteLeg l1; l1.firstWpt = 0; l1.lastWpt = 1;
        RouteLeg l2; l2.firstWpt = 1; l2.lastWpt = 2;
        r.legs = {l0, l1, l2};
        r.activeWpt = 1; r.activeLeg = 1; r.nextLeg = 2;

        const Pt ss303{31.070278, 121.125832};
        const Pt east = Dest(ss303, 90.0, 7.2);      // 7.2 NM abeam of the fix
        const double crsOut = bearingTrue(31.070278, 121.125832,
                                          31.156668, 121.121109);
        CHECK(std::abs(normalize180(356.0 - crsOut)) < 15.0,
              "356 is the outbound course");
        CHECK(TurnedOntoOutbound(r, 1, east.lat, east.lon, 356.0),
              "wings on the outbound and the fix on the beam: corner flown");
        CHECK(!TurnedOntoOutbound(r, 1, east.lat, east.lon, 300.0),
              "still turning (300) is not a flown corner");
        CHECK(ActiveFixReached(r, 1, east.lat, east.lon, 356.0),
              "the active fix releases once the wings are on the outbound");
        CHECK(!ActiveFixReached(r, 1, east.lat, east.lon, 300.0),
              "no release while the aircraft is still turning through 300");

        // An early turn: the wings are already on the outbound while the fix is
        // still 2 NM ahead.  The old gate held this at -1.0 NM and deadlocked
        // the corner; with the inbound-course evidence it relaxes to -4 NM.
        const Pt short2 = Dest(east, 180.0, 2.0);
        CHECK(TurnedOntoOutbound(r, 1, short2.lat, short2.lon, 356.0),
              "an early turn 2 NM before the beam is released");
        // Beyond the relaxed gate it is still a corner that has not been flown.
        const Pt short45 = Dest(east, 180.0, 4.5);
        CHECK(!TurnedOntoOutbound(r, 1, short45.lat, short45.lon, 356.0),
              "4.5 NM before the fix is still a corner to fly");
        // Abeam and the nose is still 40 deg off: also no release.
        CHECK(!TurnedOntoOutbound(r, 1, east.lat, east.lon, 317.0),
              "abeam with the nose 40 deg off the outbound holds the corner");
    }

    // ---- A shallow turn is not an "early turn" ------------------------------
    {
        // Inbound 360, outbound 010: a 10 deg turn.  An aircraft 3 NM short of
        // the fix that is already rolled onto 010 is merely entering the turn -
        // |track - crsIn| is 10 deg, below kTurnedFromInboundDeg, so the tight
        // -1.0 NM gate must hold it instead of cutting the corner away.
        const Pt b{31.0, 121.0};
        const Pt a = Dest(b, 180.0, 10.0);
        const Pt c = Dest(b, 10.0, 10.0);
        RouteSnapshot r;
        r.valid = true; r.sourceRoute = true;
        AddFix(r, "A", a.lat, a.lon);
        AddFix(r, "B", b.lat, b.lon);
        AddFix(r, "C", c.lat, c.lon);
        RouteLeg l0; l0.firstWpt = 0; l0.lastWpt = 0;
        RouteLeg l1; l1.firstWpt = 0; l1.lastWpt = 1;
        RouteLeg l2; l2.firstWpt = 1; l2.lastWpt = 2;
        r.legs = {l0, l1, l2};
        r.activeWpt = 1; r.activeLeg = 1; r.nextLeg = 2;

        const Pt shortS = Dest(b, 180.0, 3.0);
        CHECK(!TurnedOntoOutbound(r, 1, shortS.lat, shortS.lon, 10.0),
              "a shallow turn entered 3 NM early is not released");
        CHECK(TurnedOntoOutbound(r, 1, b.lat, b.lon, 10.0),
              "a shallow corner is released at the fix");
    }

    // ---- StallEscapeTarget never cuts a fly-by arc mid-turn ---------------
    {
        RouteSnapshot r = MakeSupa8D();
        const Pt hc307{kHc307Lat, kHc307Lon};
        for (double sweep : {10.0, 25.0, 50.0}) {
            const Pt p = ArcPoint(hc307, crsIn307, delta307, radius, sweep);
            CHECK(StallEscapeTarget(r, 1, p.lat, p.lon) == 1,
                  "stall escape holds through the fly-by arc");
        }
        const Pt end = ArcPoint(hc307, crsIn307, delta307, radius, 90.0);
        CHECK(StallEscapeTarget(r, 1, end.lat, end.lon) == 2,
              "stall escape advances once the arc is rolled out");
    }

    // ---- RF entry must advance at its entry fix, not 1.5 NM past it --------
    {
        // Real ZUUU-style geometry from the 1.2.93 flight of 2026-12-22:
        // IDBON -> LS983 (straight), LS983 -> LS985 (RF R12, +75 deg).  The
        // page showed LS985 while the aircraft was still ~0.2 NM short of
        // LS983; the ordinary ActiveFixReached overflown gate held the old
        // fix until 1.5 NM past it, so the first RF frame was already 7.5 deg
        // into the arc.  LR330 advances its track at the fix, and its RF
        // entry rule suppresses the chord fly-by; do the same here.
        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        AddFix(r, "IDBON", 29.673332, 91.324997);
        AddFix(r, "LS983", 29.728027, 91.500084);
        AddFix(r, "LS985", 29.652861, 91.766975);
        RouteLeg l0; l0.firstWpt = 0; l0.lastWpt = 0;
        RouteLeg l1; l1.firstWpt = 0; l1.lastWpt = 1;
        RouteLeg l2; l2.firstWpt = 1; l2.lastWpt = 2;
        l2.rfArc = true; l2.rfTurn = +1; l2.rfRadiusNm = 12.0;
        l2.rfTotalSweptDeg = 75.0; l2.rfEntryWpt = 1;
        r.legs = {l0, l1, l2};
        r.activeWpt = 1; r.activeLeg = 1; r.nextLeg = 2;
        const Pt ls983{29.728027, 91.500084};
        const double inbound = bearingTrue(29.673332, 91.324997,
                                           29.728027, 91.500084);
        const Pt before = Dest(ls983, normalize360(inbound + 180.0), 0.25);
        CHECK(ActiveFixReached(r, 1, before.lat, before.lon, inbound),
              "next leg RF: release the entry fix before it is overflown");
        CHECK(ClampAdvancePastRfArcs(r, 1, 2, before.lat, before.lon) == 2,
              "the one-leg page advance into RF is not clamped away");
        // Control: an ordinary next leg must keep the pre-fix hold.  Removing
        // the RF flag makes LS983 the start of a normal fly-by corner again.
        r.legs[2].rfArc = false;
        CHECK(!ActiveFixReached(r, 1, before.lat, before.lon, inbound),
              "ordinary next leg still holds the corner before the fix");
        // Sanity: an RF arc two legs away does not release the current
        // ordinary corner early (the immediate next leg is still non-RF).
        RouteSnapshot r2 = MakeSupa8D();
        r2.legs[2].rfArc = true; r2.legs[2].rfTurn = -1;
        r2.legs[2].rfRadiusNm = 3.0; r2.legs[2].rfTotalSweptDeg = 90.0;
        r2.legs[0].inboundCourseValid = true;
        r2.legs[0].inboundCourseTrueDeg = 234.0;
        const Pt hc604{kHc604Lat, kHc604Lon};
        const Pt ordinaryBefore = Dest(hc604, normalize360(234.0 + 180.0), 8.0);
        CHECK(!ActiveFixReached(r2, 0, ordinaryBefore.lat, ordinaryBefore.lon),
              "RF two legs away does not release an ordinary fly-by early");
    }

    std::printf("sequencing tests: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
