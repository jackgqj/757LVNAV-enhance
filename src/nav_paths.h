#pragma once

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace lvnv {

// Path policy for custom AIRAC data (1.2.97 +navpaths).
//
// Two GNS430 layouts exist in the wild:
//   FF757 native:  <root>/Custom Data/STSFF/navdata/...
//   X-Plane 430:   <root>/Custom Data/GNS430/navdata/...
// Both hold the same Airports.txt / Waypoints.txt / Navaids.txt / cycle_info.txt
// files.  The FF757 set wins when present; the standard GNS430 directory is a
// full peer fallback, not just a cycle_info source.
//
// Native X-Plane custom data may override Resources/default data/earth_fix.dat.
// X-Plane itself uses Custom Data/earth_fix.dat when present; the plugin must
// index that file too (the old docs claimed this, the code read only default).
inline std::string NavJoinPath(const std::string& root, const std::string& rel) {
    if (root.empty()) return rel;
    const char last = root.back();
    if (last == '/' || last == '\\') return root + rel;
    return root + "/" + rel;
}

inline std::vector<std::string> Gns430NavdataRoots(const std::string& root) {
    return {
        NavJoinPath(root, "Custom Data/STSFF/navdata/"),
        NavJoinPath(root, "Custom Data/GNS430/navdata/"),
    };
}

inline std::vector<std::string> EarthFixCandidates(const std::string& root) {
    return {
        NavJoinPath(root, "Custom Data/earth_fix.dat"),
        NavJoinPath(root, "Resources/default data/earth_fix.dat"),
    };
}

inline std::string FirstExistingNavFile(const std::vector<std::string>& paths) {
    for (const std::string& path : paths) {
        std::ifstream probe(path);
        if (probe.is_open()) return path;
    }
    return {};
}

inline std::vector<std::string> EarthNavCandidates(const std::string& root) {
    return {
        NavJoinPath(root, "Custom Data/earth_nav.dat"),
        NavJoinPath(root, "Resources/default data/earth_nav.dat"),
    };
}

inline std::vector<std::string> EarthAptmetaCandidates(const std::string& root) {
    return {
        NavJoinPath(root, "Custom Data/earth_aptmeta.dat"),
        NavJoinPath(root, "Resources/default data/earth_aptmeta.dat"),
    };
}

struct NativeAirport {
    std::string ident;
    double lat = 0.0;
    double lon = 0.0;
};

// X-Plane native earth_aptmeta.dat rows (1.2.100): ident region lat lon ...
// Example: "ZULS ZU  29.296666667   90.911666667 11715 C 13100 I 24610 FL266".
// Header lines start with I / a version number and are skipped by the numeric
// coordinate check.
inline std::vector<NativeAirport> LoadNativeAirports(const std::string& root) {
    const std::string path = FirstExistingNavFile(EarthAptmetaCandidates(root));
    std::vector<NativeAirport> out;
    if (path.empty()) return out;
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream ss(line);
        std::string ident, region, latText, lonText, extra;
        if (!(ss >> ident >> region >> latText >> lonText)) continue;
        if (ident.empty() || ident.size() > 5) continue;
        char* end1 = nullptr;
        char* end2 = nullptr;
        const double lat = std::strtod(latText.c_str(), &end1);
        const double lon = std::strtod(lonText.c_str(), &end2);
        if (end1 == latText.c_str() || end2 == lonText.c_str()) continue;
        if (!(lat >= -90.0 && lat <= 90.0 && lon >= -180.0 && lon <= 180.0)) continue;
        NativeAirport a;
        a.ident = ident;
        a.lat = lat;
        a.lon = lon;
        out.push_back(std::move(a));
    }
    return out;
}

}  // namespace lvnv
