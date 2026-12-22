#include "account_import.h"
#include "account_storage.h"
#include <cassert>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <iostream>
#include <random>
namespace fs = std::filesystem;
static std::string read(const fs::path& path) { std::ifstream f(path, std::ios::binary); std::ostringstream s; s << f.rdbuf(); return s.str(); }
static void jsonAndAuth() {
    using namespace AccountJson;
    assert(email(" Dan_Franza ") == "64616e5f6672616e7a61@jugadores.pokesurvivor.net");
    assert(email("ÁÑé") == "c3a1c3b1c3a9@jugadores.pokesurvivor.net");
    assert(email("a").empty()); assert(email("abc@mail.com").empty());
    assert(email("abcdefghijklmnopq").empty()); assert(email("a/bc").empty());
    Doc d;
    assert(d.parse("{\"s\":\"abc\\n\\t\\\\\\\"\\u00e9\\ud83d\\ude00\",\"n\":-1.5e2,\"ok\":true}"));
    assert(d.str(d.get(0, "s")) == "abc\n\t\\\"é😀");
    assert(d.number(d.get(0, "n")) == -150); assert(d.boolean(d.get(0, "ok")));
    std::string secret = "a\"b\\c\n\x01";
    assert(d.parse(quote(secret))); assert(d.str(0) == secret);
    for (auto s : {"", "{", "[1,]", "{\"a\":1,}", "{\"a\" 1}", "00", "-", "1.", "NaN", "[true false]", "\"\\ud800\"", "\"\\udc00\"", "{} garbage"}) assert(!d.parse(s));
    assert(!d.parse(std::string("{}\0", 3)));
    assert(!d.parse(std::string(70, '[') + "0" + std::string(70, ']')));
    // Malformed and truncated payloads must fail without reading outside bounds.
    std::mt19937 random(1234);
    for (int i = 0; i < 10000; ++i) {
        std::string s; for (int j = random() % 100; j > 0; --j) s += (char)(random() % 128);
        if (d.parse(s)) { d.str(0); d.get(0, "x"); d.number(0); }
    }
}
static void conversion(const fs::path& fixture) {
    using namespace AccountImport;
    AccountJson::Doc doc; std::string src = read(fixture);
    assert(doc.parse(src)); assert(valid(doc));
    auto p = preview(doc); assert(p.owned == 2 && p.shiny == 1 && p.unsupported == 1);
    assert(p.coins == 1234 && p.t1 == 7 && p.t10 == 2);
    Save s{}; s.magic = 0x50533344; s.coins = 9999; s.best = 500; s.vol = .7f; s.lang = 2;
    s.musicChoice = 3; s.quizPending = 1; s.lastChar = 3; s.owned[0] = 1; s.pupg[dex(25)][0] = 5;
    assert(apply(doc, s));
    int skin=-1;for(int i=0;i<NSKIN;i++)if(std::string(COS_SKINS[i].key)=="neon-zygarde")skin=i;
    assert(skin>=0&&(s.cosmeticSkins[skin/64]&(1ull<<(skin%64))));
    assert((s.cosmeticTrails&1)&&(s.cosmeticFrames[0]&1)&&s.cosmeticFrame==1);
    assert((s.cosmeticPhotos[0]&(1ull<<1))&&s.cosmeticPhoto==1&&s.cosmeticExpr==1);
    assert(s.coins == 1234 && s.t1 == 7 && s.t10 == 2 && s.best == 500 && s.bestLevel == 44 && s.kills == 900);
    int pika = dex(25), mewtwo = dex(150);
    assert(s.owned[0] && s.owned[pika] && s.owned[mewtwo] && s.shiny[pika] && s.shinyOn[pika]);
    assert(s.lastChar == pika && !s.quizPending && s.pupg[pika][0] == 5 && s.pupg[pika][1] == PERM[1].max);
    assert(s.startMove2[pika] == moveIndex("quick-attack") + 1 && s.pstart2[pika]);
    assert(s.pnat[pika] == nature("modest") + 1 && s.pabil[pika] == 1);
    int shadow = tmIndex("shadow-ball"), ice = tmIndex("ice-punch");
    assert(shadow >= 0 && ice >= 64);
    assert((s.ptm[mewtwo] >> shadow & 1) && (s.ptmHi[mewtwo] >> (ice - 64) & 1));
    assert(s.tms[shadow] == 3 && s.tms[ice] == 2 && s.bag[0] == 9 && s.candy == 40);
    assert(s.pity[1] == 13 && s.pity[2] == 14 && s.pity[9] == 29);
    assert(s.legends[mewtwo] && s.favoriteMon[pika]);
    assert(s.items[0] && s.items[10] && s.skin[0] && s.skin[1] && s.skinOn[1] && !s.skinOn[0]);
    assert(s.musicChoice == 3 && s.lang == 2 && s.vol == .7f && s.magic == 0x50533344);
    Save again = s; assert(apply(doc, again)); assert(memcmp(&s, &again, sizeof s) == 0);
    assert(dexKey("25garbage") < 0 && dexKey("-1") < 0 && moveIndex("fake-move") < 0);
    for (size_t n = 0; n < src.size(); n += 41) { AccountJson::Doc broken; assert(!broken.parse(src.substr(0, n))); }
    AccountJson::Doc bad; assert(bad.parse("{\"fields\":{}}"));
    Save before = s; assert(!apply(bad, s)); assert(memcmp(&before, &s, sizeof s) == 0);
    assert(!valid(bad));
    assert(amount(-10) == 0 && amount(1e100) == INT_MAX && amount(1.9) == 1);
}
static void storage(const fs::path& folder) {
    fs::create_directories(folder);
    Save old{}, next{}; old.coins = 100; next.coins = 999;
    auto active = (folder / "active.sav").string(), backup = (folder / "backup.sav").string(), tmp = (folder / "pending.sav").string();
    assert(AccountStorage::writeChecked(active.c_str(), old));
    Save ram = old;
    assert(AccountStorage::publish(ram, next, active.c_str(), backup.c_str(), tmp.c_str()));
    assert(ram.coins == 999 && read(active).size() == sizeof(Save));
    assert(read(backup) == std::string((const char*)&old, sizeof old));
    assert(read(active) == std::string((const char*)&next, sizeof next));
    assert(!fs::exists(tmp));
    // A duplicate backup, unwritable pending directory, or failed rename must
    // preserve the active file and RAM. Existing backups are never overwritten.
    std::string intact = read(active);
    assert(!AccountStorage::publish(ram, old, active.c_str(), backup.c_str(), tmp.c_str()));
    auto b2 = (folder / "backup2.sav").string(), missing = (folder / "missing/pending").string();
    assert(!AccountStorage::publish(ram, old, active.c_str(), b2.c_str(), missing.c_str()));
    assert(ram.coins == 999 && read(active) == intact);
    auto dir = (folder / "a-directory").string(), b3 = (folder / "backup3.sav").string(); fs::create_directory(dir);
    assert(!AccountStorage::publish(ram, old, dir.c_str(), b3.c_str(), tmp.c_str()));
    assert(ram.coins == 999 && read(active) == intact && !fs::exists(tmp));
    // Simulate power loss after moving the old save but before publishing.
    auto rollback = AccountStorage::rollbackPath(active.c_str());
    fs::rename(active, rollback);
    assert(AccountStorage::recover<Save>(active.c_str(), 0));
    assert(read(active) == intact && !fs::exists(rollback));
    // A completed valid publication wins over a leftover rollback checkpoint.
    assert(AccountStorage::writeChecked(rollback.c_str(), old));
    assert(AccountStorage::recover<Save>(active.c_str(), 0));
    assert(read(active) == intact && !fs::exists(rollback));
    fs::remove_all(folder);
}
int main(int argc, char** argv) {
    assert(argc == 3);
    jsonAndAuth(); conversion(argv[1]); storage(argv[2]);
    std::cout << "PASS: username/auth encoding, JSON validation/fuzz, Firestore import, SD publish/failure paths\n";
}
