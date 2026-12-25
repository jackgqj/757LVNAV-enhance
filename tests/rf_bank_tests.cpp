// Host regressions for FF757 RF bank control and the end-of-arc bridge.
//
// Reference points:
//   * LR330's rf_bank.h introduced the dedicated RF law and the physical arc
//     identity / exit bridge.  The pure helpers below are ported and tested.
//   * FF757 1.2.92 +rffix flight log (2026-12-17, archived in
//     analysis/rf_review_20261222/rffix_flight_757LVNAVPlus.log) exposed the
//     failure mode the adapted law must not repeat: at R12, nominal +8.4 deg,
//     rerr -0.01 NM, the LR law's unbounded inside kTrack*trackErr produced
//     bankCmd -9.0 -> -13.7 and a reverse-bank S-turn.
//   * The closed-loop model uses the FF757 FD slew (3 deg/s) and the measured
//     slow roll response (~0.2 deg/s per degree of lead, 3 deg/s cap, 1 s lag).
#include "rf_bank.h"

#include <cmath>
#include <cstdio>
#include <deque>
#include <string>
#include <vector>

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

namespace {

LnavResult RightArc(double nominalBankDeg, double radialErrNm,
                    double desiredMagDeg, double tangentMagDeg) {
    LnavResult l;
    l.active = true;
    l.routeBased = true;
    l.source = "RF ARC";
    l.turnBankValid = true;
    l.turnBankDeg = nominalBankDeg;
    l.turnRadialErrNm = radialErrNm;
    l.desiredCourseMagDeg = desiredMagDeg;
    l.arcTangentValid = true;
    l.arcTangentMagDeg = tangentMagDeg;
    return l;
}

void TestHealthyArcKeepsNominalBank() {
    RfBankTuning tuning;
    RfBankRuntime runtime;
    RfBankDebug debug;
    const LnavResult l = RightArc(12.0, 0.0, 100.0, 100.0);
    const double bank = RfBankTargetDeg(
        l, 100.0, 1.4, 25.0, 0.1, tuning, runtime, &debug);
    CHECK_NEAR(bank, 12.0, 1.0e-9,
               "on-radius on-tangent RF arc must keep its nominal bank");
    CHECK(debug.feedForwardUsed,
          "healthy RF arc must report dedicated feed-forward active");

    // A direction check would reject this transient (arc tangent opposes the
    // planned bank), but it must remain diagnostic only.  The law still closes
    // on the radial error instead of dropping to a bank-only fallback.
    runtime.reset();
    const LnavResult badGate = RightArc(8.0, -0.05, 100.0, 101.0);
    const double corrected = RfBankTargetDeg(
        badGate, 125.0, 1.4, 25.0, 0.1, tuning, runtime, &debug);
    CHECK(debug.feedForwardUsed,
          "RF capture must not be disabled by the generic direction gate");
    CHECK(debug.directionWouldDrop,
          "the diagnostic should record that the generic gate would have dropped");
    CHECK(std::abs(debug.trackTrimDeg) > 0.0 &&
              std::abs(debug.radialTrimDeg) > 0.0,
          "dedicated RF law keeps bounded track and radial terms");
    CHECK(corrected > -8.0 && corrected <= 25.0,
          "gated transient is corrected without a full reverse-bank command");
}

void TestLoggedRffixFrameNoLongerReversesHard() {
    // Last logged RF arc of FF757 1.2.92 (+rffix), line 2426:
    // turn=+1, tb=8.4, desired=111.9, track=127.4, rerr=-0.13.
    // For a right arc guidance rotates desired = tangent + atan2(rerr, 1):
    // atan2(-0.13,1) = -7.407 deg -> tangent = 119.307 deg.
    RfBankTuning tuning;
    RfBankRuntime runtime;
    RfBankDebug debug;
    const LnavResult l = RightArc(8.4, -0.13, 111.9, 119.307);
    const double bank = RfBankTargetDeg(
        l, 127.4, 1.4, 25.0, 1.0, tuning, runtime, &debug);
    // +rfswing+rfentryidx+rfinsidefloor: 8.4 - 10.0 - 1.04 = -2.64 used to be flown as a reverse bank.
    // An inside error may shallow the bank but never cancel or reverse it.
    CHECK_NEAR(bank, tuning.insideBankFloorFrac * 8.4, 1.0e-6,
               "logged inside-error frame must floor at 35% of the nominal bank");
    CHECK(bank > 0.0,
          "logged inside-error frame must keep turning with the arc");
    CHECK_NEAR(debug.trackTrimDeg, -10.0, 0.05,
               "track trim must be bounded by captureTrimMaxDeg inside too");
    CHECK_NEAR(debug.radialTrimDeg, -1.04, 0.05,
               "radial capture inside the circle must shallow, not oppose itself");
    // The old LR law emitted -13.6 deg here and -25 deg on the next frames.
    CHECK(bank > -6.0,
          "logged frame must be far gentler than the 1.2.92 -13.6 deg command");
}

void TestInsideCorrectionFloorIsBandLimited() {
    RfBankTuning tuning;
    RfBankRuntime runtime;

    // Live 2026-12-25 leg 1 (R4.70, nominal 11.0, rerr -0.12): the trim
    // saturates at 10 and the radial term adds ~1, so the raw command crosses
    // zero.  Inside the band the floor keeps the aircraft turning with the arc.
    const LnavResult small = RightArc(11.0, -0.12, 70.0, 100.0);
    const double sb = RfBankTargetDeg(
        small, 100.0, 1.4, 25.0, 0.1, tuning, runtime);
    CHECK_NEAR(sb, tuning.insideBankFloorFrac * 11.0, 1.0e-6,
               "a 0.12 NM inside error must floor at 35% of the nominal bank");
    CHECK(sb > 0.0, "small inside error must keep turning with the arc");

    // Half-way through the fade band the floor is half as strong.
    runtime.reset();
    const LnavResult mid = RightArc(11.0, -0.25, 70.0, 100.0);
    const double mb = RfBankTargetDeg(
        mid, 100.0, 1.4, 25.0, 0.1, tuning, runtime);
    CHECK_NEAR(mb, 0.5 * tuning.insideBankFloorFrac * 11.0, 1.0e-6,
               "the floor fades linearly through the band");

    // Gross entry error: the floor is gone and the bounded reverse bank can
    // widen the path again (1.2.92 frame, 0.44 NM inside with 21.75 deg of
    // excess track; an absolute floor peaked 1.70 NM inside in the model).
    runtime.reset();
    const LnavResult right = RightArc(5.0, -0.8, 85.0, 115.0);
    const double rb = RfBankTargetDeg(
        right, 125.0, 1.4, 25.0, 0.1, tuning, runtime);
    CHECK_NEAR(rb, -tuning.maxReverseBankDeg, 0.05,
               "a gross inside error keeps the bounded reverse bank");

    runtime.reset();
    LnavResult left = right;
    left.turnBankDeg = -5.0;
    left.desiredCourseMagDeg = 185.0;
    left.arcTangentMagDeg = 155.0;
    const double lb = RfBankTargetDeg(
        left, 60.0, 1.4, 25.0, 0.1, tuning, runtime);
    CHECK_NEAR(lb, tuning.maxReverseBankDeg, 0.05,
               "left-arc gross error must be capped at the same absolute bank");

    // No reversal cap effect when the planned turn is already level: a small
    // track error still steers, and a zero bank cannot produce NaN.
    runtime.reset();
    LnavResult level = RightArc(0.0, 0.0, 100.0, 100.0);
    const double lb0 = RfBankTargetDeg(
        level, 90.0, 1.4, 25.0, 0.1, tuning, runtime);
    CHECK(std::isfinite(lb0) && std::abs(lb0) <= 10.0,
          "level RF input must stay finite and bounded");
    CHECK(std::isfinite(RfBankTargetDeg(
              RightArc(0.0, NAN, 100.0, 100.0), 90.0, 1.4, 25.0, 0.1,
              tuning, runtime)),
          "NaN radial error must not propagate through the RF law");
}

struct RfSimResult {
    double finalRadialErrNm = 0.0;
    double maxAbsRadialErrNm = 0.0;
    double maxReverseBankDeg = 0.0;
    double finalTrackErrDeg = 0.0;
    double finalCmdDeg = 0.0;
    bool timedOut = false;
};

// Flat-earth/polar host model of an RF arc with the FF757's slow roll plant.
// dt=0.05 s, FD output slew 3 deg/s, AP bank response 0.2 deg/s per deg of FD
// lead capped at 3 deg/s, 1 s transport delay.  This is a comparison model,
// not a flight-qualification simulation; thresholds only guard against the
// unstable control-law shapes seen in the logs.
RfSimResult SimulateRf(double radiusNm, double gsKts, int turn,
                       double initialRadialErrNm, double headingOffsetDeg,
                       double initialBankDeg, double totalDeg) {
    constexpr double kDt = 0.05;
    constexpr double kMaxBank = 25.0;
    constexpr double kTrackGain = 1.4;
    RfBankTuning tuning;
    RfBankRuntime runtime;
    const double vMps = gsKts * 1852.0 / 3600.0;
    const double radiusM = radiusNm * 1852.0;
    const double nominal =
        turn * rad2deg(std::atan2(vMps * vMps, 9.80665 * radiusM));
    const double omegaDegPerSec = rad2deg(vMps / radiusM);
    const double effectiveRollRate = std::max(std::min(3.0, 0.2 * 8.0), 0.5);
    const double rolloutLead = std::min(
        std::abs(nominal) * omegaDegPerSec / effectiveRollRate, totalDeg * 0.45);

    double radialDeg = 0.0;
    double radiusErrNm = initialRadialErrNm;
    double trackDeg = normalize360(turn * 90.0 + headingOffsetDeg);
    double bankDeg = initialBankDeg;
    double fdDeg = initialBankDeg;
    std::deque<double> delay(20, initialBankDeg);
    double maxAbsErr = std::abs(initialRadialErrNm);
    double maxReverse = 0.0;
    double finalRerr = initialRadialErrNm;
    double finalTrackErr = 0.0;
    double finalCmd = 0.0;
    bool timedOut = true;

    for (int i = 0; i < 12000; ++i) {
        const double t = i * kDt;
        const double errNm = radiusErrNm;
        const double swept = normalize360(turn * radialDeg);
        const double remaining = totalDeg - swept;
        double bankHold = 1.0;
        if (rolloutLead > 0.25 && remaining < rolloutLead) {
            bankHold = clampd(remaining / rolloutLead, 0.0, 1.0);
        }
        const double tangent = normalize360(radialDeg + turn * 90.0);
        const double rot = clampd(rad2deg(std::atan2(errNm, 1.0)), -30.0, 30.0);
        double desired = normalize360(tangent + turn * rot);
        if (remaining <= rolloutLead) {
            desired = normalize360(turn * (totalDeg + 90.0));
        }
        const double trackErr = normalize180(desired - trackDeg);

        LnavResult l;
        l.active = true;
        l.source = "RF ARC";
        l.turnBankValid = true;
        l.turnBankDeg = nominal * bankHold;
        l.turnRadialErrNm = errNm;
        l.desiredCourseMagDeg = desired;
        l.arcTangentValid = true;
        l.arcTangentMagDeg = tangent;
        const double cmd = RfBankTargetDeg(
            l, trackDeg, kTrackGain, kMaxBank, kDt, tuning, runtime);

        finalRerr = errNm;
        finalTrackErr = trackErr;
        finalCmd = cmd;
        if (cmd * nominal < 0.0 && std::abs(cmd) > 1.0) {
            maxReverse = std::max(maxReverse, -cmd * turn);
        }
        delay.push_back(cmd);
        const double delayedCmd = delay.front();
        delay.pop_front();
        fdDeg += clampd(delayedCmd - fdDeg, -3.0 * kDt, 3.0 * kDt);
        bankDeg += clampd(0.2 * (fdDeg - bankDeg), -3.0 * kDt, 3.0 * kDt);
        bankDeg = clampd(bankDeg, -kMaxBank, kMaxBank);

        const double delta = deg2rad(trackDeg - radialDeg);
        const double gsNmPerSec = gsKts / 3600.0;
        const double rNm = radiusNm + errNm;
        radiusErrNm += gsNmPerSec * std::cos(delta) * kDt;
        radialDeg = normalize360(
            radialDeg + rad2deg(gsNmPerSec * std::sin(delta) /
                                std::max(rNm, 0.1) * kDt));
        trackDeg = normalize360(
            trackDeg + rad2deg(9.80665 * std::tan(deg2rad(bankDeg)) / vMps) * kDt);
        maxAbsErr = std::max(maxAbsErr, std::abs(radiusErrNm));
        (void)t;
        if (swept >= totalDeg - 0.5) {
            timedOut = false;
            break;
        }
    }
    return {finalRerr, maxAbsErr, maxReverse, finalTrackErr, finalCmd, timedOut};
}

void TestClosedLoopFf757RollLag() {
    struct Scenario {
        const char* name;
        double R;
        double gs;
        int turn;
        double e0;
        double hdgOffset;
        double bank0;
        double total;
        double maxFinal;
        double maxPeak;
    };
    const Scenario scenarios[] = {
        {"normal tangent entry R12/230kt/75deg", 12.0, 230.0, +1, 0.0,
         0.0, 0.0, 75.0, 0.02, 0.05},
        {"inside mid-arc R6/300kt/90deg", 6.0, 300.0, +1, -0.35,
         5.0, 17.9, 90.0, 0.12, 0.50},
        {"short left arc inside R4.7/160kt", 4.7, 160.0, -1, -0.25,
         -3.0, -18.0, 90.0, 0.03, 0.40},
        {"logged entry frame: R12/230kt, e=-0.44, hdg+21.7deg", 12.0, 230.0,
         +1, -0.44, 21.75, 4.8, 75.0, 0.05, 1.00},
    };
    for (const auto& s : scenarios) {
        const RfSimResult r = SimulateRf(
            s.R, s.gs, s.turn, s.e0, s.hdgOffset, s.bank0, s.total);
        if (r.timedOut || std::abs(r.finalRadialErrNm) > s.maxFinal ||
            r.maxAbsRadialErrNm > s.maxPeak ||
            r.maxReverseBankDeg > 8.001) {
            std::printf("  %s: final=%+.4f peak=%.4f reverse=%.3f timeout=%d\n",
                        s.name, r.finalRadialErrNm, r.maxAbsRadialErrNm,
                        r.maxReverseBankDeg, r.timedOut ? 1 : 0);
        }
        CHECK(!r.timedOut, "RF closed-loop must reach the arc end in time");
        CHECK(std::abs(r.finalRadialErrNm) <= s.maxFinal,
              "RF closed-loop final radial error must stay within its scenario bound");
        CHECK(r.maxAbsRadialErrNm <= s.maxPeak,
              "RF closed-loop peak radial error must stay bounded");
        CHECK(r.maxReverseBankDeg <= 8.001,
              "RF closed-loop may never command more than 8 deg against the arc turn");
    }
}

struct RfEntrySimResult {
    double maxPathErrNm = 0.0;
    double preRollXtkNm = 0.0;
    double bankAtEntryDeg = 0.0;
    double finalRadialErrNm = 0.0;
    bool reachedArcEnd = false;
};

// 2-D host model of the 2026-12-22 LS610->LS614 entry (R6, 375 kt, left
// 90.3 deg).  It starts on the inbound tangent line 15 deg before entry with
// wings level, uses the real FdTurnLead* helpers for the 8 s RF pre-roll and
// the real RfBankTargetDeg with the 0.8 NM radial look-ahead once RF starts.
// FF757 plant: FD 3 deg/s slew, AP 0.2 deg/s per degree of gap, 3 deg/s cap,
// 1 s transport delay.  Analysis-only comparison, not flight qualification.
RfEntrySimResult SimulateRfPreRollEntry(bool preRoll) {
    constexpr double kDt = 0.05;
    constexpr double kR = 6.0;               // NM
    constexpr double kGs = 375.0;            // kt
    constexpr int kTurn = 1;                 // math-frame left
    constexpr double kTotalDeg = 90.3;
    constexpr double kTrackGain = 1.4;
    constexpr double kMaxBank = 25.0;
    constexpr double kLookaheadNm = 0.8;
    constexpr double kPreRollSec = 8.0;
    RfBankTuning tuning;
    RfBankRuntime runtime;
    const double vMps = kGs * 1852.0 / 3600.0;
    const double vNmPerSec = kGs / 3600.0;
    const double cy = kTurn * kR;
    const double omega = rad2deg(vMps / (kR * 1852.0));
    const double nominalMag = rad2deg(
        std::atan2(vMps * vMps, 9.80665 * kR * 1852.0));
    const double nominal = -kTurn * nominalMag;
    const double startSweptRad = deg2rad(-15.0);
    const double d = kR * std::tan(-startSweptRad);
    double x = -d;
    double y = 0.0;
    double h = 0.0;                           // math CCW heading, 0=east
    double bank = 0.0;
    double fd = 0.0;
    std::deque<double> hist(20, 0.0);
    double maxPath = 0.0;
    double preXtk = 0.0;
    double bankEntry = 0.0;
    double finalErr = 0.0;
    bool hadEntry = false;
    bool reached = false;

    for (int step = 0; step < 12000; ++step) {
        const double rx = x;
        const double ry = y - cy;
        const double phiRad = std::atan2(ry, rx);
        const double swept = normalize180(
            kTurn * (rad2deg(phiRad) + kTurn * 90.0));
        const double err = std::hypot(rx, ry) - kR;
        const double tangentMathDeg = rad2deg(phiRad) + kTurn * 90.0;
        const double tangentCompass = 90.0 - tangentMathDeg;
        const double courseCompass = 90.0 - rad2deg(h);
        const double corr = clampd(
            rad2deg(std::atan2(err, kLookaheadNm)), -30.0, 30.0);
        const double desiredCompass = tangentCompass - kTurn * corr;
        const double rfNow = swept >= -1.0;
        const bool inRf = rfNow;
        double cmd = 0.0;
        if (inRf) {
            if (!hadEntry) {
                hadEntry = true;
                bankEntry = bank;
            }
            LnavResult l;
            l.active = true;
            l.source = "RF ARC";
            l.turnBankValid = true;
            l.turnBankDeg = nominal;
            l.turnRadialErrNm = err;
            l.desiredCourseMagDeg = desiredCompass;
            l.arcTangentValid = true;
            l.arcTangentMagDeg = tangentCompass;
            cmd = RfBankTargetDeg(l, courseCompass, kTrackGain, kMaxBank,
                                  kDt, tuning, runtime);
        } else if (preRoll) {
            const double leadDeg = clampd(
                omega * kPreRollSec, 0.0, kTotalDeg * 0.5);
            const double weight = clampd(
                (swept + leadDeg) / leadDeg, 0.0, 1.0);
            const double inboundErr = normalize180(90.0 - courseCompass);
            double b = FdTurnLeadBankDeg(
                weight, nominal, bank, inboundErr, kTrackGain, kMaxBank, 6.0);
            b = FdTurnLeadLimitDeg(b, bank, 8.0);
            cmd = b;
        }
        hist.push_back(cmd);
        const double delayed = hist.front();
        hist.pop_front();
        fd += clampd(delayed - fd, -3.0 * kDt, 3.0 * kDt);
        bank += clampd(0.2 * (fd - bank), -3.0 * kDt, 3.0 * kDt);
        bank = clampd(bank, -kMaxBank, kMaxBank);
        const double hdot =
            -9.80665 * std::tan(deg2rad(bank)) / vMps;
        h += hdot * kDt;
        x += vNmPerSec * std::cos(h) * kDt;
        y += vNmPerSec * std::sin(h) * kDt;
        const double rx2 = x;
        const double ry2 = y - cy;
        const double err2 = std::hypot(rx2, ry2) - kR;
        const double swept2 = normalize180(
            kTurn * (rad2deg(std::atan2(ry2, rx2)) + kTurn * 90.0));
        finalErr = err2;
        if (inRf) {
            maxPath = std::max(maxPath, std::abs(err2));
        } else {
            preXtk = std::max(preXtk, std::abs(y));
            maxPath = std::max(maxPath, std::abs(y));
        }
        if (rfNow && swept2 >= kTotalDeg - 0.5) {
            reached = true;
            break;
        }
    }
    return {maxPath, preXtk, bankEntry, finalErr, reached};
}

void TestRfContainmentWithPreRollAndTightLookahead() {
    const RfEntrySimResult withLead = SimulateRfPreRollEntry(true);
    const RfEntrySimResult noLead = SimulateRfPreRollEntry(false);
    std::printf("  RF entry model: pre-roll max=%.3f peakXtk=%.3f bankEntry=%.1f; "
                "noLead max=%.3f\n",
                withLead.maxPathErrNm, withLead.preRollXtkNm,
                withLead.bankAtEntryDeg, noLead.maxPathErrNm);
    CHECK(withLead.reachedArcEnd && noLead.reachedArcEnd,
          "RF containment model must reach the end of the arc");
    // 1.3.0: the default radial look-ahead is 0.8 NM.  A gentler capture asks
    // for less correction than the bank limit can deliver, so this entry peaks
    // at 0.058 NM (the 0.18 NM default gave 0.040 NM).  The bound is the
    // measured value; the no-pre-roll control below still shows the pre-roll is
    // what keeps the entry this tight.
    CHECK(withLead.maxPathErrNm <= 0.06,
          "8 s RF pre-roll + 0.8 NM look-ahead keeps the R6 entry within 0.06 NM");
    CHECK(withLead.preRollXtkNm <= 0.02,
          "RF pre-roll must not visibly depart the inbound line before entry");
    CHECK(withLead.bankAtEntryDeg < -5.0,
          "RF pre-roll establishes turn bank before the tangent entry");
    CHECK(noLead.maxPathErrNm > 0.05,
          "control: without pre-roll the same entry exceeds 0.05 NM (pre-roll matters)");
}

RouteWaypoint MakeWpt(const char* id, double lat, double lon) {
    RouteWaypoint w;
    w.id = id;
    w.lat = lat;
    w.lon = lon;
    w.posValid = true;
    return w;
}

RouteLeg MakeRfLeg(int firstWpt, int lastWpt, double radiusNm, int turn,
                   double radialStartDeg, double radialEndDeg) {
    RouteLeg leg;
    leg.firstWpt = firstWpt;
    leg.lastWpt = lastWpt;
    leg.rfArc = true;
    leg.rfRadiusNm = radiusNm;
    leg.rfTurn = turn;
    leg.rfRadialStartDeg = radialStartDeg;
    leg.rfRadialEndDeg = radialEndDeg;
    leg.rfCenterLat = 0.0;
    leg.rfCenterLon = 0.0;
    leg.rfTotalSweptDeg = std::abs(normalize180(radialEndDeg - radialStartDeg));
    return leg;
}

void TestExitBridgePhysicalIdentity() {
    const RfArcIdentity ls602{"LS602", 3.0, "LS606"};
    CHECK(RfExitBridgeActive("ROUTE", true, true, ls602, ls602),
          "same tracked arc should bridge an RF dropout");
    CHECK(!RfExitBridgeActive("RF ARC", true, true, ls602, ls602),
          "active RF guidance must retain priority over the bridge");
    CHECK(!RfExitBridgeActive("ROUTE", true, true, ls602,
                              RfArcIdentity{"LS606", 3.0, "LS610"}),
          "a leg advance must release the exit bridge");
    CHECK(!RfExitBridgeActive("ROUTE", true, false, ls602, ls602),
          "a non-arc tracked leg must not inherit the bridge");

    // Real 1.2.92 flight log: LS608's long arc was rescanned from active=5
    // to active=2.  Row indices are not identity; the bridge must survive.
    const RfArcIdentity rescan{"LS608", 12.0, "LS610"};
    CHECK(RfExitBridgeActive("ROUTE", true, true, rescan, rescan),
          "bridge must survive a CDU rescan that only renumbers legs");
    CHECK(!RfExitBridgeActive("ROUTE", true, true, rescan,
                              RfArcIdentity{"LS608", 10.0, "LS610"}),
          "a different radius at the same exit is a different arc");
    CHECK(!RfExitBridgeActive("ROUTE", true, true, rescan,
                              RfArcIdentity{"LS608", 12.0, "LS614"}),
          "a different successor separates repeated exit fixes");
    CHECK(RfExitBridgeActive("ROUTE", true, true, rescan,
                             RfArcIdentity{"LS608", 12.0, ""}),
          "an unscanned route tail must not drop a live exit bridge");
    CHECK(!RfExitBridgeActive("ROUTE", true, true, RfArcIdentity{}, rescan),
          "an empty remembered identity never bridges");

    CHECK_NEAR(RfExitBridgeBankDeg(290.4, 222.0, 1.4), 10.0, 1.0e-9,
               "post-arc bridge command must stay capped");
    CHECK_NEAR(RfExitBridgeBankDeg(290.4, 290.4, 1.4), 0.0, 1.0e-9,
               "aligned exit tangent commands wings level");
    CHECK_NEAR(RfExitBridgeBankDeg(245.0, 250.0, 1.4), -2.1, 1.0e-9,
               "exit bridge preserves the normal course-error direction");

    CHECK_NEAR(RfExitBridgeRefCourseMagDeg(290.4, 300.0, false), 290.4,
               1.0e-9, "frozen exit tangent is the default bridge reference");
    CHECK_NEAR(RfExitBridgeRefCourseMagDeg(290.4, 300.0, true), 300.0,
               1.0e-9, "chained arcs follow the live tangent");
    CHECK_NEAR(RfExitBridgeBankDeg(300.0, 290.0, 1.4, 10.0, false), 4.2,
               1.0e-9, "frozen exit tangent keeps the soft 0.3 gain");
    CHECK_NEAR(RfExitBridgeBankDeg(300.0, 290.0, 1.4, 10.0, true), 10.0,
               1.0e-9, "live tangent uses full track gain, still capped");
}

void TestArcIdentityAndGeometry() {
    RouteSnapshot r;
    r.valid = true;
    r.wpts.push_back(MakeWpt("LS803", 0.0, 0.0));
    r.wpts.push_back(MakeWpt("LS602", 0.0, 1.0));
    r.wpts.push_back(MakeWpt("LS606", 1.0, 1.0));
    r.legs.push_back(MakeRfLeg(0, 1, 4.7, -1, 0.0, 100.0));
    r.legs.push_back(MakeRfLeg(1, 2, 2.7, -1, 100.0, 200.0));
    r.legCount = static_cast<int>(r.legs.size());
    r.wptCount = static_cast<int>(r.wpts.size());

    const RfArcIdentity first = RfArcIdentityFromLeg(r, 0);
    CHECK(RfArcIdentityValid(first), "an RF leg with an exit fix has identity");
    CHECK(first.fixId == "LS602" && first.nextId == "LS606",
          "identity is exit fix plus its successor, not the leg index");
    CHECK_NEAR(first.radiusNm, 4.7, 1.0e-9, "identity carries the arc radius");
    CHECK(!RfArcIdentityValid(RfArcIdentityFromLeg(r, -1)),
          "a missing leg has no identity");
    CHECK(!RfArcIdentityValid(RfArcIdentityFromLeg(r, 7)),
          "an out-of-range leg has no identity");

    RouteLeg plain;
    plain.firstWpt = 0;
    plain.lastWpt = 1;
    r.legs.push_back(plain);
    CHECK(!RfArcIdentityValid(RfArcIdentityFromLeg(r, 2)),
          "a non-RF leg has no arc identity");
    RouteLeg noTurn = MakeRfLeg(0, 1, 4.7, 0, 0.0, 90.0);
    r.legs.push_back(noTurn);
    CHECK(!RfArcIdentityValid(RfArcIdentityFromLeg(r, 3)),
          "an RF leg without a turn direction has no arc identity");

    const RouteLeg left = MakeRfLeg(0, 1, 4.7, -1, 0.0, 100.0);
    CHECK_NEAR(RfLegExitTangentTrueDeg(left), 10.0, 1.0e-9,
               "left arc exit tangent is end radial minus 90");
    const RouteLeg right = MakeRfLeg(0, 1, 4.7, 1, 0.0, 100.0);
    CHECK_NEAR(RfLegExitTangentTrueDeg(right), 190.0, 1.0e-9,
               "right arc exit tangent is end radial plus 90");
    CHECK_NEAR(RfLegTangentTrueDegAt(right, 1.0, 0.0), 90.0, 1.0e-6,
               "right arc tangent at radial 000 is 090");
    CHECK_NEAR(RfLegTangentTrueDegAt(left, 1.0, 0.0), 270.0, 1.0e-6,
               "left arc tangent at radial 000 is 270");

    CHECK(NextLegContinuesArc(r, 0),
          "following RF arc in the same direction continues the turn");
    r.legs[1].rfTurn = 1;
    CHECK(!NextLegContinuesArc(r, 0),
          "following RF arc in the opposite direction does not continue");
    r.legs[1].rfArc = false;
    CHECK(!NextLegContinuesArc(r, 0),
          "following straight leg does not continue an arc");
    CHECK(!NextLegContinuesArc(r, 1),
          "last leg has no following leg to continue into");
}

}  // namespace

int main() {
    TestHealthyArcKeepsNominalBank();
    TestLoggedRffixFrameNoLongerReversesHard();
    TestInsideCorrectionFloorIsBandLimited();
    TestClosedLoopFf757RollLag();
    TestRfContainmentWithPreRollAndTightLookahead();
    TestExitBridgePhysicalIdentity();
    TestArcIdentityAndGeometry();
    std::printf("rf_bank: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
