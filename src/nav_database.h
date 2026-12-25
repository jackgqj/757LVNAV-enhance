#pragma once

#include <map>
#include <set>
#include <string>
#include <vector>

namespace lvnv {

struct NavFix {
    double lat = 0.0;
    double lon = 0.0;
    bool valid = false;
};

// Resolves waypoint identifiers from the FF757 AIRAC text files:
//   Custom Data/STSFF/navdata/Waypoints.txt
//   Custom Data/STSFF/navdata/Navaids.txt
//   Custom Data/STSFF/navdata/Airports.txt
class NavDatabase {
public:
    NavDatabase() = default;

    void setRootPath(const std::string& xplaneRoot) { root_ = xplaneRoot; }
    const std::string& lastError() const { return lastError_; }

    bool resolve(const std::vector<std::string>& idents, double anchorLat,
                 double anchorLon, std::vector<NavFix>& out);
    // 1.2.100: CIFP/RF coordinate resolution uses ONLY X-Plane native
    // earth_fix.dat (Custom Data first, default fallback), never GNS430
    // Waypoints.txt.  The CIFP .dat rows carry identifiers, not coordinates;
    // earth_fix.dat is X-Plane's paired coordinate database for CIFP.
    bool resolveNative(const std::vector<std::string>& idents, double anchorLat,
                       double anchorLon, std::vector<NavFix>& out);

    // Build the whole index (FF757 text files + X-Plane earth_fix.dat) up
    // front.  Called once from the plugin start so no route scan ever reads a
    // 9-15 MB file on the flight loop.  resolve() still builds lazily if a
    // tool/test does not call this.
    void preload();

private:
    // One records-table entry of the in-memory navdata index.  Kept compact
    // (16 bytes) because the combined FF757 + earth_fix set holds ~570,000
    // fixes; the full index is about 9 MB, well below the memory budget.
    struct FixEntry {
        char id[6];   // upper-case ident, max 5 chars + terminator
        float lat;
        float lon;
    };

    // Builds the in-memory index once per session: one sequential read of
    // Waypoints.txt / Navaids.txt / Airports.txt / earth_fix.dat instead of a
    // full scan per unresolved ident.
    void ensureIndex();
    void addIndexRows(const std::string& path, int identField, int latField,
                      int lonField, bool airportRowsOnly);
    // X-Plane's own fix database; contains computed procedure fixes (e.g. RF
    // arc centres such as CFBRK) that the FF757 navdata does not carry.
    void addEarthFixRows(const std::string& path, std::vector<FixEntry>& dest);
    void indexLookup(const std::string& ident);

    std::string root_;
    std::string lastError_;
    std::map<std::string, std::vector<NavFix>> cache_;
    std::vector<FixEntry> index_;
    bool indexBuilt_ = false;
    void ensureNativeIndex();
    void indexLookupNative(const std::string& ident);
    std::vector<FixEntry> nativeIndex_;
    bool nativeIndexBuilt_ = false;
    std::map<std::string, std::vector<NavFix>> nativeCache_;
    // Idents already looked up, whether or not they were found, so a route
    // rebuild never touches the same unresolved ident again.
    std::set<std::string> attempted_;
    bool probeDone_ = false;
};

} // namespace lvnv
