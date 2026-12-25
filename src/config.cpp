#include "config.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace lvnv {

namespace {

std::string trim(const std::string& s) {
    size_t a = 0;
    while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    size_t b = s.size();
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

bool parseBool(const std::string& v, bool& out) {
    std::string s = lower(trim(v));
    if (s == "1" || s == "true" || s == "yes" || s == "on") { out = true; return true; }
    if (s == "0" || s == "false" || s == "no" || s == "off") { out = false; return true; }
    return false;
}

bool parseDouble(const std::string& v, double& out) {
    try {
        size_t used = 0;
        double d = std::stod(trim(v), &used);
        if (used == 0 || std::isnan(d)) return false;
        out = d;
        return true;
    } catch (...) {
        return false;
    }
}

bool parseInt(const std::string& v, int& out) {
    try {
        size_t used = 0;
        int i = static_cast<int>(std::stol(trim(v), &used));
        if (used == 0) return false;
        out = i;
        return true;
    } catch (...) {
        return false;
    }
}

} // namespace

void Config::clampValues() {
    lnavGain = std::clamp(lnavGain, 0.0, 2.0);
    // 25 deg was the pre-Boeing-capture default; the capture model uses 30.
    if (std::abs(lnavMaxInterceptDeg - 25.0) < 1e-6) lnavMaxInterceptDeg = 30.0;
    lnavMaxInterceptDeg = std::clamp(lnavMaxInterceptDeg, 10.0, 45.0);
    lnavDirectInterceptDeg = std::clamp(lnavDirectInterceptDeg, 15.0, 60.0);
    lnavXtkBlendNm = std::clamp(lnavXtkBlendNm, 0.5, 10.0);
    lnavTurnLeadFactor = std::clamp(lnavTurnLeadFactor, 0.5, 3.0);
    lnavFlybyRfLookaheadNm = std::clamp(lnavFlybyRfLookaheadNm, 0.0, 10.0);
    lnavRfRadialLookaheadNm =
        std::clamp(lnavRfRadialLookaheadNm, 0.05, 2.0);
    lnavRfRollLeadSec = std::clamp(lnavRfRollLeadSec, 0.0, 20.0);
    lnavMaxBankDeg = std::clamp(lnavMaxBankDeg, 10.0, 35.0);
    lnavTurnBankDeg = std::clamp(lnavTurnBankDeg, 5.0, 35.0);
    lnavTurnBankLowKts = std::clamp(lnavTurnBankLowKts, 60.0, 400.0);
    lnavTurnBankHighKts = std::clamp(lnavTurnBankHighKts, 80.0, 500.0);
    lnavTurnBankHighDeg = std::clamp(lnavTurnBankHighDeg, 5.0, 35.0);
    if (lnavTurnBankHighKts <= lnavTurnBankLowKts + 10.0) {
        lnavTurnBankHighKts = std::min(500.0, lnavTurnBankLowKts + 80.0);
    }
    lnavMaxCourseErrorDeg = std::clamp(lnavMaxCourseErrorDeg, 20.0, 90.0);
    lnavL1Factor = std::clamp(lnavL1Factor, 0.0, 4.0);
    lnavL1MaxDeg = std::clamp(lnavL1MaxDeg, 0.0, 20.0);
    lnavRolloutLeadDeg = std::clamp(lnavRolloutLeadDeg, 0.0, 10.0);
    lnavMinSpeedKts = std::clamp(lnavMinSpeedKts, 30.0, 150.0);
    lnavMinDistanceNm = std::clamp(lnavMinDistanceNm, 0.0, 1.0);
    lnavRollGain = std::clamp(lnavRollGain, 0.0, 1.0);
    lnavMaxRollCorrectionDeg = std::clamp(lnavMaxRollCorrectionDeg, 0.0, 15.0);
    lnavRollRateLimitDegPerSec = std::clamp(lnavRollRateLimitDegPerSec, 0.2, 15.0);
    lnavRollSmoothingTauSec = std::clamp(lnavRollSmoothingTauSec, 0.02, 1.0);
    lnavBankKTrack = std::clamp(lnavBankKTrack, 0.0, 4.0);
    lnavBankKXtk = std::clamp(lnavBankKXtk, 0.0, 3.0);
    lnavXtkControlEnable = std::clamp(lnavXtkControlEnable, 0.0, 1.0);
    lnavCdiConvergeEnable = std::clamp(lnavCdiConvergeEnable, 0.0, 1.0);
    lnavCdiConvergeMaxDeg = std::clamp(lnavCdiConvergeMaxDeg, 0.0, 20.0);
    lnavCdiConvergeGainDegPerNm = std::clamp(lnavCdiConvergeGainDegPerNm, 0.0, 40.0);
    lnavCdiConvergeMinNm = std::clamp(lnavCdiConvergeMinNm, 0.0, 0.2);
    lnavBankArcRadialGain = std::clamp(lnavBankArcRadialGain, 0.0, 30.0);
    lnavBankArcRadialDamp = std::clamp(lnavBankArcRadialDamp, 0.0, 30.0);
    lnavBankArcRadialMaxDeg = std::clamp(lnavBankArcRadialMaxDeg, 0.0, 15.0);
    lnavBankMaxDeg = std::clamp(lnavBankMaxDeg, 5.0, 30.0);
    lnavBankLegHoldSec = std::clamp(lnavBankLegHoldSec, 0.0, 5.0);
    lnavBankPostArcXtkSuppressSec =
        std::clamp(lnavBankPostArcXtkSuppressSec, 0.0, 5.0);
    lnavBankRateDegPerSec = std::clamp(lnavBankRateDegPerSec, 1.0, 15.0);
    lnavBankDeadbandDeg = std::clamp(lnavBankDeadbandDeg, 0.0, 3.0);
    lnavBankDeadbandNm = std::clamp(lnavBankDeadbandNm, 0.0, 0.2);
    lnavBankFilterTauSec = std::clamp(lnavBankFilterTauSec, 0.0, 1.0);
    lnavBankTrackRateDamp = std::clamp(lnavBankTrackRateDamp, 0.0, 3.0);
    rudderCoordMax = std::clamp(rudderCoordMax, 0.0, 1.0);
    rudderCoordSlewPerSec = std::clamp(rudderCoordSlewPerSec, 0.05, 2.0);
    rudderCoordKBank = std::clamp(rudderCoordKBank, 0.0, 0.05);
    rudderCoordKBeta = std::clamp(rudderCoordKBeta, 0.0, 0.2);
    rudderCoordKRoll = std::clamp(rudderCoordKRoll, 0.0, 0.1);
    rudderCoordArcK = std::clamp(rudderCoordArcK, 0.0, 1.0);
    rudderCoordArcMax = std::clamp(rudderCoordArcMax, 0.0, 0.5);
    lnavTurnMode = std::clamp(lnavTurnMode, 0.0, 1.0);
    lnavTurnFdKTrack = std::clamp(lnavTurnFdKTrack, 0.0, 4.0);
    lnavTurnFdKTrackEntry = std::clamp(lnavTurnFdKTrackEntry, 0.0, 4.0);
    lnavTurnFdTightRadiusNm = std::clamp(lnavTurnFdTightRadiusNm, 0.0, 5.0);
    lnavTurnFdTightLeadBankDeg = std::clamp(lnavTurnFdTightLeadBankDeg, 0.0, 25.0);
    lnavTurnFdRadialLookaheadNm =
        std::clamp(lnavTurnFdRadialLookaheadNm, 0.5, 10.0);
    lnavTurnFdRollInLeadSec = std::clamp(lnavTurnFdRollInLeadSec, 0.0, 30.0);
    lnavTurnFdMaxLeadDeg = std::clamp(lnavTurnFdMaxLeadDeg, 0.0, 25.0);
    lnavTurnFdRollOutErrDeg = std::clamp(lnavTurnFdRollOutErrDeg, 1.0, 30.0);
    lnavTurnFdRollInSec = std::clamp(lnavTurnFdRollInSec, 0.0, 10.0);
    lnavTurnFdRollInLagSec = std::clamp(lnavTurnFdRollInLagSec, 0.0, 10.0);
    lnavTurnShallowLeadFactor =
        std::clamp(lnavTurnShallowLeadFactor, 0.0, 2.0);
    rnpNm = std::clamp(rnpNm, 0.0, 10.0);

    vnavVsGain = std::clamp(vnavVsGain, 0.0, 2.0);
    vnavAccelGain = std::clamp(vnavAccelGain, 0.0, 0.02);
    vnavMaxCorrectionDeg = std::clamp(vnavMaxCorrectionDeg, 0.0, 8.0);
    vnavRateLimitDegPerSec = std::clamp(vnavRateLimitDegPerSec, 0.2, 10.0);
    vnavSmoothingTauSec = std::clamp(vnavSmoothingTauSec, 0.02, 1.0);
    vnavMaxVsFpm = std::clamp(vnavMaxVsFpm, 200.0, 6000.0);
    vnavMinDistanceNm = std::clamp(vnavMinDistanceNm, 0.0, 2.0);
    vnavMaxAltDeltaFt = std::clamp(vnavMaxAltDeltaFt, 1000.0, 60000.0);
    vnavPathAngleDeg = std::clamp(vnavPathAngleDeg, 1.0, 6.0);
    vnavPathDevGain = std::clamp(vnavPathDevGain, 0.0, 3.0);
    vnavPathTauMin = std::clamp(vnavPathTauMin, 0.1, 10.0);
    vnavTakeoverKp = std::clamp(vnavTakeoverKp, 0.0, 2.0);
    vnavTakeoverKdSec = std::clamp(vnavTakeoverKdSec, 0.0, 3.0);
    vnavTakeoverBiasTauSec = std::clamp(vnavTakeoverBiasTauSec, 2.0, 120.0);
    vnavTakeoverMaxPitchDeg = std::clamp(vnavTakeoverMaxPitchDeg, 3.0, 20.0);
    vnavTakeoverKi = std::clamp(vnavTakeoverKi, 0.0, 2.0e-4);
    vnavTakeoverIntegralMaxDeg = std::clamp(vnavTakeoverIntegralMaxDeg, 0.0, 6.0);
    cduRescanIntervalSec = std::clamp(cduRescanIntervalSec, 0.0, 600.0);

    lnavRollMode = std::clamp(lnavRollMode, -1, 12);
    vnavPitchModeA = std::clamp(vnavPitchModeA, -1, 12);
    vnavPitchModeB = std::clamp(vnavPitchModeB, -1, 12);
    vnavPitchModeC = std::clamp(vnavPitchModeC, -1, 12);
    apCmdMode = std::clamp(apCmdMode, 0, 5);
}

bool Config::load(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        clampValues();
        return false;
    }

    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = lower(trim(line.substr(0, eq)));
        std::string value = trim(line.substr(eq + 1));

        bool b = false;
        double d = 0.0;
        int i = 0;

        if (key == "enabled") { if (parseBool(value, b)) enabled = b; }
        else if (key == "enable_lnav") { if (parseBool(value, b)) enableLnav = b; }
        else if (key == "enable_vnav") { if (parseBool(value, b)) enableVnav = b; }
        else if (key == "enable_vnav_smoothing") { if (parseBool(value, b)) enableVnavSmoothing = b; }
        else if (key == "enable_lnav_fd_roll") { if (parseBool(value, b)) enableLnavFdRoll = b; }
        else if (key == "lnav_gain") { if (parseDouble(value, d)) lnavGain = d; }
        else if (key == "lnav_max_intercept_deg") { if (parseDouble(value, d)) lnavMaxInterceptDeg = d; }
        else if (key == "lnav_direct_intercept_deg") { if (parseDouble(value, d)) lnavDirectInterceptDeg = d; }
        else if (key == "lnav_xtk_blend_nm") { if (parseDouble(value, d)) lnavXtkBlendNm = d; }
        else if (key == "lnav_turn_lead_factor") { if (parseDouble(value, d)) lnavTurnLeadFactor = d; }
        else if (key == "lnav_turn_mode") { if (parseDouble(value, d)) lnavTurnMode = d; }
        else if (key == "lnav_turn_fd_k_track") { if (parseDouble(value, d)) lnavTurnFdKTrack = d; }
        else if (key == "lnav_turn_fd_k_track_entry") { if (parseDouble(value, d)) lnavTurnFdKTrackEntry = d; }
        else if (key == "lnav_turn_fd_tight_radius_nm") { if (parseDouble(value, d)) lnavTurnFdTightRadiusNm = d; }
        else if (key == "lnav_turn_fd_tight_lead_bank_deg") { if (parseDouble(value, d)) lnavTurnFdTightLeadBankDeg = d; }
        else if (key == "lnav_turn_fd_radial_lookahead_nm") { if (parseDouble(value, d)) lnavTurnFdRadialLookaheadNm = d; }
        else if (key == "lnav_turn_fd_roll_in_lead_sec") { if (parseDouble(value, d)) lnavTurnFdRollInLeadSec = d; }
        else if (key == "lnav_turn_fd_max_lead_deg") { if (parseDouble(value, d)) lnavTurnFdMaxLeadDeg = d; }
        else if (key == "lnav_turn_fd_roll_out_err_deg") { if (parseDouble(value, d)) lnavTurnFdRollOutErrDeg = d; }
        else if (key == "lnav_turn_fd_roll_in_sec") { if (parseDouble(value, d)) lnavTurnFdRollInSec = d; }
        else if (key == "lnav_turn_fd_roll_in_lag_sec") { if (parseDouble(value, d)) lnavTurnFdRollInLagSec = d; }
        else if (key == "lnav_turn_shallow_lead_factor") { if (parseDouble(value, d)) lnavTurnShallowLeadFactor = d; }
        else if (key == "lnav_flyby_rf_lookahead_nm") { if (parseDouble(value, d)) lnavFlybyRfLookaheadNm = d; }
        else if (key == "lnav_rf_radial_lookahead_nm") { if (parseDouble(value, d)) lnavRfRadialLookaheadNm = d; }
        else if (key == "lnav_rf_roll_lead_sec") { if (parseDouble(value, d)) lnavRfRollLeadSec = d; }
        else if (key == "lnav_rf_direct_roll") { if (parseBool(value, b)) lnavRfDirectRoll = b; }
        else if (key == "lnav_max_bank_deg") { if (parseDouble(value, d)) lnavMaxBankDeg = d; }
        else if (key == "lnav_turn_bank_deg") { if (parseDouble(value, d)) lnavTurnBankDeg = d; }
        else if (key == "lnav_turn_bank_low_kt") { if (parseDouble(value, d)) lnavTurnBankLowKts = d; }
        else if (key == "lnav_turn_bank_high_kt") { if (parseDouble(value, d)) lnavTurnBankHighKts = d; }
        else if (key == "lnav_turn_bank_high_deg") { if (parseDouble(value, d)) lnavTurnBankHighDeg = d; }
        else if (key == "lnav_turn_latch") { if (parseBool(value, b)) lnavTurnLatch = b; }
        else if (key == "lnav_max_course_error_deg") { if (parseDouble(value, d)) lnavMaxCourseErrorDeg = d; }
        else if (key == "lnav_rollout_lead_deg") { if (parseDouble(value, d)) lnavRolloutLeadDeg = d; }
        else if (key == "lnav_rf_enabled") { if (parseBool(value, b)) lnavRfEnabled = b; }
        else if (key == "lnav_rf_fd_roll") { if (parseBool(value, b)) lnavRfFdRoll = b; }
        else if (key == "lnav_rf_nav_override") { if (parseBool(value, b)) lnavRfNavOverride = b; }
        else if (key == "lnav_heading_direct") { if (parseBool(value, b)) lnavHeadingDirect = b; }
        else if (key == "lnav_force_cdi") { if (parseBool(value, b)) lnavForceCdi = b; }
        else if (key == "lnav_l1_factor") { if (parseDouble(value, d)) lnavL1Factor = d; }
        else if (key == "lnav_l1_max_deg") { if (parseDouble(value, d)) lnavL1MaxDeg = d; }
        else if (key == "lnav_track_damp_gain") { if (parseDouble(value, d)) lnavTrackDampGain = d; }
        else if (key == "lnav_track_damp_max_deg") { if (parseDouble(value, d)) lnavTrackDampMaxDeg = d; }
        else if (key == "lnav_min_speed_kts") { if (parseDouble(value, d)) lnavMinSpeedKts = d; }
        else if (key == "lnav_min_distance_nm") { if (parseDouble(value, d)) lnavMinDistanceNm = d; }
        else if (key == "lnav_roll_gain") { if (parseDouble(value, d)) lnavRollGain = d; }
        else if (key == "lnav_max_roll_correction_deg") { if (parseDouble(value, d)) lnavMaxRollCorrectionDeg = d; }
        else if (key == "lnav_roll_rate_limit_deg_s") { if (parseDouble(value, d)) lnavRollRateLimitDegPerSec = d; }
        else if (key == "lnav_roll_smoothing_tau_s") { if (parseDouble(value, d)) lnavRollSmoothingTauSec = d; }
        else if (key == "lnav_bank_direct") { if (parseBool(value, b)) lnavBankDirect = b; }
        else if (key == "lnav_bank_k_track") { if (parseDouble(value, d)) lnavBankKTrack = d; }
        else if (key == "lnav_bank_k_xtk") { if (parseDouble(value, d)) lnavBankKXtk = d; }
        else if (key == "lnav_xtk_control_enable") { if (parseDouble(value, d)) lnavXtkControlEnable = d; }
        else if (key == "lnav_cdi_converge_enable") { if (parseDouble(value, d)) lnavCdiConvergeEnable = d; }
        else if (key == "lnav_cdi_converge_max_deg") { if (parseDouble(value, d)) lnavCdiConvergeMaxDeg = d; }
        else if (key == "lnav_cdi_converge_gain_deg_per_nm") { if (parseDouble(value, d)) lnavCdiConvergeGainDegPerNm = d; }
        else if (key == "lnav_cdi_converge_min_nm") { if (parseDouble(value, d)) lnavCdiConvergeMinNm = d; }
        else if (key == "lnav_bank_arc_radial_gain") { if (parseDouble(value, d)) lnavBankArcRadialGain = d; }
        else if (key == "lnav_bank_arc_radial_damp") { if (parseDouble(value, d)) lnavBankArcRadialDamp = d; }
        else if (key == "lnav_bank_arc_radial_max_deg") { if (parseDouble(value, d)) lnavBankArcRadialMaxDeg = d; }
        else if (key == "lnav_bank_max_deg") { if (parseDouble(value, d)) lnavBankMaxDeg = d; }
        else if (key == "lnav_bank_leg_hold_sec") { if (parseDouble(value, d)) lnavBankLegHoldSec = d; }
        else if (key == "lnav_bank_post_arc_xtk_suppress_sec") { if (parseDouble(value, d)) lnavBankPostArcXtkSuppressSec = d; }
        else if (key == "lnav_bank_rate_deg_s") { if (parseDouble(value, d)) lnavBankRateDegPerSec = d; }
        else if (key == "lnav_bank_deadband_deg") { if (parseDouble(value, d)) lnavBankDeadbandDeg = d; }
        else if (key == "lnav_bank_deadband_nm") { if (parseDouble(value, d)) lnavBankDeadbandNm = d; }
        else if (key == "lnav_bank_filter_tau_s") { if (parseDouble(value, d)) lnavBankFilterTauSec = d; }
        else if (key == "lnav_bank_track_rate_damp") { if (parseDouble(value, d)) lnavBankTrackRateDamp = d; }
        else if (key == "enable_rudder_coord") { if (parseBool(value, b)) enableRudderCoord = b; }
        else if (key == "rudder_coord_max") { if (parseDouble(value, d)) rudderCoordMax = d; }
        else if (key == "rudder_coord_slew_per_s") { if (parseDouble(value, d)) rudderCoordSlewPerSec = d; }
        else if (key == "rudder_coord_k_bank") { if (parseDouble(value, d)) rudderCoordKBank = d; }
        else if (key == "rudder_coord_k_beta") { if (parseDouble(value, d)) rudderCoordKBeta = d; }
        else if (key == "rudder_coord_k_roll") { if (parseDouble(value, d)) rudderCoordKRoll = d; }
        else if (key == "rudder_coord_arc_k") { if (parseDouble(value, d)) rudderCoordArcK = d; }
        else if (key == "rudder_coord_arc_max") { if (parseDouble(value, d)) rudderCoordArcMax = d; }
        else if (key == "rnp_enabled") { if (parseBool(value, b)) rnpEnabled = b; }
        else if (key == "rnp_nm") { if (parseDouble(value, d)) rnpNm = d; }
        else if (key == "vnav_vs_gain") { if (parseDouble(value, d)) vnavVsGain = d; }
        else if (key == "vnav_accel_gain") { if (parseDouble(value, d)) vnavAccelGain = d; }
        else if (key == "vnav_max_correction_deg") { if (parseDouble(value, d)) vnavMaxCorrectionDeg = d; }
        else if (key == "vnav_rate_limit_deg_s") { if (parseDouble(value, d)) vnavRateLimitDegPerSec = d; }
        else if (key == "vnav_smoothing_tau_s") { if (parseDouble(value, d)) vnavSmoothingTauSec = d; }
        else if (key == "vnav_max_vs_fpm") { if (parseDouble(value, d)) vnavMaxVsFpm = d; }
        else if (key == "vnav_min_distance_nm") { if (parseDouble(value, d)) vnavMinDistanceNm = d; }
        else if (key == "vnav_max_alt_delta_ft") { if (parseDouble(value, d)) vnavMaxAltDeltaFt = d; }
        else if (key == "vnav_augment_speed_mode") { if (parseBool(value, b)) vnavAugmentSpeedMode = b; }
        else if (key == "vnav_respect_selected_alt") { if (parseBool(value, b)) vnavRespectSelectedAlt = b; }
        else if (key == "vnav_priority") { if (parseBool(value, b)) vnavPriority = b; }
        else if (key == "vnav_speed_limits_enabled") { if (parseBool(value, b)) vnavSpeedLimitsEnabled = b; }
        else if (key == "vnav_speed_decel_factor_nm_per_10kt") { if (parseDouble(value, d)) vnavSpeedDecelFactorNmPer10Kt = d; }
        else if (key == "vnav_hard_250_below_ft") { if (parseDouble(value, d)) vnavHard250BelowFt = d; }
        else if (key == "vnav_path_profile") { if (parseBool(value, b)) vnavPathProfile = b; }
        else if (key == "vnav_path_angle_deg") { if (parseDouble(value, d)) vnavPathAngleDeg = d; }
        else if (key == "vnav_path_dev_gain") { if (parseDouble(value, d)) vnavPathDevGain = d; }
        else if (key == "vnav_path_tau_min") { if (parseDouble(value, d)) vnavPathTauMin = d; }
        else if (key == "vnav_des_takeover") { if (parseBool(value, b)) vnavDesTakeover = b; }
        else if (key == "vnav_takeover_kp") { if (parseDouble(value, d)) vnavTakeoverKp = d; }
        else if (key == "vnav_takeover_kd_sec") { if (parseDouble(value, d)) vnavTakeoverKdSec = d; }
        else if (key == "vnav_takeover_bias_tau_sec") { if (parseDouble(value, d)) vnavTakeoverBiasTauSec = d; }
        else if (key == "vnav_takeover_max_pitch_deg") { if (parseDouble(value, d)) vnavTakeoverMaxPitchDeg = d; }
        else if (key == "vnav_takeover_alpha_ff") { if (parseBool(value, b)) vnavTakeoverAlphaFf = b; }
        else if (key == "vnav_takeover_ki") { if (parseDouble(value, d)) vnavTakeoverKi = d; }
        else if (key == "vnav_takeover_i_max_deg") { if (parseDouble(value, d)) vnavTakeoverIntegralMaxDeg = d; }
        else if (key == "cdu_rescan_interval_s") { if (parseDouble(value, d)) cduRescanIntervalSec = d; }
        else if (key == "cdu_periodic_rescan") { if (parseBool(value, b)) cduPeriodicRescan = b; }
        else if (key == "cdu_scan_on_exec_only") { if (parseBool(value, b)) cduScanOnExecOnly = b; }
        else if (key == "cifp_procedure_route") { if (parseBool(value, b)) cifpProcedureRoute = b; }
        else if (key == "lnav_roll_mode") { if (parseInt(value, i)) lnavRollMode = i; }
        else if (key == "vnav_pitch_mode_a") { if (parseInt(value, i)) vnavPitchModeA = i; }
        else if (key == "vnav_pitch_mode_b") { if (parseInt(value, i)) vnavPitchModeB = i; }
        else if (key == "vnav_pitch_mode_c") { if (parseInt(value, i)) vnavPitchModeC = i; }
        else if (key == "ap_cmd_mode") { if (parseInt(value, i)) apCmdMode = i; }
        else if (key == "lnav_wide_mode") { if (parseBool(value, b)) lnavWideMode = b; }
        else if (key == "force_lnav") { if (parseBool(value, b)) forceLnav = b; }
        else if (key == "force_vnav") { if (parseBool(value, b)) forceVnav = b; }
        else if (key == "debug") { if (parseBool(value, b)) debug = b; }
    }

    // Migrate the untouched 1.0.0 default mode block.  These four values were
    // the original guessed defaults; a live FF757 build showed CMD=1,
    // LNAV=2, VNAV pitch modes 0/5/6 (early climb / SPD / PTH).  Only migrate
    // the exact legacy combination so a deliberate user setting is preserved.
    if (lnavRollMode == 3 && vnavPitchModeA == 4 &&
        vnavPitchModeB == 5 && apCmdMode == 2) {
        lnavRollMode = 2;
        vnavPitchModeA = 0;
        vnavPitchModeB = 6;
        vnavPitchModeC = 5;
        apCmdMode = 1;
    }

    // Migrate the legacy 1.1.0 default turn lead (1.35).  Starting the turn
    // 35 % early cut the corner and forced a longer bank on roll-out, which
    // showed up as an overshoot.  Only the exact legacy value is migrated.
    if (std::abs(lnavTurnLeadFactor - 1.35) < 1e-6) lnavTurnLeadFactor = 1.0;

    clampValues();
    return true;
}

bool Config::save(const std::string& path) const {
    std::ofstream out(path, std::ios::trunc);
    if (!out.is_open()) return false;

    out << "# 757 LNAV/VNAV Plus configuration\n";
    out << "# Delete this file to restore defaults.\n\n";
    out << "enabled=" << (enabled ? 1 : 0) << "\n";
    out << "enable_lnav=" << (enableLnav ? 1 : 0) << "\n";
    out << "enable_vnav=" << (enableVnav ? 1 : 0) << "\n";
    out << "enable_vnav_smoothing=" << (enableVnavSmoothing ? 1 : 0) << "\n";
    out << "enable_lnav_fd_roll=" << (enableLnavFdRoll ? 1 : 0) << "\n\n";

    out << "lnav_gain=" << lnavGain << "\n";
    out << "lnav_max_intercept_deg=" << lnavMaxInterceptDeg << "\n";
    out << "lnav_direct_intercept_deg=" << lnavDirectInterceptDeg << "\n";
    out << "lnav_xtk_blend_nm=" << lnavXtkBlendNm << "\n";
    out << "lnav_turn_lead_factor=" << lnavTurnLeadFactor << "\n";
    out << "lnav_turn_mode=" << lnavTurnMode << "\n";
    out << "lnav_turn_fd_k_track=" << lnavTurnFdKTrack << "\n";
    out << "lnav_turn_fd_k_track_entry=" << lnavTurnFdKTrackEntry << "\n";
    out << "lnav_turn_fd_tight_radius_nm=" << lnavTurnFdTightRadiusNm << "\n";
    out << "lnav_turn_fd_tight_lead_bank_deg=" << lnavTurnFdTightLeadBankDeg << "\n";
    out << "lnav_turn_fd_radial_lookahead_nm=" << lnavTurnFdRadialLookaheadNm << "\n";
    out << "lnav_turn_fd_roll_in_lead_sec=" << lnavTurnFdRollInLeadSec << "\n";
    out << "lnav_turn_fd_max_lead_deg=" << lnavTurnFdMaxLeadDeg << "\n";
    out << "lnav_turn_fd_roll_out_err_deg=" << lnavTurnFdRollOutErrDeg << "\n";
    out << "lnav_turn_fd_roll_in_sec=" << lnavTurnFdRollInSec << "\n";
    out << "lnav_turn_fd_roll_in_lag_sec=" << lnavTurnFdRollInLagSec << "\n";
    out << "lnav_turn_shallow_lead_factor=" << lnavTurnShallowLeadFactor << "\n";
    out << "lnav_flyby_rf_lookahead_nm=" << lnavFlybyRfLookaheadNm << "\n";
    out << "lnav_rf_radial_lookahead_nm=" << lnavRfRadialLookaheadNm << "\n";
    out << "lnav_rf_roll_lead_sec=" << lnavRfRollLeadSec << "\n";
    out << "lnav_rf_direct_roll=" << (lnavRfDirectRoll ? 1 : 0) << "\n";
    out << "lnav_max_bank_deg=" << lnavMaxBankDeg << "\n";
    out << "lnav_turn_bank_deg=" << lnavTurnBankDeg << "\n";
    out << "lnav_turn_bank_low_kt=" << lnavTurnBankLowKts << "\n";
    out << "lnav_turn_bank_high_kt=" << lnavTurnBankHighKts << "\n";
    out << "lnav_turn_bank_high_deg=" << lnavTurnBankHighDeg << "\n";
    out << "lnav_turn_latch=" << (lnavTurnLatch ? 1 : 0) << "\n";
    out << "lnav_max_course_error_deg=" << lnavMaxCourseErrorDeg << "\n";
    out << "lnav_rollout_lead_deg=" << lnavRolloutLeadDeg << "\n";
    out << "lnav_rf_enabled=" << (lnavRfEnabled ? 1 : 0) << "\n";
    out << "lnav_rf_fd_roll=" << (lnavRfFdRoll ? 1 : 0) << "\n";
    out << "lnav_rf_nav_override=" << (lnavRfNavOverride ? 1 : 0) << "\n";
    out << "lnav_heading_direct=" << (lnavHeadingDirect ? 1 : 0) << "\n";
    out << "lnav_force_cdi=" << (lnavForceCdi ? 1 : 0) << "\n";
    out << "lnav_l1_factor=" << lnavL1Factor << "\n";
    out << "lnav_l1_max_deg=" << lnavL1MaxDeg << "\n";
    out << "lnav_track_damp_gain=" << lnavTrackDampGain << "\n";
    out << "lnav_track_damp_max_deg=" << lnavTrackDampMaxDeg << "\n";
    out << "lnav_min_speed_kts=" << lnavMinSpeedKts << "\n";
    out << "lnav_min_distance_nm=" << lnavMinDistanceNm << "\n";
    out << "lnav_roll_gain=" << lnavRollGain << "\n";
    out << "lnav_max_roll_correction_deg=" << lnavMaxRollCorrectionDeg << "\n";
    out << "lnav_roll_rate_limit_deg_s=" << lnavRollRateLimitDegPerSec << "\n";
    out << "lnav_roll_smoothing_tau_s=" << lnavRollSmoothingTauSec << "\n";
    out << "lnav_bank_direct=" << (lnavBankDirect ? 1 : 0) << "\n";
    out << "lnav_bank_k_track=" << lnavBankKTrack << "\n";
    out << "lnav_bank_k_xtk=" << lnavBankKXtk << "\n";
    out << "lnav_xtk_control_enable=" << lnavXtkControlEnable << "\n";
    out << "lnav_cdi_converge_enable=" << lnavCdiConvergeEnable << "\n";
    out << "lnav_cdi_converge_max_deg=" << lnavCdiConvergeMaxDeg << "\n";
    out << "lnav_cdi_converge_gain_deg_per_nm=" << lnavCdiConvergeGainDegPerNm << "\n";
    out << "lnav_cdi_converge_min_nm=" << lnavCdiConvergeMinNm << "\n";
    out << "lnav_bank_arc_radial_gain=" << lnavBankArcRadialGain << "\n";
    out << "lnav_bank_arc_radial_damp=" << lnavBankArcRadialDamp << "\n";
    out << "lnav_bank_arc_radial_max_deg=" << lnavBankArcRadialMaxDeg << "\n";
    out << "lnav_bank_max_deg=" << lnavBankMaxDeg << "\n";
    out << "lnav_bank_leg_hold_sec=" << lnavBankLegHoldSec << "\n";
    out << "lnav_bank_post_arc_xtk_suppress_sec=" << lnavBankPostArcXtkSuppressSec << "\n";
    out << "lnav_bank_rate_deg_s=" << lnavBankRateDegPerSec << "\n";
    out << "lnav_bank_deadband_deg=" << lnavBankDeadbandDeg << "\n";
    out << "lnav_bank_deadband_nm=" << lnavBankDeadbandNm << "\n";
    out << "lnav_bank_filter_tau_s=" << lnavBankFilterTauSec << "\n";
    out << "lnav_bank_track_rate_damp=" << lnavBankTrackRateDamp << "\n";
    out << "enable_rudder_coord=" << (enableRudderCoord ? 1 : 0) << "\n";
    out << "rudder_coord_max=" << rudderCoordMax << "\n";
    out << "rudder_coord_slew_per_s=" << rudderCoordSlewPerSec << "\n";
    out << "rudder_coord_k_bank=" << rudderCoordKBank << "\n";
    out << "rudder_coord_k_beta=" << rudderCoordKBeta << "\n";
    out << "rudder_coord_k_roll=" << rudderCoordKRoll << "\n";
    out << "rudder_coord_arc_k=" << rudderCoordArcK << "\n";
    out << "rudder_coord_arc_max=" << rudderCoordArcMax << "\n";
    out << "rnp_enabled=" << (rnpEnabled ? 1 : 0) << "\n";
    out << "rnp_nm=" << rnpNm << "\n\n";

    out << "vnav_vs_gain=" << vnavVsGain << "\n";
    out << "vnav_accel_gain=" << vnavAccelGain << "\n";
    out << "vnav_max_correction_deg=" << vnavMaxCorrectionDeg << "\n";
    out << "vnav_rate_limit_deg_s=" << vnavRateLimitDegPerSec << "\n";
    out << "vnav_smoothing_tau_s=" << vnavSmoothingTauSec << "\n";
    out << "vnav_max_vs_fpm=" << vnavMaxVsFpm << "\n";
    out << "vnav_min_distance_nm=" << vnavMinDistanceNm << "\n";
    out << "vnav_max_alt_delta_ft=" << vnavMaxAltDeltaFt << "\n";
    out << "vnav_augment_speed_mode=" << (vnavAugmentSpeedMode ? 1 : 0) << "\n";
    out << "vnav_respect_selected_alt=" << (vnavRespectSelectedAlt ? 1 : 0) << "\n";
    out << "vnav_priority=" << (vnavPriority ? 1 : 0) << "\n";
    out << "vnav_speed_limits_enabled=" << (vnavSpeedLimitsEnabled ? 1 : 0) << "\n";
    out << "vnav_speed_decel_factor_nm_per_10kt=" << vnavSpeedDecelFactorNmPer10Kt << "\n";
    out << "vnav_hard_250_below_ft=" << vnavHard250BelowFt << "\n";
    out << "vnav_path_profile=" << (vnavPathProfile ? 1 : 0) << "\n";
    out << "vnav_path_angle_deg=" << vnavPathAngleDeg << "\n";
    out << "vnav_path_dev_gain=" << vnavPathDevGain << "\n";
    out << "vnav_path_tau_min=" << vnavPathTauMin << "\n";
    out << "vnav_des_takeover=" << (vnavDesTakeover ? 1 : 0) << "\n";
    out << "vnav_takeover_kp=" << vnavTakeoverKp << "\n";
    out << "vnav_takeover_kd_sec=" << vnavTakeoverKdSec << "\n";
    out << "vnav_takeover_bias_tau_sec=" << vnavTakeoverBiasTauSec << "\n";
    out << "vnav_takeover_max_pitch_deg=" << vnavTakeoverMaxPitchDeg << "\n";
    out << "vnav_takeover_alpha_ff=" << (vnavTakeoverAlphaFf ? 1 : 0) << "\n";
    out << "vnav_takeover_ki=" << vnavTakeoverKi << "\n";
    out << "vnav_takeover_i_max_deg=" << vnavTakeoverIntegralMaxDeg << "\n\n";

    out << "cdu_rescan_interval_s=" << cduRescanIntervalSec << "\n";
    out << "cdu_periodic_rescan=" << (cduPeriodicRescan ? 1 : 0) << "\n";
    out << "cdu_scan_on_exec_only=" << (cduScanOnExecOnly ? 1 : 0) << "\n";
    out << "cifp_procedure_route=" << (cifpProcedureRoute ? 1 : 0) << "\n\n";

    out << "# Undocumented FF757 mode enum values.  Change only if the\n";
    out << "# status window shows that a different value is used on your build.\n";
    out << "lnav_roll_mode=" << lnavRollMode << "\n";
    out << "vnav_pitch_mode_a=" << vnavPitchModeA << "\n";
    out << "vnav_pitch_mode_b=" << vnavPitchModeB << "\n";
    out << "vnav_pitch_mode_c=" << vnavPitchModeC << "\n";
    out << "ap_cmd_mode=" << apCmdMode << "\n";
    out << "lnav_wide_mode=" << (lnavWideMode ? 1 : 0) << "\n";
    out << "force_lnav=" << (forceLnav ? 1 : 0) << "\n";
    out << "force_vnav=" << (forceVnav ? 1 : 0) << "\n";
    out << "debug=" << (debug ? 1 : 0) << "\n";

    return out.good();
}

} // namespace lvnv
