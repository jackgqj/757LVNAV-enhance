#include "cdu_reader.h"

#include "geo.h"
#include "log.h"
#include "lr330/cdu_book_adapter.h"
#include "lr330/rf_advance_adapter.h"
#include "sequencing.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "XPLMUtilities.h"
#include "XPLMProcessing.h"

namespace lvnv {

namespace {

// 1.2.111 live RF advance feedback.  Plugin samples guidance+CDI after
// computeLnav once per frame; route index decisions on subsequent refreshes
// consume the LR330 latch decision.  Before the first sample the old geometry
// gate remains authoritative.
a333::RfAdvanceLatch g_rfAdvanceLatch;
bool g_rfAdvanceObserved = false;

int LrClampAdvance(const RouteSnapshot& route, int from, int to, double lat,
                   double lon) {
    const int geo = ClampAdvancePastRfArcs(route, from, to, lat, lon);
    if (geo <= from) return geo;
    const RouteLeg* leg = route.leg(from);
    if (!leg || !leg->rfArc || leg->rfTurn == 0) return geo;
    if (!g_rfAdvanceObserved || g_rfAdvanceLatch.leg != from) return geo;
    // 1.2.112: 1.2.111 let a not-yet-ready latch veto the proven geometric
    // exit gate.  A late CDI sequence sample then held the old RF leg active
    // past its exit, making the next turn visibly late.  Keep the geometry
    // gate authoritative and record the LR330 decision for comparison only;
    // do not let this new latch block sequencing until it has flight proof.
    if (!g_rfAdvanceLatch.last.advance) {
        static int lastHeldLeg = -1;
        if (lastHeldLeg != from) {
            lastHeldLeg = from;
            Logf("LR330 RF advance is not ready at geometric exit (leg %d); geometry gate remains authoritative", from);
        }
    }
    return geo;
}

constexpr int kMaxScanPages = 32;
constexpr double kActionIntervalSec = 0.35;
constexpr double kScanTimeoutSec = 25.0;
constexpr double kRestoreTimeoutSec = 8.0;
constexpr int kMaxStalledPresses = 8;

int RdI(XPLMDataRef ref) {
    if (!ref) return 0;
    const int types = XPLMGetDataRefTypes(ref);
    if (types & xplmType_Int) return XPLMGetDatai(ref);
    if (types & xplmType_Float) return static_cast<int>(XPLMGetDataf(ref));
    if (types & xplmType_Double) return static_cast<int>(XPLMGetDatad(ref));
    return 0;
}

float RdF(XPLMDataRef ref) {
    if (!ref) return 0.0f;
    const int types = XPLMGetDataRefTypes(ref);
    if (types & xplmType_Float) return XPLMGetDataf(ref);
    if (types & xplmType_Double) return static_cast<float>(XPLMGetDatad(ref));
    if (types & xplmType_Int) return static_cast<float>(XPLMGetDatai(ref));
    return 0.0f;
}

double RdD(XPLMDataRef ref) {
    if (!ref) return 0.0;
    const int types = XPLMGetDataRefTypes(ref);
    if (types & xplmType_Double) return XPLMGetDatad(ref);
    if (types & xplmType_Float) return static_cast<double>(XPLMGetDataf(ref));
    if (types & xplmType_Int) return static_cast<double>(XPLMGetDatai(ref));
    return 0.0;
}

bool ValidLatLon(double lat, double lon) {
    return std::isfinite(lat) && std::isfinite(lon) && std::abs(lat) <= 90.0 &&
           std::abs(lon) <= 180.0 && !(std::abs(lat) < 0.00001 && std::abs(lon) < 0.00001);
}

// Content signature of a displayed LEGS page.  Used to scan once per visible
// page change and to avoid rescanning the same MOD page that was already
// scanned and rejected.  Only structural content is hashed: the FF757 rewrites
// the estimated altitude and the printed leg distance continuously as the
// aircraft flies (".819/FL351", "129NM"), so including them made every poll
// look like a page edit and rescanned the whole CDU every few seconds - the
// visible hitch ("卡了一下").  Hard constraints still trigger a rescan.
std::string PageSignature(const CduPage& page) {
    std::string s;
    s.reserve(192);
    s += page.title;
    s += '|';
    s += page.routeName;
    s += '|';
    s += std::to_string(page.page);
    s += '/';
    s += std::to_string(page.pageCount);
    for (const CduLeg& leg : page.legs) {
        s += '|';
        s += leg.id;
        s += ',';
        s += std::to_string(leg.constraintAltFt);
        s += static_cast<char>('0' + static_cast<int>(leg.altConstraint));
        s += ',';
        s += std::to_string(leg.constraintSpeedKt);
        if (leg.hold) s += 'H';
        if (leg.discontinuity) s += 'D';
    }
    return s;
}

// Active-index gating (WaypointBehind / ActiveFixReached /
// ClampAdvancePastRfArcs / RescanKeepIndex) lives in sequencing.h so it can
// be unit-tested without XPLM.

// FF757 program-generated pseudo entries are written in parentheses:
//   (500)/(520)  origin/destination placeholders
//   (INTC)       course-to-intercept point of a VI/CI leg
//   (D336C)      DME/pseudo fix produced by the FMS
// None of them is a fixed navdata fix.  In particular (INTC) slides along the
// intercept heading as the aircraft moves, so its CDU course/distance must
// never be turned into a fixed waypoint.
bool IsPseudoFixIdent(const std::string& id) {
    return id.size() >= 3 && id.front() == '(' && id.back() == ')';
}

bool IsInterceptPseudoIdent(const std::string& id) {
    return IsPseudoFixIdent(id) && id.find("INTC") != std::string::npos;
}

bool IdentEquals(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (std::toupper(static_cast<unsigned char>(a[i])) !=
            std::toupper(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return true;
}

// Rebuild an (INTC) pseudo-fix from the CIFP VI/CI courses.  The previous real
// fix comes from the route when it is still in the CDU cache (the cache often
// starts at the active waypoint, so it may be absent); in that case the CIFP
// row names it and it is resolved through the nav database.
bool ComputeInterceptForPseudo(CifpDatabase& cifp, NavDatabase& nav,
                               const std::vector<CduLeg>& legs,
                               const RouteSnapshot& route, size_t index,
                               double anchorLat, double anchorLon, double magVar,
                               double& outLat, double& outLon) {
    int prev = -1;
    for (int i = static_cast<int>(index) - 1; i >= 0; --i) {
        if (!IsPseudoFixIdent(legs[static_cast<size_t>(i)].id) &&
            route.wpts[static_cast<size_t>(i)].posValid) {
            prev = i;
            break;
        }
    }
    int next = -1;
    for (int i = static_cast<int>(index) + 1;
         i < static_cast<int>(legs.size()); ++i) {
        if (!IsPseudoFixIdent(legs[static_cast<size_t>(i)].id) &&
            route.wpts[static_cast<size_t>(i)].posValid) {
            next = i;
            break;
        }
    }
    if (next < 0) return false;

    const RouteWaypoint& nextWpt = route.wpts[static_cast<size_t>(next)];
    const std::string& nextId = nextWpt.id;
    double refLat = nextWpt.lat;
    double refLon = nextWpt.lon;
    if (prev >= 0) {
        refLat = (refLat + route.wpts[static_cast<size_t>(prev)].lat) * 0.5;
        refLon = (refLon + route.wpts[static_cast<size_t>(prev)].lon) * 0.5;
    }

    std::string icao;
    if (!cifp.nearestAirportIcao(refLat, refLon, 60.0, icao)) return false;

    const std::vector<CifpInterceptRow>& rows = cifp.interceptsForAirport(icao);
    bool found = false;
    double bestDistance = 1.0e30;

    for (const CifpInterceptRow& row : rows) {
        if (!IdentEquals(row.nextFix, nextId)) continue;

        double prevLat = 0.0;
        double prevLon = 0.0;
        if (prev >= 0 && IdentEquals(legs[static_cast<size_t>(prev)].id,
                                     row.prevFix)) {
            prevLat = route.wpts[static_cast<size_t>(prev)].lat;
            prevLon = route.wpts[static_cast<size_t>(prev)].lon;
        } else if (prev < 0) {
            std::vector<NavFix> fixes;
            if (!nav.resolveNative(std::vector<std::string>{row.prevFix}, anchorLat,
                             anchorLon, fixes) ||
                fixes.empty() || !fixes[0].valid) {
                continue;
            }
            prevLat = fixes[0].lat;
            prevLon = fixes[0].lon;
        } else {
            continue;   // a different previous fix: another procedure's row
        }

        double lat = 0.0;
        double lon = 0.0;
        if (!CifpDatabase::ComputeInterceptPoint(
                row, prevLat, prevLon, nextWpt.lat, nextWpt.lon, magVar,
                lat, lon)) {
            continue;
        }
        const double toNext = distanceNm(lat, lon, nextWpt.lat, nextWpt.lon);
        if (!std::isfinite(toNext) || toNext > 20.0) continue;
        if (toNext < bestDistance) {
            bestDistance = toNext;
            outLat = lat;
            outLon = lon;
            found = true;
        }
    }
    return found;
}

} // namespace

void CduRouteReader::observeRfAdvance(double lat, double lon,
                                      double cdiDistanceNm,
                                      double cdiCourseMagDeg,
                                      bool haveGuidance,
                                      bool flybyArcActive, double turnProgress,
                                      const std::string& source) {
    a333::RfAdvanceFeedback fb;
    fb.cdiDistanceNm = cdiDistanceNm;
    fb.cdiCourseMagDeg = cdiCourseMagDeg;
    fb.haveGuidance = haveGuidance;
    fb.flybyArcActive = flybyArcActive;
    fb.turnProgress = turnProgress;
    fb.source = source;
    a333::UpdateRfAdvance(route_, activeIndex_, lat, lon, fb, g_rfAdvanceLatch);
    g_rfAdvanceObserved = true;
}

void CduRouteReader::resetRfAdvanceLatch() {
    g_rfAdvanceLatch = a333::RfAdvanceLatch{};
    g_rfAdvanceObserved = false;
}

CduRouteReader::CduRouteReader() {
    // No XPLM calls here.  This constructor runs as a static initializer
    // (global object), i.e. inside DllMain during LoadLibrary.  Calling XPLM
    // from DllMain is undefined and was failing with "DLL initialization
    // routine failed" (error 1114) on some machines.  Refs are bound lazily
    // from update() on the first flight-loop tick.
}

void CduRouteReader::bindRefs() {
    left_.lines = XPLMFindDataRef("1-sim/cduL/display/numOfLines");
    left_.width = XPLMFindDataRef("1-sim/cduL/display/numOfSymbolsInLine");
    left_.symbols = XPLMFindDataRef("1-sim/cduL/display/symbols");
    left_.prevPage = XPLMFindDataRef("757Avionics/CDU/prev_page");
    left_.nextPage = XPLMFindDataRef("757Avionics/CDU/next_page");

    right_.lines = XPLMFindDataRef("1-sim/cduR/display/numOfLines");
    right_.width = XPLMFindDataRef("1-sim/cduR/display/numOfSymbolsInLine");
    right_.symbols = XPLMFindDataRef("1-sim/cduR/display/symbols");
    right_.prevPage = XPLMFindDataRef("757Avionics/CDU2/prev_page");
    right_.nextPage = XPLMFindDataRef("757Avionics/CDU2/next_page");

    vtk_ = XPLMFindDataRef("757Avionics/fms/vtk");
    airnavDis_ = XPLMFindDataRef("757Avionics/fms/AirnavDis");
    airnavFromTo_ = XPLMFindDataRef("757Avionics/fms/AirnavFromTo");
    airnavDtk_ = XPLMFindDataRef("757Avionics/fms/AirnavDtk");
    airnavBrg_ = XPLMFindDataRef("757Avionics/fms/AirnavBrg");
    yAgl_ = XPLMFindDataRef("sim/flightmodel/position/y_agl");
    latRef_ = XPLMFindDataRef("sim/flightmodel/position/latitude");
    lonRef_ = XPLMFindDataRef("sim/flightmodel/position/longitude");
    magVar_ = XPLMFindDataRef("sim/flightmodel/position/magnetic_variation");
    psiRef_ = XPLMFindDataRef("sim/flightmodel/position/true_psi");

    if (!navRootSet_) {
        char root[512] = {0};
        XPLMGetSystemPath(root);
        if (root[0]) {
            nav_.setRootPath(root);
            cifp_.setRootPath(root);
            navRootSet_ = true;
        }
    }
}

void CduRouteReader::setRescanInterval(double seconds) {
    if (seconds >= 0.0 && seconds <= 600.0) rescanIntervalSec_ = seconds;
}

void CduRouteReader::preloadNavData() {
    if (!navRootSet_) {
        char root[512] = {0};
        XPLMGetSystemPath(root);
        if (root[0]) {
            nav_.setRootPath(root);
            cifp_.setRootPath(root);
            navRootSet_ = true;
        }
    }
    if (navRootSet_) nav_.preload();
}

const char* CduRouteReader::scanStateName() const {
    switch (state_) {
    case ScanState::Idle: return "idle";
    case ScanState::SeekFirst: return "seek-first";
    case ScanState::Collect: return "collect";
    case ScanState::Restore: return "restore";
    }
    return "unknown";
}

void CduRouteReader::releaseButton(double elapsed) {
    if (pressedRef_ && elapsed >= releaseAt_) {
        XPLMSetDatai(pressedRef_, 0);
        pressedRef_ = nullptr;
    }
}

void CduRouteReader::press(XPLMDataRef ref, double elapsed) {
    if (!ref) return;
    if (elapsed - lastPress_ < 0.35) return;
    if (pressedRef_) {
        XPLMSetDatai(pressedRef_, 0);
        pressedRef_ = nullptr;
    }
    XPLMSetDatai(ref, 1);
    pressedRef_ = ref;
    releaseAt_ = elapsed + 0.06;
    lastPress_ = elapsed;
}

bool CduRouteReader::readScreen(CduRefs& refs, std::vector<std::string>& rows) {
    lastReadBytes_ = -1;
    lastReadTotal_ = 0;
    if (!refs.complete()) return false;
    int lines = RdI(refs.lines);
    int width = RdI(refs.width);
    lines = std::max(1, std::min(lines, 32));
    width = std::max(1, std::min(width, 64));
    const int total = lines * width;
    // Size the buffer for a full 32x64 screen regardless of what the line/width
    // datarefs currently report.  A custom CDU display accessor that ignores
    // inMaxLength (right after a page change) could otherwise write past the
    // reported size and corrupt the heap; the resulting crash surfaced later,
    // inside a string helper during the route rebuild.
    constexpr size_t kMaxScreenBytes = 32 * 64;
    std::vector<char> buffer(kMaxScreenBytes, ' ');
    const int bytes = XPLMGetDatab(refs.symbols, buffer.data(), 0, total);
    lastReadBytes_ = bytes;
    lastReadTotal_ = total;
    if (bytes < total) return false;

    rows.resize(static_cast<size_t>(lines));
    for (int r = 0; r < lines; ++r) {
        std::string& line = rows[static_cast<size_t>(r)];
        line.assign(static_cast<size_t>(width), ' ');
        for (int c = 0; c < width; ++c) {
            char ch = buffer[static_cast<size_t>(r * width + c)];
            if (ch < 32 || ch > 126) ch = ' ';
            line[static_cast<size_t>(c)] = ch;
        }
    }
    return true;
}

CduRouteReader::CduRefs* CduRouteReader::chooseSide(std::vector<std::string>& rows,
                                                    CduPage& page) {
    // Prefer the right (second) CDU so the captain's left CDU stays free.
    // Fall back to the left CDU only when the right one is not on a LEGS page.
    bool fullRead = false;
    int bestBytes = -1;
    int bestTotal = 0;
    for (CduRefs* side : {&right_, &left_}) {
        std::vector<std::string> candidate;
        if (!readScreen(*side, candidate)) {
            if (lastReadBytes_ > bestBytes) {
                bestBytes = lastReadBytes_;
                bestTotal = lastReadTotal_;
            }
            continue;
        }
        fullRead = true;
        if (!IsCduLegsPage(candidate)) continue;
        CduPage parsed = ParseCduLegsPage(candidate);
        if (!parsed.valid) continue;
        rows = std::move(candidate);
        page = std::move(parsed);
        lastError_.clear();
        return side;
    }

    if (fullRead) {
        lastError_ = "CDU is not showing a LEGS page";
    } else if (bestBytes >= 0 && bestTotal > 0) {
        char msg[128];
        std::snprintf(msg, sizeof(msg),
                      "CDU display short read (%d/%d bytes); open a CDU screen",
                      bestBytes, bestTotal);
        lastError_ = msg;
    } else {
        lastError_ = "CDU display datarefs missing";
    }
    return nullptr;
}

void CduRouteReader::readAircraftPosition(double& lat, double& lon) {
    lat = RdD(latRef_);
    lon = RdD(lonRef_);
}

double CduRouteReader::readAircraftTrackTrue() { return RdF(psiRef_); }

void CduRouteReader::readAirnav(double& distanceNm, int& fromTo) {
    distanceNm = RdF(airnavDis_);
    fromTo = RdI(airnavFromTo_);
}

// Compares the currently displayed LEGS page against the cached route.  This
// catches route edits (altitude changes, inserted/deleted legs) without paging
// through all six pages.  The FF757 may start page 1 at the active waypoint,
// so the first displayed ident is located anywhere in the cache first.
bool CduRouteReader::pageMatchesCache(const CduPage& page) const {
    if (!cacheValid_ || !page.valid || page.legs.empty()) return true;
    // Do not compare pageCount here: the last page of a route can be shorter
    // than the cached page count and would otherwise trigger endless rescans.

    const std::string& firstId = page.legs.front().id;
    size_t start = cache_.legs.size();
    for (size_t i = 0; i < cache_.legs.size(); ++i) {
        if (cache_.legs[i].id == firstId) {
            start = i;
            break;
        }
    }
    if (start >= cache_.legs.size()) return false;

    for (size_t i = 0; i < page.legs.size(); ++i) {
        const size_t idx = start + i;
        if (idx >= cache_.legs.size()) return false;
        const CduLeg& displayed = page.legs[i];
        const CduLeg& cached = cache_.legs[idx];
        if (displayed.id != cached.id) return false;
        if (displayed.altFt > 0 && cached.altFt > 0 &&
            std::abs(displayed.altFt - cached.altFt) > 50) {
            return false;
        }
        // A dynamic pseudo-fix prints its remaining distance to the intercept,
        // which changes every poll; comparing it would rescan the CDU
        // continuously while a VI/CI leg is active.
        if (!IsPseudoFixIdent(displayed.id) &&
            displayed.legDistanceNm > 0.05 && cached.legDistanceNm > 0.05 &&
            std::abs(displayed.legDistanceNm - cached.legDistanceNm) > 0.2) {
            return false;
        }
    }
    return true;
}

// The FF757's AirnavDis/AirnavBrg describe its own active waypoint.  Matching
// both distance and bearing against the cached route is a much stronger
// active-index source than a one-waypoint-at-a-time distance heuristic, and it
// works even while the CDU is left on a page other than LEGS page 1.  Without
// this, passing a fix could leave the plugin one or more legs behind, the
// route course then disagreed with the GPS CDI, and LNAV fell back to CDI
// steering.
bool CduRouteReader::syncActiveFromAirnav(double airnavDistanceNm, double bearingDeg) {
    if (!cacheValid_ || route_.wpts.empty()) return false;

    double lat = 0.0;
    double lon = 0.0;
    readAircraftPosition(lat, lon);
    if (!ValidLatLon(lat, lon)) return false;

    const double magVar = RdF(magVar_);
    const int count = static_cast<int>(route_.wpts.size());
    int best = -1;
    double bestScore = 1.0e30;
    double bestDistDiff = 0.0;
    double bestBrgDiff = 0.0;

    // The FF757 computes pseudo-fixes such as (INTC) on top of an existing
    // waypoint, so two route entries can sit at the same coordinates.  Distance
    // and bearing alone then pick the lowest index, and the active leg jumps
    // backwards: live, active moved from UGOVA (index 2) to (INTC) (index 0)
    // at the same position, the CIFP annotated the stale leg with the ZULS RF
    // arc LS987, and LNAV flew 12.8 NM off the real course.  Collect every
    // near-tied candidate and keep the one closest to the current active
    // index instead of rewinding.
    struct Candidate {
        int index;
        double score;
        double distDiff;
        double brgDiff;
    };
    std::vector<Candidate> candidates;

    for (int i = 0; i < count; ++i) {
        const RouteWaypoint& w = route_.wpts[static_cast<size_t>(i)];
        if (!w.posValid) continue;
        // A dynamic FF757 pseudo-fix ((INTC), (D336C), (500)...) is not a
        // steerable target: its position moves with the aircraft and matching
        // it pulled the active index off the real fix (live ZGSZ 33: active
        // moved onto a phantom (INTC) and the active leg reversed to 158 deg).
        if (IsPseudoFixIdent(w.id)) continue;
        const double d = distanceNm(lat, lon, w.lat, w.lon);
        if (!std::isfinite(d)) continue;
        const double dDiff = std::abs(d - airnavDistanceNm);
        if (dDiff > 2.0) continue;

        const double brgTrue = bearingTrue(lat, lon, w.lat, w.lon);
        const double brgDiffTrue = std::abs(normalize180(brgTrue - bearingDeg));
        const double brgDiffMag = std::abs(normalize180(brgTrue - (bearingDeg + magVar)));
        const double bDiff = std::min(brgDiffTrue, brgDiffMag);
        if (bDiff > 35.0) continue;

        const double score = dDiff * 10.0 + bDiff * 0.1;
        candidates.push_back(Candidate{i, score, dDiff, bDiff});
        if (score < bestScore) {
            bestScore = score;
            bestDistDiff = dDiff;
            bestBrgDiff = bDiff;
            best = i;
        }
    }

    if (best < 0 || bestDistDiff > 1.5 || bestBrgDiff > 25.0) return false;

    // Tie-break: 0.5 score is 0.05 NM or 5 deg, enough to treat two fixes at
    // the same point as equal without merging genuinely distinct waypoints.
    if (activeIndex_ >= 0 && activeIndex_ < count) {
        int chosen = best;
        double chosenGap = std::abs(best - activeIndex_);
        for (const Candidate& c : candidates) {
            if (c.score > bestScore + 0.5 || c.distDiff > 1.5 || c.brgDiff > 25.0) {
                continue;
            }
            const double gap = std::abs(c.index - activeIndex_);
            if (gap < chosenGap) {
                chosen = c.index;
                chosenGap = gap;
                bestDistDiff = c.distDiff;
                bestBrgDiff = c.brgDiff;
            }
        }
        best = chosen;
    }

    // The airnav anchor may not rewind the route.  Live ZULS 28R, 2026-11-28:
    // while the aircraft sat on the runway the threshold reference at index 0
    // (RW10L) matched AirnavDis as well as the real active fix did, so this
    // anchor dragged the index 3 (LS606) -> 0 about 300 times while LEGS page 1
    // pushed it back 0 -> 3 just as often.  The merged route kept activeLeg = 0
    // (the single-point leg), guidance stayed on ROUTE/SYNTH and none of the
    // CIFP RF arcs on the departure ever engaged.  A rewind is now allowed at
    // most one leg, and only when the aircraft has *not* already flown past the
    // waypoint it would rewind to; anything else has to come from the CDU page.
    if (best < activeIndex_) {
        const int back = activeIndex_ - best;
        const bool passed = WaypointBehind(route_, best, lat, lon);
        if (back > 1 || passed) {
            Logf("CDU active sync rejected: %d (%s) -> %d (%s) back=%d passed=%d",
                 activeIndex_,
                 (activeIndex_ >= 0 && activeIndex_ < count)
                     ? route_.wpts[static_cast<size_t>(activeIndex_)].id.c_str()
                     : "-",
                 best, route_.wpts[static_cast<size_t>(best)].id.c_str(),
                 back, passed ? 1 : 0);
            return true;
        }
    } else if (best > activeIndex_) {
        // Never abandon a corner early.  The FF757 sequences at the turn
        // initiation point, so AirnavDis can name a fix one leg ahead while the
        // aircraft is still several miles before the fix it has to turn at;
        // following that killed the fly-by arc (ZSPD NINAS -> LASAN above).
        if (!ActiveFixReached(route_, activeIndex_, lat, lon,
                              readAircraftTrackTrue())) {
            // Reported once per (fix, target) pair: the airnav poll runs every
            // 0.5 s and a 90 deg arc is held for a minute, which used to log
            // 400+ identical lines per departure (~15% of the log file).
            const char* holdId =
                (activeIndex_ >= 0 && activeIndex_ < count)
                    ? route_.wpts[static_cast<size_t>(activeIndex_)].id.c_str()
                    : "-";
            const std::string& holdTarget =
                route_.wpts[static_cast<size_t>(best)].id;
            if (lastSyncHoldId_ != holdId || lastSyncHoldTarget_ != holdTarget) {
                Logf("CDU active sync held (fix ahead): %d (%s) stays, anchor wanted %d (%s) airnavDist=%.2f",
                     activeIndex_,
                     holdId, best, holdTarget.c_str(), airnavDistanceNm);
                lastSyncHoldId_ = holdId;
                lastSyncHoldTarget_ = holdTarget;
            }
            return true;
        }
        lastSyncHoldId_.clear();
        lastSyncHoldTarget_.clear();
        // The anchor must not sequence past an RF arc the aircraft has not
        // flown yet.  AirnavDis points at the FF757's active fix, and the FF757
        // sequences straight legs, so on a chain of arcs it can name a fix one
        // arc ahead while the current arc is still being turned.
        const int allowed =
            LrClampAdvance(route_, activeIndex_, best, lat, lon);
        if (allowed != best) {
            Logf("CDU active sync held on arc: %d (%s) -> %d (%s), anchor wanted %d (%s)",
                 activeIndex_,
                 (activeIndex_ >= 0 && activeIndex_ < count)
                     ? route_.wpts[static_cast<size_t>(activeIndex_)].id.c_str()
                     : "-",
                 allowed, route_.wpts[static_cast<size_t>(allowed)].id.c_str(),
                 best, route_.wpts[static_cast<size_t>(best)].id.c_str());
            best = allowed;
        }
    }

    if (best != activeIndex_) {
        Logf("CDU active sync: %d (%s) -> %d (%s) airnavDist=%.2f brg=%.1f dDiff=%.2f bDiff=%.1f",
             activeIndex_,
             (activeIndex_ >= 0 && activeIndex_ < count)
                 ? route_.wpts[static_cast<size_t>(activeIndex_)].id.c_str()
                 : "-",
             best, route_.wpts[static_cast<size_t>(best)].id.c_str(),
             airnavDistanceNm, bearingDeg, bestDistDiff, bestBrgDiff);
        activeIndex_ = best;
        buildSnapshot();
    }
    return true;
}

void CduRouteReader::update(double elapsedSeconds) {
    const double elapsed = elapsedSeconds;
    if (!navRootSet_) bindRefs();
    if (elapsed - lastBind_ > 5.0) {
        bindRefs();
        lastBind_ = elapsed;
    }
    releaseButton(elapsed);

    if (state_ == ScanState::Idle) {
        pollIdle(elapsed);
        advanceActiveIfNeeded(elapsed);
    } else {
        updateScan(elapsed);
    }
}

void CduRouteReader::pollIdle(double elapsed) {
    if (elapsed - lastPoll_ < 0.5) return;
    lastPoll_ = elapsed;

    std::vector<std::string> rows;
    CduPage page;
    CduRefs* side = chooseSide(rows, page);
    if (!side) {
        // chooseSide has set lastError_ with the specific reason (no LEGS
        // page, short display read, or missing display datarefs).
        return;
    }

    // Optional EXEC-only mode (kept for users who prefer it).  In the default
    // content-change mode a MOD page is scanned once if its content changes,
    // but the scanner keeps the previous ACT cache if the scan result is MOD.
    if (scanOnExecOnly_ && !page.activeRoute) {
        pendingExec_ = true;
        lastError_ = "route is MOD; waiting for EXEC";
        return;
    }

    const std::string signature = PageSignature(page);
    const bool pageChangedSinceLastScan = signature != lastPageSignature_;
    const bool routeChanged = cacheValid_ && !cache_.routeName.empty() &&
                              !page.routeName.empty() &&
                              page.routeName != cache_.routeName;
    const bool contentChanged = (!cacheValid_ || !pageMatchesCache(page)) &&
                                pageChangedSinceLastScan;
    const bool periodic = cacheValid_ && rescanIntervalSec_ > 0.0 &&
                          elapsed - lastScan_ > rescanIntervalSec_;

    bool needScan;
    if (scanOnExecOnly_) {
        needScan = !cacheValid_ || scanRequested_ || pendingExec_ || routeChanged;
    } else {
        // Content-change mode: one scan per visible page change.  The same
        // rejected MOD page is not rescanned until its content changes.
        needScan = scanRequested_ || contentChanged || periodic || routeChanged;
    }

    if (needScan) {
        if (!side->canPage()) {
            lastError_ = "CDU page keys unavailable; cannot scan";
            scanRequested_ = false;
            pendingExec_ = false;
            return;
        }
        lastPageSignature_ = signature;
        const char* reason = contentChanged ? "page-content"
                             : !cacheValid_ ? "initial"
                             : pendingExec_ ? "exec"
                             : scanRequested_ ? "requested"
                             : routeChanged ? "route-name"
                             : "periodic";
        Logf("CDU scan queued (%s): page %d/%d route=%s", reason, page.page,
             page.pageCount, page.routeName.empty() ? "-" : page.routeName.c_str());
        startScan(page, *side, elapsed);
        return;
    }

    updateActiveFromScreen(page, elapsed);
}

void CduRouteReader::startScan(const CduPage& page, CduRefs& refs, double elapsed) {
    scanSide_ = &refs;
    scanPage_ = page;
    originalPage_ = std::max(1, page.page);
    scanPageCount_ = std::clamp(page.pageCount, 1, kMaxScanPages);
    scannedPages_.clear();
    lastCollectedPage_ = 0;
    scanStarted_ = elapsed;
    restoreStarted_ = elapsed;
    lastAction_ = elapsed;
    collectStall_ = 0;
    seekStall_ = 0;
    scanRequested_ = false;
    pendingExec_ = false;
    lastError_ = "scanning CDU LEGS pages";

    Logf("CDU scan begin: side=%s page=%d/%d route=%s",
         scanSide_ == &right_ ? "R" : "L", originalPage_, scanPageCount_,
         scanPage_.routeName.empty() ? "-" : scanPage_.routeName.c_str());

    if (scanPageCount_ <= 1 && page.page <= 1) {
        scannedPages_.push_back(page);
        lastCollectedPage_ = 1;
        state_ = ScanState::Restore;
        restoreStarted_ = elapsed;
    } else {
        state_ = ScanState::SeekFirst;
    }
}

void CduRouteReader::updateScan(double elapsed) {
    if (!scanSide_ || elapsed - lastAction_ < kActionIntervalSec) return;

    // Hard overall limit.  A failed page key or a CDU that stops updating must
    // never leave the reader permanently in the scanning state.
    if (elapsed - scanStarted_ > kScanTimeoutSec) {
        Logf("CDU scan timeout in state=%s (pages=%zu last=%d/%d)",
             scanStateName(), scannedPages_.size(), lastCollectedPage_,
             scanPageCount_);
        if (state_ == ScanState::Restore) {
            finishScan(elapsed);
        } else {
            abortScan(elapsed);
        }
        return;
    }

    std::vector<std::string> rows;
    if (!readScreen(*scanSide_, rows)) {
        return;
    }
    CduPage page = ParseCduLegsPage(rows);
    if (!page.valid) {
        // The CDU left the LEGS page (user input or a display glitch).  Stop
        // pressing keys; finish with what has been collected so far.
        lastError_ = "CDU left the LEGS page during scan";
        Logf("CDU scan stopped: %s", lastError_.c_str());
        finishScan(elapsed);
        return;
    }

    switch (state_) {
    case ScanState::SeekFirst:
        if (page.page <= 1) {
            scannedPages_.push_back(page);
            lastCollectedPage_ = 1;
            lastAction_ = elapsed;
            seekStall_ = 0;
            if (scanPageCount_ <= 1) {
                state_ = ScanState::Restore;
                restoreStarted_ = elapsed;
            } else {
                state_ = ScanState::Collect;
                press(scanSide_->nextPage, elapsed);
            }
        } else {
            if (++seekStall_ > kMaxStalledPresses) {
                Logf("CDU seek-first stalled at page %d; aborting", page.page);
                abortScan(elapsed);
                return;
            }
            press(scanSide_->prevPage, elapsed);
            lastAction_ = elapsed;
        }
        break;

    case ScanState::Collect:
        if (page.page > lastCollectedPage_) {
            scannedPages_.push_back(page);
            lastCollectedPage_ = page.page;
            lastAction_ = elapsed;
            collectStall_ = 0;
            if (page.page >= scanPageCount_) {
                state_ = ScanState::Restore;
                restoreStarted_ = elapsed;
            } else {
                press(scanSide_->nextPage, elapsed);
            }
        } else if (page.page >= 1 && page.page < scanPageCount_) {
            if (++collectStall_ > kMaxStalledPresses) {
                Logf("CDU page-next stalled at page %d/%d; aborting", page.page,
                     scanPageCount_);
                abortScan(elapsed);
                return;
            }
            press(scanSide_->nextPage, elapsed);
            lastAction_ = elapsed;
        }
        break;

    case ScanState::Restore:
        if (elapsed - restoreStarted_ > kRestoreTimeoutSec) {
            Logf("CDU page restore timeout (on page %d, wanted %d); finishing",
                 page.page, originalPage_);
            finishScan(elapsed);
            return;
        }
        if (page.page == originalPage_) {
            finishScan(elapsed);
        } else if (page.page > originalPage_) {
            press(scanSide_->prevPage, elapsed);
            lastAction_ = elapsed;
        } else {
            press(scanSide_->nextPage, elapsed);
            lastAction_ = elapsed;
        }
        break;

    default:
        break;
    }
}

void CduRouteReader::abortScan(double elapsed) {
    lastError_ = "CDU scan aborted";
    state_ = ScanState::Restore;
    restoreStarted_ = elapsed;
    lastAction_ = elapsed;
    if (!scanSide_ || !scanSide_->canPage()) finishScan(elapsed);
}

void CduRouteReader::finishScan(double elapsed) {
    CduRoute merged;
    for (const CduPage& page : scannedPages_) AppendCduPage(merged, page);

    const bool collectedAll = !scannedPages_.empty() &&
                              lastCollectedPage_ >= scanPageCount_;
    const bool haveNewRoute = merged.valid && !merged.legs.empty();

    if (haveNewRoute && (!collectedAll && cacheValid_)) {
        // A partial scan must never replace a complete cached route.
        lastError_ = "CDU scan incomplete; using cached route";
        Logf("CDU scan incomplete: collected=%zu lastPage=%d/%d; cached route kept (%zu legs)",
             scannedPages_.size(), lastCollectedPage_, scanPageCount_,
             cache_.legs.size());
    } else if (haveNewRoute) {
        int initialActive = 0;
        // A LEGS page that starts on a dynamic pseudo-fix ((INTC)/(D336C))
        // must not make that moving point the active target.  Keep the first
        // real fix on the page instead.
        if (IsPseudoFixIdent(merged.legs.front().id)) {
            for (int i = 0; i < static_cast<int>(merged.legs.size()); ++i) {
                if (!IsPseudoFixIdent(merged.legs[static_cast<size_t>(i)].id)) {
                    initialActive = i;
                    break;
                }
            }
        }
        // Waypoint to keep active across the rescan.  A rescan used to reset
        // activeIndex_ to 0 every time, which restarted the page-1/geometry
        // tug-of-war around the ZULS pseudo-fixes.  Page 1 may pull the
        // kept index forward but never back (see RescanKeepIndex): the page
        // value goes stale while the scan pages through the CDU, and the
        // Airnav anchor keeps advancing meanwhile.
        std::string keepActiveId;
        // The FF757 LEGS page usually starts at the active waypoint, so a
        // rescan mid-route drops the fix behind it.  Keep the previously
        // scanned inbound fix when the new page set starts at the old active
        // waypoint.  That gives the geometry layer a real leg without asking
        // the avionics for a course.
        bool lrBookApplied = false;
        if (cacheValid_ && !cache_.legs.empty() &&
            cache_.routeName == merged.routeName) {
            int oldActive = activeIndex_;
            if (oldActive < 0) oldActive = 0;
            if (oldActive >= static_cast<int>(cache_.legs.size())) {
                oldActive = static_cast<int>(cache_.legs.size()) - 1;
            }
            int keepIdx = RescanKeepIndex(oldActive, screenActiveIndex_,
                                          screenActiveFresh(),
                                          static_cast<int>(cache_.legs.size()));
            keepActiveId = cache_.legs[static_cast<size_t>(keepIdx)].id;

            // 1.2.109: LR330 route_book_merge + route_reanchor take over the
            // live CDU scan merge.  CduLeg destinations are adapted to the
            // alternating waypoint/leg book; payload CduLeg fields survive
            // round-trip.  Keep the old FF757 heuristics below as a fallback
            // only if the LR330 adapter cannot produce any waypoint.
            {
                const std::vector<a333::CduBookRow> oldRows =
                    a333::BuildCduBookRows(cache_.legs);
                const std::vector<a333::CduBookRow> newRows =
                    a333::BuildCduBookRows(merged.legs);
                if (!oldRows.empty() && !newRows.empty()) {
                    const a333::RouteBookMergePlan plan =
                        a333::PlanRouteBookMerge(oldRows, newRows, keepActiveId);
                    const std::vector<a333::CduBookRow> mergedRows =
                        a333::ApplyRouteBookMerge(oldRows, newRows, plan);
                    std::vector<lvnv::CduLeg> mergedLegs =
                        a333::ExtractCduLegs(mergedRows);
                    if (!mergedLegs.empty()) {
                        // 1.2.122: merge chooses with keepActiveId, which is
                        // cache_.legs[keepIdx].id (RescanKeepIndex may pull
                        // oldActive forward using the fresh screen).  Using
                        // oldActive here made the reanchor context disagree
                        // with the merge's active fix; at LS819 it parked the
                        // index one leg early (ROUTE) until a later CDU page
                        // sync advanced to the RF leg after ~1/3 of the turn.
                        const a333::RouteReanchorContext previous =
                            a333::ReanchorContextForActive(oldRows, keepIdx);
                        const int selected = a333::SelectReanchorWaypoint(
                            a333::BuildReanchorCandidates(mergedRows), previous);
                        merged.legs = std::move(mergedLegs);
                        if (selected >= 0) initialActive = selected / 2;
                        if (initialActive < 0 ||
                            initialActive >= static_cast<int>(merged.legs.size()))
                            initialActive = 0;
                        lrBookApplied = true;
                        Logf("LR330 book takeover: action=%d old=%zu new=%zu rows=%zu legs=%zu active=%d",
                             static_cast<int>(plan.action), oldRows.size(),
                             newRows.size(), mergedRows.size(), merged.legs.size(),
                             initialActive);
                    }
                }
            }
            if (!lrBookApplied) {
            const std::string& newFirst = merged.legs.front().id;
            // Keep up to two legs that preceded the new first fix.  The LEGS
            // page normally starts at the active waypoint, so a rescan during
            // a turn dropped the inbound leg and left guidance without the
            // geometry for its fly-by arc (live: the SUPAR scan returned
            // active=0 with SUPAR as wpt[0], right when the 59 deg turn
            // needed HC606 -> SUPAR).
            //
            // A pseudo-fix is ambiguous: the same "(INTC)" exists on both the
            // approach and the missed approach, and the old lookup from the
            // end of the cache picked the missed-approach one, prepending
            // [D336C, (D336C)] in front of the approach page (live ZGSZ 33).
            // Never preserve around a pseudo-fix, and pick the found index
            // nearest the active one when a real ident appears twice.
            int newFirstIdx = -1;
            if (!newFirst.empty() && !IsPseudoFixIdent(newFirst)) {
                int bestDelta = 1 << 30;
                for (int i = 0; i < static_cast<int>(cache_.legs.size()); ++i) {
                    if (cache_.legs[static_cast<size_t>(i)].id != newFirst) continue;
                    const int delta = std::abs(i - oldActive);
                    if (delta < bestDelta) {
                        bestDelta = delta;
                        newFirstIdx = i;
                    }
                }
            }
            if (newFirstIdx > 0) {
                constexpr int kMaxPreserved = 2;
                const int keep = std::min(kMaxPreserved, newFirstIdx);
                merged.legs.insert(merged.legs.begin(),
                                   cache_.legs.begin() + (newFirstIdx - keep),
                                   cache_.legs.begin() + newFirstIdx);
                initialActive = keep;
            }
            }
        }

        cache_ = merged;
        cacheValid_ = true;
        activeIndex_ = initialActive;
        if (!lrBookApplied && !keepActiveId.empty() && !IsPseudoFixIdent(keepActiveId)) {
            int match = -1;
            int bestDelta = 1 << 30;
            for (int i = 0; i < static_cast<int>(cache_.legs.size()); ++i) {
                if (cache_.legs[static_cast<size_t>(i)].id != keepActiveId) continue;
                const int delta = std::abs(i - initialActive);
                if (delta < bestDelta) {
                    bestDelta = delta;
                    match = i;
                }
            }
            if (match >= 0) activeIndex_ = match;
        }
        // Hand the pre-rescan active ident to buildSnapshot().  The numeric
        // index has just been remapped onto the new cache, so only the ident
        // can tell whether this rescan skipped a corner that is still ahead.
        pendingPrevActiveId_ = keepActiveId;
        buildSnapshot();
        if (route_.valid) {
            lastError_.clear();
        }
    } else if (!cacheValid_) {
        route_.clear();
        lastError_ = "no active LEGS route on CDU";
    } else {
        lastError_ = "CDU scan found no route; using cached route";
    }

    Logf("CDU scan done: states=%zu legs=%zu complete=%d cachedLegs=%d active=%d%s",
         scannedPages_.size(), cache_.legs.size(), collectedAll ? 1 : 0,
         cachedLegCount(), route_.activeWpt,
         lastError_.empty() ? "" : " error=");
    if (!lastError_.empty()) Logf("CDU scan note: %s", lastError_.c_str());

    lastScan_ = elapsed;
    state_ = ScanState::Idle;
    scanSide_ = nullptr;
    collectStall_ = 0;
    seekStall_ = 0;
    if (pressedRef_) {
        XPLMSetDatai(pressedRef_, 0);
        pressedRef_ = nullptr;
    }
}

void CduRouteReader::advanceActiveIfNeeded(double elapsed) {
    if (!cacheValid_ || elapsed - lastActivePoll_ < 0.5) return;
    lastActivePoll_ = elapsed;

    // The FF757 Airnav distance/bearing describe its own active leg and are
    // authoritative.  Running geometry first advanced past ESBAG while Airnav
    // still showed it active, then the sync pulled the index back: a
    // `2 (NJ215) -> 1 (ESBAG)` tug-of-war every rescan on the ZSNJ arrival.
    // Geometry is only a substitute when Airnav is unavailable.
    double airnavDistNow = 0.0;
    int airnavFromToNow = 0;
    readAirnav(airnavDistNow, airnavFromToNow);
    const bool airnavUsable = airnavDis_ && airnavDistNow > 0.0 &&
                              airnavDistNow <= 200.0 && airnavFromToNow != 0;

    // Geometric sequencing fallback: advance while the active fix is clearly
    // behind the aircraft (bearing to it opposes the leg course).  This keeps
    // the snapshot in step with the FMS when Airnav distance/bearing is not
    // published or the CDU is left on another page; without it an RNP leg can
    // stay on waypoint 0 and never reach its RF branch.
    {
        double lat = 0.0;
        double lon = 0.0;
        readAircraftPosition(lat, lon);
        if (ValidLatLon(lat, lon) && !airnavUsable) {
            const bool pageFresh = screenActiveFresh();
            for (int guard = 0; guard < 10; ++guard) {
                const int last = static_cast<int>(route_.wpts.size()) - 1;
                if (activeIndex_ < 0 || activeIndex_ + 1 > last) break;
                // Page 1 line 1 is what the FMS is flying to.  While it is
                // authoritative, geometry may catch up to it but must not
                // advance past it; otherwise this fallback walked through the
                // ZULS pseudo-fixes to DM and page 1 pulled the index back
                // every few seconds (active-index tug-of-war).
                if (pageFresh && activeIndex_ >= screenActiveIndex_) break;
                const RouteWaypoint& cur = route_.wpts[static_cast<size_t>(activeIndex_)];
                const RouteWaypoint& nxt = route_.wpts[static_cast<size_t>(activeIndex_ + 1)];
                if (!cur.posValid || !nxt.posValid) break;
                // Chord projection is the ordinary-leg geometric fallback.
                // It must never advance OFF an active RF arc before the exit
                // radial: that arc is a circle, not a straight chord.  The
                // 1.2.95 flight left LS608->LS610 at arc 13.2/18.4 here
                // (Airnav was temporarily unusable; no other active-change
                // path logged) and jumped into LS610->LS614 already banked the
                // wrong way (line 1203).  Use the same RF gate as the page
                // and Airnav paths.
                if (LrClampAdvance(route_, activeIndex_,
                                           activeIndex_ + 1, lat, lon) <=
                    activeIndex_) {
                    break;
                }
                const double dCur = distanceNm(lat, lon, cur.lat, cur.lon);
                if (!std::isfinite(dCur) || dCur < 0.3) break;

                // Passed test: project the aircraft position onto the outbound
                // leg direction from the current fix.  A pure "bearing to the
                // fix opposes the leg course" test over-sequenced short, tightly
                // turning departures: during the initial climb/turn several
                // nearby fixes all read as "behind" and the active index ran
                // past the fix the CDU still showed on page 1.  The along-track
                // projection only advances when the aircraft is genuinely
                // beyond the fix along the leg.
                const double legCrs = bearingTrue(cur.lat, cur.lon, nxt.lat, nxt.lon);
                const double midLatRad = deg2rad((lat + cur.lat) * 0.5);
                const double northNm = (lat - cur.lat) * 60.0;
                const double eastNm = (lon - cur.lon) * 60.0 * std::cos(midLatRad);
                const double alongNm =
                    northNm * std::cos(deg2rad(legCrs)) +
                    eastNm * std::sin(deg2rad(legCrs));
                if (!std::isfinite(alongNm) || alongNm < 0.3) break;
                ++activeIndex_;
            }
            if (activeIndex_ != lastActiveBuilt_) {
                lastActiveBuilt_ = activeIndex_;
                buildSnapshot();
            }
        }
    }

    if (!airnavDis_) return;

    double distance = 0.0;
    int fromTo = 0;
    readAirnav(distance, fromTo);
    if (distance <= 0.0 || distance > 200.0 || fromTo == 0) {
        haveAirnavDis_ = false;
        return;
    }

    const double bearing = RdF(airnavBrg_);
    const bool synced =
        (std::isfinite(bearing) && std::abs(bearing) <= 360.0)
            ? syncActiveFromAirnav(distance, bearing)
            : false;

    // Fallback for builds that do not publish AirnavBrg: advance one leg when
    // the FF757 has just sequenced past a fix.
    if (!synced && haveAirnavDis_ && lastAirnavDis_ < 0.8 && distance > 2.0 &&
        activeIndex_ >= 0 && activeIndex_ < static_cast<int>(cache_.legs.size()) - 1) {
        ++activeIndex_;
        buildSnapshot();
    }

    // Stall escape: the FMS airnav anchor and CDU page can both lag on a fix
    // the aircraft has already flown past (live SS304 2026-12-03: airnav+page
    // stuck on SS304 while the aircraft was 9 NM beyond it; the geometric
    // fallback above is gated off whenever airnav is usable).  When the active
    // fix is genuinely behind, catch up even though airnav is usable.  The
    // airnav and page-poll rewind guards both refuse to pull back onto a passed
    // fix, so this cannot start the old geometry-vs-airnav tug-of-war.
    if (airnavUsable && activeIndex_ >= 0 &&
        activeIndex_ < static_cast<int>(route_.wpts.size())) {
        double latE = 0.0, lonE = 0.0;
        readAircraftPosition(latE, lonE);
        if (ValidLatLon(latE, lonE)) {
            const int start = activeIndex_;
            for (int guard = 0; guard < 10; ++guard) {
                const int esc = StallEscapeTarget(route_, activeIndex_, latE, lonE);
                if (esc <= activeIndex_) break;
                Logf("CDU stall escape: %d (%s) -> %d (%s), fix behind airnavDist=%.2f",
                     activeIndex_,
                     route_.wpts[static_cast<size_t>(activeIndex_)].id.c_str(),
                     esc, route_.wpts[static_cast<size_t>(esc)].id.c_str(),
                     distance);
                activeIndex_ = esc;
            }
            if (activeIndex_ != start) {
                lastActiveBuilt_ = activeIndex_;
                buildSnapshot();
            }
        }
    }
    lastAirnavDis_ = distance;
    haveAirnavDis_ = true;
}

bool CduRouteReader::screenActiveFresh() const {
    // Page polls run every 0.5 s while a LEGS page is displayed.  Ten seconds
    // covers a short CDU visit to another page; after that the geometric
    // sequencing fallback takes over again (CDU left elsewhere).
    return screenActiveIndex_ >= 0 &&
           XPLMGetElapsedTime() - screenActiveAt_ < 10.0;
}

void CduRouteReader::updateActiveFromScreen(const CduPage& page, double elapsed) {
    if (!cacheValid_ || page.page != 1 || page.legs.empty()) return;
    // A MOD/reference page must never move the active waypoint.
    if (!page.activeRoute) return;
    // While a VI/CI leg is active the FF757 shows its moving "(INTC)" as line
    // 1.  It is not a fixed waypoint; use the first real fix on the page
    // instead of pulling the active index onto the pseudo-fix.
    size_t firstLeg = 0;
    while (firstLeg < page.legs.size() &&
           IsPseudoFixIdent(page.legs[firstLeg].id)) {
        ++firstLeg;
    }
    if (firstLeg >= page.legs.size()) return;
    const std::string& firstId = page.legs[firstLeg].id;
    if (firstId.empty()) return;

    // Boeing LEGS page 1 line 1 is the waypoint being flown to right now (the
    // next waypoint), so the displayed page is authoritative in **both**
    // directions: starting ahead of the cached index means the index fell
    // behind, starting behind it means the geometric sequencing fallback ran
    // too far.  Previously a match behind the index was ignored, so an
    // over-advance could stick until the FMS happened to sequence again.
    // Both directions are limited to one leg per poll (see the clamp below and
    // the RF/rewind guard further down); the geometric sequencing owns the rest.
    int match = -1;
    int bestDelta = 1 << 30;
    for (int i = 0; i < static_cast<int>(cache_.legs.size()); ++i) {
        if (cache_.legs[static_cast<size_t>(i)].id != firstId) continue;
        const int delta = std::abs(i - activeIndex_);
        if (delta < bestDelta) {
            bestDelta = delta;
            match = i;
        }
    }
    if (match < 0) {
        scanRequested_ = true;
        return;
    }
    // The page is authoritative one leg at a time.  A LEGS page lists the whole
    // departure, so a single misread (or a page built before the aircraft moved)
    // used to pull the index several legs forward in one step: live ZULS 28R the
    // aircraft was still on the runway while page 1 named LS606 three legs down
    // the route.  Anything beyond one leg is left to the geometric sequencing
    // and to the airnav anchor, which both advance when the aircraft really gets
    // there.
    if (activeIndex_ >= 0 && match > activeIndex_ + 1) {
        const int pageIdx = match;
        match = activeIndex_ + 1;
        if (lastClampPage_ != pageIdx || lastClampTarget_ != match) {
            Logf("CDU active from page 1 clamped: %d (%s) -> %d (%s), page 1 showed %d (%s)",
                 activeIndex_,
                 (activeIndex_ < static_cast<int>(cache_.legs.size()))
                     ? cache_.legs[static_cast<size_t>(activeIndex_)].id.c_str()
                     : "-",
                 match, cache_.legs[static_cast<size_t>(match)].id.c_str(),
                 pageIdx, cache_.legs[static_cast<size_t>(pageIdx)].id.c_str());
            lastClampPage_ = pageIdx;
            lastClampTarget_ = match;
        }
    }
    // Do not abandon a corner early either.  The FMS names the next leg as the
    // TO waypoint at the turn initiation point (8-13 NM before the fix at
    // FL330), so acting on the page there replaces the fly-by arc with a
    // homing intercept onto the outbound course and the turn looks like it
    // starts after the fix (live ZSPD HSN, NINAS -> LASAN, 2026-11-28).
    if (activeIndex_ >= 0 && match > activeIndex_) {
        double hLat = 0.0;
        double hLon = 0.0;
        readAircraftPosition(hLat, hLon);
        if (ValidLatLon(hLat, hLon) &&
            !ActiveFixReached(route_, activeIndex_, hLat, hLon,
                              readAircraftTrackTrue())) {
            if (screenActiveIndex_ != activeIndex_) {
                Logf("CDU active from page 1 held (fix ahead): %d (%s) stays, page 1 showed %d (%s)",
                     activeIndex_,
                     (activeIndex_ < static_cast<int>(cache_.legs.size()))
                         ? cache_.legs[static_cast<size_t>(activeIndex_)].id.c_str()
                         : "-",
                     match,
                     (match < static_cast<int>(cache_.legs.size()))
                         ? cache_.legs[static_cast<size_t>(match)].id.c_str()
                         : "-");
            }
            // Keep page authority pinned to the leg being flown so the
            // geometric fallback does not take over while the hold is active.
            screenActiveIndex_ = activeIndex_;
            screenActiveAt_ = elapsed;
            return;
        }
    }
    // Even a one-leg advance must not step over an RF arc that has not been
    // flown: the arc is the path, so skipping it flies the chord between its
    // endpoints (live ZULS DEP28L 28R, 2026-11-28: page 1 named LS608 while the
    // R2.70 / 96 deg LS602 -> LS606 arc was still ahead, and the aircraft flew
    // LS602 -> LS606 straight).
    if (activeIndex_ >= 0 && match > activeIndex_) {
        double gLat = 0.0;
        double gLon = 0.0;
        readAircraftPosition(gLat, gLon);
        const int allowed =
            LrClampAdvance(route_, activeIndex_, match, gLat, gLon);
        if (allowed != match) {
            Logf("CDU active from page 1 held on arc: %d (%s) -> %d (%s), page 1 showed %d (%s)",
                 activeIndex_,
                 (activeIndex_ < static_cast<int>(cache_.legs.size()))
                     ? cache_.legs[static_cast<size_t>(activeIndex_)].id.c_str()
                     : "-",
                 allowed, cache_.legs[static_cast<size_t>(allowed)].id.c_str(),
                 match, cache_.legs[static_cast<size_t>(match)].id.c_str());
            match = allowed;
        }
    }
    // A page that still shows a waypoint the aircraft has already passed is
    // lagging the FMS sequencing (live 1.2.24: page 1 kept showing LXA while
    // the aircraft was 10+ NM past it, and every poll pulled the index back
    // from DM).  Do not rewind onto it; let the geometric sequencing own the
    // index until the page catches up.
    if (match < activeIndex_) {
        // Never rewind across an RF arc.  The FF757 sequences on its own CDI,
        // which never settles on an arc this plugin is flying, so page 1 keeps
        // showing the arc exit after the aircraft is already on the next leg.
        // Acting on that pulled the active leg back onto an arc that had been
        // flown; guidance then turned the aircraft around and re-flew the whole
        // circle (ZULS DEP28L DUM28: LS819 -> LS614, 2026-11-28).
        bool crossesRfArc = false;
        for (int i = match + 1; i <= activeIndex_; ++i) {
            const RouteLeg* l = route_.leg(i);
            if (l && l->rfArc) {
                crossesRfArc = true;
                break;
            }
        }
        if (crossesRfArc) {
            // Keep page authority alive but pinned to where we actually are,
            // so the next rescan does not renumber the route underneath us.
            screenActiveIndex_ = activeIndex_;
            screenActiveAt_ = elapsed;
            return;
        }

        double lat = 0.0;
        double lon = 0.0;
        readAircraftPosition(lat, lon);
        if (ValidLatLon(lat, lon) && WaypointBehind(route_, match, lat, lon)) {
            screenActiveIndex_ = -1;
            screenActiveAt_ = -1000.0;
            return;
        }
    }
    // Refresh the authority timestamp even when the index does not change.
    // Page 1 is displayed every 0.5 s, so this keeps the geometric sequencing
    // fallback capped while the page stays in view.
    screenActiveIndex_ = match;
    screenActiveAt_ = elapsed;
    if (match == activeIndex_) return;

    Logf("CDU active from page 1: %d (%s) -> %d (%s)",
         activeIndex_,
         (activeIndex_ >= 0 && activeIndex_ < static_cast<int>(cache_.legs.size()))
             ? cache_.legs[static_cast<size_t>(activeIndex_)].id.c_str()
             : "-",
         match, cache_.legs[static_cast<size_t>(match)].id.c_str());
    activeIndex_ = match;
    buildSnapshot();
}

void CduRouteReader::buildSnapshot() {
    // Remember which fix was active before this rebuild.  A LEGS rescan can
    // renumber the cache (the FMS drops the fix it just overflown), so the same
    // numeric index then names a *later* waypoint.  That abandons a fly-by turn
    // mid-arc: live ZSHC SUPA8D 2026-11-28, a rescan while the HC604 arc was
    // already armed (`tz=1 tan=3.2`) moved base from 234.1 to 158.9, zeroed the
    // turn and replaced it with a 45 deg intercept -- the aircraft flew through
    // HC604.  The ident, not the index, is what has to survive the rebuild.
    std::string prevActiveId = pendingPrevActiveId_;
    pendingPrevActiveId_.clear();
    if (prevActiveId.empty() && activeIndex_ >= 0 &&
        activeIndex_ < static_cast<int>(route_.wpts.size())) {
        prevActiveId = route_.wpts[static_cast<size_t>(activeIndex_)].id;
    }
    route_.clear();
    const size_t count = cache_.legs.size();
    if (count == 0) {
        lastError_ = "CDU route cache empty";
        return;
    }
    // Index this build started from.  The AirnavDis anchor below can move it,
    // and that move has to be re-checked against the RF arcs once the legs (and
    // their arc geometry) exist, at the end of this function.
    const int prevActive = activeIndex_;

    double lat = 0.0;
    double lon = 0.0;
    readAircraftPosition(lat, lon);
    const double anchorLat = ValidLatLon(lat, lon) ? lat : 0.0;
    const double anchorLon = ValidLatLon(lat, lon) ? lon : 0.0;

    std::vector<std::string> idents;
    idents.reserve(count);
    for (const CduLeg& leg : cache_.legs) idents.push_back(leg.id);

    std::vector<NavFix> fixes;
    nav_.resolve(idents, anchorLat, anchorLon, fixes);

    const double dtk = RdF(airnavDtk_);
    const double magVar = RdF(magVar_);
    double airnavDistance = 0.0;
    int fromTo = 0;
    readAirnav(airnavDistance, fromTo);

    route_.sourceRoute = true;
    route_.rawRteCount = static_cast<int>(count);
    route_.legCount = static_cast<int>(count);
    route_.wptCount = static_cast<int>(count);
    route_.wpts.resize(count);

    // Pass 1: resolve the idents the nav database knows.  Dynamic FF757
    // pseudo-fixes ((INTC)/(D336C)/(500)) are not fixed navdata fixes and are
    // handled in pass 2.
    for (size_t i = 0; i < count; ++i) {
        const CduLeg& leg = cache_.legs[i];
        RouteWaypoint& wpt = route_.wpts[i];
        wpt.id = leg.id;
        wpt.altFt = leg.altFt > 0 ? leg.altFt : INT_MIN;
        wpt.altValid = leg.altFt > 0;
        wpt.altConstraint = leg.altConstraint;
        wpt.constraintSpeedKt = leg.constraintSpeedKt;
        wpt.estSpeedKt = leg.estSpeedKt;
        wpt.speedValid = leg.estSpeedKt > 0 || leg.constraintSpeedKt > 0;

        // resize() keeps the old elements.  A fix that is not in the nav
        // database must not inherit last build's coordinates or posValid:
        // FF757 pseudo-fixes are re-projected from the CDU distance on every
        // rebuild, and a stale posValid would suppress that rebuild entirely.
        if (fixes.size() > i && fixes[i].valid) {
            wpt.lat = fixes[i].lat;
            wpt.lon = fixes[i].lon;
            wpt.posValid = true;
            wpt.synthetic = false;
        } else {
            wpt.posValid = false;
            wpt.synthetic = true;
        }
    }

    // Pass 2: build the geometry for the unresolved entries.
    double prevLat = anchorLat;
    double prevLon = anchorLon;
    bool prevValid = ValidLatLon(anchorLat, anchorLon);

    for (size_t i = 0; i < count; ++i) {
        const CduLeg& leg = cache_.legs[i];
        RouteWaypoint& wpt = route_.wpts[i];
        bool have = wpt.posValid;

        if (!have && IsInterceptPseudoIdent(leg.id)) {
            // (INTC) is a moving FMS pseudo-fix: the CDU distance is the
            // remaining distance to the intercept, not a leg length.  Rebuild
            // the fixed intercept point from the CIFP VI/CI courses.  If the
            // geometry cannot be matched, leave it unresolved rather than
            // turning the moving text into a fixed waypoint (the live ZGSZ 33
            // failure produced a phantom point and a reversed 158 deg leg).
            double outLat = 0.0;
            double outLon = 0.0;
            if (ComputeInterceptForPseudo(cifp_, nav_, cache_.legs, route_, i,
                                          anchorLat, anchorLon, magVar, outLat,
                                          outLon)) {
                wpt.lat = outLat;
                wpt.lon = outLon;
                have = true;
                wpt.synthetic = false;   // fixed intercept, not a moving point
            }
        } else if (!have && prevValid &&
                   (leg.legCourseDeg > 0 || dtk > 0.0)) {
            // Navdata lookup failed (DME-arc and altitude pseudo-fixes such as
            // D323P, D331W or (500) are not in the fix database).  Synthesise
            // the geometry from the leg's OWN CDU course and the distance
            // printed above the waypoint.  Using the single active desired
            // track for every leg put all pseudo-fixes on one line through the
            // aircraft; each rescan then rotated them, the Airnav sync picked a
            // later leg, and guidance reported "route course disagrees with CDI"
            // on the Haikou SID.
            double dist = 0.0;
            if (i == 0) {
                dist = airnavDistance;
            } else if (leg.legDistanceNm > 0.0) {
                dist = leg.legDistanceNm;
            } else {
                dist = 10.0;
            }
            if (dist > 0.0) {
                // CDU courses are magnetic; destinationPoint works in true.
                const double courseTrue =
                    leg.legCourseDeg > 0
                        ? trueFromMagnetic(leg.legCourseDeg, magVar)
                        : dtk;
                double outLat = 0.0;
                double outLon = 0.0;
                destinationPoint(prevLat, prevLon, courseTrue, dist, outLat, outLon);
                if (ValidLatLon(outLat, outLon)) {
                    wpt.lat = outLat;
                    wpt.lon = outLon;
                    have = true;
                    // The position is a projection of a *remaining distance*
                    // printed on the CDU, so it drifts as the aircraft moves.
                    // Geometric "passed the fix" tests are meaningless on it.
                    wpt.synthetic = true;
                }
            }
        }

        wpt.posValid = have;
        if (have) {
            prevLat = wpt.lat;
            prevLon = wpt.lon;
            prevValid = true;
        } else {
            prevValid = false;
        }
    }

    // Align the cached active index with the FF757's own distance-to-active.
    // A LEGS page can start at the first route waypoint even when the aircraft
    // is already downstream; after such a scan activeIndex_ would otherwise
    // point at the origin.  The FF757 AirnavDis value is exactly the distance
    // to its active waypoint, so it makes a reliable anchor.
    if (airnavDistance > 1.0 && fromTo != 0 && count > 1 && !screenActiveFresh()) {
        int best = -1;
        double bestDiff = 1.0e30;
        for (int i = 0; i < static_cast<int>(count); ++i) {
            const RouteWaypoint& w = route_.wpts[static_cast<size_t>(i)];
            if (!w.posValid) continue;
            if (IsPseudoFixIdent(w.id)) continue;   // moving FMS pseudo-fix
            const double d = distanceNm(lat, lon, w.lat, w.lon);
            if (!std::isfinite(d)) continue;
            const double diff = std::abs(d - airnavDistance);
            if (diff < bestDiff) {
                bestDiff = diff;
                best = i;
            }
        }
        if (best > activeIndex_ && bestDiff < 1.0) {
            // Only correct a clearly stale index.  On a dense terminal route
            // two fixes can be at nearly the same distance; in that case keep
            // the index the CDU page and the sequencing logic already found.
            double currentDiff = 1.0e30;
            if (activeIndex_ >= 0 && activeIndex_ < static_cast<int>(count)) {
                const RouteWaypoint& cur = route_.wpts[static_cast<size_t>(activeIndex_)];
                if (cur.posValid) {
                    const double d = distanceNm(lat, lon, cur.lat, cur.lon);
                    if (std::isfinite(d)) currentDiff = std::abs(d - airnavDistance);
                }
            }
            // A distance match alone must not teleport the active leg: many
            // fixes on a departure are the same distance from the aircraft.
            // Live ZULS 28R: 2 NM off the runway the index jumped 0 -> 7
            // (LS819) because that fix happened to be the right distance
            // ahead, and the aircraft turned back toward it.  Only advance over
            // waypoints the aircraft has genuinely flown past.
            constexpr int kMaxAirnavAdvance = 6;
            bool reachable = best - activeIndex_ <= kMaxAirnavAdvance;
            for (int i = std::max(0, activeIndex_); reachable && i < best; ++i) {
                if (!WaypointBehind(route_, i, lat, lon)) reachable = false;
            }
            if (currentDiff > 1.0 && reachable) activeIndex_ = best;
        }
    }

    if (activeIndex_ < 0) activeIndex_ = 0;
    if (activeIndex_ >= static_cast<int>(count)) activeIndex_ = static_cast<int>(count) - 1;
    route_.activeWpt = activeIndex_;
    route_.activeLeg = activeIndex_;
    route_.nextLeg = (activeIndex_ + 1 < static_cast<int>(count)) ? activeIndex_ + 1 : -1;

    route_.legs.reserve(count);
    for (int i = 0; i < static_cast<int>(count); ++i) {
        RouteLeg leg;
        leg.type = 0;
        if (i == 0) {
            leg.firstWpt = 0;
            leg.lastWpt = 0;
        } else {
            leg.firstWpt = i - 1;
            leg.lastWpt = i;
        }
        leg.hold = cache_.legs[static_cast<size_t>(i)].hold;
        leg.complex = leg.hold;
        // Inbound course of the leg's own line.  Every leg with a start fix
        // gets the fix-to-fix bearing; the single-point first leg gets the
        // course printed on its LEGS row (the active leg's course), so the
        // sequencing gate can protect the corner at that first real fix
        // instead of releasing it unconditionally (see ActiveFixReached).
        if (i == 0) {
            const CduLeg& row = cache_.legs.front();
            const bool haveCourse = row.legCourseDeg > 0 || dtk > 0.0;
            const double crsTrue = row.legCourseDeg > 0
                                       ? trueFromMagnetic(row.legCourseDeg, magVar)
                                       : dtk;
            if (haveCourse && std::isfinite(crsTrue)) {
                leg.inboundCourseValid = true;
                leg.inboundCourseTrueDeg = normalize360(crsTrue);
            }
        } else if (route_.wpts[static_cast<size_t>(i - 1)].posValid &&
                   route_.wpts[static_cast<size_t>(i)].posValid) {
            leg.inboundCourseValid = true;
            leg.inboundCourseTrueDeg = bearingTrue(
                route_.wpts[static_cast<size_t>(i - 1)].lat,
                route_.wpts[static_cast<size_t>(i - 1)].lon,
                route_.wpts[static_cast<size_t>(i)].lat,
                route_.wpts[static_cast<size_t>(i)].lon);
        }
        route_.legs.push_back(leg);
    }

    route_.vtk = RdF(vtk_);

    const RouteWaypoint& activeWpt = route_.wpts[static_cast<size_t>(activeIndex_)];
    const bool activeValid = activeWpt.posValid;
    route_.activeId = activeWpt.id;
    if (route_.nextLeg >= 0) {
        route_.nextId = route_.wpts[static_cast<size_t>(route_.nextLeg)].id;
    }
    route_.valid = activeValid && !activeWpt.id.empty();
    if (!route_.valid) {
        route_.validationError = activeValid ? "active waypoint ident empty"
                                             : "active waypoint coordinates unresolved";
        lastError_ = route_.validationError;
    } else {
        lastError_.clear();
        AnnotateRfArcs(route_, cifp_, nav_);

        // A rescan (or any other renumbering of the LEGS cache) must not move
        // the active fix past a corner that has not been flown yet.  Compare by
        // ident: after a rescan the numeric index that used to name the active
        // fix can name the fix *after* it, which silently drops the fly-by arc
        // (live ZSHC SUPA8D, HC604 -> HC307, 2026-11-28).  This is the single
        // gate covering the scan remap, the Airnav anchor, the page poll and
        // the geometric fallback, all of which end up in this rebuild.
        if (!prevActiveId.empty() && !IsPseudoFixIdent(prevActiveId) &&
            route_.activeId != prevActiveId && activeIndex_ > 0) {
            int oldPos = -1;
            for (int i = 0; i < static_cast<int>(route_.wpts.size()); ++i) {
                if (route_.wpts[static_cast<size_t>(i)].id == prevActiveId) {
                    oldPos = i;
                    break;
                }
            }
            // oldPos == 0 means the FMS has already dropped the inbound fix,
            // so holding there would select the single-point leg (no inbound
            // course at all) and guidance would fall back to synthetic direct.
            // In that case keep the new index and just report it.
            if (oldPos == 0) {
                if (lastAdvanceHoldId_ != prevActiveId ||
                    lastAdvanceHoldTarget_ != route_.activeId) {
                    Logf("CDU advance: %s dropped from LEGS, active is now %d (%s)",
                         prevActiveId.c_str(), activeIndex_,
                         route_.activeId.c_str());
                    lastAdvanceHoldId_ = prevActiveId;
                    lastAdvanceHoldTarget_ = route_.activeId;
                }
            } else if (oldPos > 0 && oldPos < activeIndex_) {
                double hLat = 0.0;
                double hLon = 0.0;
                readAircraftPosition(hLat, hLon);
                if (ValidLatLon(hLat, hLon) &&
                    !ActiveFixReached(route_, oldPos, hLat, hLon,
                                      readAircraftTrackTrue())) {
                    if (lastAdvanceHoldId_ != prevActiveId ||
                        lastAdvanceHoldTarget_ != route_.activeId) {
                        Logf("CDU advance held (fix ahead): %d (%s) -> %d (%s), %s not reached",
                             activeIndex_, route_.activeId.c_str(), oldPos,
                             prevActiveId.c_str(), prevActiveId.c_str());
                        lastAdvanceHoldId_ = prevActiveId;
                        lastAdvanceHoldTarget_ = route_.activeId;
                    }
                    activeIndex_ = oldPos;
                    route_.activeWpt = oldPos;
                    route_.activeLeg = oldPos;
                    route_.nextLeg =
                        (oldPos + 1 < static_cast<int>(count)) ? oldPos + 1 : -1;
                    route_.activeId = prevActiveId;
                    route_.nextId =
                        (route_.nextLeg >= 0)
                            ? route_.wpts[static_cast<size_t>(route_.nextLeg)].id
                            : std::string();
                    if (!route_.wpts[static_cast<size_t>(oldPos)].posValid) {
                        route_.valid = false;
                        route_.validationError = "active waypoint coordinates unresolved";
                        lastError_ = route_.validationError;
                    }
                } else {
                    lastAdvanceHoldId_.clear();
                    lastAdvanceHoldTarget_.clear();
                }
            }
        }

        // The AirnavDis fallback runs before the legs exist, so a forward move
        // it made could not be checked against the arc geometry.  Re-check it
        // now that every leg carries its arc: an unflown RF arc must not be
        // sequenced over (see ClampAdvancePastRfArcs).
        if (prevActive >= 0 && activeIndex_ > prevActive) {
            double gLat = 0.0;
            double gLon = 0.0;
            readAircraftPosition(gLat, gLon);
            const int allowed =
                LrClampAdvance(route_, prevActive, activeIndex_, gLat, gLon);
            if (allowed != activeIndex_) {
                Logf("CDU advance held on arc: %d (%s) -> %d instead of %d (%s)",
                     prevActive,
                     (prevActive < static_cast<int>(route_.wpts.size()))
                         ? route_.wpts[static_cast<size_t>(prevActive)].id.c_str()
                         : "-",
                     allowed,
                     (allowed < static_cast<int>(route_.wpts.size()))
                         ? route_.wpts[static_cast<size_t>(allowed)].id.c_str()
                         : "-",
                     activeIndex_);
                activeIndex_ = allowed;
                route_.activeWpt = allowed;
                route_.activeLeg = allowed;
                route_.nextLeg =
                    (allowed + 1 < static_cast<int>(count)) ? allowed + 1 : -1;
                route_.activeId = route_.wpts[static_cast<size_t>(allowed)].id;
                route_.nextId =
                    (route_.nextLeg >= 0)
                        ? route_.wpts[static_cast<size_t>(route_.nextLeg)].id
                        : std::string();
                if (!route_.wpts[static_cast<size_t>(allowed)].posValid ||
                    route_.activeId.empty()) {
                    route_.valid = false;
                    route_.validationError = "active waypoint coordinates unresolved";
                    lastError_ = route_.validationError;
                }
            }
        }
    }
}

} // namespace lvnv
