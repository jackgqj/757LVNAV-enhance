#include "nav_database.h"

#include "nav_paths.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <set>

namespace lvnv {

namespace {

std::string Trim(const std::string& value) {
    size_t b = 0;
    size_t e = value.size();
    while (b < e && std::isspace(static_cast<unsigned char>(value[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(value[e - 1]))) --e;
    return value.substr(b, e - b);
}

std::string Upper(const std::string& value) {
    std::string out = value;
    for (char& c : out) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return out;
}

bool ParseCoord(const std::string& text, double& out) {
    const std::string value = Trim(text);
    if (value.empty()) return false;
    char* end = nullptr;
    const double parsed = std::strtod(value.c_str(), &end);
    if (end == value.c_str()) return false;
    out = parsed;
    return true;
}

void AddCandidate(std::map<std::string, std::vector<NavFix>>& cache,
                  const std::string& ident, double lat, double lon) {
    if (!(lat >= -90.0 && lat <= 90.0 && lon >= -180.0 && lon <= 180.0)) return;
    if (std::abs(lat) < 0.00001 && std::abs(lon) < 0.00001) return;
    std::vector<NavFix>& list = cache[ident];
    for (const NavFix& existing : list) {
        if (std::abs(existing.lat - lat) < 1e-6 && std::abs(existing.lon - lon) < 1e-6) return;
    }
    if (list.size() >= 8) return;
    NavFix fix;
    fix.lat = lat;
    fix.lon = lon;
    fix.valid = true;
    list.push_back(fix);
}

double RoughDistanceSq(double lat1, double lon1, double lat2, double lon2) {
    const double dlat = lat1 - lat2;
    double dlon = lon1 - lon2;
    if (dlon > 180.0) dlon -= 360.0;
    if (dlon < -180.0) dlon += 360.0;
    const double cosLat = std::cos((lat1 + lat2) * 0.5 * 0.0174532925199433);
    return dlat * dlat + (dlon * cosLat) * (dlon * cosLat);
}

} // namespace

namespace {

// Copies field number `index` of a comma-separated line into `out` without
// building the whole field vector; the index builder runs over ~380,000 rows.
bool CsvField(const std::string& line, int index, std::string& out) {
    int field = 0;
    size_t start = 0;
    while (true) {
        const size_t comma = line.find(',', start);
        const size_t end = (comma == std::string::npos) ? line.size() : comma;
        if (field == index) {
            out.assign(line, start, end - start);
            return true;
        }
        if (comma == std::string::npos) return false;
        start = comma + 1;
        ++field;
    }
}

bool ParseFloatCoord(const std::string& text, float& out) {
    const std::string value = Trim(text);
    if (value.empty()) return false;
    char* end = nullptr;
    const double parsed = std::strtod(value.c_str(), &end);
    if (end == value.c_str()) return false;
    out = static_cast<float>(parsed);
    return true;
}

} // namespace

void NavDatabase::addIndexRows(const std::string& path, int identField,
                               int latField, int lonField, bool airportRowsOnly) {
    std::ifstream file(path);
    if (!file.is_open()) return;
    std::string line;
    std::string ident;
    std::string latText;
    std::string lonText;
    while (std::getline(file, line)) {
        // Airports.txt holds several row types; keep only the airport record.
        if (airportRowsOnly && !(line.size() > 2 && line[0] == 'A' && line[1] == ',')) {
            continue;
        }
        if (!CsvField(line, identField, ident)) continue;
        if (!CsvField(line, latField, latText)) continue;
        if (!CsvField(line, lonField, lonText)) continue;
        const std::string key = Upper(Trim(ident));
        if (key.empty() || key.size() > 5) continue;
        float lat = 0.0f;
        float lon = 0.0f;
        if (!ParseFloatCoord(latText, lat) || !ParseFloatCoord(lonText, lon)) continue;
        if (!(lat >= -90.0f && lat <= 90.0f && lon >= -180.0f && lon <= 180.0f)) continue;
        if (std::abs(lat) < 1e-5f && std::abs(lon) < 1e-5f) continue;

        FixEntry entry;
        const size_t n = std::min<size_t>(key.size(), 5);
        std::memcpy(entry.id, key.data(), n);
        entry.id[n] = '\0';
        entry.lat = lat;
        entry.lon = lon;
        index_.push_back(entry);
        if (index_.size() >= 700000) break;   // hard memory cap (~11 MB)
    }
}

void NavDatabase::ensureIndex() {
    if (indexBuilt_) return;
    indexBuilt_ = true;

    // One sequential read per file, then every lookup is a binary search.
    // Pre-sized to the observed row count so building does not reallocate.
    // earth_fix is included here: indexing it once at plugin start removes
    // the 15 MB / ~390 ms scan that used to run on the flight loop for every
    // route fix the FF757 navdata did not carry.
    index_.reserve(700000);
    // FF757 STSFF first, then the standard X-Plane GNS430 directory.  Use one
    // complete set; do not mix a Waypoints file from one cycle with Airports
    // from another.  (1.2.96 read STSFF only, so a GNS430 install under
    // Custom Data/GNS430/navdata was invisible.)
    for (const std::string& navRoot : Gns430NavdataRoots(root_)) {
        if (FirstExistingNavFile({navRoot + "Waypoints.txt"}).empty()) continue;
        addIndexRows(navRoot + "Waypoints.txt", 0, 1, 2, false);
        addIndexRows(navRoot + "Navaids.txt", 0, 6, 7, false);
        addIndexRows(navRoot + "Airports.txt", 1, 3, 4, true);
        break;
    }
    // Native custom data overrides default earth_fix.dat.  Docs promised this
    // path since the CIFP work; the old code used default only.
    const std::string earthFix = FirstExistingNavFile(EarthFixCandidates(root_));
    if (!earthFix.empty()) addEarthFixRows(earthFix, index_);

    std::sort(index_.begin(), index_.end(),
              [](const FixEntry& a, const FixEntry& b) {
                  return std::strcmp(a.id, b.id) < 0;
              });
}

void NavDatabase::preload() {
    ensureIndex();
}

void NavDatabase::indexLookup(const std::string& ident) {
    if (index_.empty()) return;
    FixEntry probe;
    std::snprintf(probe.id, sizeof(probe.id), "%s",
                  Upper(Trim(ident)).c_str());

    auto it = std::lower_bound(index_.begin(), index_.end(), probe,
                               [](const FixEntry& a, const FixEntry& b) {
                                   return std::strcmp(a.id, b.id) < 0;
                               });
    // AddCandidate keeps at most 8 candidates per ident and de-duplicates, so
    // a repeated ident in several sources or regions stays bounded.
    for (; it != index_.end() && std::strcmp(it->id, probe.id) == 0; ++it) {
        AddCandidate(cache_, probe.id, it->lat, it->lon);
    }
}

void NavDatabase::addEarthFixRows(const std::string& path,
                                  std::vector<FixEntry>& dest) {
    std::ifstream file(path);
    if (!file.is_open()) return;
    std::string line;
    while (std::getline(file, line)) {
        // Row layout: "<lat> <lon> <IDENT> <region> ..." (whitespace
        // separated); header/footer lines do not start with a number.
        size_t pos = 0;
        while (pos < line.size() &&
               std::isspace(static_cast<unsigned char>(line[pos]))) ++pos;
        if (pos >= line.size()) continue;
        const char first = line[pos];
        if (!(std::isdigit(static_cast<unsigned char>(first)) ||
              first == '-' || first == '+' || first == '.')) {
            continue;
        }
        std::string latText;
        std::string lonText;
        std::string identText;
        auto token = [&line](size_t& p, std::string& out) {
            while (p < line.size() &&
                   std::isspace(static_cast<unsigned char>(line[p]))) ++p;
            const size_t start = p;
            while (p < line.size() &&
                   !std::isspace(static_cast<unsigned char>(line[p]))) ++p;
            out.assign(line, start, p - start);
        };
        token(pos, latText);
        token(pos, lonText);
        token(pos, identText);
        if (identText.empty()) continue;
        double lat = 0.0;
        double lon = 0.0;
        if (!ParseCoord(latText, lat) || !ParseCoord(lonText, lon)) continue;
        if (!(lat >= -90.0 && lat <= 90.0 && lon >= -180.0 && lon <= 180.0)) continue;
        const std::string key = Upper(Trim(identText));
        if (key.empty() || key.size() > 5) continue;

        FixEntry entry;
        const size_t n = std::min<size_t>(key.size(), 5);
        std::memcpy(entry.id, key.data(), n);
        entry.id[n] = '\0';
        entry.lat = static_cast<float>(lat);
        entry.lon = static_cast<float>(lon);
        dest.push_back(entry);
        if (dest.size() >= 700000) break;   // hard memory cap (~11 MB)
    }
}

bool NavDatabase::resolve(const std::vector<std::string>& idents, double anchorLat,
                          double anchorLon, std::vector<NavFix>& out) {
    out.assign(idents.size(), NavFix{});
    if (idents.empty()) return false;

    std::vector<std::string> missing;
    for (size_t i = 0; i < idents.size(); ++i) {
        const std::string key = Upper(Trim(idents[i]));
        if (key.empty()) continue;
        if (cache_.find(key) != cache_.end()) continue;
        // Already searched and not found: do not touch the filesystem again.
        if (attempted_.count(key) != 0) continue;
        missing.push_back(key);
    }
    if (!missing.empty()) {
        // The index covers the whole FF757 navdata set in one read, so a new
        // ident costs a binary search instead of a 9 MB rescan.
        ensureIndex();
        for (const std::string& key : missing) indexLookup(key);

        // earth_fix.dat is part of ensureIndex(), so this lookup covers both
        // the FF757 navdata and X-Plane's computed procedure fixes.  Remember
        // every searched ident so a route rebuild never repeats it.
        for (const std::string& key : missing) attempted_.insert(key);
    }
    if (!missing.empty() && !probeDone_) {
        probeDone_ = true;
        bool anySource = false;
        for (const std::string& navRoot : Gns430NavdataRoots(root_)) {
            if (!FirstExistingNavFile({navRoot + "Waypoints.txt"}).empty()) {
                anySource = true;
                break;
            }
        }
        if (!FirstExistingNavFile(EarthFixCandidates(root_)).empty()) {
            anySource = true;
        }
        if (!anySource) {
            lastError_ =
                "no navdata source found (STSFF/GNS430 Waypoints.txt or earth_fix.dat)";
            return false;
        }
        lastError_ = "waypoint identifiers not found in the selected navdata";
    }

    double prevLat = anchorLat;
    double prevLon = anchorLon;
    bool any = false;
    for (size_t i = 0; i < idents.size(); ++i) {
        const std::string key = Upper(Trim(idents[i]));
        auto it = cache_.find(key);
        if (it == cache_.end() || it->second.empty()) continue;
        const NavFix* best = nullptr;
        double bestDist = 1e30;
        for (const NavFix& fix : it->second) {
            const double d = RoughDistanceSq(prevLat, prevLon, fix.lat, fix.lon);
            if (d < bestDist) {
                bestDist = d;
                best = &fix;
            }
        }
        if (!best) continue;
        // A same-ident fix far from the running route is a navdata collision
        // (e.g. an approach fix that only exists elsewhere in the world), not
        // this route's fix.  Reject it so the CDU reader synthesises the leg
        // from the printed course/distance instead of building a 2000 NM leg.
        const double bestNm = std::sqrt(bestDist) * 60.0;
        if (bestNm > 500.0) {
            lastError_ = "fix too far from route; ignored";
            continue;
        }
        out[i] = *best;
        prevLat = best->lat;
        prevLon = best->lon;
        any = true;
    }
    return any;
}

void NavDatabase::ensureNativeIndex() {
    if (nativeIndexBuilt_) return;
    nativeIndexBuilt_ = true;
    const std::string path = FirstExistingNavFile(EarthFixCandidates(root_));
    if (!path.empty()) addEarthFixRows(path, nativeIndex_);
    std::sort(nativeIndex_.begin(), nativeIndex_.end(),
              [](const FixEntry& a, const FixEntry& b) {
                  return std::strcmp(a.id, b.id) < 0;
              });
}

void NavDatabase::indexLookupNative(const std::string& ident) {
    const std::string key = Upper(Trim(ident));
    if (!nativeCache_.count(key)) {
        FixEntry probe;
        std::snprintf(probe.id, sizeof(probe.id), "%s", key.c_str());
        auto it = std::lower_bound(
            nativeIndex_.begin(), nativeIndex_.end(), probe,
            [](const FixEntry& a, const FixEntry& b) {
                return std::strcmp(a.id, b.id) < 0;
            });
        for (; it != nativeIndex_.end() &&
               std::strcmp(it->id, probe.id) == 0; ++it) {
            AddCandidate(nativeCache_, probe.id, it->lat, it->lon);
        }
    }
}

bool NavDatabase::resolveNative(const std::vector<std::string>& idents,
                                double anchorLat, double anchorLon,
                                std::vector<NavFix>& out) {
    out.assign(idents.size(), NavFix{});
    if (idents.empty()) return false;
    ensureNativeIndex();
    if (nativeIndex_.empty()) return false;
    double prevLat = anchorLat;
    double prevLon = anchorLon;
    bool any = false;
    for (size_t i = 0; i < idents.size(); ++i) {
        const std::string key = Upper(Trim(idents[i]));
        if (key.empty()) continue;
        indexLookupNative(key);
        auto it = nativeCache_.find(key);
        if (it == nativeCache_.end() || it->second.empty()) continue;
        const NavFix* best = nullptr;
        double bestDist = 1e30;
        for (const NavFix& fix : it->second) {
            const double d = RoughDistanceSq(prevLat, prevLon, fix.lat, fix.lon);
            if (d < bestDist) {
                bestDist = d;
                best = &fix;
            }
        }
        if (!best) continue;
        if (std::sqrt(bestDist) * 60.0 > 500.0) continue;
        out[i] = *best;
        prevLat = best->lat;
        prevLon = best->lon;
        any = true;
    }
    return any;
}

} // namespace lvnv
