#pragma once

#include <cctype>
#include <string>

namespace lvnv {

// AIRAC cycle parsed from the Navigraph / FF757 "cycle_info.txt":
//   AIRAC cycle    : 2612
//   Version        : 1
//   Valid (from/to): 26/NOV/2026 - 23/DEC/2026
// Kept header-only and pure so both the plugin and the unit tests can use it.
struct NavdataCycleInfo {
    std::string cycle;   // "2612"
    std::string valid;   // "26/NOV/2026 - 23/DEC/2026"
};

inline std::string TrimAscii(const std::string& s) {
    size_t b = 0;
    while (b < s.size() && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    size_t e = s.size();
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

inline NavdataCycleInfo ParseNavdataCycleInfo(const std::string& text) {
    NavdataCycleInfo out;
    size_t pos = 0;
    while (pos <= text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(pos, end - pos);
        if (!line.empty() && line.back() == '\r') line.pop_back();

        if (out.cycle.empty()) {
            std::string lower = line;
            for (char& ch : lower) {
                ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            }
            // "AIRAC cycle" / "cycle"; the 4-digit AIRAC number follows.
            if (lower.find("airac") != std::string::npos ||
                lower.find("cycle") != std::string::npos) {
                for (size_t i = 0; i + 3 < line.size(); ++i) {
                    if (std::isdigit(static_cast<unsigned char>(line[i])) &&
                        std::isdigit(static_cast<unsigned char>(line[i + 1])) &&
                        std::isdigit(static_cast<unsigned char>(line[i + 2])) &&
                        std::isdigit(static_cast<unsigned char>(line[i + 3]))) {
                        out.cycle = line.substr(i, 4);
                        break;
                    }
                }
            }
        }
        if (out.valid.empty()) {
            const size_t key = line.find("Valid (from/to)");
            if (key != std::string::npos) {
                const size_t colon = line.find(':', key);
                if (colon != std::string::npos) {
                    out.valid = TrimAscii(line.substr(colon + 1));
                }
            }
        }
        if (!out.cycle.empty() && !out.valid.empty()) break;
        if (end == text.size()) break;
        pos = end + 1;
    }
    return out;
}

}  // namespace lvnv
