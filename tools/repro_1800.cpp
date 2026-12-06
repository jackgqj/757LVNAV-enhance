// Temporary reproduction of the 12-04 18:0x LNAV upset: rebuild the exact route
// snapshot from the log (wpt[]/leg[]/active) and ask the shipping Guidance what
// it makes of the aircraft position the log reports.
//
//   g++ -std=c++17 -O2 -Isrc tools/repro_1800.cpp src/guidance.cpp \
//       src/bank_controller.cpp src/config.cpp -o build/repro_1800.exe
//   ./build/repro_1800.exe <log> [dist_nm] [brg_deg] [track_deg]

#include "config.h"
#include "geo.h"
#include "guidance.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

using namespace lvnv;

int main(int argc, char** argv) {
    const char* logPath = argc > 1 ? argv[1]
                                   : "E:/SteamLibrary/steamapps/common/X-Plane 12/"
                                     "Output/757LVNAVPlus.log";
    const double distNm = argc > 2 ? std::atof(argv[2]) : 13.03;
    const double brgDeg = argc > 3 ? std::atof(argv[3]) : 242.7;
    const double trackDeg = argc > 4 ? std::atof(argv[4]) : 247.8;

    std::ifstream in(logPath);
    if (!in) { std::printf("no log\n"); return 1; }

    RouteSnapshot r;
    r.valid = true;
    r.sourceRoute = true;
    std::string line;
    int nWpt = 0, nLeg = 0;
    std::string activeId, nextId;
    while (std::getline(in, line)) {
        if (line.rfind("FF757 route begin", 0) == 0) {
            r.wpts.clear(); r.legs.clear(); nWpt = nLeg = 0;
        }
        char id[32] = {0};
        double la = 0, lo = 0;
        int idx = 0;
        if (std::sscanf(line.c_str(), "wpt[%d] id=%31s lat=%lf lon=%lf",
                        &idx, id, &la, &lo) == 4) {
            if ((int)r.wpts.size() <= idx) r.wpts.resize(idx + 1);
            r.wpts[idx].lat = la;
            r.wpts[idx].lon = lo;
            r.wpts[idx].id = id;
            r.wpts[idx].posValid = true;
            nWpt = std::max(nWpt, idx + 1);
        }
        int a = -1, b = -1, cx = 0, rf = 0;
        if (std::sscanf(line.c_str(),
                        "leg[%d] type=%*d first=%d last=%d complex=%*d rf=%d",
                        &idx, &a, &b, &rf) == 4) {
            if ((int)r.legs.size() <= idx) r.legs.resize(idx + 1);
            r.legs[idx].firstWpt = a;
            r.legs[idx].lastWpt = b;
            r.legs[idx].complex = false;
            nLeg = std::max(nLeg, idx + 1);
        }
        (void)cx;
        if (std::sscanf(line.c_str(), "active=%*d next=%*d leg=%*d") == 0) {}
        if (line.find("activeLeg=") != std::string::npos) {
            int aw = -1, al = -1, nl = -1;
            if (std::sscanf(line.c_str(),
                            "route: valid=%*d source=%*d rteCount=%*d wpts=%*d "
                            "legs=%*d active=%d activeLeg=%d nextLeg=%d",
                            &aw, &al, &nl) == 3) {
                r.activeWpt = aw;
                r.activeLeg = al;
                r.nextLeg = nl;
            }
        }
    }
    r.wptCount = nWpt;
    r.legCount = nLeg;
    if (r.wpts.empty()) { std::printf("no route in log\n"); return 1; }

    std::printf("route: %d wpts %d legs active=%d activeLeg=%d next=%d\n",
                nWpt, nLeg, r.activeWpt, r.activeLeg, r.nextLeg);
    for (int i = std::max(0, r.activeLeg - 2); i < std::min(nLeg, r.activeLeg + 3); ++i) {
        const RouteLeg& L = r.legs[i];
        const RouteWaypoint* s = r.waypoint(L.firstWpt);
        const RouteWaypoint* e = r.waypoint(L.lastWpt);
        if (!s || !e) continue;
        std::printf("  leg[%d] %s(%d) -> %s(%d)  course %.1f  len %.2f NM\n",
                    i, s->id.c_str(), L.firstWpt, e->id.c_str(), L.lastWpt,
                    bearingTrue(s->lat, s->lon, e->lat, e->lon),
                    distanceNm(s->lat, s->lon, e->lat, e->lon));
    }

    // Put the aircraft where the log says: 13 NM from the active waypoint.
    const RouteWaypoint* aw = r.waypoint(r.activeWpt);
    if (!aw) { std::printf("no active wpt\n"); return 1; }
    double lat = 0, lon = 0;
    destinationPoint(aw->lat, aw->lon, normalize360(brgDeg + 180.0), distNm,
                     lat, lon);

    AircraftState s{};
    s.valid = true;
    s.apEngaged = true;
    s.lnavOverride = true;
    s.lnavModeDetected = true;
    s.lat = lat;
    s.lon = lon;
    s.trackTrueDeg = trackDeg;
    s.magVarDeg = 0.0;
    s.gsKts = 171.0;
    s.iasKts = 171.0;
    s.altFt = 1500.0;
    s.selectedAltFt = 10000.0;

    CdiInput cdi;
    cdi.valid = true;
    cdi.xtkValid = true;
    cdi.courseMagDeg = 249.0;
    cdi.distanceNm = 12.8;
    cdi.xtkNm = 0.05;      // dot ~ -0.11 in NM terms
    cdi.signIsCorrection = false;
    cdi.fromTo = 1;

    Config cfg;
    cfg.load("E:/SteamLibrary/steamapps/common/X-Plane 12/Output/preferences/"
             "757LVNAVPlus.cfg");

    Guidance g;
    for (int i = 0; i < 3; ++i) {
        const LnavResult ln = g.computeLnav(s, r, cdi, cfg);
        std::printf("frame %d: src=%s active=%d base=%.1f desired=%.1f xtk=%+.2f "
                    "dist=%.1f refused=%d/%.1f net=%d note=%s\n",
                    i, ln.source.c_str(), ln.activeLeg, ln.baseCourseMagDeg,
                    ln.desiredCourseMagDeg, ln.xtkNm, ln.distanceNm,
                    ln.refusedLeg, ln.refusedStartNm,
                    ln.xtkSafetyNetActive ? 1 : 0, ln.note.c_str());
    }
    return 0;
}
