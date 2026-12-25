#include "cifp_parser.h"
#include "geo.h"
#include "nav_database.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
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

int main() {
    // Real rows from the XP12 CIFP file for KSEA (Resources/default
    // data/CIFP/KSEA.dat), RNAV (RNP) Z RWY 16C approach: a slinky of three
    // RF arcs HEGEM -> SEGAW -> PINTR -> EPUDE.
    std::vector<std::string> lines = {
        "APPCH:010,A,R16CZ,PPAUL,PPAUL,K1,P,C,E  B, ,   ,IF, , , , , ,      ,    ,    ,    ,    ,+,05900,     ,18000, ,   ,    ,   , , , , , ,A,P,S;",
        "APPCH:020,A,R16CZ,PPAUL,FERIE,K1,P,C,E   , ,010,TF, , , , , ,      ,    ,    ,    ,    ,+,05300,     ,     , ,   ,    ,   , , , , , ,A,P,S;",
        "APPCH:030,A,R16CZ,PPAUL,HEGEM,K1,P,C,E   , ,010,TF, , , , , ,      ,    ,    ,    ,    ,+,05000,     ,     ,-,230,    ,   , , , , , ,A,P,S;",
        "APPCH:040,A,R16CZ,PPAUL,SEGAW,K1,P,C,E   ,L,010,RF, , , , , ,003150,    ,    ,    ,0040,+,03700,     ,     ,-,210,    ,   ,CFBRK,K1,P,C, ,A,P,S;",
        "APPCH:050,A,R16CZ,PPAUL,PINTR,K1,P,C,E   ,R,010,RF, , , , , ,002800,    ,    ,    ,0015,+,03200,     ,     , ,   ,    ,   ,CFBRH,K1,P,C, ,A,P,S;",
        "APPCH:060,A,R16CZ,PPAUL,EPUDE,K1,P,C,E   ,R,010,RF, , , , , ,003380,    ,    ,    ,0035,+,02200,     ,     , ,   ,    ,   ,CFBRX,K1,P,C, ,A,P,S;",
        "APPCH:070,A,R16CZ,PPAUL,SODOE,K1,P,C,EE  , ,302,TF, , , , , ,      ,    ,    ,    ,    ,+,01900,     ,     , ,   ,    ,   , , , , , ,A,P,S;",
        // Same arc repeated by the R16RZ procedure: must dedupe.
        "APPCH:020,A,R16RZ,PPAUL,HEGEM,K1,P,C,E   , ,010,TF, , , , , ,      ,    ,    ,    ,    ,+,05000,     ,     ,-,230,    ,   , , , , , ,A,P,S;",
        "APPCH:040,A,R16RZ,PPAUL,SEGAW,K1,P,C,E   ,L,010,RF, , , , , ,003150,    ,    ,    ,0040,+,03700,     ,     ,-,210,    ,   ,CFBRK,K1,P,C, ,A,P,S;",
        // STAR rows without RF legs must not produce anything.
        "STAR:010,4,HAWKZ7,BTG,BTG,K1,D, ,V  H, ,   ,IF, , , , , ,      ,    ,    ,    ,    ,+,FL240,     ,18000, ,   ,    ,   , , , , , , , , ;",
        "STAR:020,4,HAWKZ7,BTG,PTERA,K1,P,C,E   , ,   ,TF, , , , , ,      ,    ,    ,    ,    ,+,FL220,     ,     , ,   ,    ,   , , , , , , , , ;",
    };

    std::vector<RfArcRow> arcs = CifpDatabase::ParseCifpLines(lines);
    CHECK(arcs.size() == 3, "three distinct RF arcs parsed (R16RZ duplicate dropped)");

    if (arcs.size() >= 3) {
        CHECK(arcs[0].entryIdent == "HEGEM" && arcs[0].exitIdent == "SEGAW",
              "first arc entry/exit (entry is the previous row's fix)");
        CHECK(arcs[0].turn == -1, "first arc turns left");
        CHECK_NEAR(arcs[0].radiusNm, 3.150, 1e-9, "radius scaled from 0.001 NM");
        CHECK(arcs[0].centerIdent == "CFBRK", "arc centre fix ident");

        CHECK(arcs[1].entryIdent == "SEGAW" && arcs[1].exitIdent == "PINTR" &&
              arcs[1].turn == 1 && arcs[1].centerIdent == "CFBRH",
              "second arc chains from the first arc's exit");
        CHECK_NEAR(arcs[1].radiusNm, 2.800, 1e-9, "second arc radius");

        CHECK(arcs[2].entryIdent == "PINTR" && arcs[2].exitIdent == "EPUDE" &&
              arcs[2].turn == 1 && arcs[2].centerIdent == "CFBRX",
              "third arc chains from the second arc's exit");
    }

    // An RF row at the start of a transition block (no entry fix) is dropped.
    {
        std::vector<std::string> orphan = {
            "APPCH:010,A,R16CZ,PPAUL,SEGAW,K1,P,C,E   ,L,010,RF, , , , , ,003150,    ,    ,    ,0040,+,03700,     ,     ,-,210,    ,   ,CFBRK,K1,P,C, ,A,P,S;",
        };
        CHECK(CifpDatabase::ParseCifpLines(orphan).empty(),
              "RF row without a previous fix in its block is dropped");
    }

    // Malformed rows (no turn direction, no centre) are dropped.
    {
        std::vector<std::string> bad = {
            "APPCH:010,A,R16CZ,PPAUL,HEGEM,K1,P,C,E   , ,010,TF, , , , , ,      ,    ,    ,    ,    ,+,05000,     ,     ,-,230,    ,   , , , , , ,A,P,S;",
            "APPCH:020,A,R16CZ,PPAUL,SEGAW,K1,P,C,E   , ,010,RF, , , , , ,003150,    ,    ,    ,0040,+,03700,     ,     ,-,210,    ,   ,CFBRK,K1,P,C, ,A,P,S;",
            "APPCH:030,A,R16CZ,PPAUL,PINTR,K1,P,C,E   ,R,010,RF, , , , , ,002800,    ,    ,    ,0015,+,03200,     ,     , ,   ,    ,   , ,K1,P,C, ,A,P,S;",
        };
        CHECK(CifpDatabase::ParseCifpLines(bad).empty(),
              "RF rows without turn direction or centre fix are dropped");
    }

    // VI/CI course-to-intercept legs.  The FF757 prints these as a moving
    // "(INTC)" pseudo-fix on the CDU; the fixed intercept must come from the
    // coded courses (real ZGSZ ILS Y RWY33 rows).
    {
        std::vector<std::string> app = {
            "APPCH:010,A,I33-Y,NLG30,NLG30,ZG,P,C,E  C, ,   ,IF, , , , , ,      ,    ,    ,    ,    ,+,04930,     ,10800,-,205,    ,   ,SHK,ZG,D, , ,0,D,S;",
            "APPCH:020,A,I33-Y,NLG30,D049F,ZG,P,C,E   , ,   ,CF, ,SHK,ZG,D, ,      ,0490,0055,2290,0080,+,02960,     ,     , ,   ,    ,    ,   , , , , , ,0,D,S;",
            "APPCH:030,A,I33-Y,NLG30,D049C,ZG,P,C,E   , ,   ,CF, ,SHK,ZG,D, ,      ,0490,0033,2290,0022,+,02470,     ,     , ,   ,    ,    ,   , , , , , ,0,D,S;",
            "APPCH:040,A,I33-Y,NLG30,D049A,ZG,P,C,E   , ,   ,CF, ,SHK,ZG,D, ,      ,0490,0013,2290,0020, ,     ,     ,     , ,   ,    ,   , , , , , ,0,D,S;",
            "APPCH:050,A,I33-Y,NLG30, , , , , E  , ,   ,VI, ,IMH,ZG,P,I,      ,    ,    ,3060,    , ,     ,     ,     , ,   ,    ,   , , , , , ,0,D,S;",
            "FINAL,I33-Y,33,I,3",
            "APPCH:010,I,I33-Y, ,CF33,ZG,P,C,E  I, ,   ,IF, ,IMH,ZG,P,I,      ,1550,0109,    ,    ,J,02300,01810,10800, ,   ,    ,   , , , , , ,0,D,S;",
            "APPCH:020,I,I33-Y, ,FI33Y,ZG,P,C,E  F, ,   ,CF, ,IMH,ZG,P,I,      ,1560,0074,3360,0035,H,01810,01810,     , ,   ,-300,   , , , , , ,0,D,S;",
            "APPCH:030,I,I33-Y, ,RW33,ZG,P,G,G  M, ,   ,CF, ,IMH,ZG,P,I,      ,1560,0020,3360,0054, ,00066,     ,     , ,   ,-300,   , , , , , ,0,D,S;",
            "APPCH:040,I,I33-Y, ,D336C,ZG,P,C,E M , ,   ,CF, ,SHK,ZG,D, ,      ,3325,0117,3360,0027, ,     ,     ,     , ,   ,    ,   , , , , , ,0,D,S;",
            "APPCH:050,I,I33-Y, ,D336C,ZG,P,C,E   , ,   ,FD, ,IMH,ZG,D, ,      ,    ,0025,3510,0055, ,     ,     ,     , ,   ,    ,   , , , , , ,0,D,S;",
            "APPCH:060,I,I33-Y, , , , , ,    ,R,   ,CI,Y, , , , ,      ,    ,    ,1560,    , ,     ,     ,     ,-,185,    ,   , , , , , ,0,D,S;",
            "APPCH:070,I,I33-Y, ,NLG30,ZG,P,C,E   , ,   ,CF, ,SHK,ZG,D, ,      ,0485,0135,0790,0100, ,04930,     ,     , ,   ,    ,   , , , , , ,0,D,S;",
            "APPCH:080,I,I33-Y, ,NLG30,ZG,P,C,E H,R,   ,HM, , , , , ,      ,    ,    ,2590,T010,+,04930,     ,     ,-,205,    ,   , , , , , ,0,D,S;",
        };
        std::vector<CifpInterceptRow> rows =
            CifpDatabase::ParseCifpInterceptLines(app);
        CHECK(rows.size() == 2, "VI and CI intercept legs parsed");

        bool haveVi = false;
        bool haveCi = false;
        for (const CifpInterceptRow& row : rows) {
            if (row.prevFix == "D049A" && row.nextFix == "FI33Y") {
                haveVi = true;
                CHECK_NEAR(row.courseMagDeg, 306.0, 1e-9, "VI intercept course");
                CHECK_NEAR(row.nextCourseMagDeg, 336.0, 1e-9,
                           "VI next localizer course");
                // D049A -> FI33Y, X-Plane magnetic variation at ZGSZ.
                double lat = 0.0;
                double lon = 0.0;
                CHECK(CifpDatabase::ComputeInterceptPoint(
                          row, 22.511767, 113.920164, 22.544594, 113.862503,
                          3.8, lat, lon),
                      "VI intercept point intersects the localizer");
                CHECK_NEAR(distanceNm(lat, lon, 22.544594, 113.862503), 0.0, 0.3,
                           "VI intercept lands on the FAF, not 6 NM north");
                CHECK_NEAR(distanceNm(22.511767, 113.920164, lat, lon), 3.8, 0.8,
                           "VI intercept follows the coded 306 deg heading");
            }
            if (row.prevFix == "D336C" && row.nextFix == "NLG30") {
                haveCi = true;
                CHECK_NEAR(row.courseMagDeg, 156.0, 1e-9, "CI intercept course");
                CHECK_NEAR(row.nextCourseMagDeg, 79.0, 1e-9,
                           "CI next missed-approach course");
                double lat = 0.0;
                double lon = 0.0;
                CHECK(CifpDatabase::ComputeInterceptPoint(
                          row, 22.665247, 113.796402, 22.654306, 114.076311,
                          3.8, lat, lon),
                      "CI intercept point intersects the 079 deg course");
                CHECK_NEAR(distanceNm(lat, lon, 22.5960, 113.8360), 0.0, 0.6,
                           "CI intercept is the fixed D336C turn point");
            }
        }
        CHECK(haveVi, "VI leg crosses from the transition into the final segment");
        CHECK(haveCi, "CI leg takes its next course from the following CF leg");
    }

    // A VI leg in one transition must not borrow the next transition's first
    // coded course.  ZGSZ ILS Y RWY33 has an NLG VI (060) immediately followed
    // by the NLG30 transition; only the NLG30 VI continues into the final
    // segment.
    {
        std::vector<std::string> app = {
            "APPCH:010,A,I33-Y,NLG,NLG,ZG,D, ,V  A, ,   ,IF, , , , , ,      ,    ,    ,    ,    ,+,04930,     ,10800,-,205,    ,   ,NLG,ZG,D, , ,0,D,S;",
            "APPCH:020,A,I33-Y,NLG,NLG,ZG,D, ,V   , ,   ,FD, ,NLG,ZG,D, ,      ,0000,0000,1210,0056,+,02630,     ,     , ,   ,    ,   , , , , , ,0,D,S;",
            "APPCH:050,A,I33-Y,NLG, , , , , E  , ,   ,VI, ,IMH,ZG,P,I,      ,    ,    ,0060,    , ,     ,     ,     , ,   ,    ,   , , , , , ,0,D,S;",
            "APPCH:010,A,I33-Y,NLG30,NLG30,ZG,P,C,E  C, ,   ,IF, , , , , ,      ,    ,    ,    ,    ,+,04930,     ,10800,-,205,    ,   ,SHK,ZG,D, , ,0,D,S;",
            "APPCH:020,A,I33-Y,NLG30,D049F,ZG,P,C,E   , ,   ,CF, ,SHK,ZG,D, ,      ,0490,0055,2290,0080,+,02960,     ,     , ,   ,    ,    ,   , , , , , ,0,D,S;",
        };
        CHECK(CifpDatabase::ParseCifpInterceptLines(app).empty(),
              "VI without a following final-segment course is dropped");
    }

    // FF757 procedure database rows (Custom Data/STSFF/navdata/Proc).  Field 4
    // is the direction the FMS itself uses: 1 = ARC LEFT, 2 = ARC RIGHT.
    {
        std::vector<std::string> ff = {
            "SID,EO28R,28R,5",
            "",                       // real Proc files separate blocks with blanks
            "IF,RW10L,29.301139,90.888000, ,0.0,0.0,0,0,0,0,0,0,0,0",
            "TF,LS803,29.300861,90.870028,0, ,0.0,0.0,0.0,0.0,0,0,0,0,0,0,0,0",
            "RF,LS602,29.292056,90.830639,1,LS041,290.7,4.7,0,0,0,0,0,0,0,0",
            "RF,LS606,29.315278,90.758944,2,LS016,43.4,2.7,0,0,0,0,0,0,0,0",
            "RF,LS608,29.374861,90.822944,2,LS016,99.4,2.7,0,0,0,0,0,0,0,0",
            "STAR,OTHER,10L,2",
            "RF,LS999,29.1,90.1,2,LSX,10.0,5.0,0,0,0,0,0,0,0,0",
            "",                       // trailing blank / one-field junk must not crash
            "RF",
            "not-a-proc-row",
        };
        std::vector<RfArcRow> arcs = CifpDatabase::ParseFfProcLines(ff);
        CHECK(arcs.size() == 4, "FF proc: four RF rows parsed across two blocks");
        if (arcs.size() == 4) {
            CHECK(arcs[0].entryIdent == "LS803" && arcs[0].exitIdent == "LS602",
                  "FF proc: entry is the previous row's fix");
            CHECK(arcs[0].turn == -1, "FF proc: direction 1 is a left arc");
            CHECK_NEAR(arcs[0].radiusNm, 4.7, 1e-9, "FF proc: radius from field 7");
            CHECK(arcs[0].centerIdent == "LS041", "FF proc: centre fix");
            CHECK(arcs[1].entryIdent == "LS602" && arcs[1].exitIdent == "LS606" &&
                  arcs[1].turn == 1 && arcs[1].centerIdent == "LS016",
                  "FF proc: direction 2 is a right arc");
            CHECK(arcs[2].exitIdent == "LS608" && arcs[2].turn == 1 &&
                  arcs[2].centerIdent == "LS016",
                  "FF proc: consecutive arcs share the centre fix");
            CHECK(arcs[3].entryIdent.empty() && arcs[3].exitIdent == "LS999",
                  "FF proc: block change resets the entry fix");
        }
    }

    // A one-field row in the middle of a Proc file must reset the chain.
    // Reading p[1] from such a row was the 1.2.22/1.2.25 crash (0xc0000005
    // inside Trim): blank lines and a bare "RF" make SplitComma return a
    // single element, so the unconditional prevIdent assignment ran off the
    // end of the vector.
    {
        std::vector<std::string> mid = {
            "SID,TEST,10L,2",
            "TF,AAA,29.1,90.1,0, ,0.0,0.0,0.0,0.0,0,0,0,0,0,0,0,0",
            "RF",
            "RF,BBB,29.2,90.2,2,CCC,90.0,3.0,0,0,0,0,0,0,0,0",
        };
        std::vector<RfArcRow> arcs = CifpDatabase::ParseFfProcLines(mid);
        CHECK(arcs.size() == 1, "one-field row does not drop or corrupt the RF chain");
        if (!arcs.empty()) {
            CHECK(arcs[0].entryIdent.empty(),
                  "one-field row clears the entry fix before the next RF");
            CHECK(arcs[0].exitIdent == "BBB" && arcs[0].centerIdent == "CCC",
                  "RF after a one-field row keeps its own fields");
        }
    }

    // --- NavDatabase preload indexes earth_fix at plugin start -------------
    // The lazy path used to scan a 15 MB earth_fix.dat on the first route
    // scan (~390 ms, live 2026-12-11).  preload() must cover both the FF757
    // text files and earth_fix, and resolve() must then hit only memory.
    {
        namespace fs = std::filesystem;
        const fs::path root = fs::temp_directory_path() / "lvnv_nav_preload_test";
        std::error_code ec;
        fs::remove_all(root, ec);
        fs::create_directories(root / "Custom Data/STSFF/navdata", ec);
        fs::create_directories(root / "Resources/default data", ec);
        {
            std::ofstream f(root / "Custom Data/STSFF/navdata/Waypoints.txt");
            f << "FIX1,10.0,20.0\n";
        }
        {
            std::ofstream f(root / "Custom Data/STSFF/navdata/Navaids.txt");
            f << "NAV1,0,0,0,0,0,11.0,21.0\n";
        }
        {
            std::ofstream f(root / "Custom Data/STSFF/navdata/Airports.txt");
            f << "A,ZAAA,0,30.0,120.0\n";
        }
        {
            std::ofstream f(root / "Resources/default data/earth_fix.dat");
            f << "31.0 121.0 EFIX1\n";
        }

        NavDatabase db;
        db.setRootPath(root.string() + "/");
        db.preload();

        std::vector<NavFix> out;
        CHECK(db.resolve({"EFIX1"}, 31.0, 121.0, out) &&
                  out.size() == 1 && out[0].valid,
              "preload indexes earth_fix so a procedure fix resolves from memory");
        CHECK(db.resolve({"FIX1"}, 10.0, 20.0, out) &&
                  out.size() == 1 && out[0].valid,
              "preload keeps the FF757 waypoint index");
        CHECK(db.resolve({"ZAAA"}, 30.0, 120.0, out) &&
                  out.size() == 1 && out[0].valid,
              "preload keeps the airport index");

        fs::remove_all(root, ec);
    }

    // --- 1.2.97: standard GNS430 directory + custom native earth_fix --------
    // Layout shown by the user: <X-Plane 12>/Custom Data/GNS430/navdata.
    // The old loaders read only Custom Data/STSFF/navdata and the default
    // earth_fix, so this real layout produced "[Custom Data]" cycle fallback
    // and "no CIFP departure match" despite both datasets being installed.
    {
        namespace fs = std::filesystem;
        const fs::path root =
            fs::temp_directory_path() / "lvnv_nav_gns430_path_test";
        std::error_code ec;
        fs::remove_all(root, ec);
        const fs::path gns = root / "Custom Data/GNS430/navdata";
        fs::create_directories(gns, ec);
        fs::create_directories(root / "Custom Data", ec);
        {
            std::ofstream f(gns / "Waypoints.txt");
            f << "GFIX1,10.0,20.0\n";
            f << "GNAT1,10.5,20.5\n";
        }
        {
            std::ofstream f(gns / "Navaids.txt");
            f << "GNAV1,0,0,0,0,0,11.0,21.0\n";
        }
        {
            std::ofstream f(gns / "Airports.txt");
            f << "A,ZGNS,KONGGAR,30.0,120.0\n";
        }
        {
            std::ofstream f(root / "Custom Data/earth_fix.dat");
            f << "31.0 121.0 GEFX1\n";
            f << "51.0 61.0 GNAT1\n";
            f << "41.0 51.0 AAAT1\n";
        }

        NavDatabase db;
        db.setRootPath(root.string() + "/");
        db.preload();
        std::vector<NavFix> out;
        CHECK(db.resolve({"GFIX1"}, 10.0, 20.0, out) &&
                  out.size() == 1 && out[0].valid,
              "GNS430 Waypoints.txt resolves a custom waypoint");
        CHECK(db.resolve({"GNAV1"}, 11.0, 21.0, out) &&
                  out.size() == 1 && out[0].valid,
              "GNS430 Navaids.txt resolves a custom navaid");
        CHECK(db.resolve({"ZGNS"}, 30.0, 120.0, out) &&
                  out.size() == 1 && out[0].valid,
              "GNS430 Airports.txt resolves a custom airport");
        CHECK(db.resolve({"GEFX1"}, 31.0, 121.0, out) &&
                  out.size() == 1 && out[0].valid,
              "Custom Data/earth_fix.dat overrides the default earth_fix path");
        CHECK(db.resolveNative({"GNAT1"}, 51.0, 61.0, out) &&
                  out.size() == 1 && out[0].valid &&
                  std::abs(out[0].lat - 51.0) < 1e-6 &&
                  std::abs(out[0].lon - 61.0) < 1e-6,
              "CIFP/RF resolveNative uses native earth_fix, not GNS430 Waypoints.txt");
        CHECK(!db.resolveNative({"GFIX1"}, 10.0, 20.0, out),
              "resolveNative must not resolve a GNS430-only waypoint");
        CHECK(db.resolveNative({"AAAT1"}, 41.0, 51.0, out) &&
                  out.size() == 1 && out[0].valid,
              "native earth_fix index is sorted regardless of file order");

        CifpDatabase cdb;
        cdb.setRootPath(root.string() + "/");
        std::string icao;
        CHECK(cdb.nearestAirportIcao(30.001, 120.001, 5.0, icao) &&
                  icao == "ZGNS",
              "CIFP airport lookup falls back to GNS430 Airports.txt");

        fs::remove_all(root, ec);
    }

    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
