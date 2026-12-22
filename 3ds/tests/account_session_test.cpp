#include "account_platform.h"
#include "account.h"
#include "account_https.h"
#include <cassert>
#include <fstream>
#include <sstream>
#include <iostream>
#include <map>
#include <vector>
#include <algorithm>

Save gSave{};
struct Reply { u32 code; std::string body; bool fail = false; };
struct Request { int method, roots = 0; std::string url, body; std::map<std::string, std::string> headers; size_t read = 0; bool cancelled = false, closed = false; };
static std::vector<Reply> replies;
static std::vector<Request> requests;
static u64 clockNow = 100000;
static int imports, inits;
u64 osGetTime() { return clockNow; }
Result sslcInit(u32) { ++inits; return 0; } void sslcExit() { --inits; }
bool onlineNetInit() { return true; }
bool accountHttpsRequest(const std::string& url, const std::string* body, const std::string* bearer, std::string& response, uint32_t& code, std::string& failure) {
    size_t i = requests.size(); assert(i < replies.size());
    Request request{body ? HTTPC_METHOD_POST : HTTPC_METHOD_GET, 0, url, body ? *body : "", {}, 0, false, true};
    if (bearer) request.headers["Authorization"] = "Bearer " + *bearer;
    requests.push_back(request); const Reply& reply = replies[i];
    if (reply.fail) { failure = "Synthetic network failure"; return false; }
    response = reply.body; code = reply.code; return true;
}
Thread threadCreate(void(*f)(void*), void* arg, size_t, int, int, bool) { f(arg); return (Thread)1; }
Result threadJoin(Thread, u64) { return 0; } void threadFree(Thread) {}
bool saveImport(const Save& s) { ++imports; gSave = s; return true; }
static void reset(std::vector<Reply> r) { accountLogout(); requests.clear(); replies = std::move(r); imports = 0; }
static const char* auth = "{\"idToken\":\"synthetic-token\",\"localId\":\"SYNTHETIC\",\"expiresIn\":\"3600\"}";
int main(int argc, char** argv) {
    assert(argc == 2);
    std::ifstream f(argv[1]); std::ostringstream src; src << f.rdbuf(); std::string fixture = src.str();
    reset({{200, auth}, {200, fixture}});
    assert(accountLogin("Dan_Franza", "synthetic-only\"\\\n")); accountPoll();
    assert(accountState() == ACCOUNT_READY && accountLoggedIn() && accountHasPreview());
    assert(imports == 0 && gSave.coins == 0); // receiving a save is never an implicit import
    assert(requests.size() == 2 && requests[0].method == HTTPC_METHOD_POST && requests[1].method == HTTPC_METHOD_GET);
    AccountJson::Doc body; assert(body.parse(requests[0].body));
    assert(body.str(body.get(0, "email")) == "64616e5f6672616e7a61@jugadores.pokesurvivor.net");
    assert(body.str(body.get(0, "password")) == "synthetic-only\"\\\n");
    assert(requests[1].url == "https://firestore.googleapis.com/v1/projects/pokesurvivor-free/databases/(default)/documents/saves/SYNTHETIC");
    assert(requests[1].headers["Authorization"] == "Bearer synthetic-token");
    assert(inits == 0);
    assert(accountApply() && imports == 1 && gSave.coins == 1234 && !accountHasPreview());
    assert(!accountApply() && imports == 1); // each preview is consumed once
    accountLogout(); assert(!accountLoggedIn() && !accountHasPreview() && accountName()[0] == 0);
    reset({{400, "{\"error\":{\"message\":\"INVALID_LOGIN_CREDENTIALS\"}}"}});
    assert(accountLogin("Player", "synthetic")); accountPoll();
    assert(accountState() == ACCOUNT_ERROR && !accountLoggedIn() && requests.size() == 1);
    reset({{200, auth}, {403, "{}"}});
    assert(accountLogin("Player", "synthetic")); accountPoll();
    assert(accountState() == ACCOUNT_ERROR && !accountHasPreview() && !accountApply() && imports == 0);
    reset({{200, auth}, {200, "{}"}});
    assert(accountLogin("Player", "synthetic")); accountPoll(); assert(!accountHasPreview());
    reset({{200, "", true}});
    assert(accountLogin("Player", "synthetic")); accountPoll();
    assert(accountState() == ACCOUNT_ERROR && requests.size() == 1 && inits == 0);
    reset({{302, "{}"}});
    assert(accountLogin("Player", "synthetic")); accountPoll(); assert(requests.size() == 1 && accountState() == ACCOUNT_ERROR);
    reset({{200, auth}, {200, fixture}});
    assert(accountLogin("Player", "synthetic")); accountPoll(); clockNow += 3600001;
    assert(!accountLoggedIn() && !accountRefresh() && requests.size() == 2);
    reset({{200,auth},{200,fixture},{200,"{\"items\":[{\"id\":\"gift-1\",\"texto\":\"Test message\",\"gift\":{\"coins\":100}}]}"},{200,"{\"ok\":true}"},{200,fixture}});
    assert(accountLogin("Player","synthetic"));accountPoll();assert(accountInbox());accountPoll();assert(accountMailCount()==1&&std::string(accountMailText(0))=="Test message"&&accountMailGift(0));
    assert(!accountClaimGift(-1)&&!accountClaimGift(64));assert(accountClaimGift(0));accountPoll();assert(accountHasPreview()&&imports==0);assert(requests[3].url=="https://ice.pokesurvivor.com/v1/d/buzon/recoger");assert(requests[3].headers["Authorization"]=="Bearer synthetic-token");
    reset({{200,auth},{200,fixture},{200,"{\"ok\":true}"},{200,fixture}});assert(accountLogin("Player","synthetic"));accountPoll();assert(!accountRedeemCode("bad/code")&&!accountRedeemCode(""));assert(accountRedeemCode("TEST-ONLY_123"));accountPoll();assert(accountHasPreview()&&imports==0&&requests[2].url=="https://ice.pokesurvivor.com/v1/d/codes/redeem");
    reset({{200,auth},{200,fixture},{200,"{\"ok\":false,\"error\":\"none\"}"}});assert(accountLogin("Player","synthetic"));accountPoll();assert(accountRedeemCode("UNKNOWN"));accountPoll();assert(accountState()==ACCOUNT_ERROR&&!accountHasPreview()&&requests.size()==3);
    reset({}); assert(!accountLogin("x", "p") && requests.empty());
    accountExit(); assert(inits == 0);
    std::cout << "PASS: account.cpp with synthetic HTTP responses (login, preview, explicit import, logout, expiry, failure cleanup)\n";
}
