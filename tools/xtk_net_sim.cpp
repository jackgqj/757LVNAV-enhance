// Closed-loop check of the 1.2.68 straight-leg cross-track safety net.
//
// It links the SHIPPING guidance/bank code (not a re-implementation): every
// frame calls Guidance::computeLnav with the real route geometry and a CDI that
// reads "on course" (dot 0), which is what the plugin saw on 12-04 17:4x after
// the route reload.  The bank law is the same one plugin.cpp uses on a straight
// leg, plus the FF757 response measured in the sim (bar 3 deg/s, wings 0.2 deg/s
// per degree of bar-wing gap).
//
// Build/run (from the repo root):
//   g++ -std=c++17 -O2 -Isrc tools/xtk_net_sim.cpp src/guidance.cpp \
//       src/bank_controller.cpp src/config.cpp -o build/xtk_net_sim.exe
//   ./build/xtk_net_sim.exe [path/to/757LVNAVPlus.cfg]

#include "bank_controller.h"
#include "config.h"
#include "geo.h"
#include "guidance.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace lvnv;

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kDt = 0.05;          // 20 Hz, one X-Plane frame
constexpr double kG = 9.80665;

RouteSnapshot MakeRoute() {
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
    r.wpts[2].lat = 1.0;
    r.wpts[2].lon = 1.0;
    r.wpts[2].id = "CCC";
    for (auto& w : r.wpts) w.posValid = true;

    r.legs.resize(2);
    r.legs[0] = RouteLeg{0, 0, 1, false};
    r.legs[1] = RouteLeg{0, 1, 2, false};
    return r;
}

// Two collinear legs: no corner, so the net has to finish the capture on its
// own and release without a step.
RouteSnapshot MakeStraightRoute() {
    RouteSnapshot r = MakeRoute();
    r.wpts[2].lat = 0.0;
    r.wpts[2].lon = 2.0;
    r.legs[1] = RouteLeg{0, 1, 2, false};
    return r;
}

struct Result {
    double peakBankCmd = 0.0;     // largest |bankCmd| seen
    double tSat = -1.0;           // first time |bankCmd| >= 24.5 deg
    double bankAtRelease = 0.0;   // bank when |xtk| fell back under 1 NM
    double xtkAtEnd = 0.0;
    double xtkMin = 1e9;
    double tCapture = -1.0;       // first time |xtk| <= 0.05 NM
    int reversals = 0;            // |bankCmd| > 10 deg sign flips
    bool netAtEnd = false;
};

Result runCase(const char* title, const Config& cfg, double offsetNm,
               double gsKts, double startDistNm, bool verbose,
               bool straightRoute = false) {
    RouteSnapshot route = straightRoute ? MakeStraightRoute() : MakeRoute();
    Guidance guidance;

    const double courseTrue = 90.0;  // AAA -> BBB
    AircraftState s{};
    s.valid = true;
    s.onGround = false;
    s.apEngaged = true;
    s.lnavOverride = true;
    s.lnavModeDetected = true;
    s.lat = -offsetNm / 60.0;        // south of an eastbound leg = right of course
    s.lon = 1.0 - startDistNm / 60.0;
    s.trackTrueDeg = courseTrue;
    s.magVarDeg = 0.0;
    s.gsKts = gsKts;
    s.iasKts = gsKts * 0.82;
    s.altFt = 8000.0;

    CdiInput cdi;                     // healthy CDI, but dot 0: "you are on course"
    cdi.valid = true;
    cdi.xtkValid = true;
    cdi.courseMagDeg = courseTrue;
    cdi.distanceNm = startDistNm;
    cdi.xtkNm = 0.0;
    cdi.fromTo = 1;

    double bank = 0.0;                // actual roll attitude
    double bar = 0.0;                 // FD bar / roll target the AP follows
    double track = courseTrue;

    Result res;
    double lastNetBank = 0.0;
    if (verbose) {
        std::printf("\n== %s  (offset %.2f NM, %.0f kt, %.1f NM to the fix, "
                    "xtk_control=%d)\n", title, offsetNm, gsKts, startDistNm,
                    cfg.lnavXtkControlEnable > 0.0 ? 1 : 0);
        std::printf("%5s %8s %8s %8s %9s %8s %8s\n",
                    "t", "xtk", "desired", "track", "bankCmd", "bar", "bank");
    }

    bool released = false;
    for (int step = 0; step < 20 * 240; ++step) {
        const double t = step * kDt;

        // --- the plugin's straight-leg chain, identical to plugin.cpp ---
        const LnavResult ln = guidance.computeLnav(s, route, cdi, cfg);
        const double xtk = ln.xtkNm;
        const double xtkForBank =
            ControlXtkNm(xtk, cfg.lnavXtkControlEnable > 0.0, ln.xtkSafetyNetActive);
        const double trackErr = normalize180(ln.desiredCourseMagDeg - track);
        double bankCmd = ComputeBankCommandDeg(
            ln.desiredCourseMagDeg, track, xtkForBank, ln.distanceNm,
            cfg.lnavBankKTrack, cfg.lnavBankKXtk, cfg.lnavBankMaxDeg);
        const double convergeBias =
            normalize180(ln.desiredCourseMagDeg - ln.baseCourseMagDeg);
        if (BankDeadbandApplies(trackErr, convergeBias, cfg.lnavBankDeadbandDeg) &&
            std::abs(xtkForBank) < cfg.lnavBankDeadbandNm) {
            bankCmd = 0.0;
        }

        // A bank reversal inside the run is the signature of the net chattering
        // on and off at the release threshold; count the sign flips above 10 deg.
        if (std::abs(bankCmd) > 10.0 && std::abs(lastNetBank) > 10.0 &&
            bankCmd * lastNetBank < 0.0) {
            ++res.reversals;
        }
        lastNetBank = bankCmd;
        res.peakBankCmd = std::max(res.peakBankCmd, std::abs(bankCmd));
        if (res.tSat < 0.0 && std::abs(bankCmd) >= 24.5) res.tSat = t;
        if (res.tCapture < 0.0 && std::abs(xtk) <= 0.05) res.tCapture = t;
        res.xtkMin = std::min(res.xtkMin, std::abs(xtk));
        res.xtkAtEnd = xtk;
        res.netAtEnd = ln.xtkSafetyNetActive;

        // Once the net lets go (|xtk| back under 1 NM) the command must not
        // snap to zero: note what the wings looked like at that instant.
        if (!released && std::abs(xtkForBank) < 1e-9 && std::abs(xtk) < 1.0) {
            released = true;
            res.bankAtRelease = bank;
        }

        if (verbose && (step % 20 == 0 || (step < 60 && step % 5 == 0))) {
            std::printf("%5.1f %+8.2f %+8.1f %+8.1f %+9.1f %+8.1f %+8.1f\n",
                        t, xtk, ln.desiredCourseMagDeg, track, bankCmd, bar, bank);
        }

        // --- FF757 roll response: bar 3 deg/s, wings 0.2 deg/s per deg gap ---
        const double barGap = bankCmd - bar;
        const double barStep = std::min(std::abs(barGap),
                                        cfg.lnavBankRateDegPerSec * kDt);
        bar += (barGap >= 0.0 ? barStep : -barStep);

        const double wingGap = bar - bank;
        const double wingRate = std::min(3.0, 0.2 * std::abs(wingGap));
        const double wingStep = std::min(std::abs(wingGap), wingRate * kDt);
        bank += (wingGap >= 0.0 ? wingStep : -wingStep);

        // --- kinematics ---
        const double turnRateDegPerSec =
            180.0 / kPi * (kG * std::tan(bank * kPi / 180.0)) /
            (gsKts * 0.514444);
        track = normalize360(track + turnRateDegPerSec * kDt);

        const double nmPerSec = gsKts / 3600.0 * kDt;
        s.lat += nmPerSec * std::cos(track * kPi / 180.0) / 60.0;
        s.lon += nmPerSec * std::sin(track * kPi / 180.0) /
                 (60.0 * std::cos(s.lat * kPi / 180.0));
        s.trackTrueDeg = track;
        cdi.distanceNm = distanceNm(s.lat, s.lon, 0.0, 1.0);

        if (t > 60.0 && std::abs(xtk) < 0.02) break;
    }
    return res;
}

} // namespace

int main(int argc, char** argv) {
    Config cfg;
    const char* path = argc > 1 ? argv[1]
                                : "E:/SteamLibrary/steamapps/common/X-Plane 12/"
                                  "Output/preferences/757LVNAVPlus.cfg";
    if (cfg.load(path)) {
        std::printf("cfg: %s\n", path);
    } else {
        std::printf("cfg: %s not readable, using built-in defaults\n", path);
    }
    std::printf("k_track=%.2f k_xtk=%.2f max_bank=%.0f rate=%.0f "
                "deadband=%.1fdeg/%.2fNM xtk_control=%d\n",
                cfg.lnavBankKTrack, cfg.lnavBankKXtk, cfg.lnavBankMaxDeg,
                cfg.lnavBankRateDegPerSec, cfg.lnavBankDeadbandDeg,
                cfg.lnavBankDeadbandNm, cfg.lnavXtkControlEnable > 0.0 ? 1 : 0);

    // The live failure: 3.5 NM right of course, CDI reading on-course.
    Result a = runCase("3.5 NM off, CDI dead-centre", cfg, 3.5, 250.0, 8.9, true);
    std::printf("-> peak |bankCmd| %.1f deg, saturated at %.1f s, "
                "min |xtk| %.2f NM, end xtk %+.2f NM\n",
                a.peakBankCmd, a.tSat, a.xtkMin, a.xtkAtEnd);
    std::printf("   bank when the net released: %+.1f deg\n", a.bankAtRelease);

    // Just past the gate and just below it: the boundary must be sharp but the
    // aircraft below it must NOT be pulled back by an unintended command.
    Result b = runCase("1.20 NM off, CDI dead-centre", cfg, 1.20, 250.0, 30.0, false);
    std::printf("\n1.20 NM: peak |bankCmd| %.1f deg (sat at %.1f s), "
                "min |xtk| %.2f NM, end %+.2f NM\n",
                b.peakBankCmd, b.tSat, b.xtkMin, b.xtkAtEnd);
    Result c = runCase("0.80 NM off, CDI dead-centre", cfg, 0.80, 250.0, 30.0, false);
    std::printf("0.80 NM: peak |bankCmd| %.1f deg, end xtk %+.2f NM "
                "(must stay out: the net must not engage)\n",
                c.peakBankCmd, c.xtkAtEnd);

    // Long straight leg: the net has to fly the whole capture and let go.
    Result d = runCase("2.0 NM off, straight leg, CDI dead-centre", cfg,
                       2.0, 250.0, 45.0, true, true);
    if (d.tCapture >= 0.0) {
        std::printf("\n2.0 NM straight leg: peak |bankCmd| %.1f deg, inside "
                    "0.05 NM at %.1f s, end xtk %+.2f NM, %d reversals, "
                    "net held %d\n",
                    d.peakBankCmd, d.tCapture, d.xtkAtEnd, d.reversals,
                    d.netAtEnd ? 1 : 0);
    } else {
        std::printf("\n2.0 NM straight leg: peak |bankCmd| %.1f deg, closed to "
                    "%+.2f NM by 240 s, %d reversals, net held %d\n",
                    d.peakBankCmd, d.xtkAtEnd, d.reversals,
                    d.netAtEnd ? 1 : 0);
    }
    return 0;
}
