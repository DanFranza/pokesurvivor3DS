// Existing PokéSurvivor username/password accounts, using Firebase's public
// REST API. No privileged credentials, proxy, SDK, or writes to the web save.
#include "game.h"
#undef snprintf
#include "account.h"
#include "account_https.h"
#include <atomic>
#include <memory>
#include <new>

static const char API_KEY[] = "AIzaSyB1LpJcsnT7gj7c8cpRMGjhswLPr8-dnBw";
static std::atomic<int> status{ACCOUNT_IDLE};
static Thread workerThread;
static bool loginJob, havePreview;
static char username[65], password[257], message[128];
static std::string token, uid;
static u64 expiresAt;
static AccountJson::Doc cloud;
static AccountPreview summary;

static void wipe(void* p, size_t n) { volatile unsigned char* b = (volatile unsigned char*)p; while (n--) *b++ = 0; }
static bool error(const char* s) { snprintf(message, sizeof message, "%s", s); return false; }
static bool request(const std::string& url, const std::string* body, const std::string* bearer, std::string& out, u32& code) {
    std::string failure;
    if (!accountHttpsRequest(url, body, bearer, out, code, failure)) return error(failure.c_str());
    return true;
}

static bool authenticate() {
    std::string mail = AccountJson::email(username);
    std::string payload = "{\"email\":" + AccountJson::quote(mail) + ",\"password\":" + AccountJson::quote(password) + ",\"returnSecureToken\":true}";
    wipe(password, sizeof password);
    std::string response; u32 code = 0;
    bool ok = request(std::string("https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key=") + API_KEY, &payload, nullptr, response, code);
    AccountJson::erase(payload);
    if (!ok) return false;
    AccountJson::Doc doc;
    if (!doc.parse(std::move(response))) return error("Réponse de connexion invalide.");
    if (code != 200) {
        std::string why = doc.str(doc.get(doc.get(0, "error"), "message"));
        if (why == "INVALID_LOGIN_CREDENTIALS" || why == "EMAIL_NOT_FOUND" || why == "INVALID_PASSWORD") return error("Pseudo ou mot de passe incorrect.");
        if (why == "USER_DISABLED") return error("Ce compte est désactivé.");
        if (code == 429 || why.find("TOO_MANY_ATTEMPTS") == 0) return error("Trop de tentatives. Réessaie plus tard.");
        return error("Connexion refusée par le service du jeu.");
    }
    std::string newToken = doc.str(doc.get(0, "idToken")), newUid = doc.str(doc.get(0, "localId"));
    double seconds = doc.number(doc.get(0, "expiresIn"));
    if (newToken.empty() || newToken.size() > 16384 || newUid.empty() || newUid.size() > 128 || seconds < 60 || seconds > 86400) return error("Session reçue invalide.");
    for (char c : newUid) if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-')) return error("Identifiant reçu invalide.");
    for (char c : newToken) if (c <= 32 || c >= 127) return error("Session reçue invalide.");
    AccountJson::erase(token); token.swap(newToken); uid.swap(newUid);
    expiresAt = osGetTime() + (u64)(seconds - 30) * 1000;
    return true;
}
static bool download() {
    if (token.empty() || osGetTime() >= expiresAt) return error("Session expirée. Reconnecte-toi.");
    std::string response; u32 code = 0;
    std::string url = "https://firestore.googleapis.com/v1/projects/pokesurvivor-free/databases/(default)/documents/saves/" + uid;
    if (!request(url, nullptr, &token, response, code)) return false;
    if (code != 200) {
        AccountJson::erase(response);
        if (code == 404) return error("Aucune sauvegarde cloud. Enregistre sur le web.");
        if (code == 401) return error("Session expirée. Reconnecte-toi.");
        if (code == 403) return error("Accès à la sauvegarde refusé par le serveur.");
        return error("Sauvegarde cloud indisponible.");
    }
    if (!cloud.parse(std::move(response)) || !AccountImport::valid(cloud)) return error("Format cloud incompatible ou incomplet.");
    summary = AccountImport::preview(cloud); havePreview = true;
    snprintf(message, sizeof message, "Sauvegarde reçue. Choisis Importer pour l'appliquer.");
    return true;
}
static void worker(void*) {
    bool initialized = R_SUCCEEDED(sslcInit(0));
    bool ok = initialized;
    if (!ok) error("Le service Internet est indisponible.");
    if (ok && loginJob) ok = authenticate();
    wipe(password, sizeof password);
    if (ok) ok = download();
    if (initialized) sslcExit();
    status.store(ok ? ACCOUNT_READY : ACCOUNT_ERROR, std::memory_order_release);
}
int accountState() { return status.load(std::memory_order_acquire); }
void accountPoll() {
    if (workerThread && accountState() != ACCOUNT_BUSY) { threadJoin(workerThread, U64_MAX); threadFree(workerThread); workerThread = nullptr; }
}
bool accountLoggedIn() { return accountState() != ACCOUNT_BUSY && !token.empty() && osGetTime() < expiresAt; }
bool accountHasPreview() { return accountState() != ACCOUNT_BUSY && havePreview; }
const char* accountName() { return accountState() == ACCOUNT_BUSY ? "" : username; }
const char* accountMessage() { return accountState() == ACCOUNT_BUSY ? "Connexion au compte..." : message; }
AccountPreview accountPreview() { return accountHasPreview() ? summary : AccountPreview{}; }
static bool start(bool login) {
    accountPoll(); loginJob = login; havePreview = false;
    if (!onlineNetInit()) { wipe(password, sizeof password); error("Connexion Wi-Fi indisponible."); status.store(ACCOUNT_ERROR); return false; }
    status.store(ACCOUNT_BUSY, std::memory_order_release);
    workerThread = threadCreate(worker, nullptr, 64 * 1024, 0x30, -2, false);
    if (!workerThread) { wipe(password, sizeof password); error("Mémoire insuffisante pour la connexion."); status.store(ACCOUNT_ERROR); return false; }
    return true;
}
bool accountLogin(const char* name, const char* pass) {
    if (accountState() == ACCOUNT_BUSY) return false;
    accountLogout();
    if (!name || !pass || AccountJson::email(name).empty() || !*pass || strlen(pass) > 256) { error("Saisis ton pseudo et ton mot de passe du jeu web."); status.store(ACCOUNT_ERROR); return false; }
    snprintf(username, sizeof username, "%s", name); snprintf(password, sizeof password, "%s", pass);
    return start(true);
}
bool accountRefresh() {
    if (accountState() == ACCOUNT_BUSY) return false;
    if (!accountLoggedIn()) { error("Session expirée. Reconnecte-toi."); status.store(ACCOUNT_ERROR); return false; }
    return start(false);
}
bool accountApply() {
    if (!accountHasPreview()) return false;
    std::unique_ptr<Save> copy(new(std::nothrow) Save(gSave));
    if (!copy) return error("Mémoire insuffisante pour l'import.");
    if (!AccountImport::apply(cloud, *copy) || !saveImport(*copy)) return error("Import annulé : écriture SD ou sauvegarde de secours impossible.");
    havePreview = false;
    snprintf(message, sizeof message, "Progression importée. Copie de secours sur la SD.");
    return true;
}
void accountLogout() {
    if (accountState() == ACCOUNT_BUSY) return;
    accountPoll(); AccountJson::erase(token); AccountJson::erase(uid); cloud.parse("{}");
    wipe(username, sizeof username); wipe(password, sizeof password); expiresAt = 0; havePreview = false; summary = {};
    message[0] = 0; status.store(ACCOUNT_IDLE);
}
void accountExit() {
    if (workerThread) { threadJoin(workerThread, U64_MAX); threadFree(workerThread); workerThread = nullptr; }
    accountLogout();
}
