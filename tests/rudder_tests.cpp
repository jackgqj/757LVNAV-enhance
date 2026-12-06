// Unit tests for the rudder turn-coordination helpers in rudder_controller.h.
// The command is an additive bias on rudder_trim; these cover the law signs,
// deadband, clamp/slew, roll-rate filter and the additive base recovery that
// keeps the bias from accumulating or fighting the model's own trim.
#include "rudder_controller.h"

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

static const double kKB = 0.006, kKBe = 0.03, kKR = 0.012;

static void TestLawSignsAndDeadband() {
    // Wings level, no slip -> zero (also the cfg-off shape via max=0 below).
    CHECK_NEAR(RudderCoordRaw(0, 0, 0, kKB, kKBe, kKR), 0.0, 1e-9, "level zero");
    // Inside the deadband (|bank|<1 and |beta|<0.5) -> zero even with roll rate.
    CHECK_NEAR(RudderCoordRaw(0.5, 0.2, 10.0, kKB, kKBe, kKR), 0.0, 1e-9,
               "deadband zero");
    // Right bank -> positive (right) rudder; gain check.
    CHECK_NEAR(RudderCoordRaw(20, 0, 0, kKB, kKBe, kKR), 0.12, 1e-9,
               "bank feedforward gain");
    CHECK(RudderCoordRaw(20, 0, 0, kKB, kKBe, kKR) > 0.0, "right bank positive");
    // Left bank -> negative.
    CHECK(RudderCoordRaw(-20, 0, 0, kKB, kKBe, kKR) < 0.0, "left bank negative");
    CHECK_NEAR(RudderCoordRaw(-20, 0, 0, kKB, kKBe, kKR), -0.12, 1e-9,
               "left bank gain");
    // Sideslip feedback: beta>0 (slip right) -> right rudder to null it.
    CHECK_NEAR(RudderCoordRaw(0, 5, 0, kKB, kKBe, kKR), 0.15, 1e-9,
               "beta feedback gain");
    CHECK(RudderCoordRaw(0, -5, 0, kKB, kKBe, kKR) < 0.0, "left slip negative");
    // Roll-rate feedforward (bank above deadband, isolate the roll gain).
    CHECK_NEAR(RudderCoordRaw(10, 0, 3, 0.0, 0.0, kKR), 0.036, 1e-9,
               "roll rate gain");
    CHECK(RudderCoordRaw(10, 0, -3, 0.0, 0.0, kKR) < 0.0, "left roll negative");
    // Sum of all three terms.
    CHECK_NEAR(RudderCoordRaw(20, 5, 3, kKB, kKBe, kKR), 0.12 + 0.15 + 0.036,
               1e-9, "law sum");
    // NaN inputs are treated as zero, never propagate.
    CHECK_NEAR(RudderCoordRaw(NAN, 0, 0, kKB, kKBe, kKR), 0.0, 1e-9,
               "nan bank zero");
    CHECK_NEAR(RudderCoordRaw(20, NAN, 0, kKB, kKBe, kKR), 0.12, 1e-9,
               "nan beta ignored");
}

static void TestClampAndSlew() {
    // max<=0 disables the command (the off / zero-authority case).
    CHECK_NEAR(RudderCoordSlewClamp(0.5, 0.0, 0.1, 0.0, 0.4), 0.0, 1e-9,
               "max zero off");
    CHECK_NEAR(RudderCoordSlewClamp(0.5, 0.0, 0.1, -1.0, 0.4), 0.0, 1e-9,
               "max negative off");
    // Clamp to +/-max with a generous slew.
    CHECK_NEAR(RudderCoordSlewClamp(10.0, 0.0, 1.0, 0.25, 100.0), 0.25, 1e-9,
               "clamp max");
    CHECK_NEAR(RudderCoordSlewClamp(-10.0, 0.0, 1.0, 0.25, 100.0), -0.25, 1e-9,
               "clamp min");
    // Slew first step from rest: 0.4/s * 0.1s = 0.04, never the full target.
    const double first = RudderCoordSlewClamp(0.25, 0.0, 0.1, 0.25, 0.4);
    CHECK_NEAR(first, 0.04, 1e-9, "slew first step");
    CHECK(first <= 0.4 * 0.1 + 1e-9, "slew bound");
    CHECK_NEAR(RudderCoordSlewClamp(-0.25, 0.0, 0.1, 0.25, 0.4), -0.04, 1e-9,
               "negative slew first step");
    // Slew converges to the clamped target over successive frames.
    double last = 0.0;
    for (int i = 0; i < 100; ++i)
        last = RudderCoordSlewClamp(0.25, last, 0.1, 0.25, 0.4);
    CHECK_NEAR(last, 0.25, 1e-6, "slew converge");
    // NaN target/lastOut are sanitised.
    CHECK_NEAR(RudderCoordSlewClamp(NAN, 0.0, 0.1, 0.25, 0.4), 0.0, 1e-9,
               "nan target zero");
}

static void TestRollRateFilter() {
    // First sample (init=false) returns the instantaneous rate.
    CHECK_NEAR(RudderCoordRollRate(2.0, 0.0, 0.1, 0.0, 0.15, false), 20.0, 1e-9,
               "roll init instantaneous");
    // EMA converges to a steady 3 deg/s roll.
    double f = 0.0, bank = 0.0;
    bool init = false;
    for (int i = 0; i < 400; ++i) {
        const double nb = bank + 3.0 * 0.05;
        f = RudderCoordRollRate(nb, bank, 0.05, f, 0.15, init);
        init = true;
        bank = nb;
    }
    CHECK_NEAR(f, 3.0, 0.05, "roll ema converge");
    // NaN bank holds the previous filtered value.
    CHECK_NEAR(RudderCoordRollRate(NAN, 0.0, 0.05, 1.5, 0.15, true), 1.5, 1e-9,
               "roll nan holds");
}

static void TestAdditiveBaseRecovery() {
    CHECK_NEAR(RudderRecoverBase(0.3, 0.1, 1.0), 0.2, 1e-9, "base recover");
    CHECK_NEAR(RudderRecoverBase(0.0, 0.0, 1.0), 0.0, 1e-9, "base zero");
    // Clamped to the valid trim range.
    CHECK_NEAR(RudderRecoverBase(5.0, 0.0, 1.0), 1.0, 1e-9, "base clamp hi");
    CHECK_NEAR(RudderRecoverBase(-5.0, 0.0, 1.0), -1.0, 1e-9, "base clamp lo");
    // Additive round trip: write base+out, read it back, recover base exactly.
    const double base = 0.05, out = 0.12;
    CHECK_NEAR(RudderRecoverBase(base + out, out, 1.0), base, 1e-9,
               "additive round trip");
    // A second frame with a new contribution still recovers the same base.
    CHECK_NEAR(RudderRecoverBase(base + 0.2, 0.2, 1.0), base, 1e-9,
               "base stable across frames");
    // NaN readback -> 0, NaN contribution treated as 0.
    CHECK_NEAR(RudderRecoverBase(NAN, 0.1, 1.0), 0.0, 1e-9, "base nan read");
    CHECK_NEAR(RudderRecoverBase(0.3, NAN, 1.0), 0.3, 1e-9, "base nan contrib");
}

static void TestArcAssist() {
    const double kA = 0.25, mA = 0.08;
    // Left turn, outside the circle (rerr>0) -> rudder into the turn (left).
    CHECK_NEAR(RudderArcAssistTrim(-22.0, 0.2, 1.0, kA, mA), -0.05, 1e-9,
               "arc assist left outside into turn");
    // Left turn, inside (rerr<0) -> rudder out of the turn (right) to widen.
    CHECK_NEAR(RudderArcAssistTrim(-22.0, -0.2, 1.0, kA, mA), 0.05, 1e-9,
               "arc assist left inside out of turn");
    // Right turn mirrors.
    CHECK_NEAR(RudderArcAssistTrim(22.0, 0.2, 1.0, kA, mA), 0.05, 1e-9,
               "arc assist right outside into turn");
    // Deadband: on the line -> quiet.
    CHECK_NEAR(RudderArcAssistTrim(-22.0, 0.04, 1.0, kA, mA), 0.0, 1e-9,
               "arc assist deadband");
    // Feed-forward weight fades the assist (lead in / roll-out out).
    CHECK_NEAR(RudderArcAssistTrim(-22.0, 0.2, 0.5, kA, mA), -0.025, 1e-9,
               "arc assist half weight");
    CHECK_NEAR(RudderArcAssistTrim(-22.0, 0.2, 0.0, kA, mA), 0.0, 1e-9,
               "arc assist zero weight");
    // Authority cap.
    CHECK_NEAR(RudderArcAssistTrim(-22.0, 1.0, 1.0, kA, mA), -mA, 1e-9,
               "arc assist cap");
    // No turn direction / bad inputs / cfg-off -> zero.
    CHECK_NEAR(RudderArcAssistTrim(0.0, 0.2, 1.0, kA, mA), 0.0, 1e-9,
               "arc assist no turn zero");
    CHECK_NEAR(RudderArcAssistTrim(-22.0, NAN, 1.0, kA, mA), 0.0, 1e-9,
               "arc assist nan rerr zero");
    CHECK_NEAR(RudderArcAssistTrim(-22.0, 0.2, NAN, kA, mA), 0.0, 1e-9,
               "arc assist nan weight zero");
    CHECK_NEAR(RudderArcAssistTrim(-22.0, 0.2, 1.0, 0.0, mA), 0.0, 1e-9,
               "arc assist k zero off");
    CHECK_NEAR(RudderArcAssistTrim(-22.0, 0.2, 1.0, kA, 0.0), 0.0, 1e-9,
               "arc assist max zero off");
}

int main() {
    TestLawSignsAndDeadband();
    TestClampAndSlew();
    TestRollRateFilter();
    TestAdditiveBaseRecovery();
    TestArcAssist();
    std::printf("rudder: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}