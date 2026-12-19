// Bounded HTTP/1.1 response framing, independently testable without TLS or hardware.
#pragma once
#include <string>
#include <cstdint>
#include <algorithm>
namespace AccountHttp {
static const size_t LIMIT = 2 * 1024 * 1024;
inline std::string lower(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c += 'a' - 'A'; return s; }
inline std::string trim(std::string s) { size_t a = s.find_first_not_of(" \t"), b = s.find_last_not_of(" \t"); return a == std::string::npos ? "" : s.substr(a, b - a + 1); }
inline bool length(const std::string& s, int base, size_t& value) {
    if (s.empty() || s.size() > 16) return false;
    value = 0;
    for (char c : s) {
        int n = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (n < 0 || n >= base || value > (LIMIT - (size_t)n) / base) return false;
        value = value * base + n;
    }
    return true;
}
// Reader::line strips CRLF, exact appends exactly n bytes, some returns 0 at EOF.
template<class Reader> bool decode(Reader& r, uint32_t& code, std::string& body) {
    body.clear(); std::string line;
    if (!r.line(line, 8192) || line.size() < 12 || (line.compare(0, 9, "HTTP/1.1 ") && line.compare(0, 9, "HTTP/1.0 "))) return false;
    for (size_t i = 9; i < 12; ++i) if (line[i] < '0' || line[i] > '9') return false;
    if (line.size() > 12 && line[12] != ' ') return false;
    code = (line[9] - '0') * 100 + (line[10] - '0') * 10 + line[11] - '0';
    if (code < 200 || code > 599) return false;
    bool haveLength = false, chunked = false; size_t wanted = 0, headers = 0;
    for (int count = 0; ; ++count) {
        if (count > 128 || !r.line(line, 8192) || (headers += line.size() + 2) > 32768) return false;
        if (line.empty()) break;
        size_t colon = line.find(':'); if (colon == std::string::npos || !colon) return false;
        std::string key = lower(line.substr(0, colon)), value = lower(trim(line.substr(colon + 1)));
        if (key == "content-length") { if (haveLength || !length(value, 10, wanted)) return false; haveLength = true; }
        if (key == "transfer-encoding") { if (chunked || value != "chunked") return false; chunked = true; }
        if (key == "content-encoding" && value != "identity") return false;
    }
    if (haveLength && chunked) return false;
    if (haveLength) return r.exact(body, wanted);
    if (chunked) {
        for (size_t chunks = 0; chunks < 131072; ++chunks) {
            if (!r.line(line, 128)) return false;
            size_t size = 0; if (!length(trim(line.substr(0, line.find(';'))), 16, size) || size > LIMIT - body.size()) return false;
            if (!size) {
                size_t trailers = 0;
                while (r.line(line, 8192)) { if ((trailers += line.size() + 2) > 16384) return false; if (line.empty()) return true; }
                return false;
            }
            if (!r.exact(body, size) || !r.line(line, 2) || !line.empty()) return false;
        }
        return false;
    }
    for (;;) {
        char buffer[4096]; int n = r.some(buffer, sizeof buffer);
        if (n < 0 || (size_t)n > LIMIT - body.size()) return false;
        if (!n) return true;
        body.append(buffer, n);
    }
}
}
