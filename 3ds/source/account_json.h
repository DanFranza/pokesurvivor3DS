// Bounded JSON reader shared by the console client and host-side import tests.
#pragma once
#include <string>
#include <vector>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <cstdint>

namespace AccountJson {
inline void erase(std::string& s) {
    volatile char* p = s.empty() ? nullptr : &s[0];
    for (size_t i = 0; i < s.size(); ++i) p[i] = 0;
    s.clear();
}
inline std::string quote(const std::string& s) {
    static const char hex[] = "0123456789abcdef";
    std::string out = "\"";
    for (unsigned char c : s) {
        if (c == '"' || c == '\\') { out += '\\'; out += c; }
        else if (c < 32) { out += "\\u00"; out += hex[c >> 4]; out += hex[c & 15]; }
        else out += c;
    }
    return out + '"';
}
// Same lowercase UTF-8 byte encoding and username alphabet as js/core/db.js.
inline std::string email(const std::string& name) {
    size_t a = name.find_first_not_of(" \r\n\t"), b = name.find_last_not_of(" \r\n\t");
    if (a == std::string::npos) return "";
    static const char hex[] = "0123456789abcdef";
    std::string out; size_t chars = 0;
    for (size_t i = a; i <= b; ++i) {
        unsigned char c = name[i];
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        if (c == 0xc3 && i < b) {
            unsigned char e = name[++i];
            if (e == 0x81 || e == 0x89 || e == 0x8d || e == 0x91 || e == 0x93 || e == 0x9a) e += 0x20;
            if (e != 0xa1 && e != 0xa9 && e != 0xad && e != 0xb1 && e != 0xb3 && e != 0xba) return "";
            out += "c3"; out += hex[e >> 4]; out += hex[e & 15];
        } else {
            if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return "";
            out += hex[c >> 4]; out += hex[c & 15];
        }
        ++chars;
    }
    return chars >= 3 && chars <= 16 ? out + "@jugadores.pokesurvivor.net" : "";
}

struct Node { size_t start = 0, end = 0; int next = 0; char kind = 0; };
class Doc {
    std::string src;
    std::vector<Node> nodes;
    size_t pos = 0;
    bool good = true;
    void ws() { while (pos < src.size() && std::strchr(" \r\n\t", src[pos])) ++pos; }
    static int hex(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
    int unit(size_t& p) const {
        if (p + 4 > src.size()) return -1;
        int n = 0;
        for (int i = 0; i < 4; ++i) { int h = hex(src[p++]); if (h < 0) return -1; n = n * 16 + h; }
        return n;
    }
    bool stringEnd() {
        ++pos;
        while (pos < src.size()) {
            unsigned char c = src[pos++];
            if (c == '"') return true;
            if (c < 32) return false;
            if (c != '\\') continue;
            if (pos >= src.size()) return false;
            char e = src[pos++];
            if (e == 'u') {
                int u = unit(pos);
                if (u < 0 || (u >= 0xdc00 && u <= 0xdfff)) return false;
                if (u >= 0xd800 && u <= 0xdbff) {
                    if (pos + 2 > src.size() || src[pos++] != '\\' || src[pos++] != 'u') return false;
                    int v = unit(pos); if (v < 0xdc00 || v > 0xdfff) return false;
                }
            } else if (!std::strchr("\"\\/bfnrt", e)) return false;
        }
        return false;
    }
    int value(int depth) {
        ws();
        if (depth > 64 || pos >= src.size() || nodes.size() >= 131072) { good = false; return -1; }
        int id = (int)nodes.size(); nodes.push_back({pos, 0, 0, src[pos]});
        char c = src[pos];
        if (c == '"') good = stringEnd();
        else if (c == '{' || c == '[') {
            char close = c == '{' ? '}' : ']'; ++pos; ws();
            if (pos < src.size() && src[pos] != close) {
                while (good) {
                    if (c == '{') {
                        ws(); if (pos >= src.size() || src[pos] != '"') { good = false; break; }
                        value(depth + 1); ws();
                        if (!good || pos >= src.size() || src[pos++] != ':') { good = false; break; }
                    }
                    value(depth + 1); ws();
                    if (!good || pos >= src.size()) { good = false; break; }
                    if (src[pos] != ',') break;
                    ++pos;
                }
            }
            if (!good || pos >= src.size() || src[pos++] != close) good = false;
        } else {
            size_t a = pos;
            while (pos < src.size() && !std::strchr(" ,\t\r\n]}:", src[pos])) ++pos;
            std::string raw = src.substr(a, pos - a);
            if (raw != "true" && raw != "false" && raw != "null") {
                // JSON number grammar, including exponents, without NaN/Infinity.
                size_t q = 0;
                if (q < raw.size() && raw[q] == '-') ++q;
                if (q < raw.size() && raw[q] == '0') ++q;
                else { size_t beg = q; while (q < raw.size() && raw[q] >= '0' && raw[q] <= '9') ++q; if (beg == q) good = false; }
                if (q < raw.size() && raw[q] == '.') { size_t beg = ++q; while (q < raw.size() && raw[q] >= '0' && raw[q] <= '9') ++q; if (beg == q) good = false; }
                if (q < raw.size() && (raw[q] == 'e' || raw[q] == 'E')) { ++q; if (q < raw.size() && (raw[q] == '+' || raw[q] == '-')) ++q; size_t beg = q; while (q < raw.size() && raw[q] >= '0' && raw[q] <= '9') ++q; if (beg == q) good = false; }
                if (q != raw.size() || raw.empty()) good = false;
            }
        }
        nodes[id].end = pos; nodes[id].next = (int)nodes.size();
        return id;
    }
public:
    ~Doc() { erase(src); }
    bool parse(std::string input) {
        erase(src); src.swap(input); nodes.clear(); pos = 0; good = src.size() <= 2 * 1024 * 1024 && src.find('\0') == std::string::npos;
        if (good) value(0);
        ws(); good = good && pos == src.size() && !nodes.empty();
        if (!good) nodes.clear();
        return good;
    }
    char kind(int n) const { return n >= 0 && n < (int)nodes.size() ? nodes[n].kind : 0; }
    int next(int n) const { return n >= 0 && n < (int)nodes.size() ? nodes[n].next : -1; }
    int first(int n) const { return (kind(n) == '{' || kind(n) == '[') && n + 1 < next(n) ? n + 1 : -1; }
    bool inside(int parent, int child) const { return child >= 0 && child < next(parent); }
    std::string str(int n) const {
        if (kind(n) != '"') return "";
        std::string out;
        size_t p = nodes[n].start + 1, end = nodes[n].end - 1;
        while (p < end) {
            char c = src[p++];
            if (c != '\\') { out += c; continue; }
            c = src[p++];
            if (c == 'u') {
                int cp = unit(p);
                if (cp >= 0xd800 && cp <= 0xdbff) { p += 2; cp = 0x10000 + ((cp - 0xd800) << 10) + unit(p) - 0xdc00; }
                if (cp < 0x80) out += (char)cp;
                else if (cp < 0x800) { out += (char)(0xc0 | (cp >> 6)); out += (char)(0x80 | (cp & 63)); }
                else if (cp < 0x10000) { out += (char)(0xe0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 63)); out += (char)(0x80 | (cp & 63)); }
                else { out += (char)(0xf0 | (cp >> 18)); out += (char)(0x80 | ((cp >> 12) & 63)); out += (char)(0x80 | ((cp >> 6) & 63)); out += (char)(0x80 | (cp & 63)); }
            } else {
                static const char escapes[] = "bfnrt";
                const char* at = std::strchr(escapes, c);
                out += at ? "\b\f\n\r\t"[at - escapes] : c;
            }
        }
        return out;
    }
    int get(int obj, const std::string& key) const {
        if (kind(obj) != '{') return -1;
        for (int k = first(obj); inside(obj, k); ) {
            int v = k + 1;
            if (str(k) == key) return v;
            k = next(v);
        }
        return -1;
    }
    double number(int n, double fallback = 0) const {
        if (n < 0 || kind(n) == '{' || kind(n) == '[') return fallback;
        std::string raw = kind(n) == '"' ? str(n) : src.substr(nodes[n].start, nodes[n].end - nodes[n].start);
        char* end = nullptr; double v = std::strtod(raw.c_str(), &end);
        return !raw.empty() && end == raw.c_str() + raw.size() && std::isfinite(v) ? v : fallback;
    }
    bool boolean(int n) const { return kind(n) == 't'; }
    // Firestore REST typed values. No search through arbitrary nested fields.
    int map(int n) const { return get(get(n, "mapValue"), "fields"); }
    int arr(int n) const { return get(get(n, "arrayValue"), "values"); }
    int field(int n, const std::string& key) const { return get(map(n), key); }
    double num(int n, double fallback = 0) const { int v = get(n, "integerValue"); if (v < 0) v = get(n, "doubleValue"); return number(v, fallback); }
    std::string string(int n) const { return str(get(n, "stringValue")); }
    bool flag(int n) const { return boolean(get(n, "booleanValue")); }
};
}
