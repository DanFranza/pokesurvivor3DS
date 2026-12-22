// Web -> native conversion. Deliberately read-only with respect to Firebase.
#pragma once
#include "../include/save_layout.h"
#include "account_ids.h"
#include "account_json.h"
#include "../include/cosmetics.h"
#include <algorithm>
#include <climits>

struct AccountPreview { int owned = 0, shiny = 0, unsupported = 0, coins = 0, t1 = 0, t10 = 0; };
namespace AccountImport {
using AccountJson::Doc;
inline int amount(double v, int max = INT_MAX) { return v <= 0 ? 0 : v >= max ? max : (int)v; }
inline int dex(int number) { for (int i = 0; i < DEX_N; ++i) if (DEX_NUM[i] == number) return i; return -1; }
inline int dexKey(const std::string& s) {
    if (s.empty() || s.size() > 6) return -1;
    int n = 0; for (char c : s) { if (c < '0' || c > '9') return -1; n = n * 10 + c - '0'; }
    return dex(n);
}
inline int moveIndex(const std::string& s) { for (int i = 0; i < NMOVES; ++i) if (s == CLOUD_MOVE_IDS[i]) return i; return -1; }
inline int tmIndex(const std::string& s) { for (int i = 0; i < NTM; ++i) if (s == TM_ID[i]) return i; return -1; }
inline int nature(const std::string& s) { for (int i = 0; i < NNAT; ++i) if (s == CLOUD_NATURE_IDS[i]) return i; return -1; }
inline int maxOf(int a, int b) { return a > b ? a : b; }
// Same FNV/finalizer and string input as js/systems/mons.js. A web nature and
// ability are preserved even when the account never bought a Mint/Capsule.
inline double roll(uint64_t created, int number, const char* salt) {
    std::string s = std::to_string(created) + ":" + std::to_string(number) + ":" + salt;
    uint32_t h = 2166136261u;
    for (unsigned char c : s) { h ^= c; h *= 16777619u; }
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return h / 4294967296.0;
}
template<class F> void entries(const Doc& d, int val, F action) {
    int obj = d.map(val);
    for (int key = d.first(obj); d.inside(obj, key); key = d.next(key + 1)) action(d.str(key), key + 1);
}
inline int saveNode(const Doc& d) { return d.get(d.get(0, "fields"), "save"); }
inline bool valid(const Doc& d) {
    int s = saveNode(d);
    int v = amount(d.num(d.field(s, "v")));
    return d.kind(d.map(s)) == '{' && v == 3 &&
        d.kind(d.map(d.field(s, "owned"))) == '{' &&
        d.kind(d.map(d.field(s, "tickets"))) == '{' &&
        d.num(d.field(s, "coins"), -1) >= 0;
}
inline AccountPreview preview(const Doc& d) {
    AccountPreview p; int s = saveNode(d);
    p.coins = amount(d.num(d.field(s, "coins")));
    int tickets = d.field(s, "tickets");
    p.t1 = amount(d.num(d.field(tickets, "t1"))); p.t10 = amount(d.num(d.field(tickets, "t10")));
    entries(d, d.field(s, "owned"), [&](const std::string& k, int v) { if (d.kind(d.map(v)) != '{') return; if (dexKey(k) >= 0) ++p.owned; else ++p.unsupported; });
    entries(d, d.field(s, "shiny"), [&](const std::string& k, int v) { if (dexKey(k) >= 0 && d.kind(d.map(v)) == '{') ++p.shiny; });
    return p;
}
inline bool apply(const Doc& d, Save& out) {
    if (!valid(d)) return false;
    int s = saveNode(d), tickets = d.field(s, "tickets"), stats = d.field(s, "stats");
    out.coins = amount(d.num(d.field(s, "coins")));
    out.t1 = amount(d.num(d.field(tickets, "t1"))); out.t10 = amount(d.num(d.field(tickets, "t10")));
    out.best = maxOf(out.best, amount(d.num(d.field(stats, "bestTime"))));
    out.bestLevel = maxOf(out.bestLevel, amount(d.num(d.field(stats, "bestLevel"))));
    out.kills = maxOf(out.kills, amount(d.num(d.field(stats, "totalKills"))));
    out.runs = maxOf(out.runs, amount(d.num(d.field(stats, "runs"))));
    const char* statIds[] = {"bossesTotal", "evolutions", "riftWins", "pulls", "missionsDone", "judgments", "bestJudgment"};
    for (int i = 0; i < 5; ++i) out.stat[i] = maxOf(out.stat[i], amount(d.num(d.field(stats, statIds[i]))));
    int owned = d.field(s, "owned"), shiny = d.field(s, "shiny"), upgrades = d.field(s, "pupg");
    double createdN = d.num(d.field(s, "created"));
    uint64_t created = createdN > 0 && createdN <= 9007199254740991.0 ? (uint64_t)createdN : 0;
    entries(d, owned, [&](const std::string& key, int record) {
        int i = dexKey(key); if (i < 0 || d.kind(d.map(record)) != '{') return;
        out.owned[i] = 1;
        if (d.kind(d.map(d.field(shiny, key))) == '{') out.shiny[i] = 1;
        if (d.num(d.field(d.field(s, "legends"), key)) > 0) out.legends[i] = 1;
        if (d.num(d.field(d.field(s, "dfav"), key)) > 0) out.favoriteMon[i] = 1;
        int up = d.field(upgrades, key);
        if (up < 0 && d.num(d.field(s, "partner")) == DEX_NUM[i]) up = d.field(s, "upgrades");
        for (int k = 0; k < NPERM; ++k) {
            int n = amount(d.num(d.field(up, PERM_IDS[k])), PERM[k].max);
            if (k < NPERM_OLD) out.pupg[i][k] = (uint8_t)maxOf(out.pupg[i][k], n);
            else if(k==14)out.pstart2[i]=(uint8_t)maxOf(out.pstart2[i],n);else {int x=k==17?3:k==18?2:k-15;out.extraUpg[i][x]=(uint8_t)maxOf(out.extraUpg[i][x],n);}
        }
        int nm = moveIndex(d.string(d.field(d.field(s, "pstart"), key)));
        if (nm >= 0) out.startMove[i] = (uint16_t)(nm + 1);
        nm = moveIndex(d.string(d.field(d.field(s, "pstart2"), key)));
        if (nm >= 0) out.startMove2[i] = (uint16_t)(nm + 1);
        int arr = d.arr(d.field(d.field(s, "ptm"), key));
        for (int j = d.first(arr); d.inside(arr, j); j = d.next(j)) {
            int t = tmIndex(d.string(j));
            if (t >= 0 && (TM_MASK[i][t / 64] & (1ull << (t % 64)))) {
                if (t < 64) out.ptm[i] |= 1ull << t; else if(t<128)out.ptmHi[i]|=1ull<<(t-64);else if(t<256)out.ptmExtra[i][(t-128)/64]|=1ull<<(t%64);
            }
        }
        int n = nature(d.string(d.first(d.arr(d.field(d.field(s, "pnat"), key)))));
        if (n < 0) n = (int)(roll(created, DEX_NUM[i], "nat") * NNAT);
        out.pnat[i] = (uint8_t)(n + 1);
        int slotVal = d.first(d.arr(d.field(d.field(s, "pabil"), key)));
        double slotN = d.num(slotVal, -1);
        int slot = slotN >= 0 && slotN <= 2 && slotN == std::floor(slotN) ? (int)slotN : -1;
        if (slot < 0 || slot > 2 || !DEX_ABIL[i][slot]) {
            slot = DEX_ABIL[i][2] && roll(created, DEX_NUM[i], "hid") < 0.05 ? 2 :
                DEX_ABIL[i][1] && roll(created, DEX_NUM[i], "abil") < 0.5 ? 1 : 0;
        }
        out.pabil[i] = (uint8_t)(slot + 1);
        arr = d.arr(d.field(d.field(s, "pban"), key));
        if (arr >= 0) {
            memset(out.pban[i], 0, sizeof out.pban[i]);memset(out.pbanExtra[i],0,sizeof out.pbanExtra[i]); int count = 0;
            for (int j = d.first(arr); d.inside(arr, j) && count < 5; j = d.next(j)) {
                int m = moveIndex(d.string(j)); if (m >= 0) savedBan(out,i,count++) = (uint16_t)(m + 1);
            }
        }
    });
    int bag = d.field(s, "bag");
    const char* bagIds[] = {"mint", "cap", "caph"};
    for (int i = 0; i < 3; ++i) out.bag[i] = (uint16_t)amount(d.num(d.field(bag, bagIds[i])), 999);
    out.candy = (uint32_t)amount(d.num(d.field(bag, "candy")), 999);
    int tms = d.field(s, "tms");
    for (int i = 0; i < NTM; ++i) out.tms[i] = (uint16_t)amount(d.num(d.field(tms, TM_ID[i])), 999);
    int pity = d.field(s, "pity");
    // Native code uses generation numbers as indices; slot zero is unused.
    // The existing binary layout has no slot for the Halloween banner (10).
    for (int i = 1; i < 10; ++i) out.pity[i] = amount(d.num(d.field(pity, std::to_string(i))), 69);
    static const char* const itemIds[] = {"leftovers", "choiceband", "quickclaw", "focussash", "shellbell", "amuletcoin", "luckyegg", "lifeorb", "choicescarf", "rockyhelmet", "assaultvest"};
    static_assert(NITEMS == 11, "Review web/native item mapping after a catalogue change");
    for (int i = 0; i < NITEMS; ++i) if (d.num(d.field(d.field(s, "itemsFound"), itemIds[i])) > 0) out.items[i] = 1;
    static const char* const skinIds[] = {"bruja-gengar", "bruja-pikachu", "bruja-umbreon"};
    static const char* const skinDex[] = {"94", "25", "197"};
    for (int i = 0; i < 3; ++i) {
        if (d.num(d.field(d.field(s, "skins"), skinIds[i])) > 0) out.skin[i] = 1;
        int worn = d.arr(d.field(d.field(s, "pskin"), skinDex[i]));
        if (worn >= 0) out.skinOn[i] = out.skin[i] && d.string(d.first(worn)) == skinIds[i];
    }
    int chosen = dex(amount(d.num(d.field(s, "partner"))));
    if (chosen >= 0 && out.owned[chosen]) {
        out.lastChar = chosen; out.shinyOn[chosen] = d.flag(d.field(s, "partnerShiny")) && out.shiny[chosen];
        out.quizPending = 0;
    }
    for(int i=0;i<NSKIN;i++)if(d.num(d.field(d.field(s,"skins"),COS_SKINS[i].key))>0)out.cosmeticSkins[i/64]|=1ull<<(i%64);
    for(int i=0;i<NTRAIL;i++)if(d.num(d.field(d.field(s,"trails"),COS_TRAILS[i].key))>0)out.cosmeticTrails|=1ull<<i;
    int profile=d.field(s,"profile");std::string frame=d.string(d.field(profile,"frame"));
    for(int i=0;i<NFRAME;i++){
        if(d.num(d.field(d.field(s,"marcos"),COS_FRAMES[i].key))>0||(*COS_FRAMES[i].achievement&&d.flag(d.field(d.field(s,"ach"),COS_FRAMES[i].achievement))))out.cosmeticFrames[i/64]|=1ull<<(i%64);
        if(frame==COS_FRAMES[i].key&&(out.cosmeticFrames[i/64]&(1ull<<(i%64))))out.cosmeticFrame=i+1;
    }
    entries(d,d.field(s,"pskin"),[&](const std::string& key,int node){int di=dexKey(key),a=d.arr(node);if(di<0||a<0)return;std::string id=d.string(d.first(a));for(int i=0;i<NSKIN;i++)if(id==COS_SKINS[i].key&&(out.cosmeticSkins[i/64]&(1ull<<(i%64))))out.cosmeticSkin[di]=i+1;});
    auto photo=[&](const std::string& key,bool equip){
        size_t dot=key.find('.');if(dot==std::string::npos||dot>4)return;int number=0;for(size_t i=0;i<dot;i++){if(key[i]<'0'||key[i]>'9')return;number=number*10+key[i]-'0';}if(number<1||number>1025)return;
        std::string expression=key.substr(dot+1);bool shiny=expression.size()>2&&expression.substr(expression.size()-2)==".s";if(shiny)expression.resize(expression.size()-2);
        for(int e=0;e<20;e++)if(expression==COS_EXPR[e]&&(COS_PHOTOS[number][shiny]&(1u<<e))){out.cosmeticPhotos[number-1]|=1ull<<(e+20*shiny);if(equip){out.cosmeticPhoto=number;out.cosmeticExpr=e;out.cosmeticPhotoShiny=shiny;}break;}
    };
    entries(d,d.field(s,"fotos"),[&](const std::string& key,int node){if(d.num(node)>0)photo(key,false);});photo(d.string(d.field(profile,"photo")),true);
    out.cosmeticMigration=1;
    out.pupgMig = 1;
    return true;
}
}
