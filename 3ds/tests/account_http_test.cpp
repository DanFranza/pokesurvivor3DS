#include "account_http.h"
#include <cassert>
#include <cstring>
#include <iostream>
struct Input {
    std::string data; size_t pos = 0;
    bool line(std::string& s, size_t max) {
        size_t end = data.find("\r\n", pos);
        if (end == std::string::npos || end - pos > max) return false;
        s = data.substr(pos, end - pos); pos = end + 2; return true;
    }
    bool exact(std::string& out, size_t n) { if (n > data.size() - pos) return false; out.append(data, pos, n); pos += n; return true; }
    int some(char* out, size_t max) { size_t n = std::min(max, data.size() - pos); memcpy(out, data.data() + pos, n); pos += n; return (int)n; }
};
static bool parse(std::string text, std::string* out = nullptr) {
    Input in{text}; uint32_t code = 0; std::string body;
    bool ok = AccountHttp::decode(in, code, body); if (out) *out = body; return ok;
}
int main() {
    std::string body;
    assert(parse("HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\n{}", &body) && body == "{}");
    assert(parse("HTTP/1.1 400 Bad Request\r\nTransfer-Encoding: chunked\r\n\r\n1\r\n{\r\n1;extension=yes\r\n}\r\n0\r\nX-Trailer: ok\r\n\r\n", &body) && body == "{}");
    assert(parse("HTTP/1.0 403 Denied\r\nConnection: close\r\n\r\nerror", &body) && body == "error");
    for (const char* text : {
        "HTTP/1.1 200 OK\r\nContent-Length: 10\r\n\r\n{}",
        "HTTP/1.1 200 OK\r\nContent-Length: 999999999999999999\r\n\r\n",
        "HTTP/1.1 200 OK\r\nContent-Length: 0\r\nContent-Length: 0\r\n\r\n",
        "HTTP/1.1 200 OK\r\nContent-Length: 0\r\nTransfer-Encoding: chunked\r\n\r\n0\r\n\r\n",
        "HTTP/1.1 200 OK\r\nContent-Encoding: gzip\r\n\r\n",
        "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n2\r\n{\r\n0\r\n\r\n",
        "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n2\r\n{}\r\n",
        "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\nZZ\r\n{}\r\n0\r\n\r\n",
        "HTTP/1.1 200 OK\r\nTransfer-Encoding: gzip\r\n\r\n",
        "HTTP/1.1 abc Error\r\n\r\n",
        "HTTP/1.1 2000 Error\r\n\r\n"
    }) assert(!parse(text));
    std::string encoded = "HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\n{}";
    for (size_t i = 0; i < encoded.size(); ++i) assert(!parse(encoded.substr(0, i)));
    assert(!parse("HTTP/1.1 200 OK\r\n\r\n" + std::string(AccountHttp::LIMIT + 1, 'a')));
    std::cout << "PASS: HTTPS response framing (length/chunks/EOF, truncation, ambiguity and size limits)\n";
}
