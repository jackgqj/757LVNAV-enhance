#include "config.h"
#include "geo.h"
#include "guidance.h"
#include "navdata_cycle.h"

#include <cmath>
#include <cstdio>
#include <string>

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

// Near-equality with the actual values printed on failure: a bare PASS/FAIL
// line says nothing about how far off a retuned controller constant is.
#define CHECK_NEAR(a, b, eps, msg) do { \
    ++g_checks; \
    const double _nearA = (a); \
    const double _nearB = (b); \
    if (!(std::abs(_nearA - _nearB) <= (eps))) { \
        ++g_failures; \
        std::printf("FAIL: %s (got %.3f, want %.3f +- %.3f) (%s:%d)\n", \
                    msg, _nearA, _nearB, (double)(eps), __FILE__, __LINE__); \
    } \
} while (0)

static RouteSnapshot MakeRoute() {
    RouteSnapshot r;
    r.valid = true;
    r.sourceRoute = true;
    r.wptCount = 3;
    r.legCount = 2;
    r.activeWpt = 1;
    r.activeLeg = 0;
    r.nextLeg = 1;

    r.wpts.resize(3);
    r.wpts[0].lat = 0.0;
    r.wpts[0].lon = 0.0;
    r.wpts[0].id = "AAA";
    r.wpts[1].lat = 0.0;
    r.wpts[1].lon = 1.0;
    r.wpts[1].id = "BBB";
    r.wpts[2].lat = 0.5;
    r.wpts[2].lon = 1.0;
    r.wpts[2].id = "CCC";
    for (auto& w : r.wpts) w.posValid = true;

    r.legs.resize(2);
    r.legs[0] = RouteLeg{0, 0, 1, false};
    r.legs[1] = RouteLeg{0, 1, 2, false};
    return r;
}

static RouteSnapshot MakeCduRoute() {
    RouteSnapshot r;
    r.valid = true;
    r.sourceRoute = true;
    r.wptCount = 3;
    r.legCount = 3;
    r.activeWpt = 0;
    r.activeLeg = 0;
    r.nextLeg = 1;

    r.wpts.resize(3);
    r.wpts[0].lat = 0.0;
    r.wpts[0].lon = 0.0;
    r.wpts[0].id = "AAA";
    r.wpts[1].lat = 0.0;
    r.wpts[1].lon = 0.5;
    r.wpts[1].id = "BBB";
    r.wpts[2].lat = 0.0;
    r.wpts[2].lon = 1.0;
    r.wpts[2].id = "CCC";
    for (auto& w : r.wpts) w.posValid = true;

    r.legs.resize(3);
    r.legs[0] = RouteLeg{0, 0, 0, false};
    r.legs[1] = RouteLeg{0, 0, 1, false};
    r.legs[2] = RouteLeg{0, 1, 2, false};
    return r;
}

static AircraftState MakeState(double lat, double lon, double track) {
    AircraftState s;
    s.valid = true;
    s.onGround = false;
    s.apEngaged = true;
    s.lnavOverride = true;
    s.lnavModeDetected = true;
    s.vnavMode = true;
    s.lat = lat;
    s.lon = lon;
    s.trackTrueDeg = track;
    s.magVarDeg = 0.0;
    s.gsKts = 400.0;
    s.altFt = 10000.0;
    s.vsFpm = 0.0;
    s.vsAccelFpmPerSec = 0.0;
    s.iasKts = 280.0;
    return s;
}

int main() {
    // Basic geodesy.
    CHECK_NEAR(distanceNm(0, 0, 0, 1), 60.04, 0.1, "one degree longitude at equator");
    CHECK_NEAR(bearingTrue(0, 0, 0, 1), 90.0, 0.01, "eastbound bearing");

    double xtk = crossTrackNm(0.1, 0.5, 0.0, 0.0, 0.0, 1.0);
    CHECK(xtk < 0.0, "point north of eastbound course is left of course");
    CHECK_NEAR(std::abs(xtk), 6.0, 0.2, "cross-track magnitude");

    double radius = turnRadiusNm(400.0, 25.0);
    CHECK(radius > 3.0 && radius < 7.0, "turn radius in a sane range");

    // Fly-by bank schedule: the FF757 limits bank at high speed, so the
    // assumed bank falls from the low-speed value to the configured
    // high-speed value.
    {
        Config b;
        b.lnavTurnBankDeg = 17.0;
        b.lnavTurnBankLowKts = 180.0;
        b.lnavTurnBankHighKts = 260.0;
        b.lnavTurnBankHighDeg = kFlyByBankHighDeg;
        CHECK_NEAR(flyByBankDeg(b, 140.0), 17.0, 1e-9,
                   "low groundspeed uses the low-speed bank");
        CHECK_NEAR(flyByBankDeg(b, 300.0), kFlyByBankHighDeg, 1e-9,
                   "high groundspeed uses the configured high-speed bank");
        CHECK(flyByBankDeg(b, 220.0) > 17.0 &&
                  flyByBankDeg(b, 220.0) < kFlyByBankHighDeg,
              "fly-by bank interpolates with groundspeed");
        CHECK_NEAR(kFlyByBankHighDeg, 22.0, 1e-9,
                  "shipped fly-by bank is the 22 deg ToLiss steady bank");
        Config d;
        CHECK_NEAR(d.lnavTurnBankDeg, kFlyByBankHighDeg, 1e-9,
                   "shipped schedule is flat (no bank change with speed)");
        CHECK(d.lnavTurnBankDeg < d.lnavBankMaxDeg,
              "arc bank keeps margin below the bank limit");
    }

    // Shipped default since 1.2.63: the descent takeover is on.  The profile
    // backbone alone stays off (the takeover forces it when enabled).
    {
        Config shipped;
        CHECK(shipped.vnavDesTakeover, "descent takeover ships enabled");
        CHECK(!shipped.vnavPathProfile,
              "profile backbone alone stays off; takeover forces it");
        // 1.2.66: the arc radial loop ships faster than the 4/6/4 of 1.2.65,
        // which recovered 0.5 NM in 30 s (live 12-04 06:3x).
        CHECK(shipped.lnavBankArcRadialGain >= 8.0,
              "arc radial loop ships at >= 8 deg/NM");
        CHECK(shipped.lnavBankArcRadialMaxDeg >= 6.0,
              "and with room to steepen");
    }

    // 1.2.78: save() must persist the arc-rudder tuning keys.  1.2.77 dropped
    // them on every X-Plane exit (load had them, save did not), silently
    // reverting arc_k/arc_max to defaults on the next flight.
    {
        Config tuned;
        tuned.rudderCoordArcK = 0.4;
        tuned.rudderCoordArcMax = 0.15;
        const char* path = "lvnv_cfg_roundtrip_test.cfg";
        CHECK(tuned.save(path), "config save writes a file");
        Config back;
        CHECK(back.load(path), "config load reads it back");
        CHECK_NEAR(back.rudderCoordArcK, 0.4, 1e-9,
                   "arc_k survives save/load (lost on exit in 1.2.77)");
        CHECK_NEAR(back.rudderCoordArcMax, 0.15, 1e-9,
                   "arc_max survives save/load");
        std::remove(path);
    }

    Config cfg;
    // These tests assert the legacy xtk course-capture behaviour.  The
    // shipped default is xtk-free (lnavXtkControlEnable=0); see the
    // dedicated disabled-mode block below.
    cfg.lnavXtkControlEnable = 1.0;
    cfg.lnavTurnLeadFactor = 1.0;   // geometry tests assume the natural arc
    // vnavDesTakeover ships on, but these suites assert the legacy and
    // profile-alone behaviour; the takeover block turns it back on for itself.
    cfg.vnavDesTakeover = false;
    // The fly-by arc tests below assert the legacy feed-forward turn law;
    // the shipped default is the FD-led path turn (see the lnav_turn_mode=1
    // block near the end of this file).
    cfg.lnavTurnMode = 0.0;
    cfg.lnavTurnBankDeg = 17.0;     // legacy bank schedule for those tests
    cfg.lnavTurnBankHighDeg = 20.0;
    cfg.lnavMaxCourseErrorDeg = 90.0;
    cfg.vnavSpeedLimitsEnabled = false;   // legacy VNAV path tests run without speed limits
    CHECK(cfg.vnavPitchModeA == 0 && cfg.vnavPitchModeB == 6 &&
          cfg.vnavPitchModeC == 5, "observed VNAV pitch modes are enabled");
    Guidance guidance;

    // Route-based LNAV: left of the 090 course, so the target must turn right.
    {
        RouteSnapshot r = MakeRoute();
        AircraftState s = MakeState(0.1, 0.5, 85.0);
        CdiInput cdi;   // invalid on purpose
        LnavResult ln = guidance.computeLnav(s, r, cdi, cfg);
        CHECK(ln.active, "route LNAV active");
        CHECK(ln.routeBased, "route LNAV uses route");
        CHECK(ln.desiredCourseMagDeg > 90.0, "left of course -> turn right");
        CHECK_NEAR(ln.baseCourseMagDeg, 90.0, 1.0, "route base course");
        CHECK_NEAR(ln.xtkNm, xtk, 0.1, "route xtk matches");
    }

    // Turn anticipation: close to BBB, the 090 course must start turning to 000.
    {
        RouteSnapshot r = MakeRoute();
        AircraftState s = MakeState(0.0, 0.95, 90.0);
        CdiInput cdi;
        LnavResult ln = guidance.computeLnav(s, r, cdi, cfg);
        CHECK(ln.active, "turn anticipation active");
        CHECK(ln.turnProgress > 0.0, "turn progress positive");
        CHECK(ln.desiredCourseMagDeg < 90.0, "next leg is left of current leg");
    }

    // The turn is tracked round a tangent arc, so the progress must never go
    // backwards as the aircraft advances.  The old distance-based ramp
    // un-turned the course on roll-out because the straight distance to a
    // fly-by fix shrinks and then grows again inside the turn.
    {
        RouteSnapshot r = MakeRoute();
        double previous = -1.0;
        for (double lon = 0.80; lon <= 1.0; lon += 0.01) {
            AircraftState s = MakeState(0.0, lon, 90.0);
            CdiInput cdi;
            LnavResult ln = guidance.computeLnav(s, r, cdi, cfg);
            if (previous >= 0.0) {
                CHECK(ln.turnProgress >= previous,
                      "turn progress never decreases through the arc");
            }
            previous = ln.turnProgress;
        }
        CHECK(previous > 0.0, "turn progress grows approaching the fix");
    }

    // The arc must only begin at the tangent point and start from zero
    // progress there.  With the centre placed at the fix instead of at the
    // tangent point, the chord to the tangent point already subtends the full
    // turn on entry, so LNAV rolled straight onto the outbound course and cut
    // the corner.
    {
        RouteSnapshot r = MakeRoute();
        const double radius = turnRadiusNm(400.0, flyByBankDeg(cfg, 400.0));
        const double tangent = radius * std::tan(deg2rad(45.0));   // 090 -> 000
        const double tangentDeg = tangent / 60.04;                 // at the equator
        const double tangentLon = 1.0 - tangentDeg;
        CdiInput cdi;

        AircraftState s = MakeState(0.0, tangentLon - 0.02, 90.0);
        LnavResult ln = guidance.computeLnav(s, r, cdi, cfg);
        CHECK(ln.turnProgress == 0.0, "turn has not started before the tangent point");
        CHECK_NEAR(ln.desiredCourseMagDeg, 90.0, 0.5, "still tracking the inbound course");

        s = MakeState(0.0, tangentLon + 0.01, 90.0);
        ln = guidance.computeLnav(s, r, cdi, cfg);
        CHECK(ln.turnProgress > 0.0 && ln.turnProgress < 0.15,
              "turn starts from near-zero progress at the tangent point");
        CHECK(ln.desiredCourseMagDeg < 89.9 && ln.desiredCourseMagDeg > 80.0,
              "arc entry stays close to the inbound course");

        // A lateral offset must not look like turn progress: the bearing from
        // the centre is unchanged, while the chord to the tangent point would
        // read as a quarter of the turn already flown.
        s = MakeState(2.0 / 60.04, tangentLon, 90.0);
        ln = guidance.computeLnav(s, r, cdi, cfg);
        CHECK(ln.turnProgress < 0.05,
              "lateral offset does not fake arc progress");
    }

    // Lead factor scales the radius: the arc starts earlier but stays tangent
    // to both legs, and its steady bank is shallower than the fly-by bank.
    {
        Config c2 = cfg;
        c2.lnavTurnLeadFactor = 1.4;
        RouteSnapshot r = MakeRoute();
        const double radius = turnRadiusNm(400.0, flyByBankDeg(c2, 400.0)) * 1.4;
        const double tangent = radius * std::tan(deg2rad(45.0));  // 090 -> 000
        const double tangentLon = 1.0 - tangent / 60.04;
        CdiInput cdi;

        AircraftState s = MakeState(0.0, tangentLon - 0.02, 90.0);
        LnavResult ln = guidance.computeLnav(s, r, cdi, c2);
        CHECK(ln.turnProgress == 0.0,
              "scaled arc has not started before its tangent point");

        s = MakeState(0.0, tangentLon + 0.01, 90.0);
        ln = guidance.computeLnav(s, r, cdi, c2);
        CHECK(ln.turnProgress > 0.0 && ln.turnProgress < 0.15,
              "scaled arc starts at its own tangent point");
        CHECK(ln.turnBankValid && std::abs(ln.turnBankDeg) > 5.0 &&
                  std::abs(ln.turnBankDeg) < flyByBankDeg(c2, 400.0),
              "scaled arc bank is shallower than the scheduled fly-by bank");

        // At the outbound tangent point the arc ends on the outbound course
        // with no built-in cross-track (no intercept over-correction).
        s = MakeState(tangent / 60.04, 1.0, 0.0);
        ln = guidance.computeLnav(s, r, cdi, c2);
        CHECK_NEAR(std::abs(normalize180(ln.desiredCourseMagDeg)), 0.0, 0.5,
                   "scaled arc rolls out tangent on the outbound course");
    }

    // Multi-point legs (holds/arcs) must pass through untouched.
    {
        RouteSnapshot r = MakeRoute();
        r.legs[0] = RouteLeg{0, 0, 1, true};
        r.legs[0].hold = true;
        AircraftState s = MakeState(0.1, 0.5, 85.0);
        CdiInput cdi;
        cdi.valid = true;
        cdi.courseMagDeg = 90.0;
        cdi.distanceNm = 10.0;
        cdi.xtkNm = 0.5;
        LnavResult ln = guidance.computeLnav(s, r, cdi, cfg);
        CHECK(!ln.active, "hold leg hands lateral control to the FF757");
        CHECK(ln.source == "HOLD PASS", "hold leg reports HOLD PASS");
        CHECK(ln.note.find("HOLD at BBB") != std::string::npos,
              "hold note names the fix");
        CHECK(!ln.active, "complex leg passes through");
    }

    // CDI fallback: positive dot is interpreted as a right correction.
    // A fresh Guidance is used because the route hold keeps the previous
    // route command alive for ~1 s after the snapshot disappears.
    {
        Guidance gCdi;
        RouteSnapshot empty;
        AircraftState s = MakeState(0.0, 0.0, 90.0);
        CdiInput cdi;
        cdi.valid = true;
        cdi.courseMagDeg = 90.0;
        cdi.distanceNm = 10.0;
        cdi.xtkNm = 0.5;
        LnavResult ln = gCdi.computeLnav(s, empty, cdi, cfg);
        CHECK(ln.active, "CDI fallback active");
        CHECK(ln.cdiFallback, "CDI fallback flag");
        CHECK(ln.desiredCourseMagDeg > 90.0, "positive dot -> turn right");
    }

    // With no route ever seen, the hold does not engage: after a valid route
    // has been lost for more than the hold window, CDI steering takes over.
    {
        Guidance gHold;
        RouteSnapshot r = MakeRoute();
        CdiInput cdi;
        AircraftState onRoute = MakeState(0.0, 0.5, 90.0);
        gHold.computeLnav(onRoute, r, cdi, cfg);          // seed the hold

        RouteSnapshot empty;
        AircraftState s = MakeState(0.0, 0.5, 90.0);
        cdi.valid = true;
        cdi.courseMagDeg = 90.0;
        cdi.distanceNm = 10.0;
        cdi.xtkNm = 0.5;
        LnavResult ln;
        int heldFrames = 0;
        for (int i = 0; i < 30; ++i) {
            ln = gHold.computeLnav(s, empty, cdi, cfg);
            if (ln.source == "ROUTE HOLD") ++heldFrames;
        }
        CHECK(heldFrames >= 15 && heldFrames <= 22,
              "route hold covers ~20 frames before CDI takes over");
        CHECK(ln.cdiFallback,
              "CDI takes over only after the hold window expires");
    }

    // A CDU LEGS cache that starts at the active waypoint has no inbound fix
    // for leg 0.  The geometry layer must reconstruct the inbound course and
    // compute a real cross-track instead of reporting zero XTK.
    {
        RouteSnapshot r = MakeCduRoute();
        AircraftState s = MakeState(0.1, 0.0, 90.0);
        CdiInput cdi;
        cdi.valid = true;
        cdi.courseMagDeg = 90.0;
        cdi.distanceNm = 10.0;
        cdi.xtkNm = 0.5;
        LnavResult ln = guidance.computeLnav(s, r, cdi, cfg);
        CHECK(ln.active, "first CDU leg with no inbound fix active");
        CHECK(ln.routeBased, "first CDU leg is route-based");
        CHECK(!ln.cdiFallback, "first CDU leg does not fall back to CDI dots");
        CHECK(ln.source == "ROUTE/SYNTH", "first CDU leg reports synthetic inbound");
        CHECK(ln.xtkNm < 0.0, "synthetic inbound gives a real cross-track");
        CHECK(ln.desiredCourseMagDeg > 90.0, "left of course -> turn right");
    }

    // CDI sign calibration against the FF757's FD roll.  Negative dot with a
    // right bank must eventually flip to a right correction.  The check needs
    // the track aligned with the CDI course and ~2 s of continuous
    // disagreement, so a recovery turn cannot flip it.
    {
        Guidance gCdiSign;
        RouteSnapshot empty;
        AircraftState s = MakeState(0.0, 0.0, 90.0);
        s.fdRollDeg = 15.0;
        CdiInput cdi;
        cdi.valid = true;
        cdi.courseMagDeg = 90.0;
        cdi.distanceNm = 10.0;
        cdi.xtkNm = -0.5;
        LnavResult ln;
        for (int i = 0; i < 140; ++i) {
            ln = gCdiSign.computeLnav(s, empty, cdi, cfg);
        }
        CHECK(gCdiSign.cdiSign() == -1, "FD roll calibrates CDI sign");
        CHECK(ln.desiredCourseMagDeg > 90.0, "calibrated CDI dot turns right");
    }

    // Forced GPS CDI source: the sign is frozen, so a disagreeing FD roll must
    // not flip it (live 1.2.23 regression: xtk +0.97 -> -0.89, corr
    // -3.46 -> +3.41 while the aircraft stayed right of course).
    {
        Guidance gForced;
        RouteSnapshot empty;
        AircraftState s = MakeState(0.0, 0.0, 90.0);
        s.fdRollDeg = 15.0;
        CdiInput cdi;
        cdi.valid = true;
        cdi.courseMagDeg = 90.0;
        cdi.distanceNm = 10.0;
        cdi.xtkNm = -0.5;
        Config c = cfg;
        c.lnavForceCdi = true;
        LnavResult ln;
        for (int i = 0; i < 200; ++i) {
            ln = gForced.computeLnav(s, empty, cdi, c);
        }
        CHECK(gForced.cdiSign() == 1, "forced CDI keeps the calibrated sign");
        CHECK(ln.desiredCourseMagDeg < 90.0, "forced CDI dot still turns left");
    }

    // Once a trusted route cross-track confirms the dot sign, the FD-roll
    // bootstrap must stay out of the way even when the route later drops out.
    {
        Guidance gVerified;
        RouteSnapshot r = MakeRoute();
        AircraftState left = MakeState(0.1, 0.5, 90.0);   // left of course
        CdiInput cdi;
        cdi.valid = true;
        cdi.courseMagDeg = 90.0;
        cdi.distanceNm = 10.0;
        cdi.xtkNm = 0.5;   // left of course -> turn right
        gVerified.computeLnav(left, r, cdi, cfg);
        CHECK(gVerified.cdiSign() == 1, "route agreement confirms the sign");

        RouteSnapshot empty;
        AircraftState s = MakeState(0.0, 0.0, 90.0);
        s.fdRollDeg = 15.0;
        for (int i = 0; i < 200; ++i) {
            gVerified.computeLnav(s, empty, cdi, cfg);
        }
        CHECK(gVerified.cdiSign() == 1, "verified sign is not flipped by FD roll");
    }

    // Manual GPS CDI source: the route is valid but the switch forces the
    // CDI path, matching the automatic fallback with a clear note.
    {
        RouteSnapshot r = MakeRoute();
        AircraftState s = MakeState(0.0, 0.5, 90.0);
        CdiInput cdi;
        cdi.valid = true;
        cdi.courseMagDeg = 90.0;
        cdi.distanceNm = 10.0;
        cdi.xtkNm = 0.5;
        Config c = cfg;
        c.lnavForceCdi = true;
        Guidance gCdi;
        LnavResult ln = gCdi.computeLnav(s, r, cdi, c);
        CHECK(ln.active && ln.source == "GPS CDI",
              "forced GPS CDI source is used");
        CHECK(!ln.routeBased, "forced CDI does not use route geometry");
        CHECK(ln.note.find("forced") != std::string::npos,
              "forced CDI note is explicit");
    }


    // VNAV path: 2000 ft to lose over 6 nm at 400 kt = 2222 fpm (inside TOD).
    // The aircraft must already be descending; the plugin only assists, it
    // never initiates a path while level.
    {
        RouteSnapshot r = MakeRoute();
        r.wpts[1].altFt = 8000;
        r.wpts[1].altValid = true;
        AircraftState s = MakeState(0.0, 0.9, 90.0);
        s.altFt = 10000.0;
        s.vsFpm = -1500.0;
        VnavResult vn = guidance.computeVnav(s, r, cfg);
        CHECK(vn.active, "VNAV active");
        CHECK(vn.pathBased, "VNAV path based");
        CHECK(!vn.passThrough, "established descent writes a correction");
        CHECK_NEAR(vn.requiredVsFpm, -2222.2, 20.0, "required VS");
        CHECK_NEAR(vn.correctionDeg, -0.867, 0.05, "VNAV correction from the VS error");
    }

    // --- VNAV vertical profile (Zibo-style idle path) ---------------------
    // Two constrained fixes 30 NM apart.  The path is anchored on the last
    // (CCC 2000 ft) and extended backwards; BBB 5000 ft is far below the idle
    // 3 deg line, so it becomes a breakpoint.  With the aircraft on the
    // pre-BBB idle segment the plugin must command the 3 deg gradient, not a
    // chord to CCC.
    {
        Config c = cfg;
        c.vnavPathProfile = true;
        c.vnavPathDevGain = 0.0;   // isolate the path gradient

        RouteSnapshot r = MakeRoute();
        r.wpts[1].altFt = 5000;
        r.wpts[1].altValid = true;
        r.wpts[1].altConstraint = AltAt;
        r.wpts[2].altFt = 2000;
        r.wpts[2].altValid = true;
        r.wpts[2].altConstraint = AltAt;

        AircraftState s = MakeState(0.0, 0.5, 90.0);  // 30 NM to BBB
        s.gsKts = 400.0;     // 400 kt -> 3.2 deg (see VnavProfileAngleForGs)
        s.vsFpm = -1000.0;
        s.altFt = 15190.0;   // on the 3.2 deg segment from BBB
        VnavResult vn = guidance.computeVnav(s, r, c);
        CHECK(vn.active, "profile VNAV active");
        CHECK(vn.pathBased, "profile VNAV path based");
        CHECK(vn.source == "VNAV PATH", "profile source is VNAV PATH");
        CHECK_NEAR(vn.requiredVsFpm, -2259.3, 20.0,
                   "profile follows the idle gradient for this groundspeed");
        CHECK_NEAR(vn.targetAltFt, 15198.0, 40.0,
                   "profile altitude at the aircraft");
        CHECK_NEAR(vn.correctionDeg, -1.511, 0.05,
                   "profile correction from the VS error");
    }

    // The idle-path slope is not a constant: it follows groundspeed inside
    // 2.8-3.2 deg, the way an FMS performance path steepens with speed.
    {
        CHECK_NEAR(VnavProfileAngleForGs(300.0, 3.0), 3.0, 0.001,
                   "300 kt is the 3.0 deg base");
        CHECK_NEAR(VnavProfileAngleForGs(280.0, 3.0), 2.92, 0.01,
                   "280 kt shallows the path");
        CHECK_NEAR(VnavProfileAngleForGs(250.0, 3.0), 2.8, 0.001,
                   "slow flight clamps at 2.8 deg");
        CHECK_NEAR(VnavProfileAngleForGs(400.0, 3.0), 3.2, 0.001,
                   "a fast descent clamps at 3.2 deg");
        CHECK_NEAR(VnavProfileAngleForGs(500.0, 3.0), 3.2, 0.001,
                   "the clamp holds at any speed");
    }

    // Before TOD the idle path is above the aircraft: hold altitude and let
    // the FF757 own pitch instead of starting an early descent.
    {
        Config c = cfg;
        c.vnavPathProfile = true;
        c.vnavPathDevGain = 0.0;

        RouteSnapshot r = MakeRoute();
        r.wpts[1].altFt = 5000;
        r.wpts[1].altValid = true;
        r.wpts[1].altConstraint = AltAt;
        r.wpts[2].altFt = 2000;
        r.wpts[2].altValid = true;
        r.wpts[2].altConstraint = AltAt;

        AircraftState s = MakeState(0.0, 0.5, 90.0);
        s.altFt = 12000.0;   // below the path (14560 ft here)
        s.vsFpm = 0.0;
        VnavResult vn = guidance.computeVnav(s, r, c);
        CHECK(vn.active && vn.passThrough, "profile before TOD passes through");
        CHECK(vn.source == "ROUTE HOLD", "profile before TOD reports ROUTE HOLD");
        CHECK_NEAR(vn.correctionDeg, 0.0, 1e-9, "profile before TOD writes no pitch");
    }

    // A non-zero vertical speed must not bypass the before-TOD hold.  A
    // backwards-extrapolated profile altitude (the live 65540 ft case) must not
    // become the PTH target while the path is still above the aircraft.
    {
        Config c = cfg;
        c.vnavPathProfile = true;
        c.vnavPathDevGain = 0.0;

        RouteSnapshot r = MakeRoute();
        r.wpts[1].altFt = 5000;
        r.wpts[1].altValid = true;
        r.wpts[1].altConstraint = AltAt;
        r.wpts[2].altFt = 2000;
        r.wpts[2].altValid = true;
        r.wpts[2].altConstraint = AltAt;

        AircraftState s = MakeState(0.0, 0.5, 90.0);
        s.altFt = 12000.0;
        s.vsFpm = 500.0;   // climbing / transient, path still above
        VnavResult vn = guidance.computeVnav(s, r, c);
        CHECK(vn.active && !vn.pathBased,
              "profile before TOD holds with non-zero vertical speed");
        CHECK_NEAR(vn.targetAltFt, 12000.0, 1.0,
                   "before-TOD target stays at the aircraft altitude");
        CHECK(vn.source == "ROUTE HOLD", "non-zero VS still reports ROUTE HOLD");
    }

    // An "at or below" ceiling changes the breakpoint altitude.  Here 7000B is
    // above the AT 5000 case, so the idle segment starts higher and the path
    // at the aircraft is higher, while the local gradient stays 3 deg.
    {
        Config c = cfg;
        c.vnavPathProfile = true;
        c.vnavPathDevGain = 0.0;

        RouteSnapshot r = MakeRoute();
        r.wpts[1].altFt = 7000;
        r.wpts[1].altValid = true;
        r.wpts[1].altConstraint = AltAtOrAbove;
        r.wpts[2].altFt = 2000;
        r.wpts[2].altValid = true;
        r.wpts[2].altConstraint = AltAt;

        AircraftState s = MakeState(0.0, 0.5, 90.0);
        s.gsKts = 400.0;
        s.vsFpm = -1000.0;
        s.altFt = 18000.0;
        VnavResult vn = guidance.computeVnav(s, r, c);
        CHECK(vn.active && vn.pathBased, "profile ceiling path active");
        CHECK(vn.targetAltFt > 16000.0,
              "A ceiling path remains above the exact 5000 ft crossing");
        CHECK(vn.requiredVsFpm < -2000.0 && vn.requiredVsFpm > -4000.0,
              "A ceiling path gives a flyable idle descent");
    }

    // Sequencing must not throw the flown segment away.  Three NM past BBB,
    // the path continues on the BBB->CCC chord (-200 ft/NM); without the
    // passed-fix anchor it would restart at 3 deg from CCC and demand
    // -2123 fpm instead of -1333 fpm.
    {
        Config c = cfg;
        c.vnavPathProfile = true;
        c.vnavPathDevGain = 0.0;

        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.wptCount = 3;
        r.legCount = 2;
        r.activeWpt = 2;
        r.activeLeg = 1;
        r.nextLeg = 2;
        r.wpts.resize(3);
        r.wpts[0].lat = 0.0;  r.wpts[0].lon = 0.4;  r.wpts[0].id = "AAA";
        r.wpts[1].lat = 0.0;  r.wpts[1].lon = 0.5;  r.wpts[1].id = "BBB";
        r.wpts[2].lat = 0.5;  r.wpts[2].lon = 0.5;  r.wpts[2].id = "CCC";
        for (auto& w : r.wpts) w.posValid = true;
        r.legs.resize(2);
        r.legs[0] = RouteLeg{0, 0, 1, false};
        r.legs[1] = RouteLeg{0, 1, 2, false};
        r.wpts[1].altFt = 8000;
        r.wpts[1].altValid = true;
        r.wpts[1].altConstraint = AltAt;
        r.wpts[2].altFt = 2000;
        r.wpts[2].altValid = true;
        r.wpts[2].altConstraint = AltAt;

        AircraftState s = MakeState(0.05, 0.5, 0.0);  // 3 NM past BBB
        s.gsKts = 400.0;
        s.vsFpm = -1000.0;
        s.altFt = 7400.0;
        VnavResult vn = guidance.computeVnav(s, r, c);
        CHECK(vn.active && vn.pathBased, "post-sequencing profile active");
        CHECK_NEAR(vn.targetAltFt, 7400.0, 30.0,
                   "path keeps the BBB->CCC chord after sequencing");
        CHECK_NEAR(vn.requiredVsFpm, -1333.0, 25.0,
                   "post-sequencing gradient is the chord, not 3 deg");
    }

    // --- Full-DES takeover (absolute pitch) -------------------------------
    // Opt-in vnav_des_takeover: the plugin owns pitch for the whole VNAV PTH
    // descent with an absolute command bias + reqVs/(1.767*GS) + feedback.
    {
        auto takeoverRoute = []() {
            RouteSnapshot r = MakeRoute();
            r.wpts[1].altFt = 5000; r.wpts[1].altValid = true;
            r.wpts[1].altConstraint = AltAt;
            r.wpts[2].altFt = 2000; r.wpts[2].altValid = true;
            r.wpts[2].altConstraint = AltAt;
            return r;
        };
        auto descentState = []() {
            AircraftState s = MakeState(0.0, 0.5, 90.0);  // 30 NM to BBB, on path
            s.gsKts = 400.0; s.altFt = 15190.0; s.vsFpm = -1500.0;
            s.pitchDeg = -0.5; s.pitchDegValid = true;
            return s;
        };
        Config c = cfg;
        c.vnavDesTakeover = true;

        // 1. Knob off: the profile path is unchanged (regression guard).
        {
            Config off = cfg; off.vnavPathProfile = true; off.vnavDesTakeover = false;
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            VnavResult vn = g.computeVnav(s, r, off);
            CHECK(!vn.takeover, "knob off does not take over");
            CHECK(vn.source == "VNAV PATH", "knob off keeps the legacy profile source");
        }

        // 2. Takeover forces the profile backbone even with vnavPathProfile off.
        {
            Config c2 = c; c2.vnavPathProfile = false;
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            VnavResult vn = g.computeVnav(s, r, c2);
            CHECK(vn.takeover, "takeover forces the profile when vnavPathProfile is off");
        }

        // 3. Established descent engages and computes the absolute pitch target.
        {
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            VnavResult vn = g.computeVnav(s, r, c);
            CHECK(vn.takeover && vn.pathBased && !vn.passThrough,
                  "established descent engages takeover");
            CHECK(vn.source == "VNAV TAKEOVER", "takeover source");
            // bias≈1.62, reqVs≈-2259 → θ_ff≈-3.20, vsError≈-759 → θ_fb≈-0.64.
            CHECK_NEAR(vn.pitchTargetDeg, -2.219, 0.15,
                       "absolute pitch = bias + reqVs/vsPerDeg + feedback");
            CHECK_NEAR(vn.correctionDeg, 0.0, 1e-9,
                       "takeover does not use the legacy increment");
        }

        // 3b. A 150 ft dip below the path is normal descent tracking error, not
        // "before TOD".  The old -50 ft gate handed pitch back here: live
        // 12-03 21:0x the deviation oscillated around -50 ft, every crossing
        // forced pass-through for a second and VS fell ~300 fpm below reqVS.
        {
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            s.altFt -= 150.0;
            VnavResult vn = g.computeVnav(s, r, c);
            CHECK(!vn.passThrough, "150 ft below the path stays in path mode");
            CHECK(vn.source != "ROUTE HOLD", "150 ft below the path is not before TOD");
        }

        // 3c. A rescan frame publishes selectedAlt = 0 for one tick.  The MCP
        // floor must survive it instead of letting the profile fall to the next
        // constraint (live 12-03 21:1x: targetAlt 20004 -> 13430 in one frame).
        {
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            s.altFt = 19980.0; s.selectedAltFt = 20000.0;
            VnavResult a = g.computeVnav(s, r, c);
            s.selectedAltFt = 0.0;                  // rescan frame
            VnavResult b = g.computeVnav(s, r, c);
            CHECK_NEAR(b.targetAltFt, a.targetAltFt, 1.0,
                       "a 0 ft MCP frame does not move the profile");
        }

        // 4. Small error keeps authority (legacy would drop to FD PASS here).
        {
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            g.computeVnav(s, r, c);                 // engage
            s.vsFpm = -2259.0;                      // on the required VS, error ≈ 0
            VnavResult vn = g.computeVnav(s, r, c);
            CHECK(vn.takeover && !vn.passThrough,
                  "small VS error keeps takeover (no FD PASS release)");
        }

        // 5. The absolute target follows the inverse model at different GS.
        {
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            VnavResult vn = g.computeVnav(s, r, c);
            const double vsPerDeg = 1.767 * s.gsKts;
            const double expect = vn.pitchBiasDeg + vn.requiredVsFpm / vsPerDeg +
                (c.vnavTakeoverKp * (vn.requiredVsFpm - s.vsFpm)) / vsPerDeg;
            CHECK_NEAR(vn.pitchTargetDeg, expect, 0.02,
                       "pitch target matches bias + reqVs/vsPerDeg + Kp*vsError/vsPerDeg");
        }

        // 6. The level-flight bias adapts online as the steady AoA changes.
        {
            Config c6 = c; c6.vnavTakeoverBiasTauSec = 2.0;
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            s.vsFpm = -2259.0; s.pitchDeg = -1.196;   // steady alpha ≈ 2 deg
            g.computeVnav(s, r, c6, 0.0);             // bias init ≈ 2
            // The estimator is a LEVEL-FLIGHT bias, so the second sample is
            // taken in level flight: in a descent it would be measuring the
            // VS-per-degree model error instead (see computeVnav).
            s.vsFpm = -250.0; s.pitchDeg = 2.646;     // level, alpha ≈ 3 deg
            VnavResult vn;
            for (int i = 0; i < 4; ++i) vn = g.computeVnav(s, r, c6, 5.0);
            CHECK(vn.pitchBiasDeg > 2.8, "bias converges toward the new steady AoA");
            CHECK(vn.takeover, "takeover held while the bias adapts");
        }

        // 7. MCP level-off releases after ~1 s of continuous level flight.
        {
            RouteSnapshot r;
            r.valid = true; r.sourceRoute = true; r.wptCount = 3; r.legCount = 2;
            r.activeWpt = 2; r.activeLeg = 1; r.nextLeg = 2;
            r.wpts.resize(3);
            r.wpts[0].lat = 0.0; r.wpts[0].lon = 0.4; r.wpts[0].id = "AAA";
            r.wpts[1].lat = 0.0; r.wpts[1].lon = 0.5; r.wpts[1].id = "BBB";
            r.wpts[2].lat = 0.5; r.wpts[2].lon = 0.5; r.wpts[2].id = "CCC";
            for (auto& w : r.wpts) w.posValid = true;
            r.legs.resize(2);
            r.legs[0] = RouteLeg{0, 0, 1, false};
            r.legs[1] = RouteLeg{0, 1, 2, false};
            r.wpts[2].altFt = 2000; r.wpts[2].altValid = true;
            r.wpts[2].altConstraint = AltAt;
            Guidance g;
            AircraftState s = MakeState(0.36676, 0.5, 0.0);  // ~8 NM before CCC
            s.gsKts = 400.0; s.altFt = 6000.0; s.vsFpm = -1000.0;
            s.pitchDeg = -0.5; s.pitchDegValid = true; s.selectedAltFt = 5000.0;
            VnavResult vn = g.computeVnav(s, r, c);
            CHECK(vn.takeover, "MCP-limited descent engages takeover");
            CHECK(vn.source == "VNAV TKO/MCP", "MCP-limited takeover source");
            CHECK_NEAR(vn.targetAltFt, 5000.0, 1.0, "MCP floor clamps the path");
            CHECK(vn.requiredVsFpm > -1500.0, "MCP floor prevents a dive");
            // Descend to the MCP altitude and level off.
            s.altFt = 5000.0; s.vsFpm = 0.0;
            for (int i = 0; i < 3; ++i) vn = g.computeVnav(s, r, c, 0.5);
            CHECK(!vn.takeover && vn.passThrough,
                  "MCP level-off releases takeover after ~1 s");
        }

        // 8. releaseVnavTakeover() clears the latch (approach handoff).
        {
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            g.computeVnav(s, r, c);                 // engage
            g.releaseVnavTakeover();
            s.vsFpm = -100.0;                       // no longer an established descent
            VnavResult vn = g.computeVnav(s, r, c);
            CHECK(!vn.takeover && vn.passThrough,
                  "released takeover does not re-latch unless descending");
        }

        // 9. Before-TOD geometry releases takeover (ROUTE HOLD).
        {
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            g.computeVnav(s, r, c);                 // engage on path
            s.altFt = 12000.0;                      // below the path → before TOD
            VnavResult vn = g.computeVnav(s, r, c);
            CHECK(!vn.takeover && vn.passThrough, "before-TOD releases takeover");
            CHECK(vn.source == "ROUTE HOLD", "before-TOD reports ROUTE HOLD");
        }

        // 10. A climb / VNAV SPD releases takeover.
        {
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            g.computeVnav(s, r, c);                 // engage
            s.vsFpm = 500.0; s.vnavSpeedMode = true;
            VnavResult vn = g.computeVnav(s, r, c);
            CHECK(!vn.takeover, "climb releases takeover");
            CHECK(vn.source == "VNAV SPD PASS", "climb passes through to the FF757");
        }

        // 11. VNAV SPD still passes through with takeover armed.
        {
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            s.vnavSpeedMode = true;
            VnavResult vn = g.computeVnav(s, r, c);
            CHECK(vn.source == "VNAV SPD PASS", "VNAV SPD passes through");
            CHECK(!vn.takeover && vn.passThrough, "VNAV SPD does not take over");
            CHECK_NEAR(vn.correctionDeg, 0.0, 1e-9, "VNAV SPD writes no pitch");
        }

        // 12. MCP floor is respected (no dive, bounded pitch).
        {
            RouteSnapshot r;
            r.valid = true; r.sourceRoute = true; r.wptCount = 3; r.legCount = 2;
            r.activeWpt = 2; r.activeLeg = 1; r.nextLeg = 2;
            r.wpts.resize(3);
            r.wpts[0].lat = 0.0; r.wpts[0].lon = 0.4; r.wpts[0].id = "AAA";
            r.wpts[1].lat = 0.0; r.wpts[1].lon = 0.5; r.wpts[1].id = "BBB";
            r.wpts[2].lat = 0.5; r.wpts[2].lon = 0.5; r.wpts[2].id = "CCC";
            for (auto& w : r.wpts) w.posValid = true;
            r.legs.resize(2);
            r.legs[0] = RouteLeg{0, 0, 1, false};
            r.legs[1] = RouteLeg{0, 1, 2, false};
            r.wpts[2].altFt = 2000; r.wpts[2].altValid = true;
            r.wpts[2].altConstraint = AltAt;
            Guidance g;
            AircraftState s = MakeState(0.36676, 0.5, 0.0);
            s.gsKts = 400.0; s.altFt = 6000.0; s.vsFpm = -1000.0;
            s.pitchDeg = -0.5; s.pitchDegValid = true; s.selectedAltFt = 5000.0;
            VnavResult vn = g.computeVnav(s, r, c);
            CHECK_NEAR(vn.targetAltFt, 5000.0, 1.0, "MCP floor target");
            CHECK(std::abs(vn.pitchTargetDeg) <= c.vnavTakeoverMaxPitchDeg,
                  "MCP-limited pitch stays bounded");
        }

        // 13. No usable profile → fall back, never take over.
        {
            Guidance g; RouteSnapshot r = MakeRoute();  // no altitude constraints
            AircraftState s = descentState();
            VnavResult vn = g.computeVnav(s, r, c);
            CHECK(!vn.takeover, "no profile does not take over");
            CHECK(vn.passThrough, "no profile falls back to pass-through");
        }

        // 14. pitchDegValid=false → cannot engage (bias unavailable).
        {
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            s.pitchDegValid = false;
            VnavResult vn = g.computeVnav(s, r, c);
            CHECK(!vn.takeover && vn.passThrough, "invalid pitch does not take over");
            CHECK(vn.source == "VNAV TKO STBY", "armed but waiting (TKO STBY)");
        }

        // 15. Absolute pitch is clamped to vnav_takeover_max_pitch_deg.
        {
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            s.gsKts = 60.0; s.vsFpm = -4000.0;   // large VS error at low GS
            VnavResult vn = g.computeVnav(s, r, c);
            CHECK(vn.takeover, "low-GS fast descent engages");
            CHECK_NEAR(vn.pitchTargetDeg, c.vnavTakeoverMaxPitchDeg, 0.01,
                       "absolute pitch clamped to the soft limit");
        }

        // 16. Takeover reuses the profile reqVs verbatim (decel softening kept).
        {
            Guidance g1; Config c1 = cfg; c1.vnavPathProfile = true;
            RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            VnavResult legacy = g1.computeVnav(s, r, c1);
            Guidance g2;
            VnavResult tko = g2.computeVnav(s, r, c);
            CHECK_NEAR(tko.requiredVsFpm, legacy.requiredVsFpm, 1.0,
                       "takeover reqVs equals the profile reqVs");
        }

        // 17. Measured alpha replaces the frozen level-flight bias in the
        // feed-forward: theta = gamma_req + alpha.  Live 12-06 the bias was
        // 3.28 deg (learned at FL350) while the real alpha in the descent was
        // ~2.2 deg, so the command asked for ~1 deg less nose-down than the
        // path needed and the P loop held a ~600 fpm VS offset.
        {
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            s.alphaDeg = 2.0; s.alphaDegValid = true;
            VnavResult vn = g.computeVnav(s, r, c);
            CHECK(vn.alphaUsed, "valid alpha is used for the feed-forward");
            CHECK_NEAR(vn.alphaDeg, 2.0, 1e-9, "result reports the alpha used");
            CHECK_NEAR(vn.gammaReqDeg, -3.212, 0.05,
                       "gamma_req is asin(VS/GS), not the flat VS-per-degree factor");
            const double vsPerDeg = 1.767 * s.gsKts;
            const double fb = (c.vnavTakeoverKp * (vn.requiredVsFpm - s.vsFpm)) / vsPerDeg;
            const double expect = vn.gammaReqDeg + 2.0 + fb;
            CHECK_NEAR(vn.pitchTargetDeg, expect, 0.02,
                       "theta = gamma_req + measured alpha + Kp*vsError/vsPerDeg");
            const double oldTarget = vn.pitchBiasDeg + vn.requiredVsFpm / vsPerDeg + fb;
            CHECK(vn.pitchTargetDeg > oldTarget + 0.2,
                  "alpha above the bias commands less nose-down than the old law");
        }

        // 18. The A/B switch restores the old bias-based law exactly.
        {
            Config noAlpha = c; noAlpha.vnavTakeoverAlphaFf = false;
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            s.alphaDeg = 2.0; s.alphaDegValid = true;
            VnavResult vn = g.computeVnav(s, r, noAlpha);
            CHECK(!vn.alphaUsed, "vnav_takeover_alpha_ff=0 ignores the measured alpha");
            CHECK_NEAR(vn.alphaDeg, vn.pitchBiasDeg, 1e-9, "fallback uses the bias");
            const double vsPerDeg = 1.767 * s.gsKts;
            const double fb =
                (c.vnavTakeoverKp * (vn.requiredVsFpm - s.vsFpm)) / vsPerDeg;
            const double expect = VsCommandToGammaDeg(vn.requiredVsFpm, s.gsKts) +
                                  vn.pitchBiasDeg + fb;
            CHECK_NEAR(vn.pitchTargetDeg, expect, 0.02,
                       "bias fallback keeps the pre-1.2.81 law");
        }

        // 17b. A measured-alpha dropout must not step the feed-forward.
        // Live 12-11 the AoA dataref jumped 6.49 -> 2.52 -> 6.49 within
        // seconds; theta = gamma + alpha then stepped 3-4 deg and the
        // elevator followed as an up/down oscillation.  1.5 s low-pass +
        // 0.5 deg/s slew, holding below-bias samples and decaying to bias.
        {
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            s.alphaDeg = 5.5; s.alphaDegValid = true;
            VnavResult a0 = g.computeVnav(s, r, c, 1.0);
            CHECK(a0.takeover, "alpha filter test engages");
            CHECK_NEAR(a0.alphaDeg, 5.5, 0.01,
                       "the first valid sample initializes the alpha filter");
            s.alphaDeg = 1.0;   // below the frozen bias (~1.6 deg)
            VnavResult a1 = g.computeVnav(s, r, c, 1.0);
            CHECK(a1.alphaDeg > 4.5,
                  "a below-bias dropout is held, not applied as a 4 deg step");
            CHECK(std::abs(a1.alphaDeg - a0.alphaDeg) <= 0.5 + 1e-6,
                  "alpha feed-forward slews at 0.5 deg/s");
            s.alphaDeg = 5.5;
            VnavResult a2 = g.computeVnav(s, r, c, 1.0);
            CHECK(a2.alphaDeg > a1.alphaDeg,
                  "alpha recovers toward the measured value");
            CHECK(a2.alphaDeg - a1.alphaDeg <= 0.5 + 1e-6,
                  "alpha recovery is slew-limited");
        }

        // 19. VS-error integral removes the P-only offset: a persistent error
        // keeps asking for more nose-down until the clamp, and the target moves
        // monotonically.
        {
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            VnavResult first = g.computeVnav(s, r, c, 0.0);
            CHECK_NEAR(first.pitchIntegralDeg, 0.0, 1e-12, "no integral with dt=0");
            double prev = first.pitchTargetDeg;
            bool monotonic = true;
            for (int i = 0; i < 10; ++i) {
                VnavResult vn = g.computeVnav(s, r, c, 1.0);
                if (vn.pitchTargetDeg > prev + 1e-9) monotonic = false;
                prev = vn.pitchTargetDeg;
            }
            const double expectI = 10.0 * c.vnavTakeoverKi *
                                   (first.requiredVsFpm - s.vsFpm);
            CHECK(monotonic, "a persistent VS error keeps lowering the command");
            CHECK_NEAR(prev, first.pitchTargetDeg + expectI, 0.05,
                       "integral = Ki * vsError * time");
        }

        // 20. The integral is clamped and never winds up past i_max.
        {
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            VnavResult vn;
            for (int i = 0; i < 400; ++i) vn = g.computeVnav(s, r, c, 1.0);
            CHECK_NEAR(vn.pitchIntegralDeg, -c.vnavTakeoverIntegralMaxDeg, 1e-6,
                       "integral clamps at vnav_takeover_i_max_deg");
        }

        // 21. A gross error (aircraft has not responded yet) does not integrate,
        // and a level-off clears the integral.
        {
            Guidance g; RouteSnapshot r = takeoverRoute(); AircraftState s = descentState();
            g.computeVnav(s, r, c, 1.0);            // engage
            VnavResult vn = g.computeVnav(s, r, c, 1.0);
            const double held = vn.pitchIntegralDeg;
            CHECK(held < 0.0, "normal tracking error integrates");
            s.vsFpm = -100.0;                       // vsError ~ -2200 → gross
            vn = g.computeVnav(s, r, c, 1.0);
            CHECK_NEAR(vn.pitchIntegralDeg, held, 1e-9,
                       "a gross VS error freezes the integral");
            s.vsFpm = -2259.0;                      // back on speed, then level off
            s.altFt = 5000.0; s.selectedAltFt = 5000.0; s.vsFpm = 0.0;
            for (int i = 0; i < 3; ++i) vn = g.computeVnav(s, r, c, 0.5);
            CHECK_NEAR(vn.pitchIntegralDeg, 0.0, 1e-12,
                       "level-off clears the integral");
        }
    }

    // FF757 pseudo-fixes such as (500) carry a 50000 ft sentinel altitude.
    // They are not constraints: including one made the reverse-built path read
    // 50025 ft here (live 12-06) and held ROUTE HOLD through the descent.
    {
        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.wptCount = 3;
        r.legCount = 2;
        r.activeWpt = 1;
        r.activeLeg = 0;
        r.nextLeg = 1;
        r.wpts.resize(3);
        r.wpts[0].lat = 0.0; r.wpts[0].lon = 0.0; r.wpts[0].id = "AAA";
        r.wpts[1].lat = 0.0; r.wpts[1].lon = 0.1; r.wpts[1].id = "(500)";
        r.wpts[2].lat = 0.0; r.wpts[2].lon = 0.2; r.wpts[2].id = "BBB";
        for (auto& w : r.wpts) w.posValid = true;
        r.wpts[1].altFt = 50000;
        r.wpts[1].altValid = true;
        r.wpts[1].altConstraint = AltAt;
        r.wpts[2].altFt = 2000;
        r.wpts[2].altValid = true;
        r.wpts[2].altConstraint = AltAt;
        r.legs.resize(2);
        r.legs[0] = RouteLeg{0, 0, 1, false};
        r.legs[1] = RouteLeg{0, 1, 2, false};

        Config pc = cfg;
        pc.vnavDesTakeover = false;
        pc.vnavPathProfile = true;
        Guidance g;
        AircraftState s = MakeState(0.0, 0.0, 90.0);
        s.altFt = 8000.0;
        s.vsFpm = -500.0;
        s.gsKts = 300.0;
        VnavResult vn = g.computeVnav(s, r, pc);
        CHECK(vn.active && vn.source != "ROUTE HOLD",
              "the (500) sentinel does not hold ROUTE HOLD");
        CHECK(vn.targetAltFt < 10000.0,
              "the profile follows the real 2000 ft end, not the 50000 ft sentinel");
    }

    // The route contains the missed approach after the runway.  The descent
    // profile must be anchored on the runway/approach end (the lowest
    // published altitude), not on the last route constraint: live ZSNJ
    // 2026-12-10 had FF06 1810 -> ZSNJ06 9700 -> NJ411 3940 -> NJ412 4930 ->
    // NJ116 5910, and building from NJ116 5910 lifted the path ~4,000 ft
    // (FL200 path 41,398 ft, ROUTE HOLD through the descent).
    {
        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.wpts.resize(7);
        struct W { double lat, lon; int alt; const char* id; };
        const W ws[7] = {
            {31.562361, 118.748611, 2960, "NJ112"},
            {31.648001, 118.685890, 2300, "NJ105"},
            {31.683602, 118.752052, 1810, "FF06"},
            {31.728097, 118.834794, 9700, "ZSNJ06"},
            {31.869223, 119.100754, 3940, "NJ411"},
            {31.945833, 119.045280, 4930, "NJ412"},
            {31.760834, 118.697502, 5910, "NJ116"},
        };
        for (int i = 0; i < 7; ++i) {
            r.wpts[i].lat = ws[i].lat;
            r.wpts[i].lon = ws[i].lon;
            r.wpts[i].id = ws[i].id;
            r.wpts[i].posValid = true;
            r.wpts[i].altFt = ws[i].alt;
            r.wpts[i].altValid = true;
            r.wpts[i].altConstraint = AltAt;
        }
        r.wptCount = 7;
        r.legs.resize(6);
        for (int i = 0; i < 6; ++i) r.legs[i] = RouteLeg{0, i, i + 1, false};
        r.legCount = 6;
        r.activeWpt = 0;    // NJ112, 10 NM ahead
        r.activeLeg = 0;
        r.nextLeg = 1;

        // Inbound to NJ112 from the SNQ side (237.6 true); 10 NM before it.
        const double inbound = 237.6;
        double la = 0.0, lo = 0.0;
        destinationPoint(ws[0].lat, ws[0].lon, normalize360(inbound + 180.0),
                         10.0, la, lo);
        AircraftState s = MakeState(la, lo, inbound);
        s.altFt = 9000.0;
        s.gsKts = 250.0;
        s.vsFpm = -500.0;
        s.pitchDeg = 2.0;
        s.pitchDegValid = true;

        Config pc = cfg;
        pc.vnavDesTakeover = false;
        pc.vnavPathProfile = true;
        Guidance g;
        VnavResult vn = g.computeVnav(s, r, pc);
        CHECK(vn.active && vn.pathBased && vn.source != "ROUTE HOLD",
              "profile is anchored on the approach end, not the missed approach");
        CHECK(vn.targetAltFt < 8500.0,
              "the target is the FF06-anchored descent, not the missed-approach end");
    }

    // Implausible low altitude at high altitude must not command a dive.
    {
        RouteSnapshot r = MakeRoute();
        r.wpts[1].altFt = 350;       // ambiguous "350" string
        r.wpts[1].altValid = true;
        AircraftState s = MakeState(0.0, 0.667, 90.0);
        s.altFt = 35000.0;
        VnavResult vn = guidance.computeVnav(s, r, cfg);
        CHECK(vn.active && !vn.pathBased && std::abs(vn.correctionDeg) < 0.01,
              "low-altitude guard falls back to FD smoothing, no dive command");
    }

    // A 25000 ft change five miles from the fix is not a plausible path.
    {
        RouteSnapshot r = MakeRoute();
        r.wpts[1].altFt = 10000;
        r.wpts[1].altValid = true;
        AircraftState s = MakeState(0.0, 0.9167, 90.0);  // ~5 nm to BBB
        s.altFt = 35000.0;
        VnavResult vn = guidance.computeVnav(s, r, cfg);
        CHECK(vn.active && !vn.pathBased, "distance-scaled plausibility guard falls back to smoothing");
    }

    // VNAV clamp.
    {
        RouteSnapshot r = MakeRoute();
        r.wpts[1].altFt = 12000;
        r.wpts[1].altValid = true;
        AircraftState s = MakeState(0.1, 0.5, 90.0);
        s.altFt = 10000.0;
        s.vsFpm = 1000.0;
        VnavResult vn = guidance.computeVnav(s, r, cfg);
        CHECK(vn.active, "VNAV clamp active");
        CHECK(std::abs(vn.correctionDeg) <= cfg.vnavMaxCorrectionDeg + 1e-6,
              "VNAV correction clamped");
    }

    // A/B qualifiers are not floors/ceilings.  Both mean "the displayed
    // altitude ±200 ft": inside the window the fix is satisfied, outside it the
    // displayed altitude is the exact target.
    {
        RouteSnapshot r = MakeRoute();
        r.wpts[1].altFt = 15700;
        r.wpts[1].altValid = true;
        r.wpts[1].altConstraint = AltAtOrAbove;
        r.wpts[2].altFt = 11765;
        r.wpts[2].altValid = true;
        r.wpts[2].altConstraint = AltAt;

        AircraftState s = MakeState(0.0, 0.7, 90.0);  // 18 NM to BBB
        s.altFt = 28000.0;
        s.vsFpm = -1500.0;
        s.gsKts = 400.0;

        VnavResult vnOutside = guidance.computeVnav(s, r, cfg);
        CHECK(vnOutside.active && vnOutside.pathBased, "A/B window path active");
        CHECK_NEAR(vnOutside.targetAltFt, 15700.0, 1.0,
                   "outside ±200 ft uses the displayed A/B altitude");

        s.altFt = 15800.0;  // inside 15700 ±200
        VnavResult vnInside = guidance.computeVnav(s, r, cfg);
        CHECK_NEAR(vnInside.targetAltFt, 11765.0, 1.0,
                   "inside ±200 ft skips the A/B fix and uses the next target");
    }

    // Pitch-authority hysteresis: once the plugin engages on a large VS error
    // it must keep pitch until the integrated path deviation is small, not
    // hand it back to the FF757 on the first small-error frame.
    {
        RouteSnapshot r = MakeCduRoute();
        r.wpts[0].altFt = 13500;
        r.wpts[0].altValid = true;
        AircraftState s = MakeState(0.0, -0.0833, 90.0);  // ~5 nm before AAA
        s.altFt = 15000.0;
        s.gsKts = 400.0;

        Guidance g;
        // 500 fpm short for 30 s: engages and accumulates ~250 ft.
        s.vsFpm = -1500.0;
        VnavResult a = g.computeVnav(s, r, cfg, 30.0);
        CHECK(a.pathBased && a.pathHeld, "large VS error engages pitch");

        // VS now matches the profile: the 250 ft deviation keeps it engaged.
        s.vsFpm = -2000.0;
        VnavResult b = g.computeVnav(s, r, cfg, 30.0);
        CHECK(b.pathBased && b.pathHeld,
              "authority held while 250 ft of deviation remains");

        // Descend faster than required to work the deviation off.
        s.vsFpm = -2600.0;
        g.computeVnav(s, r, cfg, 30.0);
        s.vsFpm = -2000.0;
        VnavResult c = g.computeVnav(s, r, cfg, 30.0);
        CHECK(c.passThrough && !c.pathHeld,
              "authority released once deviation and VS error are small");

        // A single small-error frame on a fresh instance must not engage.
        Guidance fresh;
        s.vsFpm = -1850.0;  // 150 fpm short
        VnavResult d = fresh.computeVnav(s, r, cfg, 1.0);
        CHECK(d.passThrough && !d.pathBased, "150 fpm does not engage");
    }

    // A target thousands of miles ahead comes from a mis-resolved waypoint.
    // Live report: FI07 at 2241.8 NM produced reqVS=-43 fpm.
    {
        RouteSnapshot r = MakeCduRoute();
        r.wpts[0].altValid = false;
        r.wpts[1].lat = 0.0;
        r.wpts[1].lon = 12.0;   // ~720 NM from AAA
        r.wpts[1].altFt = 11000;
        r.wpts[1].altValid = true;
        r.wpts[2].altValid = false;
        AircraftState s = MakeState(0.0, -0.0833, 90.0);
        s.altFt = 19200.0;
        s.gsKts = 356.0;
        s.vsFpm = -1783.0;
        VnavResult vn = guidance.computeVnav(s, r, cfg);
        CHECK(!vn.pathBased, "far target is rejected, no bogus reqVS");
        CHECK(vn.passThrough, "far target falls back to pass-through");
        CHECK(vn.note.find("no usable altitude target") != std::string::npos,
              "far target is reported as unusable");
    }

    // FAR 250/10000 must not arm at cruise for a low-altitude waypoint still
    // 100+ NM ahead (live log: 250 kt target printed at 106 NM).
    {
        Guidance g;
        RouteSnapshot r = MakeRoute();
        r.wpts[1].altFt = 15700;
        r.wpts[1].altValid = true;
        r.wpts[2].altFt = 6890;
        r.wpts[2].altValid = true;
        r.wpts[2].altConstraint = AltAtOrBelow;
        AircraftState s = MakeState(0.0, 0.75, 90.0);  // 15 NM to BBB, ~45 to CCC
        s.altFt = 33000.0;
        s.gsKts = 500.0;
        s.iasKts = 300.0;
        Config c;
        VnavResult vn = g.computeVnav(s, r, c);
        CHECK(vn.targetSpdKt < 0.5,
              "no 250 kt target while still 45 NM and 23000 ft above it");
    }

    // VNAV profile: active altitude equals current, so the next lower leg is
    // used.  Distance is accumulated along the route, not a straight line to
    // the active waypoint.
    {
        RouteSnapshot r = MakeCduRoute();
        r.wpts[0].altFt = 15000;
        r.wpts[0].altValid = true;
        r.wpts[1].altFt = 11000;
        r.wpts[1].altValid = true;
        r.wpts[2].altFt = 6000;
        r.wpts[2].altValid = true;
        AircraftState s = MakeState(0.0, -0.1, 90.0);  // ~6 nm before AAA
        s.altFt = 15000.0;
        s.gsKts = 400.0;
        VnavResult vn = guidance.computeVnav(s, r, cfg);
        CHECK(vn.active && !vn.pathBased, "before-TOD hold active");
        CHECK_NEAR(vn.targetAltFt, 15000.0, 1.0, "before TOD holds current altitude");
        CHECK_NEAR(vn.requiredVsFpm, 0.0, 1.0, "before TOD commands zero VS");
        CHECK(vn.note.find("BBB") != std::string::npos, "before-TOD note names the target waypoint");
    }

    // The same "before TOD" geometry must NOT hold once the aircraft is
    // already descending: the FF757's VNAV path is live even if the 3-degree
    // estimate says the fix is farther away.  Live status showed PTH STBY /
    // ROUTE HOLD with vs=-1619 during a VNAV PTH descent.
    {
        RouteSnapshot r = MakeCduRoute();
        r.wpts[0].altFt = 15000;
        r.wpts[0].altValid = true;
        r.wpts[1].altFt = 11000;
        r.wpts[1].altValid = true;
        AircraftState s = MakeState(0.0, -0.1, 90.0);  // ~6 nm before AAA
        s.altFt = 15000.0;
        s.gsKts = 400.0;
        s.vsFpm = -1500.0;  // already descending
        VnavResult vn = guidance.computeVnav(s, r, cfg);
        CHECK(vn.active && vn.pathBased, "descending before-TOD estimate still flies the path");
        CHECK_NEAR(vn.targetAltFt, 11000.0, 1.0, "next constraint is the target");
        CHECK_NEAR(vn.requiredVsFpm, -741.0, 60.0, "required VS for the live descent");
    }

    // VNAV descent to the active waypoint, inside the 3-degree TOD window.
    {
        RouteSnapshot r = MakeCduRoute();
        r.wpts[0].altFt = 13500;
        r.wpts[0].altValid = true;
        AircraftState s = MakeState(0.0, -0.0833, 90.0);  // ~5 nm before AAA
        s.altFt = 15000.0;
        s.gsKts = 400.0;
        s.vsFpm = -1500.0;
        VnavResult vn = guidance.computeVnav(s, r, cfg);
        CHECK(vn.active && vn.pathBased, "active-waypoint descent active");
        CHECK_NEAR(vn.targetAltFt, 13500.0, 1.0, "active descent target altitude");
        CHECK_NEAR(vn.requiredVsFpm, -2000.0, 60.0, "active descent required VS");
    }

    // VNAV climb.
    {
        RouteSnapshot r = MakeCduRoute();
        r.wpts[0].altFt = 16000;
        r.wpts[0].altValid = true;
        AircraftState s = MakeState(0.0, -0.5, 90.0);
        s.altFt = 10000.0;
        s.gsKts = 400.0;
        s.vsFpm = 1000.0;
        VnavResult vn = guidance.computeVnav(s, r, cfg);
        CHECK(vn.active && vn.pathBased, "climb profile active");
        CHECK_NEAR(vn.targetAltFt, 16000.0, 1.0, "climb target altitude");
        CHECK_NEAR(vn.requiredVsFpm, 1333.0, 50.0, "climb required VS");
    }

    // VNAV SPD uses pitch to hold speed.  The default must pass through with
    // no FD pitch write; the opt-in restores the path correction.
    {
        RouteSnapshot r = MakeRoute();
        r.wpts[1].altFt = 16000;
        r.wpts[1].altValid = true;
        AircraftState s = MakeState(0.0, -0.5, 90.0);
        s.altFt = 10000.0;
        s.vnavSpeedMode = true;
        VnavResult vn = guidance.computeVnav(s, r, cfg);
        CHECK(vn.passThrough, "VNAV SPD passes pitch through by default");
        CHECK(vn.active, "VNAV SPD still reports the mode as active");
        CHECK_NEAR(vn.correctionDeg, 0.0, 1e-9, "VNAV SPD correction is zero");

        cfg.vnavAugmentSpeedMode = true;
        vn = guidance.computeVnav(s, r, cfg);
        CHECK(!vn.passThrough && vn.active, "VNAV SPD augmentation is opt-in");
        CHECK(vn.pathBased, "opt-in VNAV SPD uses the path");
        cfg.vnavAugmentSpeedMode = false;
    }

    // A level aircraft must never be pushed into a route descent by the
    // plugin; the FF757 owns vertical-path initiation.
    {
        RouteSnapshot r = MakeRoute();
        r.wpts[1].altFt = 8000;
        r.wpts[1].altValid = true;
        AircraftState s = MakeState(0.0, 0.9, 90.0);  // ~6 nm to BBB
        s.altFt = 12000.0;
        s.vsFpm = 0.0;
        VnavResult vn = guidance.computeVnav(s, r, cfg);
        CHECK(vn.active && !vn.pathBased, "level aircraft does not start a descent");
        CHECK(vn.passThrough, "level aircraft passes pitch through");
        CHECK_NEAR(vn.requiredVsFpm, 0.0, 1.0, "level aircraft keeps zero VS");
        CHECK_NEAR(vn.correctionDeg, 0.0, 1e-6, "level aircraft gets no path correction");
        CHECK(vn.source == "FF757 OWNS VS", "level aircraft reports pass-through source");
    }

    // MCP altitude must act as a floor.  A lower route constraint must not
    // command a descent when the aircraft is level at the selected altitude.
    {
        RouteSnapshot r = MakeRoute();
        r.wpts[1].altFt = 8000;
        r.wpts[1].altValid = true;
        AircraftState s = MakeState(0.0, 0.9, 90.0);  // ~6 nm to BBB
        s.altFt = 34100.0;
        s.selectedAltFt = 34100.0;
        s.vsFpm = 0.0;
        VnavResult vn = guidance.computeVnav(s, r, cfg);
        CHECK(vn.active && !vn.pathBased, "MCP altitude suppresses the descent");
        CHECK(vn.passThrough, "MCP hold passes pitch through");
        CHECK_NEAR(vn.targetAltFt, 34100.0, 1.0, "MCP altitude is the effective target");
        CHECK_NEAR(vn.requiredVsFpm, 0.0, 1.0, "MCP hold commands zero VS");
        CHECK_NEAR(vn.correctionDeg, 0.0, 1e-6, "MCP hold commands no pitch");
        CHECK(vn.note.find("MCP") != std::string::npos, "MCP hold note");
    }

    // MCP below the current altitude must not turn an above-us crossing
    // estimate into a dive: selecting 3000 at 8300 with a 8625 ft fix ahead
    // used to command -1800 fpm (live ZSNJ "3000 ft (MCP limited)").  Hold.
    {
        Guidance gMcpLow;
        RouteSnapshot r = MakeRoute();
        r.wpts[1].altFt = 8625;
        r.wpts[1].altValid = true;
        AircraftState s = MakeState(0.0, 0.9, 90.0);   // ~6 nm to BBB
        s.altFt = 8300.0;
        s.selectedAltFt = 3000.0;
        s.vsFpm = 0.0;
        VnavResult vn = gMcpLow.computeVnav(s, r, cfg);
        CHECK(vn.active, "MCP below and target above: mode active");
        CHECK(vn.passThrough, "MCP below and target above: hold, no dive");
        CHECK_NEAR(vn.requiredVsFpm, 0.0, 1.0, "no dive commanded");
        CHECK_NEAR(vn.targetAltFt, 8300.0, 1.0, "holds the current altitude");
    }

    // Boeing course capture (777): |xtk| beyond the blend distance commands a
    // constant 30 deg intercept; small offsets home direct to the fix, so the
    // angle is atan(xtk / distance-to-fix) and decays as the offset closes.
    // A long-range S-turn from a small offset must never happen.
    {
        Guidance g5;
        RouteSnapshot r = MakeRoute();
        CdiInput cdi;

        // Large offset: full constant intercept regardless of distance.
        AircraftState s = MakeState(0.1, 0.5, 90.0);      // ~6 nm left of course
        LnavResult ln = g5.computeLnav(s, r, cdi, cfg);
        CHECK_NEAR(ln.desiredCourseMagDeg, 120.0, 0.1,
                   "large xtk commands the full 30 deg intercept");

        // Small offset 20 nm out: pure direct-to-fix homing, ~3.6 deg.
        Guidance g5b;
        s = MakeState(0.02083, 0.6667, 90.0);             // ~1.25 nm off, 20 nm to go
        ln = g5b.computeLnav(s, r, cdi, cfg);
        const double mid = ln.desiredCourseMagDeg - 90.0;
        CHECK(mid > 1.0 && mid < 6.0,
              "1.25 nm offset 20 nm out homes to the fix, no forced intercept");

        // Small offset far away: even gentler.
        Guidance g5c;
        s = MakeState(0.0083, 0.0, 90.0);                 // ~0.5 nm off, 60 nm to go
        ln = g5c.computeLnav(s, r, cdi, cfg);
        const double farErr = ln.desiredCourseMagDeg - 90.0;
        CHECK(farErr > 0.2 && farErr < 1.2,
              "0.5 nm offset 60 nm out is a fraction of a degree");

        // Hand-over band: at 3 nm the constant capture angle is fully applied.
        Guidance g5d;
        s = MakeState(0.05, 0.6667, 90.0);                // 3 nm off, 20 nm to go
        ln = g5d.computeLnav(s, r, cdi, cfg);
        const double bandErr = ln.desiredCourseMagDeg - 90.0;
        CHECK(bandErr > 26.0 && bandErr < 31.0,
              "3 nm offset hands over to the 30 deg capture angle");
    }

    // Near-fix behaviour: homing aims at the fix, so the last mile can demand
    // a larger angle; the 45 deg cap still applies.
    {
        Guidance g6;
        RouteSnapshot r = MakeRoute();
        CdiInput cdi;
        AircraftState s = MakeState(0.0083, 0.983, 90.0);  // ~1 nm to BBB
        s.gsKts = 130.0;                                   // tangent < 1 nm, no arc
        LnavResult ln = g6.computeLnav(s, r, cdi, cfg);
        CHECK(ln.active, "near-fix intercept active");
        const double err = ln.desiredCourseMagDeg - 90.0;
        CHECK(err > 22.0 && err < 32.0,
              "near-fix homing aims at the fix (atan of offset over distance)");
    }

    // A placeholder leg origin ("(500)" from the FF757 private route arrays)
    // must not define the course.  Live ZSHC RWY25 SUPAR8D: the placeholder
    // coordinates gave 145 deg against the FMS 234 deg, the sustained CDI
    // disagreement check fired and LNAV dropped to GPS CDI for the departure.
    {
        Guidance gSyn;
        RouteSnapshot r = MakeRoute();
        r.wpts[0].posValid = false;
        r.wpts[0].id = "(500)";
        r.wpts[0].altFt = 50000;
        CdiInput cdi;
        cdi.valid = true;
        cdi.xtkValid = true;
        cdi.courseMagDeg = 90.0;
        cdi.distanceNm = 30.0;
        cdi.xtkNm = 0.0;
        AircraftState s = MakeState(0.0, 0.5, 90.0);   // on the 090 course to BBB
        LnavResult ln = gSyn.computeLnav(s, r, cdi, cfg);
        CHECK(ln.active && ln.source == "ROUTE/SYNTH",
              "placeholder leg start uses the FMS course, not GPS CDI");
        CHECK(!ln.cdiFallback, "placeholder leg start does not fall back to CDI");
        CHECK_NEAR(ln.baseCourseMagDeg, 90.0, 0.5,
                   "synthetic inbound keeps the FMS course");
        CHECK_NEAR(ln.xtkNm, 0.0, 0.2, "synthetic inbound keeps cross-track");
    }

    // The same placeholder id with a usable position must still be rejected as
    // a leg origin (the FF757 stores airport reference coordinates there).
    {
        Guidance gSyn;
        RouteSnapshot r = MakeRoute();
        r.wpts[0].id = "(520)";
        CdiInput cdi;
        cdi.valid = true;
        cdi.xtkValid = true;
        cdi.courseMagDeg = 90.0;
        cdi.distanceNm = 30.0;
        AircraftState s = MakeState(0.0, 0.5, 90.0);
        LnavResult ln = gSyn.computeLnav(s, r, cdi, cfg);
        CHECK(ln.source == "ROUTE/SYNTH",
              "placeholder ident is rejected even with a valid position");
    }

    // Compromise leg latch: while the FMS has already sequenced to the next
    // waypoint but the aircraft is still farther out than the fly-by tangent,
    // keep flying the previous leg instead of chasing the new leg's line with
    // a 30 deg intercept.
    {
        Guidance gSeq;
        RouteSnapshot r = MakeRoute();
        r.activeWpt = 2;      // FMS points at CCC already
        r.activeLeg = 1;
        r.nextLeg = -1;
        CdiInput cdi;

        AircraftState before = MakeState(0.0, 0.6, 90.0);   // 24 NM before BBB
        LnavResult ln = gSeq.computeLnav(before, r, cdi, cfg);
        CHECK(ln.active && ln.activeLeg == 0,
              "outside the tangent the previous leg is flown");
        CHECK_NEAR(ln.baseCourseMagDeg, 90.0, 0.5,
                   "previous leg course while latched");

        // Inside the corner the previous leg stays latched until the fix is
        // passed, so its fly-by arc (not a 30 deg intercept) flies the turn.
        AircraftState inside = MakeState(0.0, 0.95, 90.0);  // 3 NM before BBB
        LnavResult lnIn = gSeq.computeLnav(inside, r, cdi, cfg);
        CHECK(lnIn.active && lnIn.activeLeg == 0,
              "the corner arc owns the turn until the fix is passed");

        AircraftState far = MakeState(0.0, 0.1, 90.0);      // 54 NM before BBB
        LnavResult lnFar = gSeq.computeLnav(far, r, cdi, cfg);
        CHECK(lnFar.active && lnFar.activeLeg == 1,
              "a distant direct-to jump is not latched");
    }

    // Sticky latch: the FMS can sequence twice inside one high-speed turn
    // (live HC306 -> HC606 -> SUPAR within 30 s).  The corner being flown must
    // not be dropped when the second sequence arrives.
    {
        Guidance gSticky;
        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.wptCount = 4;
        r.legCount = 4;
        r.wpts.resize(4);
        r.wpts[0].lat = 0.0;   r.wpts[0].lon = 0.0;   r.wpts[0].id = "AAA";
        r.wpts[1].lat = 0.0;   r.wpts[1].lon = 1.0;   r.wpts[1].id = "BBB";
        r.wpts[2].lat = 0.5;   r.wpts[2].lon = 1.0;   r.wpts[2].id = "CCC";
        r.wpts[3].lat = 0.5;   r.wpts[3].lon = 1.5;   r.wpts[3].id = "DDD";
        for (auto& w : r.wpts) w.posValid = true;
        r.legs.resize(4);
        r.legs[0] = RouteLeg{0, 0, 0, false};
        r.legs[1] = RouteLeg{0, 0, 1, false};
        r.legs[2] = RouteLeg{0, 1, 2, false};
        r.legs[3] = RouteLeg{0, 2, 3, false};
        r.activeWpt = 2;
        r.activeLeg = 2;
        r.nextLeg = 3;

        CdiInput cdi;
        AircraftState s = MakeState(0.0, 0.9, 90.0);   // 6 NM before BBB
        LnavResult ln = gSticky.computeLnav(s, r, cdi, cfg);
        CHECK(ln.active && ln.activeLeg == 1,
              "first early sequence latches the inbound leg");

        // Second early sequence while the aircraft is still before BBB.
        r.activeWpt = 3;
        r.activeLeg = 3;
        r.nextLeg = -1;
        ln = gSticky.computeLnav(s, r, cdi, cfg);
        CHECK(ln.active && ln.activeLeg == 1,
              "a second sequence does not drop the corner being flown");
        CHECK_NEAR(ln.baseCourseMagDeg, 90.0, 0.5,
                   "sticky latch keeps the inbound course");
    }

    // Live ZSHC SUPAR8D geometry: the FMS sequenced HC306 -> HC606 4.5 NM
    // before HC306 at 285 KT.  The plugin must keep the HC307 -> HC306 leg
    // instead of starting a 30 deg intercept toward the 118 deg outbound leg.
    {
        Guidance gLive;
        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.wptCount = 6;
        r.legCount = 6;
        r.wpts.resize(6);
        const double lat[6] = {29.996111, 30.125834, 30.089722,
                               30.023056, 30.088612, 30.256666};
        const double lon[6] = {120.275002, 120.566391, 120.669724,
                               120.858055, 120.960281, 121.221664};
        const char* ids[6] = {"HC307", "HC306", "HC606",
                              "SUPAR", "OKTUG", "AND"};
        for (int i = 0; i < 6; ++i) {
            r.wpts[static_cast<size_t>(i)].lat = lat[i];
            r.wpts[static_cast<size_t>(i)].lon = lon[i];
            r.wpts[static_cast<size_t>(i)].id = ids[i];
            r.wpts[static_cast<size_t>(i)].posValid = true;
        }
        r.legs.resize(6);
        r.legs[0] = RouteLeg{0, 0, 0, false};
        for (int i = 1; i < 6; ++i) {
            r.legs[static_cast<size_t>(i)] = RouteLeg{0, i - 1, i, false};
        }
        r.activeWpt = 2;      // FMS already points at HC606
        r.activeLeg = 2;
        r.nextLeg = 3;

        const double inbound =
            bearingTrue(lat[0], lon[0], lat[1], lon[1]);
        double sLat = 0.0, sLon = 0.0;
        destinationPoint(lat[1], lon[1], normalize360(inbound + 180.0),
                         4.5, sLat, sLon);
        AircraftState s = MakeState(sLat, sLon, inbound);
        s.gsKts = 285.0;
        CdiInput cdi;
        LnavResult ln = gLive.computeLnav(s, r, cdi, cfg);
        CHECK(ln.active && ln.activeLeg == 1,
              "live HC306 early sequence keeps the inbound leg");
        CHECK_NEAR(normalize180(ln.baseCourseMagDeg - inbound), 0.0, 1.0,
                   "live HC306 latch holds the inbound course");

        // The next sequence (SUPAR) arrives during the same turn; the sticky
        // latch must not drop it.
        r.activeWpt = 3;
        r.activeLeg = 3;
        r.nextLeg = 4;
        ln = gLive.computeLnav(s, r, cdi, cfg);
        CHECK(ln.active && ln.activeLeg == 1,
              "live second sequence does not drop the HC306 corner");
    }

    // Rescan renumbering must not re-anchor the corner latch.  Live ZSHC RWY24
    // 2026-12-05 16:2x: a rescan dropped DER24 mid HC307 turn, every leg index
    // shifted down one, and the latch (stored as an index) re-anchored to the
    // outbound HC307->HC306 leg.  The corner was flown as a 43 deg straight
    // intercept and the track overshot the outbound course by 3.3 deg; HC306
    // repeated it when HC601 dropped.  The latch is now re-resolved by the
    // corner fix IDENT, so deleting an earlier fix keeps the same corner.
    {
        Guidance gRen;
        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.wptCount = 4;
        r.legCount = 3;
        r.wpts.resize(4);
        r.wpts[0].lat = 0.0;  r.wpts[0].lon = 0.0;  r.wpts[0].id = "AAA";
        r.wpts[1].lat = 0.0;  r.wpts[1].lon = 1.0;  r.wpts[1].id = "BBB";
        r.wpts[2].lat = 0.5;  r.wpts[2].lon = 1.0;  r.wpts[2].id = "CCC";
        r.wpts[3].lat = 0.5;  r.wpts[3].lon = 1.3;  r.wpts[3].id = "DDD";
        for (auto& w : r.wpts) w.posValid = true;
        r.legs.resize(3);
        r.legs[0] = RouteLeg{0, 0, 1, false};   // AAA->BBB east 090
        r.legs[1] = RouteLeg{0, 1, 2, false};   // BBB->CCC north 000 (inbound)
        r.legs[2] = RouteLeg{0, 2, 3, false};   // CCC->DDD east 090 (outbound)
        r.activeWpt = 3;      // FMS already sequenced to DDD
        r.activeLeg = 2;
        r.nextLeg = -1;

        CdiInput cdi;
        // 3 NM before CCC on the inbound, inside the fly-by tangent: the corner
        // at CCC (000 -> 090, right turn) is being flown.
        AircraftState s = MakeState(0.45, 1.0, 0.0);
        LnavResult ln = gRen.computeLnav(s, r, cdi, cfg);
        CHECK(ln.active && ln.activeLeg == 1,
              "corner at CCC latches the inbound BBB->CCC leg");
        CHECK_NEAR(ln.baseCourseMagDeg, 0.0, 1.0,
                   "latched inbound course is north");
        CHECK(ln.turnBankValid && ln.turnBankDeg > 0.0,
              "the CCC corner flies a right-turn arc, not a straight intercept");

        // Rescan drops AAA (the fix before BBB): every index shifts down one.
        // BBB->CCC is now leg 0, CCC->DDD is leg 1, and the FMS active leg is 1.
        RouteSnapshot r2;
        r2.valid = true;
        r2.sourceRoute = true;
        r2.wptCount = 3;
        r2.legCount = 2;
        r2.wpts.resize(3);
        r2.wpts[0].lat = 0.0;  r2.wpts[0].lon = 1.0;  r2.wpts[0].id = "BBB";
        r2.wpts[1].lat = 0.5;  r2.wpts[1].lon = 1.0;  r2.wpts[1].id = "CCC";
        r2.wpts[2].lat = 0.5;  r2.wpts[2].lon = 1.3;  r2.wpts[2].id = "DDD";
        for (auto& w : r2.wpts) w.posValid = true;
        r2.legs.resize(2);
        r2.legs[0] = RouteLeg{0, 0, 1, false};   // BBB->CCC north 000 (inbound)
        r2.legs[1] = RouteLeg{0, 1, 2, false};   // CCC->DDD east 090 (outbound)
        r2.activeWpt = 2;
        r2.activeLeg = 1;
        r2.nextLeg = -1;

        ln = gRen.computeLnav(s, r2, cdi, cfg);
        CHECK(ln.active && ln.activeLeg == 0,
              "renumbering re-resolves the latch to the same inbound BBB->CCC");
        CHECK_NEAR(ln.baseCourseMagDeg, 0.0, 1.0,
                   "after renumbering the corner still flies the inbound course");
        CHECK(ln.turnBankValid && ln.turnBankDeg > 0.0,
              "after renumbering the CCC corner is still a right-turn arc");
    }

    // Roll-out lead: on the last few degrees of the arc the target is frozen
    // on the outbound course so the AP levels out on course; progress reads
    // 100% while frozen.  Before the freeze window the arc is still tracked.
    {
        Guidance g7;
        Config c7 = cfg;
        RouteSnapshot r = MakeRoute();          // left turn 090 -> 000 at BBB
        CdiInput cdi;

        // Build points on the tangent arc for the scheduled fly-by bank and
        // the 4 deg rollout lead: the centre sits R north of the tangent point
        // (R west of BBB), the arc starts on radial 180 and ends on 090.
        const double R = turnRadiusNm(400.0, flyByBankDeg(c7, 400.0));
        const double latC = R / 60.04;
        const double lonC = 1.0 - R / 60.04;
        auto arcPoint = [&](double turnedDeg, double& lat, double& lon) {
            const double radial = deg2rad(180.0 - turnedDeg);   // left turn
            lat = latC + (R / 60.04) * std::cos(radial);
            lon = lonC + (R / 60.04) * std::sin(radial) / std::cos(deg2rad(latC));
        };

        // 3 deg before the outbound tangent point (inside the 4 deg lead).
        double lat = 0.0, lon = 0.0;
        arcPoint(87.0, lat, lon);
        AircraftState s = MakeState(lat, lon, 355.0);
        LnavResult ln = g7.computeLnav(s, r, cdi, c7);
        CHECK(ln.active, "rollout-lead state active");
        CHECK(std::abs(normalize180(ln.desiredCourseMagDeg)) < 0.5,
              "target frozen on the outbound course inside the lead window");
        CHECK(ln.turnProgress >= 0.999, "progress reads complete while frozen");

        arcPoint(80.0, lat, lon);   // ~80 deg turned
        AircraftState s2 = MakeState(lat, lon, 15.0);
        ln = g7.computeLnav(s2, r, cdi, c7);
        CHECK(ln.active, "mid-arc state active");
        CHECK(std::abs(normalize180(ln.desiredCourseMagDeg) - 10.0) < 2.5,
              "mid-arc target still follows the tangent course");
        CHECK(ln.turnBankValid && ln.turnBankDeg < 0.0,
              "left fly-by arc reports a negative feed-forward bank");

        // Outside the planned circle the radial term must turn further in, so
        // a bank mismatch cannot cut inside the corner.
        double outLat = 0.0, outLon = 0.0;
        destinationPoint(lat, lon, bearingTrue(latC, lonC, lat, lon), 1.0,
                        outLat, outLon);
        AircraftState sOut = MakeState(outLat, outLon, 15.0);
        ln = g7.computeLnav(sOut, r, cdi, c7);
        CHECK(normalize180(ln.desiredCourseMagDeg - 10.0) < -1.0,
              "outside the arc the command turns further in");
    }

    // --- RNP / ANP monitoring (777 FMC logic) ---
    // Phase auto-selection: enroute RNP 2.0, terminal RNP 1.0 within 30 NM of
    // the destination, approach RNP 0.3 within 8 NM.  distToDest is the
    // remaining distance to the active fix plus the rest of the route.
    {
        Guidance g3;
        CdiInput cdi;

        RouteSnapshot far = MakeRoute();     // BBB->CCC = 30 nm
        AircraftState s = MakeState(0.0, 0.5, 90.0);   // 30 + 30 = 60 nm out
        LnavResult ln = g3.computeLnav(s, far, cdi, cfg);
        CHECK_NEAR(ln.rnpNm, 2.0, 1e-9, "enroute RNP 2.0 far from destination");

        RouteSnapshot nearR = MakeRoute();
        nearR.wpts[2].lat = 0.0;             // BBB->CCC = 6 nm
        nearR.wpts[2].lon = 1.1;
        s = MakeState(0.0, 0.9, 90.0);       // 6 + 6 = 12 nm out
        ln = g3.computeLnav(s, nearR, cdi, cfg);
        CHECK_NEAR(ln.rnpNm, 1.0, 1e-9, "terminal RNP 1.0 within 30 nm");
        s = MakeState(0.0, 0.98, 90.0);      // 1.2 + 6 = 7.2 nm out
        ln = g3.computeLnav(s, nearR, cdi, cfg);
        CHECK_NEAR(ln.rnpNm, 0.3, 1e-9, "approach RNP 0.3 within 8 nm");
    }

    // ANP is a 95% containment proxy (2 x filtered |xtk|).  Sustained ANP >
    // RNP raises the alert; clearing needs a clean margin (hysteresis), like
    // the FMC's NAV UNABLE RNP message.
    {
        Guidance g4;
        Config c4 = cfg;
        c4.rnpNm = 0.5;                      // force a tight requirement
        RouteSnapshot r = MakeRoute();
        CdiInput cdi;

        bool raised = false;
        for (int i = 0; i < 60; ++i) {
            AircraftState s = MakeState(0.05, 0.5, 90.0);   // ~3 nm off course
            LnavResult ln = g4.computeLnav(s, r, cdi, c4);
            raised = ln.rnpUnable;
        }
        CHECK(raised, "sustained ANP > RNP raises NAV UNABLE RNP");

        bool cleared = false;
        for (int i = 0; i < 260; ++i) {
            AircraftState s = MakeState(0.001, 0.5, 90.0);  // back on track
            LnavResult ln = g4.computeLnav(s, r, cdi, c4);
            cleared = !ln.rnpUnable;
        }
        CHECK(cleared, "ANP back inside 0.8*RNP clears the alert");
    }

    // --- RF (constant-radius-to-fix) arc tracking ---
    // Geometry from the real KSEA RNAV (RNP) Z RWY 16C approach: arc
    // HEGEM -> SEGAW, centre CFBRK, R = 3.150 NM, left turn, swept ~72 deg.
    auto MakeRfRoute = [](bool complexLeg) {
        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.wptCount = 4;
        r.legCount = 3;
        r.activeWpt = 2;
        r.activeLeg = 1;
        r.nextLeg = 2;

        r.wpts.resize(4);
        r.wpts[0].lat = 47.697239; r.wpts[0].lon = -122.483956; r.wpts[0].id = "FERIE";
        r.wpts[1].lat = 47.646133; r.wpts[1].lon = -122.459689; r.wpts[1].id = "HEGEM";
        r.wpts[2].lat = 47.609656; r.wpts[2].lon = -122.385864; r.wpts[2].id = "SEGAW";
        r.wpts[3].lat = 47.559656; r.wpts[3].lon = -122.385864; r.wpts[3].id = "NEXT";
        for (auto& w : r.wpts) w.posValid = true;

        r.legs.resize(3);
        r.legs[0] = RouteLeg{0, 0, 1, false};
        r.legs[2] = RouteLeg{0, 2, 3, false};

        RouteLeg& rf = r.legs[1];
        rf.type = 0;
        rf.firstWpt = 1;
        rf.lastWpt = 2;
        rf.complex = complexLeg;
        rf.rfArc = true;
        rf.rfRadiusNm = 3.150;
        rf.rfCenterLat = 47.662125;
        rf.rfCenterLon = -122.385728;
        rf.rfTurn = -1;                 // left
        rf.rfRadialStartDeg = 252.23;   // centre -> HEGEM
        rf.rfRadialEndDeg = 180.10;     // centre -> SEGAW
        rf.rfTotalSweptDeg = 72.13;
        rf.rfEntryWpt = 1;
        rf.rfEntryId = "HEGEM";
        rf.rfEntryLat = 47.646133;
        rf.rfEntryLon = -122.459689;
        rf.rfEntryValid = true;
        return r;
    };

    // On the circle at the entry fix the target is the inbound tangent
    // (252.23 - 90 = 162.23 true), matching the FERIE->HEGEM course of 162.
    {
        Guidance g;
        RouteSnapshot r = MakeRfRoute(true);
        CdiInput cdi;
        AircraftState s = MakeState(47.646133, -122.459689, 162.0);
        LnavResult ln = g.computeLnav(s, r, cdi, cfg);
        CHECK(ln.active && ln.source == "RF ARC", "RF arc branch active");
        // 1.2.96 tightens the RF radial look-ahead to 0.18 NM, so tiny
        // coordinate-rounding radial errors now add a few degrees of target
        // rotation at the entry (deliberately, for RNP-scale containment).
        CHECK_NEAR(ln.desiredCourseMagDeg, 162.23, 8.0,
                   "RF entry target stays near tangent with tight radial capture");
        CHECK(ln.turnProgress < 0.05, "RF progress ~0 at entry");
    }

    // Flying the arc in small steps: desired course sweeps monotonically to
    // the left and progress never runs backwards.
    {
        Guidance g;
        RouteSnapshot r = MakeRfRoute(true);
        CdiInput cdi;
        double prevCourse = 999.0;
        double prevProg = -1.0;
        bool monotonicCourse = true;
        bool monotonicProg = true;
        for (double radial = 250.0; radial >= 183.0; radial -= 2.0) {
            double lat = 0.0, lon = 0.0;
            destinationPoint(47.662125, -122.385728, radial, 3.15, lat, lon);
            AircraftState s = MakeState(lat, lon, radial - 90.0);
            LnavResult ln = g.computeLnav(s, r, cdi, cfg);
            if (!ln.active || ln.source != "RF ARC") monotonicCourse = false;
            if (prevCourse < 900.0) {
                if (normalize180(ln.desiredCourseMagDeg - prevCourse) > 1.0)
                    monotonicCourse = false;
                if (ln.turnProgress < prevProg - 1e-6) monotonicProg = false;
            }
            prevCourse = ln.desiredCourseMagDeg;
            prevProg = ln.turnProgress;
        }
        CHECK(monotonicCourse, "RF desired course sweeps monotonically left");
        CHECK(monotonicProg, "RF progress monotonic non-decreasing");
        CHECK(prevProg > 0.95, "RF progress reaches the roll-out window");
    }

    // Inside the roll-out lead (3 deg) the target freezes on the outbound
    // tangent: radialEnd 180.10 - 90 = 90.10 true.
    {
        Guidance g;
        RouteSnapshot r = MakeRfRoute(true);
        CdiInput cdi;
        double lat = 0.0, lon = 0.0;
        destinationPoint(47.662125, -122.385728, 181.5, 3.15, lat, lon);
        AircraftState s = MakeState(lat, lon, 95.0);
        LnavResult ln = g.computeLnav(s, r, cdi, cfg);
        CHECK_NEAR(ln.desiredCourseMagDeg, 90.10, 1.5,
                   "RF target frozen on the outbound course in the lead window");
        CHECK(ln.turnProgress >= 0.999, "RF progress complete while frozen");
    }

    // The tangent handed to the bank law must not move with the radial error.
    // Reading the rotated target as the arc direction made an aircraft inside
    // the circle look over-turned, and the arc bank was dropped for a whole
    // leg (live 12-04 17:0x: 26 frames at ff=0, a steady 0.3 NM offset).
    {
        Guidance g;
        RouteSnapshot r = MakeRfRoute(true);
        CdiInput cdi;
        double lat = 0.0, lon = 0.0;
        destinationPoint(47.662125, -122.385728, 216.0, 3.65, lat, lon);
        AircraftState s = MakeState(lat, lon, 126.0);
        LnavResult off = g.computeLnav(s, r, cdi, cfg);
        destinationPoint(47.662125, -122.385728, 216.0, 3.15, lat, lon);
        s = MakeState(lat, lon, 126.0);
        LnavResult on = g.computeLnav(s, r, cdi, cfg);
        CHECK(off.arcTangentValid && on.arcTangentValid,
              "RF publishes the arc tangent");
        CHECK_NEAR(off.arcTangentMagDeg, on.arcTangentMagDeg, 0.01,
                   "RF tangent is independent of the radial error");
        CHECK(std::abs(normalize180(off.desiredCourseMagDeg -
                                    off.arcTangentMagDeg)) > 20.0,
              "the target, not the tangent, carries the radial correction");
    }

    // The bank feed-forward is unloaded before the arc ends at the rate the
    // wings can follow.  Keeping full bank to the last degree rolled the
    // aircraft 18 deg past the outbound course (live 12-04 17:0x, +27 deg of
    // bank at the exit of a 130 deg arc, then a 0.5 -> 0.78 NM offset on the
    // reverse arc that followed).
    {
        Guidance g;
        RouteSnapshot r = MakeRfRoute(true);
        CdiInput cdi;
        double lat = 0.0, lon = 0.0;
        destinationPoint(47.662125, -122.385728, 200.0, 3.15, lat, lon);
        AircraftState s = MakeState(lat, lon, 110.0);
        s.gsKts = 180.0;
        LnavResult mid = g.computeLnav(s, r, cdi, cfg);
        destinationPoint(47.662125, -122.385728, 182.0, 3.15, lat, lon);
        s = MakeState(lat, lon, 92.0);
        s.gsKts = 180.0;
        LnavResult end = g.computeLnav(s, r, cdi, cfg);
        CHECK(mid.turnBankValid && end.turnBankValid, "RF reports the arc bank");
        CHECK(std::abs(mid.turnBankDeg) > 6.0, "mid-arc holds the arc bank");
        CHECK(std::abs(end.turnBankDeg) < 0.5 * std::abs(mid.turnBankDeg),
              "the last degrees unload the bank for the roll-out");
    }

    // Off-circle correction: outside the circle the target rotates inward
    // from the tangent; inside it rotates outward.  xtk reports the radial
    // error in the route convention (positive = right of the path).
    {
        Guidance g;
        RouteSnapshot r = MakeRfRoute(true);
        CdiInput cdi;
        double lat = 0.0, lon = 0.0;
        destinationPoint(47.662125, -122.385728, 216.0, 3.65, lat, lon);
        AircraftState s = MakeState(lat, lon, 126.0);
        LnavResult ln = g.computeLnav(s, r, cdi, cfg);
        CHECK(ln.desiredCourseMagDeg > 95.0 && ln.desiredCourseMagDeg < 105.0,
              "RF outside the circle steers inward of the tangent (126 deg)");
        CHECK(ln.xtkNm > 0.4, "RF outside the circle is right of path on a left arc");
        // The arc's own geometry must reach the bank law, otherwise the radial
        // term of the arc controller sees a perfect 0.00 NM and the wings stay
        // on the nominal-radius bank no matter how far off the circle the
        // aircraft is (live 12-03 22:0x: 0.9 NM outside, `rerr=+0.00`).
        CHECK_NEAR(ln.turnRadialErrNm, 0.50, 0.02,
                   "RF reports the radial error to the bank law");
        CHECK_NEAR(ln.turnArcTotalDeg, 72.13, 0.5, "RF reports the total sweep");
        CHECK(ln.turnArcDeg > 0.0 && ln.turnArcDeg < ln.turnArcTotalDeg,
              "RF reports the swept angle");
        CHECK(ArcRadialBankCorrectionDeg(ln.turnRadialErrNm, 0.0,
                                         ln.turnBankDeg, 4.0, 6.0, 4.0) < -1.0,
              "RF outside the circle steepens the bank into the turn");
        // The shipped 8/8/6 is deliberately stronger than the 4/6/4 of 1.2.65:
        // 0.5 NM must buy ~4 deg of bank, not 2 (live 12-04 06:3x took 30 s).
        CHECK(ArcRadialBankCorrectionDeg(0.5, 0.0, 7.2, 8.0, 8.0, 6.0) > 3.5,
              "shipped arc gain gives 4 deg for a 0.5 NM error");

        destinationPoint(47.662125, -122.385728, 216.0, 2.65, lat, lon);
        s = MakeState(lat, lon, 126.0);
        ln = g.computeLnav(s, r, cdi, cfg);
        CHECK(ln.desiredCourseMagDeg > 148.0 && ln.desiredCourseMagDeg < 157.0,
              "RF inside the circle steers outward of the tangent");
        CHECK(ln.xtkNm < -0.4, "RF inside the circle is left of path on a left arc");
        CHECK_NEAR(ln.turnRadialErrNm, -0.50, 0.02,
                   "RF reports an inside error with the opposite sign");
        CHECK(ArcRadialBankCorrectionDeg(ln.turnRadialErrNm, 0.0,
                                         ln.turnBankDeg, 4.0, 6.0, 4.0) > 1.0,
              "RF inside the circle shallows the bank");
    }

    // lnav_rf_enabled=0 restores the old behaviour: the complex leg passes
    // through to the FF757 untouched.
    {
        Guidance g;
        Config c = cfg;
        c.lnavRfEnabled = false;
        RouteSnapshot r = MakeRfRoute(true);
        CdiInput cdi;
        AircraftState s = MakeState(47.646133, -122.459689, 162.0);
        LnavResult ln = g.computeLnav(s, r, cdi, c);
        CHECK(!ln.active, "RF disabled: complex leg passes through");
    }

    // A CDU-synthesised route has straight legs only; an annotated RF leg
    // (complex=false) must still be tracked as an arc.
    {
        Guidance g;
        RouteSnapshot r = MakeRfRoute(false);
        CdiInput cdi;
        AircraftState s = MakeState(47.646133, -122.459689, 162.0);
        LnavResult ln = g.computeLnav(s, r, cdi, cfg);
        CHECK(ln.active && ln.source == "RF ARC",
              "RF annotation on a straight CDU leg still tracks the arc");
    }

    // RF capture gate: the leg becomes active many miles before the arc entry.
    // The FF757 cannot fly RF legs, so the plugin must fly the inbound course
    // to the entry fix itself (lead-in) instead of handing the leg back.
    {
        Guidance g;
        RouteSnapshot r = MakeRfRoute(true);
        CdiInput cdi;
        // 8 NM before HEGEM along the inbound course (162.23 true).
        double lat = 0.0, lon = 0.0;
        destinationPoint(r.wpts[1].lat, r.wpts[1].lon,
                         normalize360(162.23 + 180.0), 8.0, lat, lon);
        AircraftState s = MakeState(lat, lon, 162.0);
        LnavResult ln = g.computeLnav(s, r, cdi, cfg);
        CHECK(ln.active, "RF lead-in is flown by the plugin, not handed back");
        CHECK(ln.note.find("RF arc lead-in") != std::string::npos,
              "note reports the RF lead-in");
        CHECK_NEAR(ln.desiredCourseMagDeg, 162.2, 2.5,
                   "lead-in follows the inbound course to the entry fix");
        CHECK(std::abs(ln.distanceNm - 8.0) < 1.0,
              "lead-in distance counts to the arc entry fix");
    }

    // The FF757's own route is unreliable on RNP segments, so the arc must not
    // be gated by the FMS course: purely geometric capture.
    {
        Guidance g;
        RouteSnapshot r = MakeRfRoute(true);
        CdiInput cdi;
        cdi.valid = true;
        cdi.courseMagDeg = normalize360(162.23 - 60.0);   // FMS disagrees by 60 deg
        cdi.distanceNm = 3.15;
        cdi.xtkNm = 0.0;
        AircraftState s = MakeState(47.646133, -122.459689, 162.0);
        LnavResult ln = g.computeLnav(s, r, cdi, cfg);
        CHECK(ln.active && ln.source == "RF ARC",
              "RF arc ignores the FMS course and captures from geometry alone");
        CHECK(ln.note.find("(course from FMS)") == std::string::npos,
              "RF tracking does not claim an FMS course anchor");
    }

    // On the circle at the entry the arc still captures (regression guard).
    {
        Guidance g;
        RouteSnapshot r = MakeRfRoute(true);
        CdiInput cdi;
        cdi.valid = true;
        cdi.courseMagDeg = 162.23;
        cdi.distanceNm = 3.15;
        cdi.xtkNm = 0.0;
        AircraftState s = MakeState(47.646133, -122.459689, 162.0);
        LnavResult ln = g.computeLnav(s, r, cdi, cfg);
        CHECK(ln.active && ln.source == "RF ARC",
              "RF arc captures on the circle at the entry with an agreeing FMS course");
    }

    // CDU cache style route: the snapshot starts at the active waypoint, so an
    // RF leg can be active with its entry fix absent.  Guidance must still fly
    // the lead-in and capture the arc, using the entry coordinates from CIFP.
    {
        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.wptCount = 2;
        r.legCount = 1;
        r.activeWpt = 0;                 // LS-type cache: starts at the exit
        r.activeLeg = 0;
        r.nextLeg = -1;
        r.wpts.resize(2);
        r.wpts[0].lat = 47.609656; r.wpts[0].lon = -122.385864; r.wpts[0].id = "SEGAW";
        r.wpts[1].lat = 47.559656; r.wpts[1].lon = -122.385864; r.wpts[1].id = "NEXT";
        r.wpts[0].posValid = true; r.wpts[1].posValid = true;

        RouteLeg leg;
        leg.type = 0;
        leg.firstWpt = 0;
        leg.lastWpt = 0;
        leg.complex = true;
        leg.rfArc = true;
        leg.rfRadiusNm = 3.150;
        leg.rfCenterLat = 47.662125;
        leg.rfCenterLon = -122.385728;
        leg.rfTurn = -1;
        leg.rfRadialStartDeg = 252.23;
        leg.rfRadialEndDeg = 180.10;
        leg.rfTotalSweptDeg = 72.13;
        leg.rfEntryWpt = -1;             // entry fix not in the snapshot
        leg.rfEntryId = "HEGEM";
        leg.rfEntryLat = 47.646133;
        leg.rfEntryLon = -122.459689;
        leg.rfEntryValid = true;
        r.legs.push_back(leg);

        Guidance gLead;
        CdiInput cdi;
        double lat = 0.0, lon = 0.0;
        destinationPoint(leg.rfEntryLat, leg.rfEntryLon,
                         normalize360(162.23 + 180.0), 8.0, lat, lon);
        AircraftState s = MakeState(lat, lon, 162.0);
        LnavResult ln = gLead.computeLnav(s, r, cdi, cfg);
        CHECK(ln.active, "RF lead-in works without the entry fix in the route");
        CHECK(ln.note.find("RF arc lead-in to HEGEM") != std::string::npos,
              "lead-in note names the CIFP entry fix");
        CHECK_NEAR(ln.desiredCourseMagDeg, 162.2, 2.5,
                   "lead-in course comes from the arc entry tangent");
        CHECK(std::abs(ln.distanceNm - 8.0) < 1.0,
              "lead-in distance counts to the CIFP entry point");

        Guidance gArc;
        AircraftState onCircle = MakeState(leg.rfEntryLat, leg.rfEntryLon, 162.0);
        LnavResult ln2 = gArc.computeLnav(onCircle, r, cdi, cfg);
        CHECK(ln2.active && ln2.source == "RF ARC",
              "arc captures at the entry even without the entry waypoint");

        // Exit-only CIFP match borrowed from another airport: the arc tangent
        // disagrees with the FMS course, so it must not take over.  Live 1.2.23
        // case: LS987 tangent 145.7 vs FMS 091.9 produced a 12.8 NM phantom xtk.
        Guidance gReject;
        CdiInput fms;
        fms.valid = true;
        fms.courseMagDeg = 108.2;   // 54 deg off the 162.2 entry tangent
        fms.distanceNm = 8.0;
        fms.xtkNm = 0.0;
        LnavResult ln3 = gReject.computeLnav(s, r, fms, cfg);
        CHECK(!ln3.active, "disagreeing FMS course rejects the borrowed RF arc");
        CHECK(ln3.note.find("RF arc lead-in") == std::string::npos,
              "rejected RF arc is not flown as a lead-in");
    }

    // --- VNAV: speed-limit (DECEL) handling ---
    // A descent profile that also hits a DECEL point at the same altitude
    // should soften the fpm requirement by the deceleration lead (1 NM / 10 KT).
    {
        Guidance g;
        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;   // CDU-declared route (speed constraints only come from CDU)
        r.wptCount = 2;
        r.legCount = 1;
        r.activeWpt = 1;
        r.activeLeg = 0;
        r.nextLeg = -1;
        // DECEL at lat=0, AAA behind at lat=-1 (60 NM) - irrelevant for distance calc
        r.wpts.resize(2);
        r.wpts[0].lat = -1.0; r.wpts[0].lon = 0.0; r.wpts[0].id = "AAA"; r.wpts[0].posValid = true;
        r.wpts[1].lat = 0.0;   r.wpts[1].lon = 0.0;
        r.wpts[1].id = "DECEL"; r.wpts[1].posValid = true;
        r.wpts[1].altFt = 8000; r.wpts[1].altValid = true;
        r.wpts[1].constraintSpeedKt = 250;
        r.legs.resize(1);
        r.legs[0] = RouteLeg{0, 0, 1, false};

        AircraftState s;
        s.valid = true; s.onGround = false; s.apEngaged = true; s.vnavMode = true;
        // 4 NM from DECEL (4 minutes of lat = 4 * 1 NM), above minDistance=3 NM
        s.lat = 0.066667; s.lon = 0.0;
        s.altFt = 10000.0; s.vsFpm = -500.0; s.vsAccelFpmPerSec = 0.0;
        s.gsKts = 250.0; s.iasKts = 350.0;  // 100 KT slowdown needed
        s.selectedAltFt = 0.0;
        Config c;
        c.vnavRespectSelectedAlt = true;

        VnavResult vn = g.computeVnav(s, r, c);
        CHECK(vn.active && vn.pathBased, "DECEL leg path-based VNAV active");
        CHECK(vn.targetSpdKt > 0.5 && vn.targetSpdKt < 251.0,
              "DECEL point found: speed limit 250 kt");
        CHECK(vn.targetSpdLeadNm > 9.5 && vn.targetSpdLeadNm < 10.5,
              "decel lead = 10 NM for 100 KT slowdown (1 NM / 10 KT)");
        // Nominal descent from 10000 to 8000 at 4 NM → rawRequired = -2082 fpm.
        // DECEL lead = 10 NM → softened = -2082 * (4 / (4+10)) ≈ -595 fpm.
        CHECK(vn.requiredVsFpm < -200.0 && vn.requiredVsFpm > -800.0,
              "DECEL lead softens the required descent fpm well below the nominal");
    }

    // Hard 250 KT / 10000 ft auto-enforcement: waypoint below 10000 ft with
    // speed above 270 KT triggers the FAR limit even with no CDU constraint.
    {
        Guidance g;
        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.wptCount = 2;
        r.legCount = 1;
        r.activeWpt = 1;
        r.activeLeg = 0;
        r.nextLeg = -1;
        r.wpts.resize(2);
        r.wpts[0].lat = -1.0; r.wpts[0].lon = 0.0; r.wpts[0].id = "AAA"; r.wpts[0].posValid = true;
        r.wpts[1].lat = 0.0;   r.wpts[1].lon = 0.0;
        r.wpts[1].id = "APPR1"; r.wpts[1].posValid = true;
        r.wpts[1].altFt = 8000; r.wpts[1].altValid = true;   // below 10000 ft
        // no constraintSpeedKt set - FAR 250/10000 must kick in automatically
        r.legs.resize(1);
        r.legs[0] = RouteLeg{0, 0, 1, false};

        AircraftState s;
        s.valid = true; s.onGround = false; s.apEngaged = true; s.vnavMode = true;
        s.lat = 0.05; s.lon = 0.0;         // 3 NM from APPR1
        s.altFt = 11000.0; s.vsFpm = -800.0; s.vsAccelFpmPerSec = 0.0;
        s.gsKts = 300.0; s.iasKts = 310.0;
        Config c;

        VnavResult vn = g.computeVnav(s, r, c);
        CHECK(vn.targetSpdKt > 0.5 && vn.targetSpdKt < 251.0,
              "auto FAR 250/10000 detected on a low-altitude waypoint");
        CHECK(vn.targetSpdLeadNm > 5.5 && vn.targetSpdLeadNm < 6.5,
              "decel lead = 6 NM for 60 KT slowdown");
    }

    // Route WITHOUT speed constraint (cruise waypoint) must NOT invent a limit.
    {
        Guidance g;
        RouteSnapshot r = MakeRoute();
        CdiInput cdi;
        AircraftState s = MakeState(0.0, 0.5, 90.0);
        s.altFt = 35000.0; s.iasKts = 320.0; s.gsKts = 490.0; s.vsFpm = 0.0;
        Config c;
        VnavResult vn = g.computeVnav(s, r, c);
        CHECK(vn.targetSpdKt < 0.5, "no speed limit invented for cruise");
    }

    // --- Long leg, small offset, high speed: no phantom intercept ---
    // Reproduces the reported swing: UU402 -> BOKIR (60 NM), aircraft 11 NM
    // along and ~1 NM right of the leg, 305 KT IAS / 400 KT GS.  Our computed
    // course differs from the FMS leg course by 1.2 deg, which over 49 NM is
    // a ~1 NM phantom cross-track.  Old logic turned that into a 21 deg left
    // intercept; the aircraft must now stay within a few degrees.
    {
        Guidance g;
        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.wptCount = 2;
        r.legCount = 1;
        r.activeWpt = 1;
        r.activeLeg = 0;
        r.nextLeg = -1;
        r.wpts.resize(2);
        r.wpts[0].lat = 30.753416; r.wpts[0].lon = 104.135750; r.wpts[0].id = "UU402";
        r.wpts[1].lat = 31.767778; r.wpts[1].lon = 104.349724; r.wpts[1].id = "BOKIR";
        r.wpts[0].posValid = true; r.wpts[1].posValid = true;
        r.legs.resize(1);
        r.legs[0] = RouteLeg{0, 0, 1, false};

        // 11 NM along the leg, 1 NM right of it.
        const double legCrs = bearingTrue(r.wpts[0].lat, r.wpts[0].lon,
                                          r.wpts[1].lat, r.wpts[1].lon);
        double lat = 0.0, lon = 0.0;
        destinationPoint(r.wpts[0].lat, r.wpts[0].lon, legCrs, 11.0, lat, lon);
        double offLat = 0.0, offLon = 0.0;
        destinationPoint(lat, lon, normalize360(legCrs + 90.0), 1.0, offLat, offLon);

        AircraftState s = MakeState(offLat, offLon, legCrs);
        s.magVarDeg = 0.0;
        s.gsKts = 400.0;
        s.iasKts = 305.0;

        // FMS reports the same leg 1.2 deg off our computed course.
        CdiInput cdi;
        cdi.valid = true;
        cdi.courseMagDeg = normalize360(legCrs - 1.2);
        cdi.distanceNm = 60.3;
        cdi.xtkNm = 0.03;
        cdi.xtkValid = true;

        LnavResult ln = g.computeLnav(s, r, cdi, cfg);
        CHECK(ln.active && ln.source == "ROUTE", "long leg route LNAV active");
        CHECK(std::abs(ln.xtkNm) < 0.3,
              "long leg uses the FMS cross-track directly");
        CHECK(std::abs(ln.correctionDeg) < 5.0,
              "no phantom intercept: correction stays under 5 deg");
        CHECK(ln.note.find("course from FMS") != std::string::npos,
              "note reports the FMS course source");
    }

    // 130 NM leg: the FMS CDI course is the local great-circle track at the
    // aircraft while the route course is the leg's initial bearing.  Rebuilding
    // the line from the local course rotated the leg by its convergence and
    // produced a persistent -1.36 NM offset in ROUTE mode while the CDI stayed
    // at ~0.05 NM (live LH -> GYA).  The FMS cross-track must be used directly.
    {
        Guidance g;
        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.wptCount = 2;
        r.legCount = 1;
        r.activeWpt = 1;
        r.activeLeg = 0;
        r.nextLeg = -1;
        r.wpts.resize(2);
        r.wpts[0].lat = 21.135000; r.wpts[0].lon = 110.333333; r.wpts[0].id = "LH";
        r.wpts[1].lat = 23.070000; r.wpts[1].lon = 112.486667; r.wpts[1].id = "GYA";
        r.wpts[0].posValid = true; r.wpts[1].posValid = true;
        r.legs.resize(1);
        r.legs[0] = RouteLeg{0, 0, 1, false};

        const double legCrs = bearingTrue(r.wpts[0].lat, r.wpts[0].lon,
                                          r.wpts[1].lat, r.wpts[1].lon);
        double lat = 0.0, lon = 0.0;
        destinationPoint(r.wpts[0].lat, r.wpts[0].lon, legCrs, 0.5, lat, lon);
        AircraftState s = MakeState(lat, lon, legCrs);
        s.magVarDeg = 0.0;

        CdiInput cdi;
        cdi.valid = true;
        cdi.courseMagDeg = normalize360(legCrs - 0.5);   // local vs initial
        cdi.distanceNm = 128.9;
        cdi.xtkNm = 0.05;
        cdi.xtkValid = true;

        LnavResult ln = g.computeLnav(s, r, cdi, cfg);
        CHECK(ln.active && ln.source == "ROUTE", "130 NM leg route active");
        CHECK(std::abs(ln.xtkNm) < 0.1,
              "130 NM leg uses the FMS cross-track, not a rebuilt line");
        CHECK(std::abs(ln.correctionDeg) < 1.0,
              "130 NM leg phantom offset does not command a turn");
        CHECK(ln.note.find("course from FMS") != std::string::npos,
              "130 NM leg reports the FMS course source");
    }

    // Without a CDI course the geometry still must not swing: a 1.26 NM
    // offset 49 NM from the fix is a ~1.5 deg correction, not 21 deg.
    {
        Guidance g;
        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.wptCount = 2;
        r.legCount = 1;
        r.activeWpt = 1;
        r.activeLeg = 0;
        r.nextLeg = -1;
        r.wpts.resize(2);
        r.wpts[0].lat = 30.753416; r.wpts[0].lon = 104.135750; r.wpts[0].id = "UU402";
        r.wpts[1].lat = 31.767778; r.wpts[1].lon = 104.349724; r.wpts[1].id = "BOKIR";
        r.wpts[0].posValid = true; r.wpts[1].posValid = true;
        r.legs.resize(1);
        r.legs[0] = RouteLeg{0, 0, 1, false};

        const double legCrs = bearingTrue(r.wpts[0].lat, r.wpts[0].lon,
                                          r.wpts[1].lat, r.wpts[1].lon);
        double lat = 0.0, lon = 0.0;
        destinationPoint(r.wpts[0].lat, r.wpts[0].lon, legCrs, 11.0, lat, lon);
        double offLat = 0.0, offLon = 0.0;
        destinationPoint(lat, lon, normalize360(legCrs + 90.0), 1.26, offLat, offLon);

        AircraftState s = MakeState(offLat, offLon, legCrs);
        s.gsKts = 400.0;
        s.iasKts = 305.0;

        LnavResult ln = g.computeLnav(s, r, CdiInput{}, cfg);
        CHECK(std::abs(ln.correctionDeg) < 5.0,
              "geometry-only homing: 1.26 NM offset at 49 NM commands < 5 deg");
        CHECK(std::abs(ln.xtkNm - 1.26) < 0.15,
              "cross-track still reports the true 1.26 NM offset");
    }

    // A genuine large offset still gets the Boeing capture: 4 NM off with
    // 10 NM to run must command close to the 30 deg limit.
    {
        Guidance g;
        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.wptCount = 2;
        r.legCount = 1;
        r.activeWpt = 1;
        r.activeLeg = 0;
        r.nextLeg = -1;
        r.wpts.resize(2);
        r.wpts[0].lat = 0.0; r.wpts[0].lon = 0.0; r.wpts[0].id = "AAA";
        r.wpts[1].lat = 0.166667; r.wpts[1].lon = 0.0; r.wpts[1].id = "BBB";
        r.wpts[0].posValid = true; r.wpts[1].posValid = true;
        r.legs.resize(1);
        r.legs[0] = RouteLeg{0, 0, 1, false};

        // Place the aircraft 10 NM from the fix, 4 NM right of the line.
        double lat = 0.0, lon = 0.0;
        destinationPoint(r.wpts[1].lat, r.wpts[1].lon, 180.0, 10.0, lat, lon);
        double oLat = 0.0, oLon = 0.0;
        destinationPoint(lat, lon, 90.0, 4.0, oLat, oLon);
        AircraftState s = MakeState(oLat, oLon, 0.0);
        s.gsKts = 250.0;

        LnavResult ln = g.computeLnav(s, r, CdiInput{}, cfg);
        CHECK(ln.xtkNm > 3.8 && ln.xtkNm < 4.2, "4 NM offset measured");
        CHECK(std::abs(ln.correctionDeg) > 20.0,
              "large offset still commands the Boeing capture angle");
    }

    // Arc radial bank feedback: bounded, rate-damped, and never able to
    // reverse the planned turn.  1.2.49's gain-8/cap-8 undamped version drove
    // the command to the bank limit and pushed the aircraft through the arc.
    {
        CHECK_NEAR(ArcRadialBankCorrectionDeg(0.5, 0.0, 14.6, 3.0, 6.0, 3.0),
                   1.5, 1e-9, "outside a right turn adds right bank");
        CHECK_NEAR(ArcRadialBankCorrectionDeg(0.5, 0.0, -14.6, 3.0, 6.0, 3.0),
                   -1.5, 1e-9, "outside a left turn adds left bank");
        CHECK_NEAR(ArcRadialBankCorrectionDeg(-0.3, 0.0, 14.6, 3.0, 6.0, 3.0),
                   -0.9, 1e-9, "inside the circle loosens the turn");
        CHECK_NEAR(ArcRadialBankCorrectionDeg(0.05, 0.0, 14.6, 3.0, 6.0, 3.0),
                   0.0, 1e-9, "deadband ignores noise");
        CHECK_NEAR(ArcRadialBankCorrectionDeg(5.0, 0.0, 14.6, 3.0, 6.0, 3.0),
                   3.0, 1e-9, "feedback is capped at maxDeg");
        CHECK_NEAR(ArcRadialBankCorrectionDeg(0.5, 0.0, 14.6, 0.0, 6.0, 3.0),
                   0.0, 1e-9, "gain 0 disables the term");
        CHECK_NEAR(ArcRadialBankCorrectionDeg(0.5, -0.2, 14.6, 3.0, 6.0, 3.0),
                   0.3, 1e-9, "closing error damps the correction");
        CHECK_NEAR(ArcRadialBankCorrectionDeg(5.0, 0.0, 2.0, 3.0, 6.0, 3.0),
                   1.5, 1e-9, "correction cannot reverse a shallow turn");
    }

    // Bank target hold across a guidance-leg change: no one-frame roll in the
    // wrong direction when xtk is re-measured against the new leg.
    {
        BankLegHold h;
        CHECK_NEAR(h.apply(-17.0, 0.1, 1, 234.0, 1.0), -17.0, 1e-9,
                   "first sample passes through");
        CHECK_NEAR(h.apply(+15.6, 0.1, 2, 159.0, 1.0), -17.0, 1e-9,
                   "leg change holds the previous bank");
        CHECK_NEAR(h.apply(+15.6, 0.1, 2, 159.0, 1.0), -17.0, 1e-9,
                   "still held inside the window");
        double released = 0.0;
        for (int i = 0; i < 10; ++i)
            released = h.apply(+15.6, 0.15, 2, 159.0, 1.0);
        CHECK_NEAR(released, +15.6, 1e-9, "releases after the hold expires");
        BankLegHold h2;
        h2.apply(-20.0, 0.1, 1, 100.0, 1.0);
        CHECK_NEAR(h2.apply(-21.0, 0.1, 1, 100.5, 1.0), -21.0, 1e-9,
                   "small base drift does not trigger a hold");
        BankLegHold h3;
        h3.apply(-20.0, 0.1, 1, 100.0, 0.0);
        CHECK_NEAR(h3.apply(+15.0, 0.1, 2, 159.0, 0.0), +15.0, 1e-9,
                   "holdSeconds 0 disables the hold");
        BankLegHold h4;
        h4.apply(-15.4, 0.1, 1, 118.3, 0.5, true);
        CHECK_NEAR(h4.apply(+25.0, 0.1, 1, 118.3, 0.5, false), -15.4, 1e-9,
                   "dropping feed-forward holds the previous bank target");
        CHECK_NEAR(h4.apply(+25.0, 0.1, 1, 118.3, 0.5, false), -15.4, 1e-9,
                   "still held after ff stays off");
        double ffReleased = 0.0;
        for (int i = 0; i < 6; ++i)
            ffReleased = h4.apply(+25.0, 0.15, 1, 118.3, 0.5, false);
        CHECK_NEAR(ffReleased, +25.0, 1e-9, "ff hold releases after the window");
        BankLegHold h5;
        h5.apply(-20.0, 0.1, 1, 100.0, 0.5, true);
        CHECK_NEAR(h5.apply(-21.0, 0.1, 1, 100.0, 0.5, true), -21.0, 1e-9,
                   "steady feed-forward does not trigger a hold");
    }

    // EXPERIMENTAL RF-style fly-by tangent law.
    {
        CHECK_NEAR(FlybyArcDesiredTrueDeg(180.0, 0.0, +1.0, 1.0), 270.0, 1e-9,
                   "on the circle, right turn steers the tangent");
        CHECK_NEAR(FlybyArcDesiredTrueDeg(180.0, 0.0, -1.0, 1.0), 90.0, 1e-9,
                   "on the circle, left turn steers the tangent");
        CHECK_NEAR(FlybyArcDesiredTrueDeg(180.0, 1.0, +1.0, 1.0), 300.0, 1e-9,
                   "outside a right turn adds a capped correction towards the circle");
        CHECK_NEAR(FlybyArcDesiredTrueDeg(180.0, 1.0, -1.0, 1.0), 60.0, 1e-9,
                   "outside a left turn corrects the other way");
        CHECK_NEAR(FlybyArcDesiredTrueDeg(180.0, 100.0, +1.0, 1.0), 300.0, 1e-9,
                   "correction is capped at RF's 30 deg");
        CHECK_NEAR(FlybyArcDesiredTrueDeg(350.0, 0.0, +1.0, 1.0), 80.0, 1e-9,
                   "result is normalised to 0..360");
    }

    // Dropping the arc feed-forward must never flip the turn direction.
    {
        CHECK_NEAR(ArcFeedForwardFallbackDeg(-14.6, -10.0, 2.0, 25.0),
                   -18.6, 1e-9, "left arc keeps left bank with track trim");
        CHECK_NEAR(ArcFeedForwardFallbackDeg(+14.6, +10.0, 2.0, 25.0),
                   +18.6, 1e-9, "right arc keeps right bank with track trim");
        CHECK_NEAR(ArcFeedForwardFallbackDeg(-2.0, +100.0, 2.0, 25.0),
                   -2.0, 1e-9, "track trim cannot reverse a shallow turn");
        CHECK_NEAR(ArcFeedForwardFallbackDeg(24.0, +100.0, 2.0, 25.0),
                   25.0, 1e-9, "fallback respects the bank limit");
        // An RF leg passes a wider trim: the +/-4 deg clamp that is right for
        // a fly-by corner left a 0.3 NM arc offset permanently uncorrected
        // (live 12-04 17:0x, ff=0 across a whole leg).
        CHECK_NEAR(ArcFeedForwardFallbackDeg(-10.0, +30.0, 1.4, 25.0, 10.0),
                   0.0, 1e-9, "RF fallback can trim 10 deg off the arc bank");
        CHECK_NEAR(ArcFeedForwardFallbackDeg(-10.0, +30.0, 1.4, 25.0),
                   -6.0, 1e-9, "fly-by fallback keeps the 4 deg trim");
        // The reported RF-arc stall (12-03 21:4x, LS608->LS610): 3 deg ahead of
        // the tangent on a right arc must still hold a right bank.  The
        // straight-leg cross-track law commanded -4 here, 26 deg away, and the
        // rate-limited bar took ten seconds to come back.
        CHECK_NEAR(ArcFeedForwardFallbackDeg(+21.8, -3.0, 2.5, 25.0),
                   19.55, 0.1, "a 3 deg lead keeps the arc bank");
    }

    // Post-arc cross-track gate: no opposite-bank command on leg change.
    {
        PostArcXtkSuppress g;
        g.update(true, 0.1, 1.5);
        CHECK_NEAR(g.xtk(-0.53, true), -0.53, 1e-9,
                   "xtk is left alone while on the arc");
        g.update(false, 0.1, 1.5);
        CHECK_NEAR(g.xtk(-0.53, false), 0.0, 1e-9,
                   "xtk suppressed right after leaving the arc");
        CHECK_NEAR(g.xtk(-0.41, false), 0.0, 1e-9,
                   "still suppressed during roll-out");
        for (int i = 0; i < 20; ++i) g.update(false, 0.1, 1.5);
        CHECK_NEAR(g.xtk(-0.20, false), -0.20, 1e-9,
                   "xtk returns after the window expires");
        PostArcXtkSuppress off;
        off.update(true, 0.1, 0.0);
        off.update(false, 0.1, 0.0);
        CHECK_NEAR(off.xtk(-0.53, false), -0.53, 1e-9,
                   "window 0 disables the gate");
    }

    // Roll-out clamp: the RF tangent law must not sail past the outbound
    // course (live 2026-11-29: 90 deg left turn 159 -> 68.8 commanded 50.9).
    {
        // sign -1 = left turn; wanted would be 50.9, outbound 68.8.
        const double d = FlybyArcDesiredTrueDeg(140.9, 0.0, -1.0, 1.0, 68.8);
        CHECK_NEAR(d, 68.8, 1e-9,
                   "left turn target is clamped at the outbound course");
        CHECK_NEAR(FlybyArcDesiredTrueDeg(190.0, 0.0, -1.0, 1.0, 68.8),
                   100.0, 1e-9, "before roll-out the tangent is unchanged");
        CHECK_NEAR(FlybyArcDesiredTrueDeg(350.0, 0.0, +1.0, 1.0, 80.0),
                   80.0, 1e-9,
                   "right turn wraps correctly and clamps at outbound");
        CHECK_NEAR(FlybyArcDesiredTrueDeg(300.0, 0.0, +1.0, 1.0, 80.0),
                   30.0, 1e-9, "right turn before roll-out is unchanged");
    }

    // xtk master gate: disabled removes cross-track from the control chain
    // unless the straight-leg safety net is holding.
    {
        CHECK_NEAR(ControlXtkNm(-0.53, true, false), -0.53, 1e-9,
                   "enabled passes xtk through");
        CHECK_NEAR(ControlXtkNm(+2.40, true, false), +2.40, 1e-9,
                   "enabled keeps the sign");
        CHECK_NEAR(ControlXtkNm(-0.53, false, false), 0.0, 1e-9,
                   "disabled removes xtk from control");
        CHECK_NEAR(ControlXtkNm(+2.40, false, true), +2.40, 1e-9,
                   "the held net keeps a gross offset in the chain");
    }

    // Safety-net latch: engage at 1 NM, release only back on the leg.  A bare
    // threshold release made the desired course step at |xtk| = 1.0 NM, which
    // the wings answered with a full bank reversal every ~35 s (closed-loop run
    // in tools/xtk_net_sim.cpp).
    {
        CHECK(!UpdateXtkNet(false, 0.90), "0.9 NM stays out of the chain");
        CHECK(UpdateXtkNet(false, 1.05), "past 1 NM the net engages");
        CHECK(UpdateXtkNet(true, 0.55), "a held net stays in at 0.55 NM");
        CHECK(UpdateXtkNet(true, 0.12), "a held net stays in at 0.12 NM");
        CHECK(!UpdateXtkNet(true, 0.05), "the net releases back on the leg");
        CHECK(!UpdateXtkNet(false, NAN), "a non-finite offset releases the net");
    }

    // Default (xtk control disabled): a normal offset leaves the desired course
    // at the leg course, but xtk is still measured for logs / RNP monitoring.
    // Past the 1 NM safety net the plugin's own geometry intercepts, because a
    // dead or mis-tuned CDI must not leave the aircraft paralleling the leg.
    {
        Config off;                       // lnavXtkControlEnable defaults to 0
        off.lnavMaxCourseErrorDeg = 90.0;
        Guidance gx;
        RouteSnapshot r = MakeRoute();
        AircraftState s = MakeState(0.1, 0.5, 90.0);   // ~6 NM left of course
        LnavResult ln = gx.computeLnav(s, r, CdiInput{}, off);
        CHECK(ln.active, "xtk-disabled route LNAV is active");
        CHECK(std::abs(normalize180(ln.desiredCourseMagDeg - 90.0)) > 5.0,
              "xtk-disabled target intercepts a gross 6 NM offset");
        CHECK(ln.xtkNm < -3.0, "xtk is still reported for monitoring");
    }

    // A leg whose two fixes are the same point (a SID usually has the first fix
    // at the runway end) must not define a course line.  Its bearing is noise:
    // live 12-04 18:0x, DER24 -> HC601 read 0.03 NM / 173.6 deg while the
    // aircraft was 13 NM out on the FMS course 249, so the plugin reported
    // 12.4 NM of cross-track, NAV UNABLE RNP 14.6/2.0 and - once the safety net
    // was in - rolled a 25 deg intercept away from the departure.
    {
        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.wptCount = 3;
        r.legCount = 3;
        r.activeWpt = 1;
        r.activeLeg = 1;
        r.nextLeg = 2;
        r.wpts.resize(3);
        r.wpts[0].lat = 30.141947;  r.wpts[0].lon = 120.190691;  r.wpts[0].id = "DER24";
        r.wpts[1].lat = 30.141390;  r.wpts[1].lon = 120.190834;  r.wpts[1].id = "HC601";
        r.wpts[2].lat = 29.996111;  r.wpts[2].lon = 120.275002;  r.wpts[2].id = "HC307";
        for (auto& w : r.wpts) w.posValid = true;
        r.legs.resize(3);
        r.legs[0] = RouteLeg{0, 0, 0, false};
        r.legs[1] = RouteLeg{0, 0, 1, false};
        r.legs[2] = RouteLeg{0, 1, 2, false};

        // 13 NM before HC601 on the CDI course, 3 deg right of it.
        double lat = 0.0, lon = 0.0;
        destinationPoint(r.wpts[1].lat, r.wpts[1].lon, 62.7, 13.03, lat, lon);

        AircraftState s = MakeState(lat, lon, 247.8);
        s.gsKts = 171.0;
        s.altFt = 1500.0;

        CdiInput cdi;
        cdi.valid = true;
        cdi.xtkValid = true;
        cdi.courseMagDeg = 249.0;
        cdi.distanceNm = 12.8;
        cdi.xtkNm = 0.05;
        cdi.fromTo = 1;

        Config cfg;
        cfg.lnavXtkControlEnable = 0.0;
        Guidance gx;
        const LnavResult ln = gx.computeLnav(s, r, cdi, cfg);
        CHECK_NEAR(ln.baseCourseMagDeg, 249.0, 1.0,
                   "a 0.03 NM leg takes its course from the CDI, not its bearing");
        CHECK(std::abs(ln.xtkNm) < 0.5,
              "the short-leg line puts the aircraft on course, not 12 NM off");
        CHECK(!ln.xtkSafetyNetActive,
              "no safety net on a course the FMS agrees with");
        CHECK(std::abs(normalize180(ln.desiredCourseMagDeg -
                                    ln.baseCourseMagDeg)) < 5.0,
              "no 30 deg intercept on the departure");
    }

    // GPS CDI straight-leg convergence: gentle, capped, sign-correct, and
    // disabled when the FMS is on a different leg.
    {
        CHECK_NEAR(GpsCdiConvergeDeg(1.0, 20.0, 0.65, 6.0, 0.0, true),
                   rad2deg(std::atan2(0.65, 20.0)), 1e-9,
                   "right deviation commands a small right correction");
        CHECK_NEAR(GpsCdiConvergeDeg(-1.0, 20.0, 0.65, 6.0, 0.0, true),
                   -rad2deg(std::atan2(0.65, 20.0)), 1e-9,
                   "left deviation commands a small left correction");
        CHECK_NEAR(GpsCdiConvergeDeg(0.02, 20.0, 0.65, 6.0, 0.0, true), 0.0, 1e-9,
                   "sub-0.05 NM noise is ignored");
        CHECK_NEAR(GpsCdiConvergeDeg(20.0, 1.0, 0.65, 6.0, 0.0, true), 6.0, 1e-9,
                   "convergence is tightly capped");
        CHECK_NEAR(GpsCdiConvergeDeg(2.0, 10.0, 0.65, 6.0, 25.0, true), 0.0, 1e-9,
                   "FMS course disagreement disables convergence");
        CHECK_NEAR(GpsCdiConvergeDeg(2.0, 10.0, 0.65, 6.0, 0.0, false), 0.0, 1e-9,
                   "disabled passes through zero");
    }

    // The 0.05 NM cutoff used to be the parking point (live 2026-12-03: 0.11-
    // 0.16 NM that never closed while the FMS cdi read 0-0.03).  The threshold
    // is configurable now and the deadband no longer zeroes a standing bias.
    {
        const double g = 10.0;
        CHECK_NEAR(GpsCdiConvergeDeg(0.03, 20.0, 0.65, 6.0, 0.0, true, g),
                   0.0, 1e-9, "legacy default still ignores 0.03 NM");
        CHECK_NEAR(GpsCdiConvergeDeg(0.03, 20.0, 0.65, 6.0, 0.0, true, g, 0.015),
                   0.3, 1e-9, "0.015 NM floor keeps a 0.3 deg bias at 0.03 NM");
        CHECK_NEAR(GpsCdiConvergeDeg(0.01, 20.0, 0.65, 6.0, 0.0, true, g, 0.015),
                   0.0, 1e-9, "below the floor nothing is commanded");
        CHECK_NEAR(GpsCdiConvergeDeg(-0.03, 20.0, 0.65, 6.0, 0.0, true, g, 0.015),
                   -0.3, 1e-9, "floor keeps the sign");

        // Deadband: jitter is ignored, a convergence bias is not.
        CHECK(BankDeadbandApplies(0.3, 0.0, 0.5),
              "no bias, small track error: deadband applies");
        CHECK(!BankDeadbandApplies(0.3, 1.0, 0.5),
              "with a 1 deg convergence bias the wings must keep working");
        CHECK(!BankDeadbandApplies(0.4, 0.25, 0.5),
              "0.25 deg bias (0.025 NM at 10 deg/NM) also bypasses the deadband");
        CHECK(!BankDeadbandApplies(0.9, 0.0, 0.5),
              "a real track error is never deadbanded");
        CHECK(!BankDeadbandApplies(std::nan(""), 0.0, 0.5),
              "NaN track error is not silently zeroed by the deadband");

        // End-to-end: a 0.03 NM CDI deviation at 0.05 NM from the line now
        // steers, where the old 0.05 NM cutoff returned zero.
        Guidance gE;
        Config cE;
        RouteSnapshot rE = MakeRoute();
        AircraftState sE = MakeState(0.0, 0.5, 90.0);
        CdiInput cdiE;
        cdiE.valid = true;
        cdiE.xtkValid = true;
        cdiE.courseMagDeg = 90.0;
        cdiE.distanceNm = 30.0;
        cdiE.xtkNm = 0.03;
        LnavResult lnE = gE.computeLnav(sE, rE, cdiE, cE);
        CHECK_NEAR(lnE.desiredCourseMagDeg, 90.6, 0.15,
                   "0.03 NM deviation produces a 0.6 deg bias at 20 deg/NM");
        cE.lnavCdiConvergeMinNm = 0.05;
        LnavResult lnOld = gE.computeLnav(sE, rE, cdiE, cE);
        CHECK_NEAR(lnOld.desiredCourseMagDeg, 90.0, 0.15,
                   "the old 0.05 NM cutoff parks the aircraft on the offset");
    }

    // Fixed-gain convergence law (lnav_cdi_converge_gain_deg_per_nm): the
    // correction must not shrink with the distance to the fix.  Live
    // 2026-11-29 12:4x: 0.19 NM at 50 NM -> 0.15 deg, offset never decayed.
    {
        const double g = 10.0;
        CHECK_NEAR(GpsCdiConvergeDeg(0.19, 50.0, 0.65, 6.0, 0.0, true, g), 1.9, 1e-9,
                   "0.19 NM at 50 NM now commands 1.9 deg");
        CHECK_NEAR(GpsCdiConvergeDeg(0.19, 50.0, 0.65, 6.0, 0.0, true, 0.0),
                   rad2deg(std::atan2(0.65 * 0.19, 50.0)), 1e-9,
                   "gain 0 keeps the legacy aim-at-the-fix law");
        CHECK_NEAR(GpsCdiConvergeDeg(0.19, 5.0, 0.65, 6.0, 0.0, true, g), 1.9, 1e-9,
                   "fixed gain is independent of the distance to the fix");
        CHECK_NEAR(GpsCdiConvergeDeg(-0.19, 50.0, 0.65, 6.0, 0.0, true, g), -1.9, 1e-9,
                   "fixed gain keeps the sign");
        CHECK_NEAR(GpsCdiConvergeDeg(0.9, 50.0, 0.65, 6.0, 0.0, true, g), 6.0, 1e-9,
                   "fixed gain still respects the cap");
        CHECK_NEAR(GpsCdiConvergeDeg(0.19, 50.0, 0.65, 6.0, 25.0, true, g), 0.0, 1e-9,
                   "fixed gain keeps the FMS-course guard");
        CHECK_NEAR(GpsCdiConvergeDeg(0.19, 50.0, 0.65, 6.0, 0.0, false, g), 0.0, 1e-9,
                   "fixed gain respects the enable switch");
        // End-to-end through computeLnav with the default config: 0.3 NM CDI
        // deviation on a 50 NM straight leg steers 3 deg, and the deviation
        // is exposed for the servo log.
        Guidance gC;
        Config cfgD;
        RouteSnapshot rD = MakeRoute();
        AircraftState sD = MakeState(0.0, 0.5, 90.0);
        CdiInput cdiD;
        cdiD.valid = true;
        cdiD.xtkValid = true;
        cdiD.courseMagDeg = 90.0;
        cdiD.distanceNm = 30.0;
        cdiD.xtkNm = 0.3;
        LnavResult lnD = gC.computeLnav(sD, rD, cdiD, cfgD);
        CHECK(lnD.active && lnD.routeBased, "fixed-gain CDI convergence: route LNAV active");
        CHECK_NEAR(lnD.desiredCourseMagDeg, 96.0, 0.3,
                   "0.3 NM CDI deviation steers 6 deg on a long leg (20 deg/NM default)");
        CHECK_NEAR(lnD.cdiCorrectionNm, 0.3, 1e-9,
                   "CDI deviation used for convergence is reported");
        cfgD.lnavCdiConvergeGainDegPerNm = 0.0;
        LnavResult lnL = gC.computeLnav(sD, rD, cdiD, cfgD);
        CHECK_NEAR(lnL.desiredCourseMagDeg,
                   90.0 + rad2deg(std::atan2(0.65 * 0.3, 30.0)), 0.3,
                   "gain 0 through computeLnav reproduces the legacy law");
    }

    // Synthetic inbound course filter for a single-point first leg.
    {
        SyntheticInboundCourse sc;
        CHECK_NEAR(sc.update(0, 90.0), 90.0, 1e-9, "new leg adopts the CDI course at once");
        CHECK_NEAR(sc.update(0, 91.0), 91.0, 1e-9, "small change is followed directly");
        CHECK_NEAR(sc.update(0, 0.0), 91.0, 1e-9, "course step is not adopted at once");
        for (int i = 0; i < SyntheticInboundCourse::kAdoptFrames - 1; ++i) {
            sc.update(0, 0.0);
        }
        CHECK_NEAR(sc.courseTrue, 91.0, 1e-9, "course step still pending just before 2 s");
        CHECK_NEAR(sc.update(0, 0.0), 0.0, 1e-9, "persistent course step is adopted after 2 s");
        sc.freeze();
        CHECK_NEAR(sc.update(0, 45.0), 0.0, 1e-9, "frozen leg ignores any course step");
        CHECK_NEAR(sc.update(1, 45.0), 45.0, 1e-9, "a new leg re-adopts and unfreezes");
        CHECK(!sc.frozen, "freeze clears on a leg change");
        sc.freeze();
        sc.reset();
        CHECK(sc.leg == -1 && !sc.frozen, "reset clears the state");
    }

    // ANP through a planned fly-by arc is measured against the path (the
    // circle, then the outbound line), not against the inbound extension.
    // Live 2026-11-29: three false NAV UNABLE RNP alerts while exactly on the
    // planned circle (|xtk| 2.1 -> 2.8 NM against the inbound line).
    {
        Config c = cfg;
        c.rnpEnabled = true;
        c.rnpNm = 2.0;
        RouteSnapshot r = MakeRoute();                  // 090 -> 000 at BBB
        const double R = turnRadiusNm(400.0, flyByBankDeg(c, 400.0));
        const double tangent = R * std::tan(deg2rad(45.0));
        double tLat = 0.0, tLon = 0.0, cLat = 0.0, cLon = 0.0;
        destinationPoint(0.0, 1.0, 270.0, tangent, tLat, tLon);   // tangent point
        destinationPoint(tLat, tLon, 0.0, R, cLat, cLon);         // centre, left of course
        CdiInput cdi;

        Guidance gAnp;
        bool allOnArc = true;
        double maxAnp = 0.0;
        double bigXtk = 0.0;
        for (double sweep : {10.0, 30.0, 50.0, 70.0}) {
            double pLat = 0.0, pLon = 0.0;
            destinationPoint(cLat, cLon, 180.0 - sweep, R, pLat, pLon);
            AircraftState s = MakeState(pLat, pLon, 90.0 - sweep);
            for (int i = 0; i < 50; ++i) {
                LnavResult ln = gAnp.computeLnav(s, r, cdi, c);
                allOnArc = allOnArc && ln.turnZone == 1;
                maxAnp = std::max(maxAnp, ln.anpNm);
                if (sweep == 50.0) bigXtk = std::max(bigXtk, std::abs(ln.xtkNm));
            }
        }
        CHECK(allOnArc, "aircraft on the planned circle is inside the turn zone");
        CHECK(bigXtk > 1.0,
              "inbound-relative xtk is large at mid-arc (the old alert source)");
        CHECK(maxAnp < 0.6, "ANP stays small on the planned arc");
        CHECK(!gAnp.computeLnav(MakeState(0.0, 0.5, 0.0), r, cdi, c).rnpUnable,
              "no false NAV UNABLE RNP on the planned arc");

        // Past the arc the outbound line is the reference.
        Guidance gOut;
        AircraftState onOutbound = MakeState(R / 60.04, 1.0, 0.0);
        for (int i = 0; i < 60; ++i) {
            LnavResult ln = gOut.computeLnav(onOutbound, r, cdi, c);
            CHECK(ln.anpNm < 0.2, "ANP is ~0 when rolled out on the outbound line");
        }
        Guidance gOff;
        AircraftState offOutbound = MakeState(R / 60.04 + 1.0 / 60.04, 1.0 + 2.0 / 60.04, 0.0);
        LnavResult last;
        for (int i = 0; i < 150; ++i) {
            last = gOff.computeLnav(offOutbound, r, cdi, c);
        }
        CHECK(last.rnpUnable, "2 NM off the outbound line after the arc still alerts");

        // Control: the same monitor still sees a real deviation from the
        // circle.  1.5 NM outside the planned arc must raise the alert.
        Guidance gDev;
        double dLat = 0.0, dLon = 0.0;
        destinationPoint(cLat, cLon, 180.0 - 40.0, R + 1.5, dLat, dLon);
        AircraftState offArc = MakeState(dLat, dLon, 50.0);
        LnavResult dev;
        for (int i = 0; i < 150; ++i) {
            dev = gDev.computeLnav(offArc, r, cdi, c);
        }
        CHECK(dev.turnZone == 1, "off-arc control point is inside the turn zone");
        CHECK(dev.rnpUnable, "1.5 NM outside the planned circle still raises NAV UNABLE RNP");
    }

    // A single-point first leg keeps its corner when the FMS steps the CDI
    // course to the next leg at its turn-initiation point.  Live 2026-11-29
    // HC604: the synthetic inbound rotated 234 -> 153 ten degrees into the
    // arc and guidance homed the new line at full bank.
    {
        RouteSnapshot r = MakeCduRoute();
        // Leg 0 is the single-point leg on AAA.  Its synthetic inbound is 090
        // (from the CDI) and the next leg AAA -> BBB is 000: a 90 deg left
        // corner at the FIRST real fix of the route.
        r.wpts[1].lat = 0.5;
        r.wpts[1].lon = 0.0;
        r.wpts[2].lat = 0.5;
        r.wpts[2].lon = 0.5;
        const double R = turnRadiusNm(400.0, flyByBankDeg(cfg, 400.0));
        const double Rdeg = R / 60.04;                  // at the equator
        const double tLon = -Rdeg;                      // tangent point (45 deg turn)
        const double cLat = Rdeg, cLon = -Rdeg;         // centre, north of it
        CdiInput cdi;
        cdi.valid = true;
        cdi.xtkValid = true;
        cdi.courseMagDeg = 90.0;                        // FMS still on the inbound
        cdi.distanceNm = 6.0;

        Guidance g;
        // Before the tangent point: plain synthetic inbound.
        LnavResult ln = g.computeLnav(MakeState(0.0, tLon - 0.02, 90.0), r, cdi, cfg);
        CHECK(ln.turnZone == 0 && ln.source == "ROUTE/SYNTH",
              "single-point leg tracks the synthetic inbound before the corner");
        CHECK_NEAR(ln.baseCourseMagDeg, 90.0, 0.5, "synthetic inbound follows the CDI course");

        // Corner begins: the inbound course freezes for this leg.
        ln = g.computeLnav(MakeState(0.0, tLon + 0.01, 90.0), r, cdi, cfg);
        CHECK(ln.turnZone == 1, "corner starts at the tangent point");

        // The FMS sequences: CDI course steps to the next leg (000).
        cdi.courseMagDeg = 0.0;
        bool arcKept = true;
        double maxAnp = 0.0;
        for (double sweep : {20.0, 40.0, 60.0}) {
            double pLat = 0.0, pLon = 0.0;
            destinationPoint(cLat, cLon, 180.0 - sweep, R, pLat, pLon);
            AircraftState s = MakeState(pLat, pLon, 90.0 - sweep);
            for (int i = 0; i < 40; ++i) {
                ln = g.computeLnav(s, r, cdi, cfg);
                arcKept = arcKept && ln.turnZone == 1 &&
                          std::abs(normalize180(ln.baseCourseMagDeg - 90.0)) < 1.5 &&
                          ln.turnArcDeg > 0.0 && ln.source == "ROUTE/SYNTH";
                maxAnp = std::max(maxAnp, ln.anpNm);
            }
        }
        CHECK(arcKept, "FMS course step does not rotate the inbound under the arc");
        CHECK(ln.turnArcDeg > 50.0 && ln.turnArcDeg < 70.0,
              "arc progress follows the planned circle");
        CHECK(maxAnp < 0.6, "no ANP rise through the single-point corner");

        // Rolled out on the outbound: target is the outbound course, the
        // frozen inbound only labels the leg.
        ln = g.computeLnav(MakeState(Rdeg, 0.0, 0.0), r, cdi, cfg);
        CHECK_NEAR(ln.desiredCourseMagDeg, 0.0, 1.0,
                   "single-point corner rolls out on the outbound course");

        // Limit: a course step that arrives BEFORE the corner is adopted after
        // 2 s (it is a genuine course change then); no arc is invented.
        Guidance gEarly;
        AircraftState far = MakeState(0.0, tLon - 0.02, 90.0);
        for (int i = 0; i < 45; ++i) {
            ln = gEarly.computeLnav(far, r, cdi, cfg);
        }
        CHECK_NEAR(ln.baseCourseMagDeg, 0.0, 0.5,
                   "early course step is adopted once it persists");
        CHECK(ln.turnZone == 0, "no turn zone without a corner in the geometry");
    }

    // --- FD-led path turn (lnav_turn_mode=1, ToLiss style) ---
    // Reference: TLS A346, ZSHC HC604 -> HC307 (75 deg left, 265 KT GS,
    // 2026-12-02): tangent arc at ~22 deg with no widening, FD bar leading the
    // roll, ~3 deg/s roll rate, 0 -> 22 deg in ~8 s, FD bar 2-3 deg of heading
    // ahead of the aircraft around the tangent point.
    {
        Guidance g;
        Config c = cfg;
        c.lnavTurnMode = 1.0;
        c.lnavTurnBankDeg = 22.0;
        c.lnavTurnBankHighDeg = 22.0;
        c.lnavTurnLeadFactor = 1.0;
        c.lnavBankRateDegPerSec = 3.0;
        RouteSnapshot r = MakeRoute();          // left turn 090 -> 000 at BBB
        CdiInput cdi;
        const double R = turnRadiusNm(400.0, flyByBankDeg(c, 400.0));
        const double latC = R / 60.04;
        const double lonC = 1.0 - R / 60.04;
        auto arcPoint = [&](double turnedDeg, double& lat, double& lon) {
            const double radial = deg2rad(180.0 - turnedDeg);   // left turn
            lat = latC + (R / 60.04) * std::cos(radial);
            lon = lonC + (R / 60.04) * std::sin(radial) / std::cos(deg2rad(latC));
        };

        // Geometry of the two windows.
        const double omega = ArcTurnRateDegPerSec(400.0, R);
        CHECK(omega > 1.0 && omega < 1.2, "22 deg / 400 kt arc turns at ~1.1 deg/s");
        const double leadDeg = FdTurnRollInLeadDeg(omega, c.lnavTurnFdRollInLeadSec);
        CHECK_NEAR(leadDeg, omega * 12.0, 1e-9, "lead window is 12 s of arc");
        CHECK_NEAR(FdTurnRollInLeadDeg(omega, -1.0), 0.0, 1e-9, "no negative lead");
        const double effRate = FdTurnEffectiveRollRateDegPerSec(
            c.lnavBankRateDegPerSec, c.lnavTurnFdMaxLeadDeg);
        CHECK_NEAR(effRate, 0.2 * 8.0, 1e-9,
                   "8 deg lead limit sustains 1.6 deg/s of roll");
        CHECK_NEAR(FdTurnRollInLeadSec(12.0, -22.0, effRate, 3.0),
                   22.0 / 1.6 + 3.0, 1e-9,
                   "base lead covers the roll-in at the sustained rate plus lag");
        CHECK_NEAR(FdTurnRollInLeadSec(12.0, -22.0, 3.0, 3.0), 12.0, 1e-9,
                   "never below the tuned base lead");
        CHECK_NEAR(FdTurnRollInLeadSec(12.0, 0.0, effRate, 3.0), 12.0, 1e-9,
                   "zero arc bank keeps the base lead");
        CHECK_NEAR(FdTurnEffectiveRollRateDegPerSec(3.0, 0.0), 3.0, 1e-9,
                   "no lead limit: the FD slew rate is the roll rate");
        CHECK_NEAR(FdTurnEffectiveRollRateDegPerSec(3.0, 30.0), 3.0, 1e-9,
                   "roll rate never exceeds the FD slew rate");
        CHECK_NEAR(FdTurnLeadLimitDeg(25.0, 5.0, 8.0), 13.0, 1e-9,
                   "FD bar capped at bank + lead limit");
        CHECK_NEAR(FdTurnLeadLimitDeg(-25.0, 5.0, 8.0), -3.0, 1e-9,
                   "FD bar floored at bank - lead limit");
        CHECK_NEAR(FdTurnLeadLimitDeg(9.0, 5.0, 8.0), 9.0, 1e-9, "inside the limit: unchanged");
        CHECK_NEAR(FdTurnLeadLimitDeg(25.0, 5.0, 0.0), 25.0, 1e-9, "limit 0 disables it");
        const double rollInDeg = FdTurnRollInDeg(omega, 2.0, 90.0);
        CHECK_NEAR(rollInDeg, omega * 2.0, 1e-9, "roll-in window is 2 s of arc");
        CHECK_NEAR(FdTurnRollInDeg(omega, 0.0, 90.0), 1.0, 1e-9,
                   "roll-in window has a 1 deg floor");
        // Roll-out knee: the weight starts fading only this many degrees of
        // turn from the outbound course, so a slow unload cannot leave the
        // corner half flown (live 12-06: wings level 9 deg short).
        const double kneeDeg = FdTurnRollOutErrDeg(c.lnavTurnFdRollOutErrDeg, 90.0);
        CHECK_NEAR(kneeDeg, 8.0, 1e-9, "roll-out knee is the configured 8 deg");
        CHECK_NEAR(FdTurnRollOutErrDeg(30.0, 8.0), 4.0, 1e-9,
                   "roll-out knee never exceeds half a short turn");
        CHECK_NEAR(FdTurnRollOutErrDeg(0.0, 90.0), 1.0, 1e-9,
                   "roll-out knee has a 1 deg floor");
        CHECK_NEAR(FdTurnRollOutWeightByTurn(30.0, kneeDeg), 1.0, 1e-9,
                   "full feed-forward while the turn is far from done");
        CHECK_NEAR(FdTurnRollOutWeightByTurn(4.0, kneeDeg), 0.5, 1e-9,
                   "half faded with half the knee left");
        CHECK_NEAR(FdTurnRollOutWeightByTurn(0.0, kneeDeg), 0.0, 1e-9,
                   "weight 0 on the outbound course");
        CHECK_NEAR(FdTurnRollOutWeightByTurn(-4.0, kneeDeg), 0.5, 1e-9,
                   "past the outbound: still proportional, so no snap");
        CHECK_NEAR(FdTurnRollOutWeightByTurn(NAN, kneeDeg), 1.0, 1e-9,
                   "NaN remaining turn keeps the bank");
        CHECK_NEAR(FdTurnFeedForwardWeight(-leadDeg, rollInDeg, leadDeg, 1.0),
                   0.0, 1e-9, "weight 0 at the start of the lead window");
        CHECK_NEAR(FdTurnFeedForwardWeight(0.0, rollInDeg, leadDeg, 1.0),
                   1.0, 1e-9, "weight 1 at the tangent point (12 s lead > 2 s roll-in)");
        CHECK_NEAR(FdTurnFeedForwardWeight(45.0, rollInDeg, leadDeg, 1.0),
                   1.0, 1e-9, "weight 1 mid-arc");
        CHECK_NEAR(FdTurnFeedForwardWeight(45.0, rollInDeg, leadDeg, 0.4),
                   0.4, 1e-9, "roll-out weight caps the lead schedule");
        CHECK_NEAR(FdTurnFeedForwardWeight(0.0, rollInDeg, leadDeg, 0.0),
                   0.0, 1e-9, "roll-out weight 0 wins over the lead ramp");
        bool shaped = true;
        double prev = FdTurnFeedForwardWeight(-leadDeg, rollInDeg, leadDeg, 1.0);
        for (double a = -leadDeg + 0.1; a < 90.0; a += 0.1) {
            const double w = FdTurnFeedForwardWeight(a, rollInDeg, leadDeg, 1.0);
            if (a < rollInDeg - leadDeg) shaped = shaped && w >= prev;   // rising in
            else shaped = shaped && w == 1.0;
            prev = w;
        }
        CHECK(shaped, "weight rises through the roll-in and then holds at 1");

        // Bank law: faded feed-forward plus track error.
        CHECK_NEAR(FdTurnArcBankDeg(1.0, -22.0, 10.0, 10.0, 2.5, 25.0), -22.0, 1e-9,
                   "on the tangent mid-arc: exactly the arc bank");
        CHECK_NEAR(FdTurnArcBankDeg(0.0, -22.0, 10.0, 15.0, 2.5, 25.0), -12.5, 1e-9,
                   "zero weight: pure track error, no step");
        CHECK_NEAR(FdTurnArcBankDeg(0.5, -22.0, 10.0, 10.0, 2.5, 25.0), -11.0, 1e-9,
                   "half feed-forward mid roll-in");
        CHECK_NEAR(FdTurnArcBankDeg(1.0, -22.0, 10.0, 15.0, 2.5, 25.0), -25.0, 1e-9,
                   "clamped to the bank limit");
        CHECK_NEAR(FdTurnArcBankDeg(1.0, 22.0, 100.0, 95.0, 2.5, 25.0), 25.0, 1e-9,
                   "right turn is symmetric");

        // Lead-window bank: pure schedule, hold same-sign bank, no track
        // error (live 12-05 NINAS: the old k_track term unloaded the command
        // to -9.6 at the tangent point, wings -9.7 instead of -22).
        CHECK_NEAR(FdTurnLeadInBankDeg(1.0, -22.0, 0.0), -22.0, 1e-9,
                   "lead: full weight, level wings -> full arc bank");
        CHECK_NEAR(FdTurnLeadInBankDeg(0.3, -22.0, -10.0), -10.0, 1e-9,
                   "lead: holds same-sign bank already established");
        CHECK_NEAR(FdTurnLeadInBankDeg(0.3, -22.0, -24.5), -22.0, 1e-9,
                   "lead: hold capped at the arc bank");
        CHECK_NEAR(FdTurnLeadInBankDeg(0.3, -22.0, 5.0), -6.6, 1e-9,
                   "lead: opposite-sign wings follow the schedule alone");
        CHECK_NEAR(FdTurnLeadInBankDeg(0.3, -22.0, 0.0), -6.6, 1e-9,
                   "lead: level wings follow the schedule alone");
        CHECK_NEAR(FdTurnLeadInBankDeg(0.3, 22.0, 10.0), 10.0, 1e-9,
                   "lead: right turn is symmetric");
        CHECK_NEAR(FdTurnLeadInBankDeg(0.5, 0.0, -10.0), 0.0, 1e-9,
                   "lead: zero arc bank commands zero");
        CHECK_NEAR(FdTurnLeadInBankDeg(0.3, -22.0,
                                       std::numeric_limits<double>::quiet_NaN()),
                   -6.6, 1e-9, "lead: non-finite roll falls back to the schedule");

        // 1.2.78 leadintercept: same-sign intercept error adds bank inside
        // the lead window (live 12-06 NINAS: the schedule-only lead stalled a
        // 20 deg intercept, entry xtk +0.09 / 8 deg outward drift, rerr +0.66
        // by arc end).  Opposite-sign error stays excluded (12-05 unload).
        CHECK_NEAR(FdTurnLeadInterceptDeg(-20.0, -22.0, 2.5, 6.0), -6.0, 1e-9,
                   "lead intercept: same-sign error adds k*err capped at 6");
        CHECK_NEAR(FdTurnLeadInterceptDeg(-2.0, -22.0, 2.5, 6.0), -5.0, 1e-9,
                   "lead intercept: below the cap it is k*err");
        CHECK_NEAR(FdTurnLeadInterceptDeg(20.0, -22.0, 2.5, 6.0), 0.0, 1e-9,
                   "lead intercept: opposite-sign (pre-roll) error excluded");
        CHECK_NEAR(FdTurnLeadInterceptDeg(20.0, 22.0, 2.5, 6.0), 6.0, 1e-9,
                   "lead intercept: right turn is symmetric");
        CHECK_NEAR(FdTurnLeadInterceptDeg(-20.0, 0.0, 2.5, 6.0), 0.0, 1e-9,
                   "lead intercept: zero arc bank adds nothing");
        CHECK_NEAR(FdTurnLeadBankDeg(0.3, -22.0, -10.0, -20.0, 2.5, 25.0, 6.0),
                   -16.0, 1e-9,
                   "lead bank: hold -10 plus capped intercept -6");
        CHECK_NEAR(FdTurnLeadBankDeg(1.0, -22.0, -24.0, -20.0, 2.5, 25.0, 6.0),
                   -25.0, 1e-9, "lead bank: composition clamped at the limit");
        CHECK_NEAR(FdTurnLeadBankDeg(0.3, -22.0, -10.0, 20.0, 2.5, 25.0, 6.0),
                   FdTurnLeadInBankDeg(0.3, -22.0, -10.0), 1e-9,
                   "lead bank: opposite-sign error keeps the 1.2.77 law");
        CHECK_NEAR(FdTurnInterceptLeadSec(-20.0, -1.0, 2.0, 12.0), 10.0, 1e-9,
                   "intercept lead: error / planned turn rate");
        CHECK_NEAR(FdTurnInterceptLeadSec(-40.0, -1.0, 2.0, 12.0), 12.0, 1e-9,
                   "intercept lead: capped");
        CHECK_NEAR(FdTurnInterceptLeadSec(20.0, -1.0, 2.0, 12.0), 0.0, 1e-9,
                   "intercept lead: opposite-sign entry needs no extra");
        CHECK_NEAR(FdTurnInterceptLeadSec(-20.0, -1.0, 0.0, 12.0), 0.0, 1e-9,
                   "intercept lead: zero turn rate adds nothing");

        // Roll-out bank is the pure schedule (kTrack = 0): the ~20 deg track
        // error against the outbound course must not pin the command at the
        // limit while the weight fades (live 12-05: w 0.99->0.50, bankCmd -25
        // throughout, wings -19.6->-25).
        CHECK_NEAR(FdTurnArcBankDeg(0.99, -22.0, 68.7, 90.6, 0.0, 25.0),
                   -21.78, 1e-9, "roll-out: pure schedule despite 22 deg track error");
        CHECK_NEAR(FdTurnArcBankDeg(0.5, -22.0, 68.7, 77.5, 0.0, 25.0),
                   -11.0, 1e-9, "roll-out: half weight, half bank, no pin");

        // 2.2 NM before the tangent point (lead = 1.86 NM at 400 kt once the
        // base lead covers 22 deg at 1.6 deg/s + 3 s lag): nothing has started.
        double lat0 = 0.0, lon0 = 0.0, lat = 0.0, lon = 0.0;
        arcPoint(0.0, lat, lon);
        destinationPoint(lat, lon, 270.0, 2.2, lat0, lon0);
        LnavResult ln = g.computeLnav(MakeState(lat0, lon0, 90.0), r, cdi, c);
        CHECK(ln.turnZone == 0 && !ln.turnBankValid && !ln.flybyArcActive,
              "no turn before the lead window");
        CHECK_NEAR(ln.turnFeedForwardWeight, 0.0, 1e-9, "weight 0 before the lead window");

        // 1.5 NM before the tangent point: inside the extended lead window
        // (the old 12 s lead = 1.33 NM + 0.1 left this point outside).  The
        // zone is open, the weight is growing across the window and the
        // reference is still the inbound course.
        destinationPoint(lat, lon, 270.0, 1.5, lat0, lon0);
        ln = g.computeLnav(MakeState(lat0, lon0, 90.0), r, cdi, c);
        CHECK(ln.turnZone == 1,
              "roll-in lead opens the zone 1.5 NM out at 400 kt");
        // signedArc is the geometric radial angle atan(d/R) ~ -14.6 deg here,
        // so w = (18.4 - 14.6)/15.1 ~ 0.25 (old law: zone closed, w = 0).
        CHECK(ln.turnFeedForwardWeight > 0.1 && ln.turnFeedForwardWeight < 0.5,
              "weight ramps across the lead window, not only its last 2 s");
        CHECK(std::abs(normalize180(ln.desiredCourseMagDeg - 90.0)) < 0.5,
              "extended lead window still references the inbound course");
        CHECK_NEAR(ln.turnArcDeg, 0.0, 1e-6, "no arc angle in the extended lead");
        CHECK(ln.turnLeadIn, "lead window flagged for the pure-schedule bank law");
        // Revert check: without the FD lead limit the sustained roll rate is
        // the 3 deg/s slew, 22/3 + 3 = 10.3 s < 12 s base, so the old 12 s
        // lead (1.33 NM) applies and 1.5 NM is outside the zone again.
        {
            Config c0 = c;
            c0.lnavTurnFdMaxLeadDeg = 0.0;
            LnavResult l0 = g.computeLnav(MakeState(lat0, lon0, 90.0), r, cdi, c0);
            CHECK(l0.turnZone == 0, "no lead limit: base 12 s lead restored");
        }

        // Lead window, 1.2 NM before the tangent point (0.8 NM into the
        // lead): the arc owns the bank and the feed-forward is growing, but
        // the reference is still the inbound course and no arc angle is
        // counted.
        destinationPoint(lat, lon, 270.0, 1.2, lat0, lon0);
        ln = g.computeLnav(MakeState(lat0, lon0, 90.0), r, cdi, c);
        CHECK(ln.turnZone == 1, "turn zone opens with the lead window");
        CHECK(ln.turnBankValid && ln.flybyArcActive,
              "FD-led arc owns the bank from the lead window");
        CHECK(ln.turnFeedForwardWeight > 0.3 && ln.turnFeedForwardWeight < 0.9,
              "feed-forward growing in the lead window");
        CHECK(std::abs(normalize180(ln.desiredCourseMagDeg - 90.0)) < 0.5,
              "lead window target is the inbound course");
        CHECK_NEAR(ln.turnArcDeg, 0.0, 1e-6, "no arc angle before the tangent point");
        CHECK(ln.anpNm < 0.2, "lead window is not an ANP excursion");
        CHECK(!ln.turnRollOut, "not in the roll-out window in the lead");
        CHECK(ln.turnLeadIn, "1.2 NM lead probe flagged as lead window");
        CHECK(ln.turnProgress < 0.01, "progress ~0 in the lead window");

        // At the tangent point: full weight, target still the inbound course
        // (no 7.6 deg jump).
        ln = g.computeLnav(MakeState(lat, lon, 90.0), r, cdi, c);
        CHECK(ln.turnZone == 1, "turn zone entered at the tangent point");
        CHECK(ln.turnBankValid && ln.flybyArcActive,
              "FD-led arc owns the bank at the tangent point");
        CHECK_NEAR(ln.turnFeedForwardWeight, 1.0, 1e-6,
                   "feed-forward weight is 1 at the tangent point");
        CHECK_NEAR(ln.turnArcTotalDeg, 90.0, 1.0, "total turn angle reported");
        CHECK_NEAR(ln.turnRadiusNm, R, 0.05, "planned radius reported");
        CHECK_NEAR(ln.turnBankDeg, -22.0, 0.5, "arc bank is the 22 deg geometry");
        CHECK(std::abs(normalize180(ln.desiredCourseMagDeg - 90.0)) < 0.5,
              "target still the inbound course at the tangent point (no 7.6 deg jump)");
        CHECK(!ln.turnRollOut, "not in the roll-out window at the arc start");
        CHECK(ln.turnProgress < 0.01, "progress ~0 at the tangent point");
        CHECK(ln.turnLeadIn, "tangent point still uses the lead-window bank law");

        // Mid-arc: full weight, tangent target, half the turn done.
        arcPoint(45.0, lat, lon);
        AircraftState s = MakeState(lat, lon, 45.0);
        ln = g.computeLnav(s, r, cdi, c);
        CHECK(ln.turnBankValid && ln.flybyArcActive && !ln.turnRollOut,
              "mid-arc: arc owns the bank, tangent reference");
        CHECK_NEAR(ln.turnFeedForwardWeight, 1.0, 1e-6, "weight 1 mid-arc");
        CHECK(std::abs(normalize180(ln.desiredCourseMagDeg - 45.0)) < 2.5,
              "mid-arc target follows the tangent");
        CHECK_NEAR(ln.turnProgress, 0.5, 0.02, "progress is arc / total");
        CHECK_NEAR(ln.turnArcDeg, 45.0, 1.0, "arc angle mid-arc");
        CHECK(!ln.turnLeadIn, "mid-arc keeps the tangent bank law, not the lead law");

        // Outside the planned circle by 1 NM: the tangent target turns
        // further in, by atan2(1, 2 NM) ~ 26 deg, so the bank mismatch
        // cannot leave the aircraft wide of the arc.
        double outLat = 0.0, outLon = 0.0;
        destinationPoint(lat, lon, bearingTrue(latC, lonC, lat, lon), 1.0, outLat, outLon);
        ln = g.computeLnav(MakeState(outLat, outLon, 45.0), r, cdi, c);
        CHECK(normalize180(ln.desiredCourseMagDeg - 45.0) < -10.0,
              "outside the arc the command turns further in");
        CHECK(ln.turnBankValid, "outside the arc the arc still owns the bank");

        // Roll-out follows the turn still to be flown.  Late in the arc with
        // the aircraft still 30 deg short of the outbound course the weight
        // must stay 1: that is the 12-06 case where the old arc-position
        // window had already faded to 0.98 at arc 62/90 and the wings were
        // level 9 deg before the corner was finished.
        arcPoint(70.0, lat, lon);
        s = MakeState(lat, lon, 30.0);           // outbound 000: 30 deg to go
        ln = g.computeLnav(s, r, cdi, c);
        CHECK(!ln.turnRollOut, "no roll-out while 30 deg of turn remain at arc 70/90");
        CHECK_NEAR(ln.turnFeedForwardWeight, 1.0, 1e-9,
                   "lagging aircraft keeps the full arc bank (no early roll-out)");
        CHECK_NEAR(ln.turnRemainingDeg, 30.0, 0.5, "remaining turn reported");

        // Within the knee: weight proportional to the remaining turn, the
        // reference switches to the outbound course, the arc still owns the
        // bank.
        arcPoint(85.0, lat, lon);
        s = MakeState(lat, lon, 4.0);
        ln = g.computeLnav(s, r, cdi, c);
        CHECK(ln.turnRollOut, "roll-out flagged inside the knee");
        CHECK(!ln.turnLeadIn, "roll-out is not the lead window");
        CHECK(ln.turnBankValid && ln.flybyArcActive,
              "arc keeps the bank through the roll-out");
        CHECK(std::abs(normalize180(ln.desiredCourseMagDeg)) < 0.5,
              "roll-out reference is the outbound course");
        CHECK_NEAR(ln.turnFeedForwardWeight, 0.5, 0.06,
                   "half the knee left: half the feed-forward");
        CHECK_NEAR(ln.turnProgress, 85.0 / 90.0, 0.02,
                   "progress keeps counting through the roll-out");

        // On the outbound course the feed-forward is gone but the arc still
        // owns the bank until the arc is complete.
        arcPoint(89.0, lat, lon);
        s = MakeState(lat, lon, 0.5);
        ln = g.computeLnav(s, r, cdi, c);
        CHECK(ln.turnRollOut && ln.turnBankValid && ln.flybyArcActive,
              "at the arc end: roll-out, arc still in charge");
        CHECK(ln.turnFeedForwardWeight < 0.1, "feed-forward gone at the outbound course");

        // Arc complete: the outbound leg owns the aircraft again.
        double latE = 0.0, lonE = 0.0, latP = 0.0, lonP = 0.0;
        arcPoint(90.0, latE, lonE);
        destinationPoint(latE, lonE, 0.0, 0.5, latP, lonP);
        ln = g.computeLnav(MakeState(latP, lonP, 0.0), r, cdi, c);
        CHECK(!ln.flybyArcActive && !ln.turnBankValid && !ln.turnRollOut,
              "arc releases the bank once complete");
        CHECK(std::abs(normalize180(ln.desiredCourseMagDeg)) < 1.0,
              "rolled out on the outbound course");
        CHECK_NEAR(ln.turnProgress, 1.0, 1e-6, "progress complete");

        // Legacy switch: lnav_turn_mode=0 restores the stepping feed-forward
        // (valid only strictly inside the arc, weight unused).
        Config c0 = c;
        c0.lnavTurnMode = 0.0;
        Guidance g0;
        arcPoint(0.0, lat, lon);
        ln = g0.computeLnav(MakeState(lat, lon, 90.0), r, cdi, c0);
        CHECK(!ln.turnBankValid && !ln.flybyArcActive,
              "legacy law has no feed-forward at arc = 0");
        arcPoint(45.0, lat, lon);
        ln = g0.computeLnav(MakeState(lat, lon, 45.0), r, cdi, c0);
        CHECK(ln.turnBankValid && ln.flybyArcActive && !ln.turnRollOut,
              "legacy law valid mid-arc");
        CHECK_NEAR(ln.turnArcTotalDeg, 0.0, 1e-9, "legacy law leaves the FD fields unset");
    }

    // --- Turn-zone lead must cover an opposite-bank entry (live 2026-12-05
    // 17:0x, NINAS 74 deg right at GS 573) -----------------------------------
    // The wings entered the turn zone at -15 deg (residual intercept) while
    // the corner needed +22.  The FD lead limit sustains only ~1.6 deg/s of
    // roll, so unwinding ~37 deg takes ~23 s - far more than the 12 s base
    // lead.  The aircraft crossed the tangent point still rolling, bulged
    // 0.84 NM outside the planned circle and the radial loop pinned at the
    // 25 deg bank limit for the whole arc: the ND trend line never came back
    // onto the magenta arc.  The zone must open early enough to reverse the
    // opposing bank; same-sign entries keep the tuned 12 s lead.
    {
        Guidance g;
        Config c = cfg;
        c.lnavTurnMode = 1.0;
        c.lnavTurnBankDeg = 22.0;
        c.lnavTurnBankHighDeg = 22.0;
        c.lnavTurnLeadFactor = 1.0;
        c.lnavBankRateDegPerSec = 3.0;
        RouteSnapshot r = MakeRoute();          // left turn 090 -> 000 at BBB
        CdiInput cdi;
        const double R = turnRadiusNm(573.0, flyByBankDeg(c, 573.0));
        const double latT = 0.0;
        const double lonT = 1.0 - R / 60.04;    // inbound tangent point
        double lat0 = 0.0, lon0 = 0.0;
        destinationPoint(latT, lonT, 270.0, 3.0, lat0, lon0);

        AircraftState s = MakeState(lat0, lon0, 90.0);
        s.gsKts = 573.0;
        s.bankDeg = 0.0;
        LnavResult ln = g.computeLnav(s, r, cdi, c);
        CHECK(ln.turnZone == 0,
              "level wings 3 NM before the tangent: base lead unchanged");

        // 2.2 NM out: the base lead now covers 22 deg at 1.6 deg/s + 3 s lag
        // (16.75 s = 2.67 NM at 573 kt); the old 12 s lead (1.91 NM + 0.1)
        // left this point outside the zone and the wings level at the tangent.
        destinationPoint(latT, lonT, 270.0, 2.2, lat0, lon0);
        AircraftState s2 = MakeState(lat0, lon0, 90.0);
        s2.gsKts = 573.0;
        ln = g.computeLnav(s2, r, cdi, c);
        CHECK(ln.turnZone == 1,
              "level entry 2.2 NM out: lead covers the roll-in to arc bank");

        s.bankDeg = -24.0;   // same sign as the left turn: no extra lead
        ln = g.computeLnav(s, r, cdi, c);
        CHECK(ln.turnZone == 0,
              "same-sign bank 3 NM before the tangent: base lead unchanged");

        s.bankDeg = +24.0;   // opposite the left turn: must reverse first
        ln = g.computeLnav(s, r, cdi, c);
        CHECK(ln.turnZone == 1,
              "opposite bank opens the zone early enough to reverse the roll");
        CHECK(ln.turnBankValid && ln.flybyArcActive,
              "the arc owns the bank during the extended lead");
        CHECK(std::abs(normalize180(ln.desiredCourseMagDeg - 90.0)) < 0.5,
              "extended lead still references the inbound course");
        CHECK_NEAR(ln.turnArcDeg, 0.0, 1e-6,
                   "no arc angle counted before the tangent point");
    }

    // --- FMS sequence arriving inside the fly-by arc (live 2026-12-02 21:5x,
    // SUPAR -> OKTUG) ------------------------------------------------------
    // The FMS sequences at its turn-anticipation point, which lies ON the arc.
    // legStillAhead() then released the corner while 17 deg of turn remained:
    // the feed-forward stepped to 0, the straight-leg law took over with a
    // -13.6 deg bank command and the track crossed the outbound course by
    // 1.2 deg / 0.19 NM before being pulled back.  The corner must now be held
    // until the wings are on the outbound course.
    {
        CHECK(TurnHoldStillNeeded(30.0, 47.0, 1.0, 2.0, 3.0),
              "17 deg of turn left, close to the corner: hold");
        CHECK(!TurnHoldStillNeeded(30.0, 31.5, 1.0, 2.0, 3.0),
              "within the release angle: no hold");
        CHECK(!TurnHoldStillNeeded(30.0, 29.0, 1.0, 2.0, 3.0),
              "already past the outbound course: no hold");
        CHECK(!TurnHoldStillNeeded(30.0, 47.0, 5.0, 2.0, 3.0),
              "beyond the distance guard: no hold");
        CHECK(!TurnHoldStillNeeded(30.0, 47.0, 1.0, 2.0, 0.0),
              "max distance 0 disables the hold");
        CHECK(!TurnHoldStillNeeded(std::nan(""), 47.0, 1.0, 2.0, 3.0),
              "no outbound course: no hold");
        CHECK(!TurnHoldStillNeeded(30.0, 47.0, 1.0, 2.0, 3.0, true),
              "arc already complete: never hold the corner a second time");

        Config c = cfg;
        c.lnavTurnMode = 1.0;
        c.lnavTurnBankDeg = 22.0;
        c.lnavTurnBankHighDeg = 22.0;
        c.lnavTurnLeadFactor = 1.0;
        c.lnavBankRateDegPerSec = 3.0;

        // 090 -> 030 at BBB: a 60 deg left corner, sharp enough that the
        // along-track passes the fix while the arc still has 20 deg to run.
        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.wpts.resize(3);
        r.wpts[0].lat = 0.0;  r.wpts[0].lon = 0.0;  r.wpts[0].id = "AAA";
        r.wpts[1].lat = 0.0;  r.wpts[1].lon = 1.0;  r.wpts[1].id = "BBB";
        r.wpts[2].lat = 0.3464; r.wpts[2].lon = 1.2; r.wpts[2].id = "CCC";
        for (auto& w : r.wpts) w.posValid = true;
        r.wptCount = 3;
        r.legs.resize(2);
        r.legs[0] = RouteLeg{0, 0, 1, false};
        r.legs[1] = RouteLeg{0, 1, 2, false};
        r.legCount = 2;
        r.activeWpt = 1;
        r.activeLeg = 0;
        r.nextLeg = 1;

        CdiInput cdi;
        const double R = turnRadiusNm(400.0, flyByBankDeg(c, 400.0));
        // Tangent point: R * tan(delta/2) before the fix (delta = 60 deg).
        const double latC = R / 60.04;
        const double lonC = 1.0 - R * std::tan(deg2rad(30.0)) / 60.04;
        auto arcPt = [&](double turnedDeg, double& la, double& lo) {
            const double radial = deg2rad(180.0 - turnedDeg);
            la = latC + (R / 60.04) * std::cos(radial);
            lo = lonC + (R / 60.04) * std::sin(radial) / std::cos(deg2rad(latC));
        };

        Guidance g;
        double la = 0.0, lo = 0.0;
        arcPt(40.0, la, lo);
        LnavResult ln = g.computeLnav(MakeState(la, lo, 50.0), r, cdi, c);
        CHECK(ln.flybyArcActive, "arc active before the sequence");
        CHECK_NEAR(ln.turnArcTotalDeg, 60.0, 1.5, "60 deg corner");
        CHECK(ln.turnProgress > 0.5 && ln.turnProgress < 0.8, "40 of 60 deg flown");

        // The FMS sequences to the next leg: the corner stays in charge.
        r.activeLeg = 1;
        r.activeWpt = 2;
        r.nextLeg = 2;
        ln = g.computeLnav(MakeState(la, lo, 50.0), r, cdi, c);
        CHECK(ln.flybyArcActive, "corner survives the FMS sequence");
        CHECK_NEAR(ln.baseCourseMagDeg, 90.0, 2.0,
                   "still steering the inbound course, not the new leg");
        CHECK(ln.turnProgress > 0.5,
              "arc progress is not reset by the sequence");
        CHECK(ln.turnFeedForwardWeight > 0.0,
              "the feed-forward keeps fading on schedule (was: step to 0)");

        // 2 deg of turn still to fly: the hold stays on.
        arcPt(58.0, la, lo);
        ln = g.computeLnav(MakeState(la, lo, 33.5), r, cdi, c);
        CHECK(ln.flybyArcActive, "hold continues while the turn is unfinished");

        // Wings on the outbound course: hand over to the new leg.
        arcPt(62.0, la, lo);
        ln = g.computeLnav(MakeState(la, lo, 29.0), r, cdi, c);
        CHECK(!ln.flybyArcActive, "hold releases once the wings are on course");
        CHECK_NEAR(ln.baseCourseMagDeg, 30.0, 2.0, "new leg owns the aircraft");

        // A completed arc must not be held again on the next frame even when
        // the roll-out is 3.5 deg short and the corner fix still reads ahead in
        // a renumbered LEGS list (live NJ105 STAR).  Without the arcComplete
        // release the hold stays on and base remains on the old leg, which is
        // what fed the circle.
        {
            Guidance g2;
            r.activeWpt = 1;
            r.activeLeg = 0;
            r.nextLeg = 1;
            arcPt(40.0, la, lo);
            g2.computeLnav(MakeState(la, lo, 50.0), r, cdi, c);  // latch the corner
            r.activeWpt = 2;
            r.activeLeg = 1;
            r.nextLeg = 2;
            g2.computeLnav(MakeState(la, lo, 50.0), r, cdi, c);  // FMS sequence
            arcPt(62.0, la, lo);
            const LnavResult l1 =
                g2.computeLnav(MakeState(la, lo, 33.5), r, cdi, c);
            // A rescan re-projects the old corner fix ahead again even though
            // the arc is already complete.  Without the arcComplete release the
            // sticky latch keeps the old leg and base stays at 90.
            r.wpts[1].lon = 1.08;
            const LnavResult l2 =
                g2.computeLnav(MakeState(la, lo, 33.5), r, cdi, c);
            CHECK_NEAR(l1.baseCourseMagDeg, 90.0, 3.0,
                       "the last arc frame still flies the corner");
            CHECK_NEAR(l2.baseCourseMagDeg, 19.1, 3.0,
                       "arc complete releases the corner on the next frame");
        }
    }

    // --- Shallow-corner roll-in lead cap (live PD302 2026-12-10) ------------
    // A 30 deg corner at 250 kt has a 0.6 NM tangent but needs ~17 s to roll
    // to 22 deg; the uncapped lead opened the turn zone 2.0 NM before the fix
    // and the aircraft was already 14 deg into the turn at the tangent.  The
    // cap holds the nominal lead to the tangent distance.  A 90 deg corner's
    // tangent is longer than the full lead and must keep the old window.
    {
        Config c = cfg;
        c.lnavTurnMode = 1.0;
        c.lnavTurnBankDeg = 22.0;
        c.lnavTurnBankHighDeg = 22.0;
        c.lnavTurnLeadFactor = 1.0;
        c.lnavBankRateDegPerSec = 3.0;

        auto cornerRoute = [](double outboundDeg) {
            RouteSnapshot r;
            r.valid = true;
            r.sourceRoute = true;
            r.wpts.resize(3);
            r.wpts[0].lat = 0.0; r.wpts[0].lon = 0.0; r.wpts[0].id = "AAA";
            r.wpts[1].lat = 0.0; r.wpts[1].lon = 1.0; r.wpts[1].id = "BBB";
            destinationPoint(0.0, 1.0, outboundDeg, 1.0,
                             r.wpts[2].lat, r.wpts[2].lon);
            r.wpts[2].id = "CCC";
            for (auto& w : r.wpts) w.posValid = true;
            r.wptCount = 3;
            r.legs.resize(2);
            r.legs[0] = RouteLeg{0, 0, 1, false};
            r.legs[1] = RouteLeg{0, 1, 2, false};
            r.legCount = 2;
            r.activeWpt = 1;
            r.activeLeg = 0;
            r.nextLeg = 1;
            return r;
        };
        auto inboundState = [](double distNm) {
            double la = 0.0, lo = 0.0;
            destinationPoint(0.0, 1.0, 270.0, distNm, la, lo);
            AircraftState s = MakeState(la, lo, 90.0);
            s.gsKts = 250.0;
            return s;
        };

        CdiInput cdi;
        Config capped = c;
        capped.lnavTurnShallowLeadFactor = 1.0;
        Config uncapped = c;
        uncapped.lnavTurnShallowLeadFactor = 0.0;

        const RouteSnapshot r30 = cornerRoute(60.0);   // 090 -> 060, 30 deg left
        Guidance gCap, gOld;
        const LnavResult lnCap =
            gCap.computeLnav(inboundState(1.8), r30, cdi, capped);
        const LnavResult lnOld =
            gOld.computeLnav(inboundState(1.8), r30, cdi, uncapped);
        CHECK(lnOld.turnZone == 1,
              "uncapped shallow corner opens the turn zone early");
        CHECK(lnCap.turnZone == 0,
              "shallow lead is capped at the tangent distance");

        const RouteSnapshot r90 = cornerRoute(0.0);    // 090 -> 000, 90 deg left
        Guidance g90;
        const LnavResult ln90 =
            g90.computeLnav(inboundState(1.8), r90, cdi, capped);
        CHECK(ln90.turnZone == 1, "90 deg corner keeps its full roll-in lead");
    }

    // --- Segmented mid-arc kTrack (live NJ112 2026-12-10 S-turn) ------------
    // The roll-in lead leaves the aircraft 13-19 deg ahead of the tangent at
    // arc entry; the full gain commands a reverse bank there.  Low entry gain,
    // smooth blend to the configured main gain by ~44 % of the arc.
    {
        CHECK_NEAR(FdTurnBankKTrackAt(0.5, 1.4, 0.0, 90.0), 0.5, 1e-9,
                   "entry gain at the start of the arc");
        CHECK_NEAR(FdTurnBankKTrackAt(0.5, 1.4, 20.0, 90.0), 0.5, 0.01,
                   "entry gain through the first ~22 %");
        const double mid = FdTurnBankKTrackAt(0.5, 1.4, 30.0, 90.0);
        CHECK(mid > 0.8 && mid < 1.1, "smooth blend in the middle");
        CHECK_NEAR(FdTurnBankKTrackAt(0.5, 1.4, 40.0, 90.0), 1.4, 1e-9,
                   "full gain after the blend");
        CHECK_NEAR(FdTurnBankKTrackAt(0.5, 1.4, 10.0, 0.0), 1.4, 1e-9,
                   "no turn total: keep the main gain");
    }

    // --- Tight-corner lead bank cap (live NJ112 2026-12-11) -----------------
    // 90.2 deg at 1.5 NM radius: the full lead bank pre-turned the aircraft
    // 24 deg before the arc, then the mid-arc gain flattened the bank to 6.5.
    // Cap the lead bank at 12 for tight 90 deg corners; wide/high-speed and
    // shallow corners stay unchanged.
    {
        CHECK_NEAR(FdTurnTightLeadBankDeg(22.0, 1.5, 90.0, 1.8, 12.0), 12.0,
                   1e-9, "tight 90 deg corner caps the lead bank at 12");
        CHECK_NEAR(FdTurnTightLeadBankDeg(-22.0, 1.5, 90.0, 1.8, 12.0), -12.0,
                   1e-9, "the cap preserves the left-turn sign");
        CHECK_NEAR(FdTurnTightLeadBankDeg(22.0, 3.0, 90.0, 1.8, 12.0), 22.0,
                   1e-9, "wide/high-speed 90 deg corner keeps the full lead bank");
        CHECK_NEAR(FdTurnTightLeadBankDeg(22.0, 1.5, 30.0, 1.8, 12.0), 22.0,
                   1e-9, "shallow corner is not capped by this rule");
        CHECK_NEAR(FdTurnTightLeadBankDeg(22.0, 1.5, 90.0, 1.8, 0.0), 22.0,
                   1e-9, "tight_lead_bank=0 disables the cap");
        CHECK_NEAR(FdTurnTightLeadBankDeg(10.0, 1.5, 90.0, 1.8, 12.0), 10.0,
                   1e-9, "a lead bank already below the cap is untouched");
    }

    // --- Shallow corner banked like a real turn (live 2026-12-03 06:4x, AND) --
    // A 3.4 deg course change was flown with the full 22 deg arc bank: the FD
    // asked for +19 deg, the wings reached +15, the track swung 59.3 -> 66.1
    // (6.8 deg for a 3.4 deg corner) and then had to bank -5 to come back.
    // The planned radius comes from the bank limit, so the corner size has to
    // scale the bank.
    {
        CHECK_NEAR(FdTurnArcBankScale(3.4), 0.15, 1e-9,
                   "a 3.4 deg corner gets the floor bank, not the turn bank");
        CHECK_NEAR(FdTurnArcBankScale(12.5), 0.5, 1e-9, "half of the full-bank turn");
        CHECK_NEAR(FdTurnArcBankScale(25.0), 1.0, 1e-9, "25 deg earns the full bank");
        CHECK_NEAR(FdTurnArcBankScale(58.8), 1.0, 1e-9, "a real turn is unaffected");
        CHECK_NEAR(FdTurnArcBankScale(std::nan("")), 1.0, 1e-9,
                   "no turn angle: leave the planned bank alone");

        Config c = cfg;
        c.lnavTurnMode = 1.0;
        c.lnavTurnBankDeg = 22.0;
        c.lnavTurnBankHighDeg = 22.0;
        c.lnavTurnLeadFactor = 1.0;
        c.lnavBankRateDegPerSec = 3.0;

        // 090 -> 093.4 at BBB.
        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.wpts.resize(3);
        r.wpts[0].lat = 0.0;      r.wpts[0].lon = 0.0;   r.wpts[0].id = "AAA";
        r.wpts[1].lat = 0.0;      r.wpts[1].lon = 1.0;   r.wpts[1].id = "BBB";
        r.wpts[2].lat = -0.0237;  r.wpts[2].lon = 1.399; r.wpts[2].id = "CCC";
        for (auto& w : r.wpts) w.posValid = true;
        r.wptCount = 3;
        r.legs.resize(2);
        r.legs[0] = RouteLeg{0, 0, 1, false};
        r.legs[1] = RouteLeg{0, 1, 2, false};
        r.legCount = 2;
        r.activeWpt = 1;
        r.activeLeg = 0;
        r.nextLeg = 1;

        CdiInput cdi;
        Guidance g;
        // 0.2 NM short of BBB, on the inbound course: inside the turn zone.
        LnavResult ln = g.computeLnav(MakeState(0.0, 1.0 - 0.2 / 60.04, 90.0), r, cdi, c);
        CHECK_NEAR(ln.turnArcTotalDeg, 3.4, 0.6, "3.4 deg corner");
        CHECK(ln.flybyArcActive, "the arc still runs for a shallow corner");
        CHECK_NEAR(ln.turnBankDeg, 22.0 * 0.15, 0.8,
                   "shallow corner: floor bank instead of the full 22 deg");
        CHECK(std::abs(ln.desiredCourseMagDeg - 90.0) < 6.0,
              "no big course command for a 3.4 deg bend");
    }

    // --- A bad index must not start a turn early (live ZSPD 16R, 2026-12-03
    // 19:5x, +seqguard) ----------------------------------------------------
    // SS303 is a 75 deg right turn (288 -> 3.8).  The index had already moved
    // to the SS303 -> SS304 leg while the aircraft was still on 288, seven
    // miles before the fix: `base` became 3.8, the straight-leg law flew a
    // 60 deg intercept, the corner was never flown and the aircraft rolled out
    // six miles east of the route.  The geometric guard has to refuse the leg
    // the index asked for and keep flying the corner.
    {
        Config c = cfg;
        c.lnavTurnMode = 1.0;
        // The latch is the first responder; the guard has to hold the corner
        // even with it switched off, because that is the case a bad index
        // creates (the latch needs legStillAhead, which is exactly what the
        // renumbering can confuse).
        c.lnavTurnLatch = false;
        c.lnavTurnBankDeg = 22.0;
        c.lnavTurnBankHighDeg = 22.0;
        c.lnavTurnLeadFactor = 1.0;
        c.lnavBankRateDegPerSec = 3.0;

        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.wpts.resize(3);
        r.wpts[0].id = "PD307"; r.wpts[0].lat = 31.006666; r.wpts[0].lon = 121.473610;
        r.wpts[1].id = "SS303"; r.wpts[1].lat = 31.070278; r.wpts[1].lon = 121.125832;
        r.wpts[2].id = "SS304"; r.wpts[2].lat = 31.156668; r.wpts[2].lon = 121.121109;
        for (auto& w : r.wpts) w.posValid = true;
        r.wptCount = 3;
        // Live layout: leg[i] ends at wpt[i], leg[0] is the single-point leg.
        r.legs.resize(3);
        r.legs[0] = RouteLeg{0, 0, 0, false};
        r.legs[1] = RouteLeg{0, 0, 1, false};
        r.legs[2] = RouteLeg{0, 1, 2, false};
        r.legCount = 3;
        r.activeWpt = 2;
        r.activeLeg = 2;      // the index has already run ahead of the aircraft
        r.nextLeg = 3;

        const double crsIn = bearingTrue(31.006666, 121.473610,
                                         31.070278, 121.125832);
        double lat7 = 0.0, lon7 = 0.0;
        destinationPoint(31.070278, 121.125832,
                         normalize360(crsIn + 180.0), 5.0, lat7, lon7);

        CdiInput cdi;
        Guidance g;
        LnavResult ln = g.computeLnav(MakeState(lat7, lon7, 288.6), r, cdi, c);
        CHECK(ln.refusedLeg == 2, "the leg the index asked for is refused");
        CHECK_NEAR(ln.refusedStartNm, 5.0, 0.6,
                   "its start fix really is five miles ahead");
        CHECK_NEAR(ln.baseCourseMagDeg, crsIn, 1.5,
                   "steering the corner's inbound course, not the outbound");
        CHECK(ln.turnArcTotalDeg > 70.0 && ln.turnArcTotalDeg < 80.0,
              "the 75 deg corner is armed instead of being skipped");

        // Same geometry with the index on the right leg: nothing to refuse.
        Guidance g2;
        RouteSnapshot r2 = r;
        r2.activeWpt = 1;
        r2.activeLeg = 1;
        r2.nextLeg = 2;
        LnavResult ln2 = g2.computeLnav(MakeState(lat7, lon7, 288.6), r2, cdi, c);
        CHECK(ln2.refusedLeg == -1, "a correct index is not refused");
        CHECK_NEAR(ln2.baseCourseMagDeg, crsIn, 1.5, "still the inbound course");
    }

    // --- Steering stuck on a finished corner (live ZSHC SUPA8D, 2026-12-02
    // 21:2x, +fdturn3) -----------------------------------------------------
    // The reader advanced to HC307 while the aircraft was rolling out of the
    // HC604 turn, but every frame kept steering leg 1 with the course frozen at
    // the roll-out value: no turn at HC307 either.  A CDU rescan during the
    // turn had re-projected the pseudo-fix (500) 17 NM BEYOND HC604, so leg 1
    // ((500) -> HC604) pointed backwards and the sticky latch read it as
    // "still ahead" forever.
    {
        Config c = cfg;
        c.lnavTurnLatch = true;
        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.wpts.resize(4);
        r.wpts[0].id = "(500)";
        r.wpts[1].id = "HC604";
        r.wpts[1].lat = 30.073889;  r.wpts[1].lon = 120.229164;
        r.wpts[2].id = "HC307";
        r.wpts[2].lat = 29.996111;  r.wpts[2].lon = 120.275002;
        r.wpts[3].id = "HC306";
        r.wpts[3].lat = 30.125834;  r.wpts[3].lon = 120.566391;
        r.wpts[0].synthetic = true;
        for (auto& w : r.wpts) w.posValid = true;
        r.legs.resize(4);
        r.legs[0] = RouteLeg{0, 0, 0, false};
        r.legs[1] = RouteLeg{0, 0, 1, false};
        r.legs[2] = RouteLeg{0, 1, 2, false};
        r.legs[3] = RouteLeg{0, 2, 3, false};
        r.wptCount = 4;
        r.legCount = 4;
        r.activeWpt = 2;
        r.activeLeg = 2;
        r.nextLeg = 3;

        // 3 NM down the outbound HC604 -> HC307, as in the log.
        const double crsOut = bearingTrue(r.wpts[1].lat, r.wpts[1].lon,
                                          r.wpts[2].lat, r.wpts[2].lon);
        double pLat = 0.0, pLon = 0.0;
        destinationPoint(r.wpts[1].lat, r.wpts[1].lon, crsOut, 3.0, pLat, pLon);
        AircraftState s = MakeState(pLat, pLon, crsOut);
        CdiInput cdi;
        cdi.valid = true;
        cdi.courseMagDeg = crsOut;
        cdi.distanceNm = 2.3;

        // The broken case: (500) re-projected beyond HC604 (log line 479).
        r.wpts[0].lat = 29.897869;  r.wpts[0].lon = 119.960303;
        Guidance g;
        LnavResult ln;
        for (int i = 0; i < 5; ++i) ln = g.computeLnav(s, r, cdi, c);
        CHECK(ln.activeLeg == 2 && ln.nextLeg == 3,
              "a leg that starts on a misplaced pseudo-fix never latches");
        CHECK_NEAR(ln.baseCourseMagDeg, crsOut, 1.0,
                    "steering follows the HC604 -> HC307 leg the reader activated");

        // Control: the same state further down the leg, still on leg 2.
        destinationPoint(r.wpts[1].lat, r.wpts[1].lon, crsOut, 4.8, pLat, pLon);
        ln = g.computeLnav(MakeState(pLat, pLon, crsOut), r, cdi, c);
        CHECK(ln.activeLeg == 2, "no late latch onto the finished leg");

        // Control: with (500) where it belongs (before HC604, log line 290)
        // nothing latches either: the leg is behind the aircraft.
        Guidance g2;
        r.wpts[0].lat = 30.209503;  r.wpts[0].lon = 120.388770;
        destinationPoint(r.wpts[1].lat, r.wpts[1].lon, crsOut, 3.0, pLat, pLon);
        ln = g2.computeLnav(MakeState(pLat, pLon, crsOut), r, cdi, c);
        CHECK(ln.activeLeg == 2, "a passed leg with a correct start does not latch");
    }

    // --- A re-projected synthetic DER must not flip a held corner -----------
    // (live ZSHC RWY24 SUPAR8D, 2026-12-04 18:3x, +shortleg log L454/L488)
    // DER24 is a dynamic runway-end pseudo-fix: cdu_reader rebuilds its
    // position from the CDU remaining distance and flags it synthetic.  While
    // it sat collapsed on HC601 the DER24->HC601 leg was a short leg flown as
    // ROUTE/SYNTH with the inbound frozen at the CDI course 249.2M, and the
    // 89.8 deg left corner at HC601 was held across the FMS sequence.  A CDU
    // rescan then re-projected DER24 7.9 NM south-west (behind the aircraft):
    // the leg became "long enough" and non-placeholder, so the real geometry
    // took over - inbound 51.8M, the corner flipped to a 107.6 deg RIGHT turn,
    // tb -22 -> +22, rerr +0.25 -> +0.78, xtk ran to +4.96 and NAV UNABLE RNP
    // (ANP 2.09) fired mid-turn.  A synthetic start has no trustworthy
    // geometry: the leg must stay on the frozen synthetic inbound, and the
    // corner must release on the outbound course, not on the drifting line.
    {
        Config c = cfg;
        c.lnavTurnMode = 1.0;          // FD-led path turn, as the live flight
        c.lnavTurnLatch = true;
        c.lnavTurnBankDeg = 22.0;
        c.lnavTurnBankHighDeg = 22.0;
        c.lnavTurnLeadFactor = 1.0;

        RouteSnapshot r;
        r.valid = true;
        r.sourceRoute = true;
        r.wpts.resize(4);
        r.wpts[0].id = "DER24";
        r.wpts[0].synthetic = true;
        r.wpts[1].id = "HC601"; r.wpts[1].lat = 30.141390; r.wpts[1].lon = 120.190834;
        r.wpts[2].id = "HC307"; r.wpts[2].lat = 29.996111; r.wpts[2].lon = 120.275002;
        r.wpts[3].id = "HC306"; r.wpts[3].lat = 30.125834; r.wpts[3].lon = 120.566391;
        // DER24 collapsed onto HC601 (log L291): a short leg -> synthetic inbound.
        r.wpts[0].lat = 30.142234; r.wpts[0].lon = 120.190518;
        for (auto& w : r.wpts) w.posValid = true;
        r.legs.resize(4);
        r.legs[0] = RouteLeg{0, 0, 0, false};
        r.legs[1] = RouteLeg{0, 0, 1, false};
        r.legs[2] = RouteLeg{0, 1, 2, false};
        r.legs[3] = RouteLeg{0, 2, 3, false};
        r.wptCount = 4;
        r.legCount = 4;
        r.activeWpt = 1;
        r.activeLeg = 1;
        r.nextLeg = 2;

        // Inbound course = the CDI course the FMS flies (airport -> HC601).
        const double crsIn = bearingTrue(30.238218, 120.408303,
                                         30.141390, 120.190834);
        const double crsOut = bearingTrue(r.wpts[1].lat, r.wpts[1].lon,
                                          r.wpts[2].lat, r.wpts[2].lon);
        const double delta = normalize180(crsOut - crsIn);   // ~ -89 deg (left)
        const double R = turnRadiusNm(400.0, flyByBankDeg(c, 400.0)) *
                         c.lnavTurnLeadFactor;
        const double tangent =
            clampd(R * std::tan(deg2rad(std::abs(delta) * 0.5)), 0.3, 20.0);
        double tLat = 0.0, tLon = 0.0;
        destinationPoint(r.wpts[1].lat, r.wpts[1].lon,
                         normalize360(crsIn + 180.0), tangent, tLat, tLon);

        CdiInput cdi;
        cdi.valid = true;
        cdi.courseMagDeg = crsIn;
        cdi.distanceNm = 8.0;

        Guidance g;
        // Phase A: inbound, before the corner.  Establishes the synthetic
        // inbound on leg 1 at the CDI course.
        double pLat = 0.0, pLon = 0.0;
        destinationPoint(r.wpts[1].lat, r.wpts[1].lon,
                         normalize360(crsIn + 180.0), 8.0, pLat, pLon);
        LnavResult ln = g.computeLnav(MakeState(pLat, pLon, crsIn), r, cdi, c);
        CHECK(ln.source == "ROUTE/SYNTH", "collapsed DER24 flies a synthetic inbound");
        CHECK_NEAR(ln.baseCourseMagDeg, crsIn, 1.0, "inbound is the CDI course");

        // Phase B: reach the tangent point -> the corner freezes the inbound
        // and arms the turn hold.
        cdi.distanceNm = tangent;
        ln = g.computeLnav(MakeState(tLat, tLon, crsIn), r, cdi, c);
        CHECK(ln.turnZone == 1, "corner has begun at the tangent point");
        CHECK(ln.flybyArcActive, "fly-by arc owns the corner");

        // Phase C: the FMS sequences to leg 2 AND a rescan re-projects DER24
        // 7.9 NM behind the aircraft (log L454).  The held corner must keep
        // its frozen inbound and its left turn.
        r.activeWpt = 2;
        r.activeLeg = 2;
        r.nextLeg = 3;
        r.wpts[0].lat = 30.050237; r.wpts[0].lon = 120.082634;
        cdi.courseMagDeg = crsOut;
        cdi.distanceNm = 10.0;
        for (int i = 0; i < 5; ++i)
            ln = g.computeLnav(MakeState(tLat, tLon, crsIn), r, cdi, c);
        CHECK(ln.activeLeg == 1 && ln.nextLeg == 2,
              "the corner is still held across the sequence");
        CHECK(ln.source == "ROUTE/SYNTH",
              "a re-projected synthetic start keeps the synthetic inbound");
        CHECK_NEAR(ln.baseCourseMagDeg, crsIn, 1.5,
                   "inbound stays frozen, not the drifting DER24 bearing");
        CHECK(ln.turnArcTotalDeg > 80.0 && ln.turnArcTotalDeg < 100.0,
              "the ~89 deg left corner is kept, not flipped to 107 deg");
        CHECK(ln.turnBankDeg < 0.0, "still a LEFT turn (tb < 0)");
        CHECK(!ln.rnpUnable && ln.anpNm < 1.0,
              "no NAV UNABLE RNP off the re-projected geometry");

        // Phase D: wings level on the outbound -> the corner must release.
        // The drifting DER24 line still reads "ahead", so without the
        // synthetic guard the latch would keep steering the finished corner.
        destinationPoint(r.wpts[1].lat, r.wpts[1].lon, crsOut, 2.0, pLat, pLon);
        cdi.distanceNm = 8.0;
        for (int i = 0; i < 5; ++i)
            ln = g.computeLnav(MakeState(pLat, pLon, crsOut), r, cdi, c);
        CHECK(ln.activeLeg == 2,
              "the corner releases on the outbound, not on the drifting line");
    }

    // --- CDI cross-track is only borrowed while the CDI is on this leg ------
    // Same flight, same corner.  The FMS sequenced at its turn-initiation
    // point 1.7 NM before HC604; from then on the CDI deviation is measured
    // from the NEXT leg's line and read -2.15 NM with the aircraft on its
    // inbound.  Taken raw on a synthetic-inbound leg it became a phantom
    // cross-track: the planned circle moved 2 NM and the desired course slewed
    // 2 deg/s to the roll-out clamp at 25 deg bank (NAV UNABLE RNP 3.24).
    {
        // Single-point leg 0 on F = (0, 0) with synthetic inbound 090; next
        // leg F -> G (0.5, 0) is 000: a 90 deg left corner at F.  The aircraft
        // runs in along the equator, i.e. exactly on the inbound line.
        RouteSnapshot r = MakeCduRoute();
        r.wpts[0].lat = 0.0;  r.wpts[0].lon = 0.0;      // F
        r.wpts[1].lat = 0.5;  r.wpts[1].lon = 0.0;      // G
        r.wpts[2].lat = 1.0;  r.wpts[2].lon = 0.0;
        const double R = turnRadiusNm(400.0, flyByBankDeg(cfg, 400.0));
        const double Rdeg = R / 60.04;
        const double cLat = Rdeg, cLon = -Rdeg;         // centre: north of the tangent point
        CdiInput cdi;
        cdi.valid = true;
        cdi.xtkValid = true;
        cdi.courseMagDeg = 90.0;                        // FMS on this leg
        cdi.distanceNm = 6.0;
        cdi.xtkNm = 0.30;                               // CDI: 0.3 NM off this leg

        Guidance g;
        LnavResult ln = g.computeLnav(MakeState(0.0, -Rdeg - 0.06, 90.0), r, cdi, cfg);
        CHECK(ln.turnZone == 0 && ln.source == "ROUTE/SYNTH",
              "single-point leg on its inbound, before the corner");
        CHECK_NEAR(std::abs(ln.xtkNm), 0.30, 0.05,
                   "CDI cross-track is used while the CDI is on this leg");

        // 20 deg into the planned arc, exactly on the circle.
        double pLat = 0.0, pLon = 0.0;
        destinationPoint(cLat, cLon, 180.0 - 20.0, R, pLat, pLon);
        AircraftState mid = MakeState(pLat, pLon, 70.0);
        ln = g.computeLnav(mid, r, cdi, cfg);
        CHECK(ln.turnZone == 1, "corner has begun");
        CHECK(std::abs(ln.turnArcDeg - 20.0) < 3.0,
              "control: on the planned circle the arc progress is geometric");
        CHECK(std::abs(ln.turnRadialErrNm) < 0.2, "control: on the planned circle");

        // As in the flight: the aircraft is in the corner with the CDI still
        // on this leg (the inbound is now frozen), THEN the FMS sequences.
        Guidance g2;
        ln = g2.computeLnav(MakeState(0.0, -Rdeg - 0.06, 90.0), r, cdi, cfg);
        ln = g2.computeLnav(MakeState(0.0, -Rdeg + 0.01, 90.0), r, cdi, cfg);
        CHECK(ln.turnZone == 1, "corner has begun before the FMS sequences");
        CHECK_NEAR(ln.baseCourseMagDeg, 90.0, 0.5, "inbound still this leg's");
        cdi.courseMagDeg = 0.0;
        cdi.xtkNm = 2.15;
        // Still on the inbound at the tangent point (arc = 0): this is where
        // the flight raised NAV UNABLE RNP 3.24 off the phantom cross-track.
        AircraftState atTangent = MakeState(0.0, -Rdeg + 0.01, 90.0);
        bool noAlert = true;
        for (int i = 0; i < 40; ++i) {
            ln = g2.computeLnav(atTangent, r, cdi, cfg);
            noAlert = noAlert && !ln.rnpUnable;
        }
        CHECK(ln.source == "ROUTE/SYNTH", "a CDI on the next leg does not drop the leg");
        CHECK_NEAR(ln.baseCourseMagDeg, 90.0, 0.5, "frozen inbound does not rotate");
        CHECK(std::abs(ln.xtkNm) < 0.3,
              "a CDI that has moved to the next leg lends no cross-track");
        CHECK(noAlert && ln.anpNm < 1.0, "no NAV UNABLE RNP off the phantom cross-track");
        // Mid-arc the same: the aircraft on its circle, reference its tangent.
        ln = g2.computeLnav(mid, r, cdi, cfg);
        CHECK(std::abs(ln.turnArcDeg - 20.0) < 3.0 &&
                  std::abs(ln.turnRadialErrNm) < 0.2,
              "arc progress and radial error stay geometric mid-arc");
        CHECK(std::abs(normalize180(ln.desiredCourseMagDeg - 70.0)) < 12.0,
              "mid-arc reference is the arc tangent");

        // Control: a matching CDI keeps lending its cross-track.
        Guidance g3;
        cdi.courseMagDeg = 90.0;
        cdi.xtkNm = 0.45;
        ln = g3.computeLnav(MakeState(0.0, -Rdeg - 0.06, 90.0), r, cdi, cfg);
        CHECK_NEAR(std::abs(ln.xtkNm), 0.45, 0.05,
                   "a matching CDI keeps lending its cross-track");
    }

    // --- Navdata cycle display (cycle_info.txt) ---------------------------
    {
        const NavdataCycleInfo c = ParseNavdataCycleInfo(
            "AIRAC cycle    : 2612\r\nVersion        : 1\r\n"
            "Valid (from/to): 26/NOV/2026 - 23/DEC/2026\r\n");
        CHECK(c.cycle == "2612", "AIRAC cycle parsed from cycle_info.txt");
        CHECK(c.valid == "26/NOV/2026 - 23/DEC/2026",
              "validity period parsed and trimmed");
        CHECK(ParseNavdataCycleInfo("no cycle here").cycle.empty(),
              "missing cycle info stays empty");
        CHECK(ParseNavdataCycleInfo("Valid for AIRAC cycle 2613").cycle == "2613",
              "falls back to the validity line's cycle");
    }

    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
