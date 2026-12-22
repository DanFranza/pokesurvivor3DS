// TLS 1.2 is provided by unmodified upstream mbedTLS, not the old 3DS SSL
// protocol engine. ssl:C is used only as a hardware entropy source.
#include <3ds.h>
#include "account_https.h"
#include "account_http.h"
#include "account_json.h"
#include "account_ca.h"
#include <mbedtls/ssl.h>
#include <mbedtls/entropy.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/x509_crt.h>
#include <mbedtls/platform_time.h>
#include <sys/socket.h>
#include <netdb.h>
#include <poll.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <memory>
#include <new>
#include <cstring>

extern "C" int mbedtls_hardware_poll(void*, unsigned char* output, size_t len, size_t* olen) {
    *olen = 0;
    if (len > UINT32_MAX || R_FAILED(sslcGenerateRandomData(output, len))) return MBEDTLS_ERR_ENTROPY_SOURCE_FAILED;
    *olen = len; return 0;
}
extern "C" mbedtls_ms_time_t mbedtls_ms_time(void) { return (mbedtls_ms_time_t)osGetTime(); }
namespace {
struct Tls {
    int fd = -1; u64 deadline = 0;
    mbedtls_ssl_context ssl;
    mbedtls_ssl_config config;
    mbedtls_x509_crt ca;
    mbedtls_entropy_context entropy;
    mbedtls_ctr_drbg_context random;
    Tls() { mbedtls_ssl_init(&ssl); mbedtls_ssl_config_init(&config); mbedtls_x509_crt_init(&ca); mbedtls_entropy_init(&entropy); mbedtls_ctr_drbg_init(&random); }
    ~Tls() {
        if (fd >= 0) { mbedtls_ssl_close_notify(&ssl); closesocket(fd); }
        mbedtls_ssl_free(&ssl); mbedtls_ssl_config_free(&config); mbedtls_x509_crt_free(&ca); mbedtls_ctr_drbg_free(&random); mbedtls_entropy_free(&entropy);
    }
    bool wait(short ev) {
        while (osGetTime() < deadline) {
            pollfd p = {fd, ev, 0};
            int n = poll(&p, 1, (int)std::min<u64>(1000, deadline - osGetTime()));
            if (n > 0) return (p.revents & (ev | POLLHUP)) && !(p.revents & (POLLERR | POLLNVAL));
            if (n < 0 && errno != EINTR) return false;
        }
        return false;
    }
    static int sendBio(void* context, const unsigned char* data, size_t size) {
        Tls* t = (Tls*)context; int n = send(t->fd, data, size, 0);
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)) return MBEDTLS_ERR_SSL_WANT_WRITE;
        return n < 0 ? MBEDTLS_ERR_SSL_INTERNAL_ERROR : n;
    }
    static int recvBio(void* context, unsigned char* data, size_t size) {
        Tls* t = (Tls*)context; int n = recv(t->fd, data, size, 0);
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)) return MBEDTLS_ERR_SSL_WANT_READ;
        return n < 0 ? MBEDTLS_ERR_SSL_INTERNAL_ERROR : n;
    }
    bool again(int ret) {
        if (ret == MBEDTLS_ERR_SSL_WANT_READ) return wait(POLLIN);
        if (ret == MBEDTLS_ERR_SSL_WANT_WRITE) return wait(POLLOUT);
        return false;
    }
    bool connect(const std::string& host) {
        deadline = osGetTime() + 45000;
        addrinfo hint = {}; hint.ai_family = AF_INET; hint.ai_socktype = SOCK_STREAM;
        addrinfo* addresses = nullptr;
        if (getaddrinfo(host.c_str(), "443", &hint, &addresses) != 0 || !addresses) return false;
        bool connected = false;
        for (auto* a = addresses; a && osGetTime() < deadline; a = a->ai_next) {
            fd = socket(a->ai_family, a->ai_socktype, 0);
            if (fd < 0) continue;
            int flags = fcntl(fd, F_GETFL, 0);
            if (flags >= 0 && fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0) {
                int ret = ::connect(fd, a->ai_addr, a->ai_addrlen);
                connected = ret == 0;
                if (!connected && (errno == EINPROGRESS || errno == EAGAIN) && wait(POLLOUT)) {
                    int err = 0; socklen_t length = sizeof err;
                    connected = getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &length) == 0 && err == 0;
                }
            }
            if (connected) break;
            closesocket(fd); fd = -1;
        }
        freeaddrinfo(addresses);
        if (!connected) return false;
        const unsigned char personal[] = "PokeSurvivor3DS account";
        if (mbedtls_ctr_drbg_seed(&random, mbedtls_entropy_func, &entropy, personal, sizeof personal - 1) != 0) return false;
        if (mbedtls_ssl_config_defaults(&config, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT) != 0) return false;
        for (const auto& root : ACCOUNT_CAS) if (mbedtls_x509_crt_parse_der(&ca, root.data, root.size) != 0) return false;
        mbedtls_ssl_conf_min_tls_version(&config, MBEDTLS_SSL_VERSION_TLS1_2);
        mbedtls_ssl_conf_max_tls_version(&config, MBEDTLS_SSL_VERSION_TLS1_2);
        mbedtls_ssl_conf_authmode(&config, MBEDTLS_SSL_VERIFY_REQUIRED);
        mbedtls_ssl_conf_ca_chain(&config, &ca, nullptr);
        mbedtls_ssl_conf_rng(&config, mbedtls_ctr_drbg_random, &random);
        if (mbedtls_ssl_setup(&ssl, &config) != 0 || mbedtls_ssl_set_hostname(&ssl, host.c_str()) != 0) return false;
        mbedtls_ssl_set_bio(&ssl, this, sendBio, recvBio, nullptr);
        for (;;) { int ret = mbedtls_ssl_handshake(&ssl); if (ret == 0) break; if (!again(ret)) return false; }
        return mbedtls_ssl_get_verify_result(&ssl) == 0;
    }
    int read(char* out, size_t size) {
        while (osGetTime() < deadline) {
            int ret = mbedtls_ssl_read(&ssl, (unsigned char*)out, size);
            if (ret >= 0) return ret;
            if (ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY) return 0;
            if (!again(ret)) return -1;
        }
        return -1;
    }
    bool write(const std::string& text) {
        size_t sent = 0;
        while (sent < text.size() && osGetTime() < deadline) {
            int ret = mbedtls_ssl_write(&ssl, (const unsigned char*)text.data() + sent, std::min<size_t>(16384, text.size() - sent));
            if (ret > 0) sent += ret;
            else if (!again(ret)) return false;
        }
        return sent == text.size();
    }
};
class Reader {
    Tls& tls; char buffer[4096]; size_t at = 0, end = 0;
    int byte() { if (at == end) { int n = tls.read(buffer, sizeof buffer); if (n <= 0) return -1; at = 0; end = n; } return (unsigned char)buffer[at++]; }
public:
    explicit Reader(Tls& t) : tls(t) {}
    bool line(std::string& out, size_t max) {
        out.clear();
        while (out.size() <= max) {
            int c = byte(); if (c < 0) return false;
            if (c == '\r') return byte() == '\n';
            if (c == '\n' || c == 0) return false;
            out += (char)c;
        }
        return false;
    }
    int some(char* out, size_t max) {
        if (at < end) { size_t n = std::min(max, end - at); memcpy(out, buffer + at, n); at += n; return (int)n; }
        return tls.read(out, max);
    }
    bool exact(std::string& out, size_t size) {
        while (size) { char part[4096]; int n = some(part, std::min(size, sizeof part)); if (n <= 0) return false; out.append(part, n); size -= n; }
        return true;
    }
};
}
bool accountHttpsRequest(const std::string& url, const std::string* body, const std::string* bearer,
                         std::string& response, uint32_t& code, std::string& failure) {
    if (url.compare(0, 8, "https://") || url.find_first_of("\r\n") != std::string::npos) { failure = "Adresse de connexion invalide."; return false; }
    size_t slash = url.find('/', 8);
    if (slash == std::string::npos) { failure = "Adresse de connexion invalide."; return false; }
    std::string host = url.substr(8, slash - 8);
    if (host != "identitytoolkit.googleapis.com" && host != "firestore.googleapis.com" && host != "pokesurvivor.com" && host != "ice.pokesurvivor.com") { failure = "Service de connexion non autorisé."; return false; }
    if(host=="pokesurvivor.com"&&(body||bearer||url.substr(slash).find("/assets/tienda/fotos-perfil/")!=0)){failure="Adresse de photo invalide.";return false;}
    std::unique_ptr<Tls> tls(new(std::nothrow) Tls);
    if (!tls || !tls->connect(host)) { failure = "Connexion TLS impossible. Vérifie le Wi-Fi et la date de la console."; return false; }
    std::string request = std::string(body ? "POST " : "GET ") + url.substr(slash) + " HTTP/1.1\r\nHost: " + host + "\r\nConnection: close\r\nAccept: application/json\r\nAccept-Encoding: identity\r\n";
    if (bearer) request += "Authorization: Bearer " + *bearer + "\r\n";
    if (body) request += "Content-Type: application/json\r\nContent-Length: " + std::to_string(body->size()) + "\r\n";
    request += "\r\n"; if (body) request += *body;
    bool sent = tls->write(request); AccountJson::erase(request);
    Reader reader(*tls);
    if (!sent || !AccountHttp::decode(reader, code, response)) { AccountJson::erase(response); failure = "Réponse interrompue, invalide ou trop grande."; return false; }
    if (code >= 300 && code < 400) { AccountJson::erase(response); failure = "Redirection HTTPS refusée."; return false; }
    return true;
}
