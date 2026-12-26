#include "stereo.h"
// Simulación y dibujo de la partida: mundo, enemigos, movimientos, efectos.
#include "game.h"
#include "vfxmeta.h"
#include "species_evos.h"
#include "species_progress.h"
#include "boss_rules.h"
#include "judgment_rules.h"
#include "rift_moves.h"
#include "power_rules.h"
#include "powers.h"

// ---------------------------------------------------------------- límites (todo estático)
#define MAXE   84
#define CAPE (DIFFICULTY[gDifficulty].cap)
static int gDifficulty;
#define MAXS   110
#define MAXES  70
#define MAXP   170
#define MAXF   44
#define MAXH   26
#define MAXFX  120
#define TS     32
#define PI_F   3.14159265f

// ---------------------------------------------------------------- tipos de datos
static WeeklyRules::Config gWeekly;
void playWeeklyConfigure(const WeeklyRules::Config& c){gWeekly=c;}
bool playWeeklyActive(){return gWeekly.week!=0;}uint32_t playWeeklyKey(){return gWeekly.week;}
#include "seasonal_chase_rules.h"
#include "chase_boss_rules.h"
static ChaseBoss::State gChaseBoss;static float gChaseJump;
static bool gChaseWanted=false,gChaseActive=false;static SeasonalChase::State gChase;static int gChaseSlot=-1;static float gChaseMob,gChaseReset,gChaseHide,gChasePhasePause;
void playChaseConfigure(bool enabled){gChaseWanted=enabled;}bool playChaseActive(){return gChaseActive;}
struct Enemy {
    bool on, boss, moving, legend, judge, shiny,gold, fury, binit, arceus, eterna, ecore;
    u8 bmode, bst, batk, bside; float bcd, bmodeT, bt, bax, bay, bdx, bdy;
    short di;                       // fila en DEX
    u8 beh, dir, st;
    float x, y, hp, maxHp, spd, dmg, xp, r, flash, t, t2, tx, ty, kx, ky, shield, hitCd, took;
    float shotDmg, shotCd, range;
    short minion; u8 fanN, zones;
    float burn, burnT, burnTick, poison, poiT, poiTick, slow, slowT, stun, shredT;
    float orbCd[8];
    int id; u8 ephase, coreSlot; float ecast;
};
struct Shot {
    bool on, boom, back, z; u8 own;
    float x, y, vx, vy, life, dmg, r, burn, poison, slow, knock, homing, boomT, bsp, px, py, grow, r0;
    u8 type, pierce, bounce, cat, nh; short mid;
    int hits[MAXE];
};
struct EShot {signed char type,cat;short source; bool on; float x, y, vx, vy, life, dmg, r; u32 col; };
struct Haz {signed char type,cat;short source; bool on, line, fired, tru,bomber; float x, y, ang, len, w, r, t, delay, dmg, post; u32 col; };
struct Pick { bool on; u8 kind; float x, y, val, t; };       // 0 xp 1 moneda 2 curar 3 ticket 4 imán
struct Field {
    bool on; u8 kind, type, own; short mid;
    float x, y, t, life, r, dmg, ca, sa, next, a;
    int n, i;
    int hits[40]; u8 nh;
    float v[NK_];
};
enum { FD_MINE, FD_METEOR, FD_TURRET, FD_PATCH, FD_CHARGE, FD_SPIN, FD_QUAKE, FD_VORTEX, FD_STUN,
       FD_TREMOR, FD_WAVE, FD_CROSS, FD_PUNCH, FD_DECOY, FD_MODERN };
enum { FX_RING, FX_ARC, FX_BEAM, FX_PART, FX_TEXT, FX_FLASH, FX_BOLT, FX_BUFF };
struct Fx {
    bool on; u8 kind, rimmed;
    float x, y, x2, y2, r0, r1, a, arc, t, life, w, vx, vy;
    u32 rgb; char txt[28];
};
struct Player {
    float x, y, hp, maxHp, spd, invuln, flash, aim, vx, vy, dashT;
    int dir; bool moving;
    float atkMul, spdMul, cdMul, dmgReduce, itemReduce, regen, magnet, xpMul, coinMul, crit;
    int level; float xp, xpNeed;
    int di;
    int form,lookForm;bool formPicked,formBroken;float formTimer;
    float buffAtk, buffAtkT, buffSpd, buffSpdT, buffDef, buffDefT;
    float slowT, liqT,slowImmunity,altarT[4];bool berries[3];int munchCarry;
    float restT, screenT[2], screenK[2];
    int rerolls;
    int mega,megaPreviousAbility; float megaT, megaCd, megaHp, megaRegen, megaAtk, megaSpd, megaCdScale, megaArmor;
    SpeciesProgress::State evolution;
    float baseHp;
    int power,powerForm,powerPreviousForm,powerType,powerMegaSlot,gmax;float gmaxTick;bool zExclusive; bool powerOn; float powerT, powerCd, powerHp, powerTick;
    float gainAmt[6], gainT[6];
    unsigned castN[4],rampN[4],escapeN[4];float rampAt[4],abilityMoxie,abilityWeatherT,abilitySashT,abilityMoodT,abilityShedT;int abilityMood;bool abilityAngry,abilityBoomed;
    float orbA[4];
    int actK, actDir; float actS, actD;   // animación de ataque en curso (0 = ninguna)
};

enum { BEH_COUNT = 13, B_THIEF = 99 };
struct Def {
    short di; u8 beh, fanN, zones; short minion;
    float hp, spd, dmg, xp, shotDmg, shotCd, range,hpF,dmgF,xpF;int tier;
};
struct TierT { float from; int bstLo, bstHi; float hp, spd, dmg, xp; int cast; };
static const TierT TIERS[6] = {
    {0, 180, 330, 17, 56, 6, 3.5f, 7},   {70, 300, 405, 32, 62, 8.5f, 5, 7}, {160, 385, 465, 52, 60, 11, 8, 7},
    {260, 445, 515, 88, 70, 14, 13, 7},  {380, 495, 560, 150, 66, 22, 24, 7}, {500, 530, 620, 250, 72, 28, 38, 7}};
struct BossSlot { float at, hp, dmg, xp; int bstLo, bstHi; };
static const BossSlot BOSS_SLOTS[5] = {
    {120, 1400, 34, 220, 490, 545}, {360, 3200, 42, 420, 520, 580}, {600, 5600, 48, 680, 540, 600},
    {840, 9000, 56, 1000, 580, 700}, {1080, 16000, 68, 1800, 600, 700}};

// ---------------------------------------------------------------- estado global
static Enemy gE[MAXE];
static Shot gS[MAXS];
static EShot gES[MAXES];
static Haz gH[MAXH];
static Pick gP[MAXP];
static Field gF[MAXF];
static Fx gFx[MAXFX];
// Estado propio de cada jugador (en cooperativo hay dos; el resto del mundo es compartido).
struct Ctx {
    Player p;
    MoveInst moves[4];
    float damage[NMOVES], arceusDamage[NMOVES];
    int active, bonds, bondAskN, startDi;
    u8 grpN;
    int item, itemNew,extraItems[3],itemCapacity;float critPower,metroT,sprayT,sprayCd;int metroGroup;
    float itemRegen, sashT, bell, bellT;
    int rerollsLeft, target;
    float aimX, aimY;
    u32 manualDown;
    int statTaken[10];
    int pend;                       // niveles por elegir (cooperativo: la partida no se pausa)
    bool rocketSkin;bool powerOffer, evoOffer, formOffer;int powerPicking;
    bool dead, shiny;
    MonStat ms; DexE formDex; int abil, nature;           // estadísticas con naturaleza · habilidad
    bool bondWait, adead;           // vínculo por decidir (pausa) · caído dentro de la grieta
};
static int gTickN;
static Ctx gC[2];
static Ctx* gCur = &gC[0];
static int gCi, gNP = 1, gLoc;      // contexto activo, nº de jugadores, jugador de esta consola
MoveInst* gMovesL = gC[0].moves;
#undef gMoves
#define gMoves (gCur->moves)
#define P (gCur->p)
#define gActive (gCur->active)
#define gBonds (gCur->bonds)
#define gBondAskN (gCur->bondAskN)
#define gGrpN (gCur->grpN)
#define gItem (gCur->item)
#define gItemNew (gCur->itemNew)
#define gItemRegen (gCur->itemRegen)
#define gSashT (gCur->sashT)
#define gBell (gCur->bell)
#define gBellT (gCur->bellT)
#define gRerollsLeft (gCur->rerollsLeft)
#define gTarget (gCur->target)
#define gAimX (gCur->aimX)
#define gAimY (gCur->aimY)
#define gManualDown (gCur->manualDown)
#define gStatTaken (gCur->statTaken)
// ejecuta código en el contexto de otro jugador
struct Sc {
    Ctx* o; int oi;
    explicit Sc(int i) { o = gCur; oi = gCi; gCur = &gC[i]; gCi = i; }
    ~Sc() { gCur = o; gCi = oi; }
};
static int& heldSlot(int slot){return slot==0?gItem:gCur->extraItems[slot-1];}
static bool hasItem(int id){return gItem==id||gCur->extraItems[0]==id||gCur->extraItems[1]==id||gCur->extraItems[2]==id;}
static int megaStone(){return hasItem(11)?11:hasItem(12)?12:-1;}
static bool cloakBlocks(float x,float y){
 for(int i=0;i<gNP;i++){const Ctx& c=gC[i];if(c.dead)continue;bool has=c.item==16||c.extraItems[0]==16||c.extraItems[1]==16||c.extraItems[2]==16;if(has&&hypotf(c.p.x-x,c.p.y-y)<220)return true;}return false;
}
static u32 gVrs = 2463534242u;      // RNG sólo visual: no puede alterar la simulación
static float vfrand() { gVrs ^= gVrs << 13; gVrs ^= gVrs >> 17; gVrs ^= gVrs << 5; return (gVrs & 0xFFFFFF) / 16777216.0f; }
static float vfrange(float a, float b) { return a + (b - a) * vfrand(); }

static PlayState gPS = PS_RUN;
static float gTime, gSpawnAcc, gSurgeT, gShake, gBannerT, gPreT;
static char gBanner[80];
static int gKills, gBossesDown, gCoins, gT1, gT10, gNextId, gChar, gSet, gNextBoss;
static EternaState gEt;
static bool gEternaSpawned;
static float gEternaFightT;
static int gRunShinies;
static int gKillsType[18], gChests, gEvolves, gRifts;
static float gCamX, gCamY;
// Orbes: cuatro tipos distintos, hasta tres unidades por tipo.
enum { OB_SLEEP, OB_SLOW, OB_BLOW, OB_FOCUS, OB_LIGHT, OB_QUICK, OB_N };
static const char* const ORB_NAME[OB_N] = {"Orbe Sueño", "Orbe Lentitud", "Orbe Soplo", "Orbe Concentración", "Orbe Luz", "Orbe Veloz"};
static const u32 ORB_RGB[OB_N] = {0x8f7bff, 0x4fd0ff, 0x6fe08a, 0xff5a4f, 0xffe55a, 0xffa23d};
static int gOrbT[4] = {-1, -1, -1, -1}, gOrbN[4];
static int gOrbBind[2] = {-1, -1}; // L, R
static float gOrbFocusT, gOrbLightT, gVW = 400, gVH = 240, gZoom = 1;
static Def gCast[6][8]; static int gNCast[6];
static Def gBossDef[5];
// eventos: ladrón de monedas y grieta (arena del legendario)
static float ARENA_H = 320;
static bool gArena, gArenaDead, gPortal;
static float gArenaX, gArenaY, gArenaT, gArenaEnd, gSavedX[2], gSavedY[2];
static float gThiefT, gRiftChk, gRiftMiss, gPortalX, gPortalY, gPortalT;
static int gThiefN;
// Pokémon perdido: lo tocas, te sigue y lo llevas a la marca verde
static struct { bool on, follow, moving; int di, who, dir; float x, y, tx, ty, hp, t, hitCd, flash, r; } gLost;
static float gLostT;
#include "world_event_rules.h"
#include "combat_balance.h"
#include "ability_rules.h"
#include "ability_extra_rules.h"
#include "form_power_rules.h"
#include "web_balance.h"
#include "damage_source.h"
static DamageSource gDamageSource;
static WorldEventRules::Ledger gAltarLedger;
static short gHordePool[DEX_N];static int gHordeCount;
static bool gWinterRun;
static int gWorldKind,gWorldLast,gWorldType,gWorldBerry,gWorldBerries,gWorldReplace;
static float gWorldClock,gWorldDuration,gWorldX,gWorldY;
struct WorldObject{bool used;int tx,ty;float x,y,charge,timer;int kind,effect;};static WorldObject gWorldObjects[24];
static struct{float x,y;bool used;int kind;}gWorldBushes[10];
static struct{float x,y;int state,carrier;}gGifts[6];static int gGiftsGot;static float gGiftThiefT;
static Enemy sE[MAXE]; static Pick sP[MAXP]; static Field sF[MAXF];
// objetos equipables
struct ItemDef { const char* name; const char* desc; };
static const ItemDef ITEMS[26] = {
    {"Restos", "Recuperas un 1,5% de tu vida por segundo."},
    {"Cinta Elección", "+40% de daño, pero no puedes cambiar de movimiento."},
    {"Garra Rápida", "-20% de recarga en todos tus movimientos."},
    {"Banda Focus", "Un golpe mortal te deja con 1 de vida (cada 60 s)."},
    {"Cascabel Concha", "Recuperas vida con el daño que haces."},
    {"Moneda Amuleto", "+50% de Pokémonedas al acabar."},
    {"Huevo Suerte", "+30% de experiencia."},
    {"Vidasfera", "+30% de daño, pero cada ataque te quita vida."},
    {"Pañuelo Elección", "+35% de velocidad."},
    {"Casco Dentado", "Los que te tocan reciben daño."},
    {"Chaleco Asalto", "-20% de daño recibido."},
    {"Megapiedra A", "SELECT: megaevolución temporal; recarga de 40 s."},
    {"Megapiedra B", "SELECT: segunda megaevolución; recarga de 40 s."},
{"Botas Gruesas","Las trampas no te afectan, la lava no te quema y el agua no te frena."},
{"Metrónomo","Cada 3 s seguidos con el mismo ataque: +6% de daño, hasta +48%. Se pierde al cambiar de ataque."},
{"Hierba Copia","Los poderes de los altares te duran el doble."},
{"Capa Furtiva","Los enemigos que curan o ponen escudos no ayudan a los que tienes cerca."},
{"Guante de Boxeo","+30% de daño con los ataques físicos cuerpo a cuerpo."},
{"Supertapones","Los ataques con aviso en el suelo te quitan un 30% menos."},
{"Espray Bucal","+25% de Ataque Especial durante 8 s al cambiar de ataque (cada 12 s como mucho)."},
{"Dado Trucado","Los ataques con varios proyectiles o golpes lanzan uno más."},
{"Gafa Protectora","Los climas no te debilitan ni te frenan (sí te potencian)."},
{"Amuleto Exp.","+20% de experiencia y +10% de Pokémonedas."},
{"Incienso Suerte","+60% de Pokémonedas, pero −15% de daño."},
{"Incienso Raro","Los shiny salvajes salen el doble de a menudo (en grupo, si lo lleva el anfitrión)."},
{"Gafas Radar","Un minimapa arriba a la derecha con lo que hay cerca: jefes, shiny, cofres, altares, manantiales, objetos y la grieta."}};
// la Sentencia de Arceus (al llegar a WIN_TIME): arena enorme, Arceus invencible y legendarios cada vez más fuertes
static int gJPlate;
static int gJ, gJN, gJDowns, gJArDi, gJNs; static u8 gJDir; static bool gJMoving;
static float gJT, gJBossT, gJCast, gJTouch, gJLift, gJX, gJY, gJBase, gJSecT, gJSamp[30];
static bool gHazTru;
// clima: 1 sol, 2 lluvia, 3 arena, 4 nieve, 5 niebla
static int gWx; static float gWxT, gWxDur, gWxChk, gWxChip;
static const char* WX_NAMES[6] = {"", "Sol abrasador", "Lluvia", "Tormenta de arena", "Nevada", "Niebla"};
static const char* WX_HINT[6] = {"", "Fuego se potencia, Agua se debilita", "Agua se potencia, Fuego se debilita", "Roca, Tierra y Acero se potencian; el resto sufre", "Hielo se potencia; el resto sufre", "Fantasma, Hada y Psíquico se potencian"};
static const u32 WX_COL[6] = {0, 0xffcb3d, 0x7fb8ff, 0xe0bf73, 0xd8f1ff, 0xc9cfdc};
static float wxLevel() { return gWx ? fmaxf(0, fminf(1, fminf(gWxT / 3, (gWxDur - gWxT) / 3))) : 0; }
static float wxMult(int type) {
    static const float M[6][18] = {
        {}, {0, 1.5f, 0.5f}, {0, 0.5f, 1.5f, 1.2f}, {0, 0, 0, 0, 0, 0, 0, 0, 1.3f, 0, 0, 0, 1.3f, 0, 0, 0, 1.3f}, {0, 0, 0, 0, 0, 1.5f},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1.3f, 0, 0, 1.3f, 0, 0, 0, 1.3f}};
    if (!gWx || type < 0 || type > 17 || M[gWx][type] == 0) return 1;
    return 1 + (M[gWx][type] - 1) * wxLevel();
}
static bool wxHurts(int t1, int t2) {
    if (gWx != 3 && gWx != 4) return false;
    auto safe = [](int t) { return gWx == 3 ? (t == 12 || t == 8 || t == 16) : t == 5; };
    return !(safe(t1) || (t2 < 18 && safe(t2)));
}
static float wxSpeed(int t1, int t2) { return gWx == 4 && !(t1 == 5 || t2 == 5) ? 1 - 0.1f * wxLevel() : 1; }
static float gTargetD;
static u8 gBroken[512][2]; static int gNBroken;
static int gTrapBroken[512][2], gNTrapBroken;
static bool gLiqGrid[18][24];
static int gTierNow;
static u64 gMs;

// ---------------------------------------------------------------- utilidades
static float distf(float ax, float ay, float bx, float by) { return sqrtf((ax - bx) * (ax - bx) + (ay - by) * (ay - by)); }
static u32 rgbA(u32 rgb, int a) { return COL((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, a); }
static u32 lighten(u32 rgb, float k) {
    int r = (rgb >> 16) & 255, g = (rgb >> 8) & 255, b = rgb & 255;
    r += (int)((255 - r) * k); g += (int)((255 - g) * k); b += (int)((255 - b) * k);
    return ((u32)r << 16) | ((u32)g << 8) | (u32)b;
}
static u32 darken(u32 rgb, float k) {
    int r = (rgb >> 16) & 255, g = (rgb >> 8) & 255, b = rgb & 255;
    return ((u32)(r * k) << 16) | ((u32)(g * k) << 8) | (u32)(b * k);
}
static float guardMul(float def) { return clampf(powf(75.0f / (def < 5 ? 5 : def), 0.35f), 0.78f, 1.25f); }

float typeMult(int a, int t1, int t2) {
    float m = TYPE_CHART[a][t1];
    if (t2 != 255) m *= TYPE_CHART[a][t2];
    return clampf(m, 0.3f, 2.4f);
}
const char* effLabel(float m) {
    if (m >= 1.55f) return "¡Eficaz!";
    if (m <= 0.4f) return "Inmune";
    if (m <= 0.8f) return "Poco";
    return "";
}

void moveRecompute(MoveInst& m) {
    const MoveDef& d = MOVES[m.id];
    memcpy(m.v, d.v, sizeof m.v);
    for (int l = 0; l < m.lvl - 1 && l < 4; l++) {
        const MoveUp& u = d.ups[l];
        for (int i = 0; i < u.n; i++) {
            int k = u.m[i].key;
            float v = u.m[i].v;
            if (u.m[i].op == 1) m.v[k] += v;
            else if (u.m[i].op == 0 && m.v[k] != 0) m.v[k] *= v;
            else m.v[k] = v;
        }
    }
    if (m.evo) {
        const EvoMod& e = EVO_MOVE_MODS[m.id];
        for (int i = 0; i < e.n; i++) {
            int k = e.m[i].key; float v = e.m[i].v;
            if (e.m[i].op == 1) m.v[k] += v;
            else if (e.m[i].op == 0 && m.v[k] != 0) m.v[k] *= v;
            else m.v[k] = v;
        }
    }
}
const char* moveName(const MoveInst& m) { return T(m.evo ? EVO_NAME[m.id] : MOVES[m.id].name); }

// ---------------------------------------------------------------- efectos
static Fx* newFx(u8 kind, float life) {
    static int cur;
    for (int k = 0; k < MAXFX; k++) {
        int i = (cur + k) % MAXFX;
        if (!gFx[i].on) { cur = i + 1; Fx& f = gFx[i]; memset(&f, 0, sizeof f); f.on = true; f.kind = kind; f.life = life; return &f; }
    }
    return nullptr;
}
static void fxRing(float x, float y, float r0, float r1, u32 rgb, float life, float w) {
    Fx* f = newFx(FX_RING, life); if (!f) return; f->x = x; f->y = y; f->r0 = r0; f->r1 = r1; f->rgb = rgb; f->w = w;
}
static void fxArc(float x, float y, float r, float aim, float arc, u32 rgb, float life) {
    Fx* f = newFx(FX_ARC, life); if (!f) return; f->x = x; f->y = y; f->r1 = r; f->a = aim; f->arc = arc; f->rgb = rgb;
}
static void fxBeam(float x, float y, float x2, float y2, float w, u32 rgb, float life) {
    Fx* f = newFx(FX_BEAM, life); if (!f) return; f->x = x; f->y = y; f->x2 = x2; f->y2 = y2; f->w = w; f->rgb = rgb;
}
static void fxFlash(float x, float y, float r, u32 rgb, float life) {
    Fx* f = newFx(FX_FLASH, life); if (!f) return; f->x = x; f->y = y; f->r1 = r; f->rgb = rgb;
}
static void fxBurst(float x, float y, u32 rgb, int n, float spd) {
    for (int i = 0; i < n; i++) {
        Fx* f = newFx(FX_PART, vfrange(0.25f, 0.5f)); if (!f) return;
        float a = vfrand() * 6.283f, s = vfrange(0.4f, 1.0f) * spd;
        f->x = x; f->y = y; f->vx = cosf(a) * s; f->vy = sinf(a) * s; f->rgb = rgb; f->w = vfrange(2.5f, 4.5f);
    }
}
static void fxText(float x, float y, const char* s, u32 rgb, float scale) {
    Fx* f = newFx(FX_TEXT, 0.8f); if (!f) return;
    f->x = x; f->y = y; f->rgb = rgb; f->w = scale; f->vy = -38;
    snprintf(f->txt, sizeof f->txt, "%s", T(s));
}
static void fxBolt(float x, float y, float x2, float y2, u32 rgb) {
    Fx* f = newFx(FX_BOLT, 0.22f); if (!f) return; f->x = x; f->y = y; f->x2 = x2; f->y2 = y2; f->rgb = rgb;
}
static void banner(const char* s, float t = 2.8f) { snprintf(gBanner, sizeof gBanner, "%s", T(s)); gBannerT = t; }

// ---------------------------------------------------------------- mundo procedural
static u32 wseed() { return (u32)gSet * 7919u + (playWeeklyActive()?gWeekly.seed:13u); }
static float vnoise(float x, float y, u32 seed) {
    int xi = (int)floorf(x), yi = (int)floorf(y);
    float fx = x - xi, fy = y - yi;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = (hash2(xi, yi, seed) & 0xFFFF) / 65535.0f, b = (hash2(xi + 1, yi, seed) & 0xFFFF) / 65535.0f;
    float c = (hash2(xi, yi + 1, seed) & 0xFFFF) / 65535.0f, d = (hash2(xi + 1, yi + 1, seed) & 0xFFFF) / 65535.0f;
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
static bool liquidRaw(int tx, int ty) {
    float pools = TILESET_POOLS[gSet];
    if (pools <= 0) return false;
    if (tx * tx + ty * ty < 36) return false;
    if (gArena && fabsf(tx * TS + 16 - gArenaX) < ARENA_H + TS && fabsf(ty * TS + 16 - gArenaY) < ARENA_H + TS) return false;
    return vnoise(tx / 4.5f, ty / 4.5f, wseed() + 3) > 0.78f - pools * 0.85f;
}
enum { PR_NONE, PR_TREE, PR_ROCK, PR_CHEST, PR_BIG, PR_AROCK, PR_PUMPKIN };
static bool gHwRun;                 // partida de Halloween (se fija al empezar y dura hasta el final)
static int gCandy, gCandyDrop;
static bool breakable(int k) { return k == PR_ROCK || k == PR_CHEST || k == PR_PUMPKIN; }
static bool isBroken(int tx, int ty) {
    for (int i = 0; i < gNBroken; i++) if (gBroken[i][0] == (u8)(tx & 255) && gBroken[i][1] == (u8)(ty & 255)) return true;
    return false;
}
static int propRaw(int tx, int ty, int* var);
static bool liquidTile(int tx, int ty);
static int propAt(int tx, int ty, int* var);
static int propRaw(int tx, int ty, int* var) {
    if (tx * tx + ty * ty < 30) return PR_NONE;
    if (gArena && fabsf(tx * TS + 16 - gArenaX) < ARENA_H + TS && fabsf(ty * TS + 16 - gArenaY) < ARENA_H + TS) {
        if (gJ || gEt.active) return PR_NONE;
        float cdx=tx*TS+16-gArenaX,cdy=ty*TS+27-gArenaY;
        if(fabsf(fabsf(cdx)-112)<18&&fabsf(fabsf(cdy)-112)<18)return PR_AROCK;
        float dx = tx * TS + 16 - gArenaX, dy = ty * TS + 27 - gArenaY;
        if (fabsf(dx) > ARENA_H - 60 || fabsf(dy) > ARENA_H - 60) return PR_NONE;
        if (dx * dx + dy * dy < 100 * 100 || dx * dx + (dy - 160) * (dy - 160) < 80 * 80 || dx * dx + (dy + 120) * (dy + 120) < 80 * 80) return PR_NONE;
        u32 ha = hash2(tx, ty, wseed() + 7);
        if ((ha & 0xFFFF) / 65536.0f >= 0.022f) return PR_NONE;
        if (var) *var = (ha >> 16) % 2;
        return PR_AROCK;
    }
    u32 h = hash2(tx, ty, wseed() + 1);
    float r = (h & 0xFFFF) / 65536.0f;
    int kind = PR_NONE;
    float a = TILESET_TREES[gSet], b = a + TILESET_PILLARS[gSet];
    if (r < a) kind = PR_TREE;
    else if (r < b) kind = PR_ROCK;
    else if (r < b + 0.0016f) kind = PR_CHEST;
    else if (r < b + 0.0021f) kind = PR_BIG;
    else if (gHwRun && r > 0.972f && r <= 0.9795f) kind = PR_PUMPKIN;
    if (kind == PR_NONE) return kind;
    if (liquidTile(tx, ty)) return PR_NONE;
    if (kind >= PR_ROCK && isBroken(tx, ty)) return PR_NONE;
    if (var) *var = (h >> 16) % (kind == PR_TREE ? 3 : 2);
    return kind;
}

// Caché del mundo procedural: props y agua por casilla. Se vacía si cambia algo de lo que dependen.
struct PCell { int tx, ty; s8 kind, var, liq; bool v; };
static PCell gPC[2048];
static struct { int set; bool arena; float ax, ay, ah; int j, nb; } gPCStamp = {-1, false, 0, 0, 0, 0, 0};
static void pcInvalidate() { memset(gPC, 0, sizeof gPC); gPCStamp.set = -1; }
static PCell& pcSlot(int tx, int ty) {
    if (gPCStamp.set != gSet || gPCStamp.arena != gArena || gPCStamp.ax != gArenaX || gPCStamp.ay != gArenaY || gPCStamp.ah != ARENA_H || gPCStamp.j != gJ || gPCStamp.nb != gNBroken) {
        memset(gPC, 0, sizeof gPC);
        gPCStamp = {gSet, gArena, gArenaX, gArenaY, ARENA_H, gJ, gNBroken};
    }
    PCell& c = gPC[((u32)tx * 73856093u ^ (u32)ty * 19349663u) & 2047];
    if (!c.v || c.tx != tx || c.ty != ty) { c.tx = tx; c.ty = ty; c.v = true; c.kind = -1; c.liq = -1; c.var = 0; }
    return c;
}
static bool liquidTile(int tx, int ty) {
    PCell& c = pcSlot(tx, ty);
    if (c.liq < 0) c.liq = liquidRaw(tx, ty);
    return c.liq;
}
static int propAt(int tx, int ty, int* var) {
    PCell& c = pcSlot(tx, ty);
    if (c.kind < 0) { int v = 0; c.kind = (s8)propRaw(tx, ty, &v); c.var = (s8)v; }
    if (var) *var = c.var;
    return c.kind;
}
// Trampas de suelo independientes de los objetos sólidos.
static int trapAt(int tx, int ty) {
    if (gArena || (float)tx * tx + (float)ty * ty <= 144) return -1;
    if ((hash2(tx, ty, wseed() + 909) & 0xffff) >= 138) return -1;
    for (int i = 0; i < gNTrapBroken; i++) if (gTrapBroken[i][0] == tx && gTrapBroken[i][1] == ty) return -1;
    if (liquidTile(tx, ty) || propAt(tx, ty, nullptr) != PR_NONE) return -1;
    return hash2(tx, ty, wseed() + 910) % 3;
}
static float propR(int k) { return k == PR_TREE ? 8.0f : (k == PR_ROCK || k == PR_AROCK || k == PR_PUMPKIN) ? 11.0f : 9.0f; }
static void propPos(int tx, int ty, float* x, float* y) { *x = tx * TS + 16; *y = ty * TS + 27; }
static void pushOut(float& x, float& y, float r) {
    int tx0 = (int)floorf(x / TS), ty0 = (int)floorf(y / TS);
    for (int ty = ty0 - 1; ty <= ty0 + 1; ty++)
        for (int tx = tx0 - 1; tx <= tx0 + 1; tx++) {
            int k = propAt(tx, ty, nullptr);
            if (k == PR_NONE) continue;
            float px, py; propPos(tx, ty, &px, &py);
            float dx = x - px, dy = y - py, d = sqrtf(dx * dx + dy * dy), m = r + propR(k);
            if (d < m) {
                if (d < 0.01f) { dx = 1; dy = 0; d = 1; }
                x = px + dx / d * m; y = py + dy / d * m;
            }
        }
}
static int liquidKind() { return TILESET_LIQUID[gSet]; }

// ---------------------------------------------------------------- jugador y estadísticas
static int abilityExt(){return gCur->abil>=0?ABIL[gCur->abil].ext:AX_NONE;}
static const DexE& pdex() { return P.form>=0 ? gCur->formDex : DEX[P.di]; }
static float atkBase(const MoveDef& d) {
    const DexE& p = pdex();
    const MonStat& m = gCur->ms;
    float a = (P.altarT[0]>0?2:1)*P.atkMul * (P.buffAtkT > 0 ? 1 + P.buffAtk : 1) * m.atk;
    float fit = d.cat == 0 ? m.pa / m.atk : d.cat == 1 ? m.sa / m.atk : 1;
    int t1 = p.t1, t2 = p.t2;
    if (P.mega >= 0) {
        const MegaDef& mega = MEGAS[P.mega];
        fit *= d.cat == 0 ? mega.pa / fmaxf(0.1f, p.pa) : d.cat == 1 ? mega.sa / fmaxf(0.1f, p.sa) : 1;
        t1 = mega.t1; t2 = mega.t2;
    }
    if (d.cat != 2 && t2 == 255 && d.type == t1) fit *= 1.2f;
    if(P.powerOn&&P.power==3)fit*=PowerRules::tera(P.powerType,d.type,t1,t2);
    if(hasItem(14))a*=1+fminf(.48f,floorf(gCur->metroT/3)*.06f);
    if(gCur->sprayT>0&&d.cat==1)a*=1.25f;
    if(hasItem(17)&&d.cat==0&&(d.kind==MK_MELEE||d.kind==MK_PUNCH||d.kind==MK_DASH||d.kind==MK_SPIN||d.kind==MK_BLITZ||d.kind==MK_HAMMER||d.kind==MK_HITRUN||d.kind==MK_LEAP||d.kind==MK_SCISSOR))a*=1.3f;
    a *= 1 + P.gainAmt[0];
    if (d.cat == 0) a *= 1 + P.gainAmt[1];
    if (d.cat == 1) a *= 1 + P.gainAmt[2];
    return a * fit;
}
static float xpFor(int lv) { return WebBalance::xpFor(lv); }

static void healPlayer(float v,bool raw=false) {if(playWeeklyActive()&&gWeekly.condition==7)return;if(!raw){int ext=abilityExt();v*=ext==AX_GLUTTONY?1.4f:ext==AX_HARVEST?1.3f:1;}P.hp = fminf(P.maxHp, P.hp + v); }

#include "play_consumables.inc"

static int grpSize(int g) { int n = 0; for (int b = 0; b < 4; b++) if (gMoves[b].id >= 0 && gMoves[b].grp == g) n++; return n; }
static bool inActive(int b) { return gActive >= 0 && gMoves[b].id >= 0 && gMoves[gActive].id >= 0 && gMoves[b].grp == gMoves[gActive].grp; }
static void slotPlace(int mid) {
    static const int order[4] = {3, 2, 1, 0};
    for (int k = 0; k < 4; k++) {
        int b = order[k];
        if (gMoves[b].id < 0) {
            P.escapeN[b]=0;gMoves[b].id = mid; gMoves[b].lvl = 1; gMoves[b].evo = false; gMoves[b].grp = ++gGrpN; gMoves[b].cd = 0.3f; gMoves[b].dealt = 0; moveRecompute(gMoves[b]);
            if (gActive < 0 || gMoves[gActive].id < 0) gActive = b;
            return;
        }
    }
}
static bool ownsMove(int mid) { for (int b = 0; b < 4; b++) if (gMoves[b].id == mid) return true; return false; }
static int nMoves() { int n = 0; for (int b = 0; b < 4; b++) if (gMoves[b].id >= 0) n++; return n; }

void playSwapSlots(int a, int b) { MoveInst t = gMoves[a]; gMoves[a] = gMoves[b]; gMoves[b] = t;unsigned uses=P.escapeN[a];P.escapeN[a]=P.escapeN[b];P.escapeN[b]=uses; }

// ---------------------------------------------------------------- enemigos: tablas de reparto
static float baseHp(const DexE& p) { return (p.hp - 70) / 0.45f; }
static float baseSpd(const DexE& p) { return (p.spd - 78) / 0.42f; }
static bool isPlain(int b) { return b == B_CHASE || b == B_CHARGER || b == B_RANGED || b == B_TANK; }
static bool isSupport(int b) { return b == B_HEALER || b == B_SHIELDER || b == B_SUMMONER; }

static Def defFor(int di, int ti) {
    const DexE& p = DEX[di]; const TierT& tier = TIERS[ti];
    Def d; memset(&d, 0, sizeof d);
    d.di = di; d.beh = p.beh;d.tier=ti;
    float hpK = clampf(baseHp(p) / 65, 0.7f, 1.6f), spdK = clampf(0.75f + baseSpd(p) / 260, 0.75f, 1.3f);
    bool tank = d.beh == B_TANK;
    d.hp = tier.hp * hpK * (tank ? 1.5f : 1); d.spd = tier.spd * spdK * (tank ? 0.7f : 1);
    d.dmg = tier.dmg * (tank ? 1.2f : 1); d.xp = fmaxf(3, tier.xp * (tank ? 1.3f : 1));
    float cd = 0;
    switch (d.beh) {
        case B_RANGED: cd = 2.2f - ti * 0.15f; break;
        case B_FAN: cd = 3.2f - ti * 0.15f; break;
        case B_BEAMER: cd = 4.4f - ti * 0.2f; break;
        case B_ZONER: cd = 4.6f - ti * 0.2f; break;
        case B_HEALER: cd = 3.5f; break;
        case B_SUMMONER: cd = 7; break;
    }
    if (cd > 0) {
        d.shotDmg = tier.dmg * (d.beh == B_FAN ? 0.7f : 0.8f); d.shotCd = cd;
        d.range = (d.beh == B_BEAMER ? 260 : (d.beh == B_HEALER || d.beh == B_SUMMONER) ? 230 : 190) + ti * 6;
    }
    d.minion = p.minion; d.fanN = ti < 2 ? 3 : 5; d.zones = ti < 2 ? 1 : ti < 4 ? 2 : 3;
    if (d.beh == B_BOMBER) { d.spd *= 1.25f; d.hp *= 0.8f; }
    d.hpF=d.hp/tier.hp;d.dmgF=d.dmg/tier.dmg;d.xpF=tank?1.3f:1;
    return d;
}
static bool candidate(int i, int ti) {
    const DexE& p = DEX[i];
    return (!playWeeklyActive()||gWeekly.type<0||p.t1==gWeekly.type||p.t2==gWeekly.type)&&p.rarity < 5 && !p.leg && p.bst >= TIERS[ti].bstLo && p.bst <= TIERS[ti].bstHi && sprHas(DEX_NUM[i]);
}
// bonbons: 1,25 por minuto de partida como mucho; los fantasmas sueltan con más facilidad
static bool takeCandy(int need) {
    if ((!gHwRun&&!gWinterRun) || (int)(gTime / 60 * 1.25f) - gCandyDrop < need) return false;
    gCandyDrop++;
    return true;
}
static void rollRun() {
    static short all[DEX_N], pick[16];
    for (int ti = 0; ti < 6; ti++) {
        int n = 0;
        for (int i = 0; i < DEX_N; i++) if (candidate(i, ti)) all[n++] = i;
        int cnt = 0;
        auto take = [&](bool (*pred)(int), int want) {
            for (int tries = 0; tries < 60 && want > 0 && cnt < TIERS[ti].cast; tries++) {
                if (!n) return;
                int di = all[rnd() % n];
                if (!pred(DEX[di].beh)) continue;
                bool dup = false; for (int k = 0; k < cnt; k++) if (pick[k] == di) dup = true;
                if (dup) continue;
                pick[cnt++] = di; want--;
            }
        };
        // un tipo de apoyo a partes iguales
        int kinds[3], nk = 0;
        for (int b : {B_HEALER, B_SHIELDER, B_SUMMONER}) { for (int k = 0; k < n; k++) if (DEX[all[k]].beh == b) { kinds[nk++] = b; break; } }
        if (nk) {
            int sk = kinds[rnd() % nk];
            for (int tries = 0; tries < 80; tries++) { int di = all[rnd() % n]; if (DEX[di].beh == sk) { pick[cnt++] = di; break; } }
        }
        if (ti > 0) take([](int b) { return !isPlain(b) && !isSupport(b); }, 1);
        if (ti == 0) take(isPlain, TIERS[ti].cast); else take([](int) { return true; }, TIERS[ti].cast);
        if (gHwRun) {   // dos fantasmas más por tramo
            int n2 = 0;
            for (int i = 0; i < DEX_N; i++) if ((DEX[i].t1 == 13 || DEX[i].t2 == 13) && candidate(i, ti)) all[n2++] = i;
            for (int tries = 0, add = 0; n2 && tries < 30 && add < 2 && cnt < 8; tries++) {
                int di = all[rnd() % n2]; bool dup = false;
                for (int k = 0; k < cnt; k++) if (pick[k] == di) dup = true;
                if (!dup) { pick[cnt++] = di; add++; }
            }
        }
        gNCast[ti] = cnt;
        for (int k = 0; k < cnt; k++) gCast[ti][k] = defFor(pick[k], ti);
        // el más rápido de los sencillos pasa a corredor
        int best = -1;
        for (int k = 0; k < cnt; k++) { u8 b = gCast[ti][k].beh; if ((b == B_CHASE || b == B_CHARGER || b == B_TANK) && (best < 0 || gCast[ti][k].spd > gCast[ti][best].spd)) best = k; }
        if (best >= 0) { Def& d = gCast[ti][best]; d.beh = B_RUNNER; d.spd *= 1.6f; d.hp *= 0.7f; }
    }
    bool used[DEX_N]; memset(used, 0, sizeof used);
    for (int s = 0; s < 5; s++) {
        int n = 0;
        for (int i = 0; i < DEX_N; i++)
            if ((!playWeeklyActive()||gWeekly.type<0||DEX[i].t1==gWeekly.type||DEX[i].t2==gWeekly.type)&&!DEX[i].leg && sprHas(DEX_NUM[i]) && !used[i] && DEX[i].bst >= BOSS_SLOTS[s].bstLo && DEX[i].bst <= BOSS_SLOTS[s].bstHi) all[n++] = i;
        if (!n) for (int i = 0; i < DEX_N; i++) if ((!playWeeklyActive()||gWeekly.type<0||DEX[i].t1==gWeekly.type||DEX[i].t2==gWeekly.type)&&!DEX[i].leg && sprHas(DEX_NUM[i])) all[n++] = i;
        int di = all[rnd() % n]; used[di] = true;
        Def& d = gBossDef[s]; memset(&d, 0, sizeof d);
        d.di = di; d.hp = BOSS_SLOTS[s].hp * 1.35f; d.spd = clampf(40 + baseSpd(DEX[di]) * 0.5f, 40, 100);
        d.dmg = BOSS_SLOTS[s].dmg * 1.2f; d.xp = BOSS_SLOTS[s].xp;
        d.beh = DEX[di].beh == B_RANGED ? B_RANGED : (baseSpd(DEX[di]) > 90 ? B_CHARGER : B_CHASE);
        d.shotDmg = BOSS_SLOTS[s].dmg * 0.55f; d.shotCd = 1.1f; d.range = 260;
    }
}
void playPreloadSprites() {
    sprLoad(DEX_NUM[P.di]); sprLoad(skinNum(P.di));
    if (sprHas(890)) sprLoad(890);
    for (int ti = 0; ti < 6; ti++) for (int k = 0; k < gNCast[ti]; k++) { sprLoad(DEX_NUM[gCast[ti][k].di]); if (gCast[ti][k].minion) sprLoad(gCast[ti][k].minion); }
    for (int s = 0; s < 5; s++) sprLoad(DEX_NUM[gBossDef[s].di]);
}

// ---------------------------------------------------------------- recogidas
static int megaIndex(int dex, int slot) {
    for (int i = 0; i < NMEGAS; i++) if (MEGAS[i].base == dex && MEGAS[i].slot == slot) return i;
    return -1;
}
static const char* megaDisplayName(int k) {
    static char name[80];
    const MegaDef& m = MEGAS[k];
    int di = dexIndexOf(m.base);
    const char* base = di >= 0 ? pname(di) : m.name;
    size_t len = strlen(m.name);
    const char* suffix = len > 2 && m.name[len - 2] == ' ' && strchr("XYZ", m.name[len - 1]) ? m.name + len - 2 : "";
    snprintf(name, sizeof name, "%s%s%s", gSave.lang == LANG_FR ? "Méga-" : "Mega-", base, suffix);
    return name;
}
static int itemRoll() {
    int dex = DEX_NUM[P.di];
    if (megaIndex(dex, 0) >= 0 && frand() < 0.10f) {
        int slot = megaIndex(dex, 1) >= 0 && (rnd() & 1) ? 1 : 0;
        if (!hasItem(11+slot)) return 11 + slot;
    }
    int i; do {i=rnd()%24;if(i>=11)i+=2;} while (hasItem(i)); return i;
}
static void dropPick(u8 kind, float x, float y, float val);
static void orbDrop(float x, float y, float chance);
static void dropPick(u8 kind, float x, float y, float val) {
    if(kind==5&&playWeeklyActive()&&gWeekly.noItems){kind=1;val=30;}
    for (int i = 0; i < MAXP; i++)
        if (!gP[i].on) { gP[i] = {true, kind, x, y, val, 0}; return; }
    if (kind == 0) { P.xp += val * P.xpMul; }
    else if (kind == 1) gCoins += (int)val;
}

static void orbDrop(float x, float y, float chance) {
    if (gNP > 1 || frand() >= chance) return;
    dropPick(7, x + frange(-8, 8), y - 4, (float)(rnd() % OB_N));
}

// ---------------------------------------------------------------- enemigos
static int spawnEnemy(const Def& d, float x, float y, bool boss, bool elite, float t) {
    int slot = -1;
    for (int i = 0; i < MAXE; i++) if (!gE[i].on) { slot = i; break; }
    if (slot < 0) return -1;
    Enemy& e = gE[slot]; memset(&e, 0, sizeof e);
    e.tx=-1;e.on = true; e.boss = boss;e.gold=!boss&&gWorldKind==2; e.di = d.di; if(!playWeeklyActive()&&d.di>=0&&d.di<DEX_N)gSave.seenSpecies[d.di/64]|=1ull<<(d.di%64); e.beh = d.beh; e.x = x; e.y = y; e.id = ++gNextId;
    float hpK, dmgK, spdK;
    if (boss) { hpK = 1 + t / 600; dmgK = 1 + t / 600; spdK = 1; }
    else { hpK = (1 + t / 95) * (3.3f + fminf(1.7f, t / 210)); dmgK = (1 + t / 420) * 2.4f; spdK = 1 + fminf(0.35f, t / 1400); }
    e.maxHp = e.hp = d.hp * hpK*(boss?DIFFICULTY[gDifficulty].boss:DIFFICULTY[gDifficulty].hp); e.spd = d.spd * spdK; e.dmg = d.dmg * dmgK*DIFFICULTY[gDifficulty].damage; e.xp = boss ? d.xp : roundf(d.xp * 5.6f);
    e.shotDmg = DIFFICULTY[gDifficulty].damage*d.shotDmg * dmgK * (boss ? 1 : 2.4f); e.shotCd = d.shotCd; e.range = d.range; e.minion = d.minion; e.fanN = d.fanN; e.zones = d.zones;
    if(!boss&&d.beh!=B_THIEF){bool old=d.tier<gTierNow;float hpF=d.hpF>0?d.hpF:1,dmgF=d.dmgF>0?d.dmgF:1,xpF=d.xpF>0?d.xpF:1;
      e.maxHp=e.hp=WebBalance::mobHP(t,gNP,DIFFICULTY[gDifficulty].hp)*hpF*(old?.6f:1);
      e.dmg=WebBalance::curve(WebBalance::damage,t)*DIFFICULTY[gDifficulty].damage*dmgF*(old?.75f:1);
      e.xp=fmaxf(1,roundf(WebBalance::mobXP(t)*hpF*xpF));
      if(d.dmg>0)e.shotDmg=e.dmg*d.shotDmg/d.dmg;
    }
    if(boss)for(int i=0;i<5;i++)if(&d==&gBossDef[i]){e.maxHp=e.hp=WebBalance::bossHP(t,i,gNP,DIFFICULTY[gDifficulty].boss);e.dmg=1.6f*WebBalance::curve(WebBalance::damage,t)*DIFFICULTY[gDifficulty].damage;if(d.dmg>0)e.shotDmg=e.dmg*d.shotDmg/d.dmg;}
    if(playWeeklyActive()&&gWeekly.condition==5)e.spd*=1.3f;
    if(e.gold)e.xp*=2;
    if (elite) { e.maxHp = e.hp = e.hp * 1.6f; e.dmg *= 1.25f; e.xp = roundf(e.xp * 1.6f); }
    const PokeSpr& s = POKE_SPR[DEX_NUM[d.di]];
    float sz = fminf((float)s.w, (float)s.h);
    e.r = clampf(sz * 0.34f, 8, 16) * (boss ? 1.9f : 1);
    e.t = frange(0, 2); e.t2 = frange(0, 1);
    if (!gArena && d.beh != B_THIEF && rnd() % ((gC[0].item==24||gC[0].extraItems[0]==24||gC[0].extraItems[1]==24||gC[0].extraItems[2]==24)?2048:4096)==0 && sprHasShiny(DEX_NUM[d.di])) {
        e.shiny = true; e.maxHp = e.hp = e.hp * 2; e.xp *= 5;
        char b[64]; snprintf(b, sizeof b, T("¡Un %s shiny anda cerca!"), pname(d.di)); banner(b, 3.4f);
        sfxPlay(SFX_RARE);
    }
    return slot;
}

static void thiefLoot(Enemy& e);
static void riftWin(Enemy& e);
static void shinyCaught(Enemy& e) {
    gRunShinies++;
    char b[64];
    if (!gSave.shiny[e.di]) {
        gSave.shiny[e.di] = 1; gSave.owned[e.di] = 1;
        snprintf(b, sizeof b, T("¡Has conseguido a %s shiny!"), pname(e.di)); saveWrite();
    } else {
        gCoins += 300;
        snprintf(b, sizeof b, T("¡Otro %s shiny! (+300 monedas)"), pname(e.di));
    }
    banner(b, 3.6f); sfxPlay(SFX_RARE);
    fxRing(e.x, e.y - 8, 6, 110, 0x70f0ff, 0.7f, 5); fxBurst(e.x, e.y - 8, 0x70f0ff, 24, 150);
}
static void killEnemy(Enemy& e) {
    if (!e.on) return;
    e.on = false;
    if(e.beh==98&&e.tx>=0&&e.tx<6){int k=(int)e.tx;gGifts[k].x=e.x;gGifts[k].y=e.y;gGifts[k].state=0;gGifts[k].carrier=0;}
    if (e.ecore) {
        fxRing(e.x, e.y, 9, 65, 0xff526e, 0.5f, 5);
        sfxPlay(SFX_BOSS);
        return;
    }
    if(gCur->abil>=0)for(int i=0;i<ABIL[gCur->abil].nt;i++)if(ABIL[gCur->abil].t[i].op==AO_MOXIE)P.abilityMoxie=CombatBalance::moxie(P.abilityMoxie,ABIL[gCur->abil].t[i].k);
    if(!playWeeklyActive()&&e.di>=0&&e.di<DEX_N)gSave.beatenSpecies[e.di/64]|=1ull<<(e.di%64);
    gKills++;eggOnKill();if(e.gold&&frand()<.4f)dropPick(1,e.x,e.y,2);
    {
        const DexE& dp = DEX[e.di];
        if (dp.t1 < 18) gKillsType[dp.t1]++;
        if (dp.t2 < 18 && dp.t2 != dp.t1) gKillsType[dp.t2]++;
    }
    if (e.beh == B_THIEF) { thiefLoot(e); return; }
    if (e.legend) { riftWin(e); return; }
    if (e.shiny) shinyCaught(e);
    fxBurst(e.x, e.y - 8, 0xffffff, e.boss ? 18 : 6, e.boss ? 150 : 90);
    if (e.boss) fxRing(e.x, e.y - 8, 6, 90, 0xffe070, 0.5f, 5);
    sfxPlay(e.boss ? SFX_BOSS : SFX_KILL);
    dropPick(0, e.x, e.y, e.xp);
    if (e.judge) {
        gJDowns++;
        if (gJDowns > gSave.stat[SB_JBEST]) gSave.stat[SB_JBEST] = gJDowns;
        return;
    }
    float r = frand();
    if (e.boss) {
        gBossesDown++;dropPick(9,e.x+20,e.y,treatRoll());
        if (e.eterna) {
            gCoins += 600; gT10++;gEt.won=true;gEt.exitT=3.5f;
            banner(T("¡Victoria ante Eternatus Eternamax!"), 4.0f);
            for (int i = 0; i < gNP; i++) if (!gC[i].dead) gC[i].powerOffer = true;
            if (gNP == 1) gPS = PS_LEVELUP;
        }
        dropPick(5, e.x - 26, e.y - 10, (float)itemRoll());
        for (int i = 0; i < 12; i++) dropPick(1, e.x + frange(-24, 24), e.y + frange(-18, 18), 3);
        if (frand() < 1.0f / 3) dropPick(3, e.x, e.y - 10, 10);   // ticket ×10 (como en la web)
        orbDrop(e.x + 24, e.y - 6, 1.0f); orbDrop(e.x - 12, e.y + 8, 0.4f);
        dropPick(2, e.x + 14, e.y, 1);
        gShake = 0.5f;
    } else {
        if (frand() < 1.0f / 400) dropPick(3, e.x + frange(-6, 6), e.y, 1);
        if (gHwRun||gWinterRun) {int type=gWinterRun?5:13; bool gh = DEX[e.di].t1 == type || DEX[e.di].t2 == type; if (takeCandy(gh ? 1 : 3)) dropPick(8, e.x, e.y - 6, 1); }
        if (r < 0.10f) dropPick(1, e.x + frange(-6, 6), e.y + frange(-4, 4), 1);
        else if (r < 0.115f) dropPick(2, e.x, e.y, 1);
        else if (r < 0.12f) dropPick(4, e.x, e.y, 1);
        else if (r < 0.126f) dropPick(6, e.x, e.y, 1);
        else if (r < 0.138f) orbDrop(e.x, e.y, 1.0f);
    }
}

static void damageEnemyRaw(Enemy& e, float dmg) {
    if(gChaseActive&&gChaseSlot>=0&&&e==&gE[gChaseSlot]){if(gChaseHide>0||gChasePhasePause>0)return;int phase=gChase.phase;float before=gChase.sack;gChase.hit(gChase.guard(dmg*gChaseBoss.damageMultiplier(),P.powerOn));if(gChaseBoss.damaged(before-gChase.sack,gChase.maxSack))banner(T("¡Se ha despertado de golpe!"),2);if(gChase.phase!=phase)gChasePhasePause=1.6f;e.hp=gChase.sack;e.flash=.12f;return;}

    if(e.beh==98)return;
    if (e.eterna) {
        bool cores=false;for(const Enemy& core:gE)if(core.on&&core.ecore)cores=true;
        dmg=BossRules::phaseDamage(e.ephase,e.hp,e.maxHp,dmg,cores);
    }
    if(e.legend){if(e.bst==3||e.bst==4)return;float floor=e.ephase<=1?e.maxHp*2/3:e.ephase==2?e.maxHp/3:0;dmg=fminf(dmg,fmaxf(0,e.hp-floor));}
    if (e.arceus) {   // invencible: sólo una parte mínima del daño, cada vez menos
        e.hp = fmaxf(1, e.hp - dmg * 0.06f / (1 + gJT / 45));
        e.flash = 0.08f;
        return;
    }
    if (e.shield > 0) { float a = fminf(e.shield, dmg); e.shield -= a; dmg -= a; }
    e.hp -= dmg;
    e.took += dmg;
    if (hasItem(4)) gBell = fminf(4, gBell + dmg * 0.04f);
    e.flash = 0.12f;
    if (e.hp <= 0) killEnemy(e);
}

// Habilidad del jugador: términos {op,a,k} de gamedata (los sin términos dan +8% a los movimientos de su tipo).
static float abilOut(const Enemy& e, int type, int cat,int mid) {
    if (gCur->abil < 0) return 1;
    const AbilE& A = ABIL[gCur->abil];
    const DexE& p = pdex();
    float m = 1;
    float hf = P.hp / P.maxHp;
    if ((A.nt == 0&&A.ext==AX_NONE) || A.plus) { if (type == p.t1) m *= 1.08f; }
    for (int i = 0; i < A.nt; i++) {
        const AbTerm& t = A.t[i];
        switch (t.op) {
            case AO_OUT_TYPE: if (type == t.a) m *= t.k; break;
            case AO_OUT_PINCH: if (CombatBalance::pinch(type,t.a,hf)) m *= t.k; break;
            case AO_OUT_HIGH: if (hf > 0.25f) m *= t.k; break;
            case AO_OUT_CAT: if (cat == t.a) m *= t.k; break;
            case AO_OUT_ALL: m *= t.k; break;
            case AO_OUT_HALFCAT: if (hf<.5f&&cat == t.a) m *= t.k; break;
            case AO_OUT_STAB: if (type == p.t1 || type == p.t2) m *= t.k; break;
            case AO_OUT_BOSS: if (e.boss) m *= t.k; break;
            case AO_OUT_ELOW: if (e.hp < e.maxHp * 0.5f) m *= t.k; break;
            case AO_OUT_ETYPE: if (DEX[e.di].t1 == t.a || DEX[e.di].t2 == t.a) m *= t.k; break;
            case AO_OUT_WX: if (gWx == t.a) m *= t.k; break;
            case AO_OUT_KIND:if(mid>=0&&mid<NMOVES&&MOVES[mid].kind==t.a)m*=t.k;break;
            case AO_OUT_DEFEAT:m*=CombatBalance::defeatist(hf);break;
            case AO_MOXIE:m*=1+P.abilityMoxie;break;
        }
    }
    if(mid>=0&&mid<NMOVES){int ext=A.ext;const DexE& foe=DEX[e.di];bool shared=p.t1==foe.t1||p.t1==foe.t2||(p.t2<18&&(p.t2==foe.t1||p.t2==foe.t2));float eff=typeMult(type,foe.t1,foe.t2);
      m*=AbilityExtra::outgoing(ext,MOVES[mid],MOVE_IDS[mid],hf,gTime,P.slowT>0,hasItem(0)||playHeldCount()>0,P.abilityAngry,P.abilityMood,shared,eff,foe.t1==13||foe.t2==13);
      if(ext==AX_HUSTLE&&cat==0)m*=frand()<1.f/6?.3f:1.25f;
      if(ext==AX_SAND_FORCE&&gWx==3&&(type==8||type==12||type==16))m*=1.3f;
      if(ext==AX_SOLAR_POWER&&gWx==1&&cat==1)m*=1.4f;
    }
    return m;
}
static void hitEnemy(Enemy& e, float dmg, int type, int cat, float burn, float poison, float slow, float knock, float dx, float dy, int mid) {
    const DexE& p = DEX[e.di];
    float tm = e.arceus ? typeMult(type, gJPlate, 255) : typeMult(type, p.t1, p.t2);
    float g = cat == 2 ? 1 : guardMul(cat == 1 ? p.sd : p.df);
    float critUp = mid >= 0 && mid < NMOVES ? MOVES[mid].v[K_CRITUP] : 0;
    float critical=gCur->abil>=0?AbilityRules::critical(ABIL[gCur->abil]):1.5f;
    bool crit = frand() < fminf(0.6f, P.crit + critUp + (gOrbFocusT > 0 ? 0.6f : 0));
    float finish=1;
    if(mid>=0&&mid<NMOVES&&e.hp<e.maxHp*.5f) {
        finish=MOVES[mid].v[K_FINISH];
        for(int b=0;b<4;b++)if(gMoves[b].id==mid)finish=gMoves[b].v[K_FINISH];
        if(finish<=0)finish=1;
    }
    float d = dmg * finish * tm * g * (crit ? critical+gCur->critPower : 1) *(hasItem(21)?fmaxf(1,wxMult(type)):wxMult(type))*abilOut(e, type, cat,mid) * (e.shredT > 0 ? 1.25f : 1);
    int ext=abilityExt();
    if(ext==AX_SHEER_FORCE){burn=poison=slow=knock=0;}else if(ext==AX_SERENE_GRACE){burn*=2;poison*=2;slow*=2;}
    if(ext==AX_POISON_TOUCH&&mid>=0&&(MOVES[mid].kind==MK_MELEE||MOVES[mid].kind==MK_DASH))poison=fmaxf(poison,2);
    if(ext==AX_INFILTRATOR)e.shield=0;
    if(ext==AX_STENCH&&frand()<.1f){e.slow=fmaxf(e.slow,.35f);e.slowT=fmaxf(e.slowT,1.5f);}
    knock *= e.boss ? 0.25f : 1;
    float L = sqrtf(dx * dx + dy * dy);
    if (L > 0.01f && knock > 0) { e.kx += dx / L * knock; e.ky += dy / L * knock; }
    if (burn > 0) { e.burn = fminf(8, e.burn + burn); e.burnT = 3; }
    if (poison > 0) { e.poison = fminf(8, e.poison + poison); e.poiT = 4; }
    if (slow > 0) { e.slow = fmaxf(e.slow, clampf(slow, 0, 0.85f)); e.slowT = fmaxf(e.slowT, 1.2f); }
    int num = (int)(d + 0.5f);
    char b[12]; snprintf(b, sizeof b, "%d", num);
    const char* lab = effLabel(tm);
    u32 col = crit ? 0xffee55 : tm >= 1.55f ? 0xff8a3d : tm <= 0.8f ? 0xa0a8b8 : 0xffffff;
    if (e.boss || tm >= 1.55f || tm <= 0.8f || crit || frand() < 0.5f) {
        fxText(e.x, e.y - 22, lab[0] ? lab : b, col, lab[0] ? 0.42f : crit ? 0.6f : 0.46f);
        if (lab[0] && frand() < 0.7f) fxText(e.x, e.y - 34, b, col, 0.5f);
    }
    fxBurst(e.x, e.y - 8, typeColor(type) & 0xFFFFFF ? (u32)(TYPE_RGB[type]) : 0xffffff, 2, 70);
    float before = e.hp;
    bool arceus = e.arceus;
    damageEnemyRaw(e, d);
    if(P.powerOn&&P.power==1&&mid>=0)for(Enemy& other:gE)if(other.on&&&other!=&e&&distf(other.x,other.y,e.x,e.y)<48+other.r)damageEnemyRaw(other,d*.3f);
    float actual = fmaxf(0, before - fmaxf(0, e.hp));
    if (mid >= 0 && mid < NMOVES) {
        gCur->damage[mid] += actual;
        if (arceus) gCur->arceusDamage[mid] += actual;
        for (int b = 0; b < 4; b++) if (gMoves[b].id == mid) gMoves[b].dealt += actual;
    }
}

// ---------------------------------------------------------------- disparos del jugador
static Shot* newShot() {
    for (int i = 0; i < MAXS; i++) if (!gS[i].on) { memset(&gS[i], 0, sizeof gS[i]); gS[i].on = true; gS[i].own = (u8)gCi; return &gS[i]; }
    return nullptr;
}
static void fillShot(Shot* s, const MoveInst& m, float x, float y, float a, float sp, float dmg, float life) {
    const MoveDef& d = MOVES[m.id];
    s->x = x; s->y = y; s->px = x; s->py = y; s->vx = cosf(a) * sp; s->vy = sinf(a) * sp; s->life = life; s->dmg = dmg; s->r = m.v[K_SIZE] > 0 ? m.v[K_SIZE] : 6;
    s->pierce = (u8)m.v[K_PIERCE]; s->bounce = (u8)m.v[K_BOUNCE]; s->homing = m.v[K_HOMING]; s->mid = m.id;
    s->burn = m.v[K_BURN]; s->poison = m.v[K_POISON]; s->slow = m.v[K_SLOW]; s->knock = m.v[K_KNOCK];
    s->type = d.type; s->cat = d.cat; s->grow=m.v[K_GROW];s->r0=s->r;
}
static float reachOf(const MoveInst& m) {
    const MoveDef& d = MOVES[m.id]; const float* v = m.v;
    switch (d.kind) {
        case MK_MELEE: return v[K_RADIUS] + 30;
        case MK_BEAM: return v[K_RADIUS] + 20;
        case MK_BOOMERANG: return v[K_RADIUS] + 40;
        case MK_CHAIN: return 280;
        case MK_METEOR: return 340;
        case MK_DASH: return v[K_RADIUS] + 60;
        case MK_CONE: return v[K_SPEED] * v[K_LIFE] + 30;
        case MK_SPIN: case MK_SHOVE: case MK_CHARGE: return v[K_RADIUS] + 20;
        case MK_QUAKE: return (int)v[K_COUNT] * 34 + v[K_RADIUS];
        case MK_VORTEX: case MK_STUN: return 300;
        case MK_TREMOR: case MK_WAVE: case MK_PUNCH: case MK_SCISSOR: case MK_BLITZ: case MK_BOOM: return v[K_RADIUS] + 40;
        case MK_CROSS: return 300;
        case MK_STORM: return 460;
        case MK_LEAP: return v[K_RANGE] > 0 ? v[K_RANGE] : 220;
        default: return 360;
    }
}
static bool needsTarget(int kind) {
    switch (kind) {
        case MK_AURA: case MK_NOVA: case MK_BUFF: case MK_MINE: case MK_TURRET: case MK_TRAIL: case MK_ORBIT:
        case MK_GUARD: case MK_REST: case MK_SCREEN: case MK_DECOY: case MK_WEATHER: return false;
        default: return true;
    }
}
static Field* newField(int kind, const MoveInst& m, float x, float y) {
    for (int i = 0; i < MAXF; i++) if (!gF[i].on) {
        Field& f = gF[i]; memset(&f, 0, sizeof f);
        f.on = true; f.own = (u8)gCi; f.kind = kind; f.mid = m.id; f.type = MOVES[m.id].type; f.x = x; f.y = y; memcpy(f.v, m.v, sizeof f.v);
        return &f;
    }
    return nullptr;
}
static void impactExtras(Enemy& e, const float* v, int mid, float dmg) {
    if (v[K_SHRED] > 0 && e.on) e.shredT = fmaxf(e.shredT, v[K_SHRED]);
    if (v[K_DRAIN] > 0) healPlayer(v[K_DRAIN]);
    float x = e.x, y = e.y; int id = e.id;
    if (v[K_SPLASH] > 0) {
        fxRing(x, y, 4, v[K_SPLASH], TYPE_RGB[MOVES[mid].type], 0.25f, 3);
        for (int k = 0; k < MAXE; k++) if (gE[k].on && gE[k].id != id && distf(gE[k].x, gE[k].y, x, y) <= v[K_SPLASH] + gE[k].r)
            damageEnemyRaw(gE[k], dmg * 0.6f);
    }
    if (v[K_PUDDLE] > 0) {
        MoveInst tmp = {}; tmp.id = mid; memcpy(tmp.v, v, sizeof tmp.v);
        Field* f = newField(FD_PATCH, tmp, x, y);
        if (f) { f->life = v[K_PUDDLE]; f->r = v[K_PR] > 0 ? v[K_PR] : 30; f->dmg = dmg * 0.3f; }
        int count = 0;
        for (int k = 0; k < MAXF; k++) if (gF[k].on && gF[k].kind == FD_PATCH && gF[k].mid == mid && gF[k].own == gCi) count++;
        for (int k = 0; k < MAXF && count > 12; k++) if (gF[k].on && gF[k].kind == FD_PATCH && gF[k].mid == mid && gF[k].own == gCi && &gF[k] != f) { gF[k].on = false; count--; }
    }
}
static float segDist2(float ax, float ay, float bx, float by, float cx, float cy) {
    float dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy;
    float t = l2 > 0 ? clampf(((cx - ax) * dx + (cy - ay) * dy) / l2, 0, 1) : 0;
    float px = ax + dx * t - cx, py = ay + dy * t - cy;
    return px * px + py * py;
}
static void hitMove(Enemy& e, float dmg, int type, int cat, const float* v, float dx, float dy, int mid, float knockOverride = -1) {
    hitEnemy(e, dmg, type, cat, v[K_BURN], v[K_POISON], v[K_SLOW], knockOverride >= 0 ? knockOverride : v[K_KNOCK], dx, dy, mid);
    impactExtras(e, v, mid, dmg);
}

static int nearestEnemy(float x, float y, float maxD, const int* skipIds = nullptr, int nSkip = 0) {
    int best = -1, arc = -1; float bd = maxD * maxD, ad = bd;
    for (int i = 0; i < MAXE; i++) {
        if (!gE[i].on) continue;
        if (gE[i].arceus) {
            float dx = gE[i].x - x, dy = gE[i].y - y, d = dx * dx + dy * dy;
            if (d < ad) { ad = d; arc = i; }
            continue;
        }
        bool skip = false; for (int k = 0; k < nSkip; k++) if (skipIds[k] == gE[i].id) skip = true;
        if (skip) continue;
        float dx = gE[i].x - x, dy = gE[i].y - y, d = dx * dx + dy * dy;
        if (d < bd) { bd = d; best = i; }
    }
    if (best < 0) {   // sin legendarios a la vista, los ataques apuntan a Arceus
        bool skip = false; for (int k = 0; k < nSkip && arc >= 0; k++) if (skipIds[k] == gE[arc].id) skip = true;
        if (!skip) return arc;
    }
    return best;
}
static void shake(float s) { if (s > gShake) gShake = s; }

static void blastAt(const Field& f, float r, float k) {
    for (int i = 0; i < MAXE; i++) {
        Enemy& e = gE[i];
        if (!e.on) continue;
        if (distf(e.x, e.y, f.x, f.y) <= r + e.r) hitMove(e, f.dmg * k, f.type, MOVES[f.mid].cat, f.v, e.x - f.x, e.y - f.y, f.mid);
    }
}
static bool fieldFirstHit(Field& f, int id) {
    for (int i = 0; i < f.nh; i++) if (f.hits[i] == id) return false;
    if (f.nh >= 40) return false;
    f.hits[f.nh++] = id; return true;
}
static void breakProps(float x, float y, float r, float dmg);

// misma tabla que la web: tipo de movimiento → animación (0 Attack, 1 Shoot, 2 Charge; -1 = caminar)
static int actKindOf(int k) {
    switch (k) {
        case MK_MELEE: case MK_NOVA: case MK_DASH: case MK_SPIN: case MK_SHOVE: case MK_QUAKE: case MK_STUN: case MK_CHARGE:
        case MK_TREMOR: case MK_WAVE: case MK_PUNCH: case MK_SCISSOR: case MK_BLITZ: case MK_LEAP: case MK_BOOM: return 0;
        case MK_AURA: case MK_BUFF: case MK_ORBIT: case MK_MINE: case MK_METEOR: case MK_TURRET: case MK_VORTEX:
        case MK_CROSS: case MK_STORM: case MK_GUARD: case MK_REST: case MK_SCREEN: case MK_DECOY: case MK_WEATHER: return 2;
        case MK_TRAIL: return -1;
        default: return 1;
    }
}
#include "play_moves.inc"

static bool castMove(int b) {
    MoveInst& m = gMoves[b];
    const MoveDef& d = MOVES[m.id]; const float* v = m.v;
    float dmg = v[K_DMG] * atkBase(d);
    if (v[K_LOWHP] > 0) dmg *= 1 + (v[K_LOWHP] - 1) * (1 - P.hp / fmaxf(1, P.maxHp));
    if (v[K_FULLHP] > 0) dmg *= v[K_FULLHP] + (1 - v[K_FULLHP]) * P.hp / fmaxf(1, P.maxHp);
    if (v[K_COMBO] > 0 && (P.castN[b] + 1) % (int)v[K_COMBO] == 0) dmg *= fmaxf(1, v[K_COMBOK]);
    float ca = cosf(P.aim), sa = sinf(P.aim);
    u32 rgb = TYPE_RGB[d.type];
    float cx = P.x, cy = P.y - 8;
    switch (d.kind) {
        case MK_COUNTER: case MK_DIVE: case MK_FIELD: case MK_GEYSER:
        case MK_HAMMER: case MK_HITRUN: case MK_MARK: case MK_TERRAIN:
            return modernCast(b);
        case MK_PROJECTILE: case MK_HOMING: case MK_BOUNCE: {
            int n = (int)fmaxf(1, v[K_COUNT]); float spread = v[K_SPREAD];
            for (int i = 0; i < n; i++) {
                float off = n == 1 ? 0 : ((float)i / (n - 1) - 0.5f) * spread * n;
                Shot* s = newShot(); if (!s) break;
                float a = P.aim + off + frange(-0.03f, 0.03f);
                fillShot(s, m, cx + cosf(a) * 4, cy + sinf(a) * 4, a, v[K_SPEED], dmg, v[K_LIFE]);
            }
            fxFlash(cx + ca * 10, cy + sa * 10, 9, rgb, 0.12f);
            sfxPlay(SFX_SHOOT);
            break;
        }
        case MK_NOVA: {
            int n = (int)fmaxf(3, v[K_COUNT]);
            for (int i = 0; i < n; i++) {
                Shot* s = newShot(); if (!s) break;
                float a = (float)i / n * 6.283f + frange(-0.06f, 0.06f);
                fillShot(s, m, cx, cy, a, v[K_SPEED], dmg, v[K_LIFE]);
            }
            fxRing(cx, cy, 8, 46, rgb, 0.3f, 4);
            sfxPlay(SFX_BOOM);
            break;
        }
        case MK_CONE: {
            int n = (int)fmaxf(2, v[K_COUNT]); float arc = v[K_ARC] > 0 ? v[K_ARC] : 0.9f;
            for (int i = 0; i < n; i++) {
                Shot* s = newShot(); if (!s) break;
                float a = P.aim + ((float)i / (n - 1) - 0.5f) * arc + frange(-0.05f, 0.05f);
                fillShot(s, m, cx + cosf(a) * 5, cy + sinf(a) * 5, a, v[K_SPEED] * frange(0.85f, 1.1f), dmg, v[K_LIFE] * frange(0.85f, 1.05f));
            }
            fxFlash(cx + ca * 12, cy + sa * 12, 12, rgb, 0.14f);
            sfxPlay(SFX_SHOOT);
            break;
        }
        case MK_MELEE: {
            if(v[K_WAKE]>0) {
                Shot* shot=newShot();if(shot) {
                    fillShot(shot,m,P.x+ca*v[K_RADIUS]*.5f,P.y+sa*v[K_RADIUS]*.5f,P.aim,v[K_SPEED],dmg*v[K_WAKE],v[K_LIFE]);
                    shot->pierce=99;shot->knock=0;
                }
            }
            float half = fminf(v[K_ARC], 6.283f) / 2;
            fxArc(cx, cy, v[K_RADIUS], P.aim, half * 2, rgb, 0.22f);
            for (int i = 0; i < MAXE; i++) {
                Enemy& e = gE[i]; if (!e.on) continue;
                float dx = e.x - P.x, dy = e.y - P.y, dist = sqrtf(dx * dx + dy * dy);
                if (dist > v[K_RADIUS] + e.r) continue;
                float da = atan2f(dy, dx) - P.aim;
                while (da > PI_F) da -= 6.283f; while (da < -PI_F) da += 6.283f;
                if (dist > 12 && fabsf(da) > half + e.r / (dist + 1)) continue;
                hitMove(e, dmg, d.type, d.cat, v, dx, dy, m.id);
            }
            breakProps(P.x + ca * v[K_RADIUS] * 0.5f, P.y + sa * v[K_RADIUS] * 0.5f, v[K_RADIUS] * 0.6f, dmg);
            sfxPlay(SFX_HIT);
            break;
        }
        case MK_BEAM: {
            float len = v[K_RADIUS], w = v[K_WIDTH] > 0 ? v[K_WIDTH] : 20;
            fxBeam(cx, cy, cx + ca * len, cy + sa * len, w, rgb, 0.3f);
            for (int i = 0; i < MAXE; i++) {
                Enemy& e = gE[i]; if (!e.on) continue;
                float px = e.x - P.x, py = e.y - P.y, along = px * ca + py * sa;
                if (along < -e.r || along > len + e.r) continue;
                if (fabsf(-px * sa + py * ca) <= w / 2 + e.r) hitMove(e, dmg, d.type, d.cat, v, ca, sa, m.id);
            }
            breakProps(P.x + ca * len / 2, P.y + sa * len / 2, len / 2, dmg * 0.3f);
            shake(0.12f); sfxPlay(SFX_BEAM);
            break;
        }
        case MK_AURA: {
            fxRing(P.x, P.y, v[K_RADIUS] * 0.5f, v[K_RADIUS], rgb, 0.3f, 3);
            fxFlash(P.x, P.y, v[K_RADIUS], rgb, 0.18f);
            float heal = 0;
            for (int i = 0; i < MAXE; i++) {
                Enemy& e = gE[i]; if (!e.on) continue;
                if (distf(e.x, e.y, P.x, P.y) <= v[K_RADIUS] + e.r) { hitMove(e, dmg, d.type, d.cat, v, e.x - P.x, e.y - P.y, m.id); heal += 0; }
            }
            break;
        }
        case MK_BUFF: {
            int st = d.stat;
            float amt = v[K_AMOUNT], dur = v[K_DUR];
            if (st == ST_ATK || st == ST_PATK || st == ST_SATK) { P.buffAtk = amt; P.buffAtkT = dur; }
            else if (st == ST_SPD) { P.buffSpd = amt; P.buffSpdT = dur; }
            else if (st == ST_DEF) { P.buffDef = amt; P.buffDefT = dur; }
            else if (st == ST_REGEN) healPlayer(P.maxHp * 0.25f);
            fxRing(P.x, P.y, 28, 6, rgb, 0.4f, 3);
            for (int i = 0; i < 3; i++) {
                Fx* f = newFx(FX_BUFF, 0.6f); if (!f) break;
                f->x = P.x + vfrange(-18, 18); f->y = P.y - vfrange(0, 24);
                f->vy = -70; f->r0 = VFX_MOVE[m.id].buff; f->r1 = VFX_MOVE[m.id].pal;
            }
            fxText(P.x, P.y - 30, moveName(m), rgb, 0.45f);
            sfxPlay(SFX_PICK);
            break;
        }
        case MK_BOOMERANG: {
            int n = (int)fmaxf(1, v[K_COUNT]); float spread = v[K_SPREAD] > 0 ? v[K_SPREAD] : 0.5f;
            float out = v[K_RADIUS] / v[K_SPEED];
            for (int i = 0; i < n; i++) {
                Shot* s = newShot(); if (!s) break;
                float a = P.aim + (n == 1 ? 0 : ((float)i / (n - 1) - 0.5f) * spread * fminf((float)n, 3));
                fillShot(s, m, cx, cy, a, v[K_SPEED], dmg, out * 4 + 1.5f);
                s->pierce = 250; s->boom = true; s->boomT = out; s->bsp = v[K_SPEED] * 1.1f; s->r = fmaxf(s->r, 8);
            }
            sfxPlay(SFX_SHOOT);
            break;
        }
        case MK_CHAIN: {
            int cur = gTarget >= 0 && gE[gTarget].on && distf(P.x, P.y, gE[gTarget].x, gE[gTarget].y) <= 280 ? gTarget : nearestEnemy(P.x, P.y, 280);
            if (cur < 0) return false;
            float fx = cx, fy = cy, k = 1;
            int done[12]; int nd = 0;
            int n = (int)fminf(12, fmaxf(1, v[K_COUNT]));
            for (int i = 0; i < n && cur >= 0; i++) {
                Enemy& e = gE[cur]; done[nd++] = e.id;
                float tx = e.x, ty = e.y - 8;
                fxBolt(fx, fy, tx, ty, rgb);
                bool hexed = !strcmp(d.name, "Infortunio") && (e.burn > 0 || e.poison > 0 || e.slow > 0);
                hitMove(e, dmg * k * (hexed ? 1.7f : 1.0f), d.type, d.cat, v, tx - fx, ty - fy, m.id);
                k *= 0.85f; fx = tx; fy = ty;
                cur = nearestEnemy(tx, e.y, v[K_RADIUS] > 0 ? v[K_RADIUS] : 120, done, nd);
            }
            shake(0.05f); sfxPlay(SFX_BEAM);
            break;
        }
        case MK_MINE: {
            int n = (int)fmaxf(1, v[K_COUNT]);
            for (int i = 0; i < n; i++) {
                float a = frand() * 6.283f, dist = n == 1 ? 0 : frange(18, 46);
                Field* f = newField(FD_MINE, m, P.x + cosf(a) * dist, P.y + sinf(a) * dist * 0.8f); if (!f) break;
                f->life = v[K_DUR] > 0 ? v[K_DUR] : 7; f->r = v[K_RADIUS]; f->dmg = dmg; f->next = 0.35f;
            }
            int cnt = 0, lim = 4 + n * 2;
            for (int i = 0; i < MAXF; i++) if (gF[i].on && gF[i].kind == FD_MINE && gF[i].mid == m.id) cnt++;
            for (int i = 0; i < MAXF && cnt > lim; i++) if (gF[i].on && gF[i].kind == FD_MINE && gF[i].mid == m.id) { gF[i].on = false; cnt--; }
            break;
        }
        case MK_METEOR: {
            int n = (int)fmaxf(1, v[K_COUNT]);
            for (int i = 0; i < n; i++) {
                int ei = nearestEnemy(P.x + frange(-60, 60), P.y + frange(-60, 60), 340);
                float x = ei >= 0 ? gE[ei].x + frange(-8, 8) : P.x + frange(-140, 140);
                float y = ei >= 0 ? gE[ei].y + frange(-6, 6) : P.y + frange(-100, 100);
                Field* f = newField(FD_METEOR, m, x, y); if (!f) break;
                f->t = -i * 0.09f; f->life = 0.5f; f->r = v[K_RADIUS]; f->dmg = dmg;
            }
            sfxPlay(SFX_SHOOT);
            break;
        }
        case MK_TURRET: {
            float a = P.aim + PI_F + frange(-0.6f, 0.6f);
            Field* f = newField(FD_TURRET, m, P.x + cosf(a) * 26, P.y + sinf(a) * 20); if (!f) break;
            f->life = v[K_DUR] > 0 ? v[K_DUR] : 6; f->next = 0.3f; f->dmg = dmg;
            int cnt = 0, lim = (int)fmaxf(1, v[K_COUNT]);
            for (int i = 0; i < MAXF; i++) if (gF[i].on && gF[i].kind == FD_TURRET && gF[i].mid == m.id) cnt++;
            for (int i = 0; i < MAXF && cnt > lim; i++) if (gF[i].on && gF[i].kind == FD_TURRET && gF[i].mid == m.id && &gF[i] != f) { gF[i].on = false; cnt--; }
            fxRing(P.x, P.y, 4, 30, rgb, 0.3f, 2);
            break;
        }
        case MK_DASH: {
            float sx = P.x, sy = P.y, len = 0;
            for (float dd = 8; dd <= v[K_RADIUS]; dd += 8) {
                float tx = sx + ca * dd, ty = sy + sa * dd;
                float px = tx, py = ty; pushOut(px, py, 7);
                if (fabsf(px - tx) > 0.5f || fabsf(py - ty) > 0.5f) break;
                len = dd;
            }
            P.x = sx + ca * len; P.y = sy + sa * len; P.invuln = fmaxf(P.invuln, 0.3f);
            fxBeam(sx, sy - 8, P.x, P.y - 8, 18, rgb, 0.3f);
            fxArc(P.x, P.y - 8, 34, P.aim, 2.2f, rgb, 0.2f);
            float w = v[K_WIDTH] > 0 ? v[K_WIDTH] : 34;
            for (int i = 0; i < MAXE; i++) {
                Enemy& e = gE[i]; if (!e.on) continue;
                float lim = w / 2 + e.r;
                if (segDist2(sx, sy, P.x, P.y, e.x, e.y) <= lim * lim) hitMove(e, dmg, d.type, d.cat, v, ca, sa, m.id);
            }
            shake(0.12f); sfxPlay(SFX_HIT);
            break;
        }
        case MK_TRAIL: {
            for (int i = 0; i < MAXF; i++)
                if (gF[i].on && gF[i].kind == FD_PATCH && gF[i].mid == m.id && gF[i].t < 1 && distf(gF[i].x, gF[i].y, P.x, P.y) < v[K_RADIUS] * 0.9f) return true;
            Field* f = newField(FD_PATCH, m, P.x, P.y); if (!f) break;
            f->life = v[K_DUR] > 0 ? v[K_DUR] : 3; f->r = v[K_RADIUS]; f->dmg = dmg; f->next = 0;
            int cnt = 0;
            for (int i = 0; i < MAXF; i++) if (gF[i].on && gF[i].kind == FD_PATCH) cnt++;
            for (int i = 0; i < MAXF && cnt > 20; i++) if (gF[i].on && gF[i].kind == FD_PATCH && &gF[i] != f) { gF[i].on = false; cnt--; }
            break;
        }
        case MK_CHARGE: {
            Field* f = newField(FD_CHARGE, m, P.x, P.y); if (!f) break;
            f->life = v[K_CHARGE] > 0 ? v[K_CHARGE] : 0.75f; f->dmg = dmg; f->ca = ca; f->sa = sa;
            fxRing(P.x, P.y - 8, 60, 10, rgb, f->life, 3);
            break;
        }
        case MK_SPIN: {
            Field* f = newField(FD_SPIN, m, P.x, P.y); if (!f) break;
            f->n = (int)fmaxf(1, v[K_COUNT]); f->a = P.aim; f->dmg = dmg; f->r = v[K_RADIUS];
            break;
        }
        case MK_QUAKE: {
            Field* f = newField(FD_QUAKE, m, P.x, P.y); if (!f) break;
            f->ca = ca; f->sa = sa; f->n = (int)fmaxf(1, v[K_COUNT]); f->dmg = dmg; f->r = v[K_RADIUS];
            shake(0.1f); sfxPlay(SFX_BOOM);
            break;
        }
        case MK_VORTEX: {
            int ei = gTarget >= 0 ? gTarget : -1;
            float x = ei >= 0 ? gE[ei].x : P.x + ca * 120, y = ei >= 0 ? gE[ei].y : P.y + sa * 100;
            Field* f = newField(FD_VORTEX, m, x, y); if (!f) break;
            f->life = v[K_DUR] > 0 ? v[K_DUR] : 2.6f; f->r = v[K_RADIUS]; f->dmg = dmg; f->next = 0.15f; f->a = v[K_PULL] > 0 ? v[K_PULL] : 140;
            fxRing(x, y, v[K_RADIUS], 6, rgb, 0.4f, 3);
            int cnt = 0;
            for (int i = 0; i < MAXF; i++) if (gF[i].on && gF[i].kind == FD_VORTEX && gF[i].mid == m.id) cnt++;
            for (int i = 0; i < MAXF && cnt > 2; i++) if (gF[i].on && gF[i].kind == FD_VORTEX && gF[i].mid == m.id && &gF[i] != f) { gF[i].on = false; cnt--; }
            break;
        }
        case MK_SHOVE: {
            fxRing(P.x, P.y, 10, v[K_RADIUS], rgb, 0.35f, 5);
            fxBurst(P.x, P.y - 8, rgb, 8, 140);
            for (int i = 0; i < MAXE; i++) {
                Enemy& e = gE[i]; if (!e.on) continue;
                if (distf(e.x, e.y, P.x, P.y) <= v[K_RADIUS] + e.r) hitMove(e, dmg, d.type, d.cat, v, e.x - P.x, e.y - P.y, m.id, v[K_KNOCK] > 0 ? v[K_KNOCK] : 300);
            }
            breakProps(P.x, P.y, v[K_RADIUS], dmg);
            shake(0.1f); sfxPlay(SFX_BOOM);
            break;
        }
        case MK_STUN: {
            int ei = gTarget;
            if (ei < 0) return false;
            Field* f = newField(FD_STUN, m, gE[ei].x, gE[ei].y); if (!f) break;
            f->life = 0.45f; f->r = v[K_RADIUS]; f->dmg = dmg;
            break;
        }
        case MK_TREMOR: {
            Field* f = newField(FD_TREMOR, m, P.x, P.y); if (!f) break;
            f->life = 0.55f; f->r = v[K_RADIUS]; f->dmg = dmg;
            shake(0.4f); sfxPlay(SFX_BOOM); break;
        }
        case MK_WAVE: {
            Field* f = newField(FD_WAVE, m, P.x - ca * 50, P.y - sa * 50); if (!f) break;
            f->life = (v[K_RADIUS] + 50) / fmaxf(1, v[K_SPEED]);
            f->r = v[K_WIDTH] * 0.5f; f->dmg = dmg; f->ca = ca; f->sa = sa;
            sfxPlay(SFX_BEAM); break;
        }
        case MK_CROSS: {
            if (gTarget < 0) return false;
            Field* f = newField(FD_CROSS, m, gE[gTarget].x, gE[gTarget].y); if (!f) break;
            f->life = 0.3f; f->r = v[K_RADIUS]; f->a = v[K_WIDTH]; f->dmg = dmg;
            break;
        }
        case MK_STORM: {
            int n = (int)fmaxf(1, v[K_COUNT]);
            for (int i = 0; i < n; i++) {
                int ei = nearestEnemy(P.x + frange(-130, 130), P.y + frange(-100, 100), 460);
                if (ei < 0) break;
                Field* f = newField(FD_METEOR, m, gE[ei].x + frange(-12, 12), gE[ei].y + frange(-8, 8)); if (!f) break;
                f->t = -i * 0.09f; f->life = 0.32f; f->r = v[K_RADIUS]; f->dmg = dmg;
            }
            sfxPlay(SFX_BEAM); break;
        }
        case MK_PUNCH: {
            Field* f = newField(FD_PUNCH, m, P.x, P.y); if (!f) break;
            f->n = (int)fmaxf(1, v[K_COUNT]); f->dmg = dmg; f->r = v[K_RADIUS]; f->ca = ca; f->sa = sa;
            break;
        }
        case MK_SCISSOR: {
            for (float off : {-0.45f, 0.45f}) {
                float a = P.aim + off, half = v[K_ARC] * 0.5f;
                fxArc(P.x, P.y - 8, v[K_RADIUS], a, v[K_ARC], rgb, 0.22f);
                for (int i = 0; i < MAXE; i++) {
                    Enemy& e = gE[i]; if (!e.on) continue;
                    float dd = distf(e.x, e.y, P.x, P.y);
                    if (dd > v[K_RADIUS] + e.r) continue;
                    float da = atan2f(e.y - P.y, e.x - P.x) - a;
                    while (da > PI_F) da -= 6.283f; while (da < -PI_F) da += 6.283f;
                    if (fabsf(da) <= half + e.r / (dd + 1)) hitMove(e, dmg, d.type, d.cat, v, e.x - P.x, e.y - P.y, m.id);
                }
            }
            breakProps(P.x + ca * v[K_RADIUS] * 0.5f, P.y + sa * v[K_RADIUS] * 0.5f, v[K_RADIUS], dmg);
            sfxPlay(SFX_HIT); break;
        }
        case MK_BLITZ: {
            int seen[12], ns = 0, n = (int)fminf(12, fmaxf(1, v[K_COUNT]));
            for (int i = 0; i < n; i++) {
                int ei = nearestEnemy(P.x, P.y, v[K_RADIUS], seen, ns);
                if (ei < 0) break;
                Enemy& e = gE[ei]; seen[ns++] = e.id;
                float ox = P.x, oy = P.y;
                P.x = e.x - ca * (e.r + 12); P.y = e.y - sa * (e.r + 12); pushOut(P.x, P.y, 7);
                fxBeam(ox, oy - 8, P.x, P.y - 8, 12, rgb, 0.15f);
                hitMove(e, dmg, d.type, d.cat, v, e.x - ox, e.y - oy, m.id);
            }
            P.invuln = fmaxf(P.invuln, 0.4f); sfxPlay(SFX_HIT); break;
        }
        case MK_LEAP: {
            if (gTarget < 0) return false;
            float ox = P.x, oy = P.y; P.x = gE[gTarget].x; P.y = gE[gTarget].y; pushOut(P.x, P.y, 7);
            P.invuln = fmaxf(P.invuln, 0.45f);
            float power = playHeldCount()==0 && v[K_NOITEM] > 0 ? v[K_NOITEM] : 1;
            fxBeam(ox, oy - 8, P.x, P.y - 8, 12, rgb, 0.25f);
            fxRing(P.x, P.y, 6, v[K_RADIUS], rgb, 0.35f, 4);
            for (int i = 0; i < MAXE; i++) if (gE[i].on && distf(P.x, P.y, gE[i].x, gE[i].y) <= v[K_RADIUS] + gE[i].r)
                hitMove(gE[i], dmg * power, d.type, d.cat, v, gE[i].x - P.x, gE[i].y - P.y, m.id);
            breakProps(P.x, P.y, v[K_RADIUS], dmg); sfxPlay(SFX_HIT); break;
        }
        case MK_GUARD:
            P.invuln = fmaxf(P.invuln, v[K_DUR]);
            fxRing(P.x, P.y - 8, 30, 8, rgb, 0.3f, 3); sfxPlay(SFX_PICK); break;
        case MK_REST:
            if (P.hp >= P.maxHp * 0.98f) return false;
            healPlayer(P.maxHp * v[K_AMOUNT]); P.restT = v[K_DUR];
            fxRing(P.x, P.y - 8, 6, 60, rgb, 0.5f, 3); sfxPlay(SFX_PICK); break;
        case MK_SCREEN: {
            int cat = v[K_SHIELD] >= 1 ? 1 : 0;
            P.screenT[cat] = v[K_DUR]; P.screenK[cat] = v[K_AMOUNT];
            fxRing(P.x, P.y - 8, 10, 45, rgb, 0.4f, 3); sfxPlay(SFX_PICK); break;
        }
        case MK_DECOY: {
            int n = (int)fmaxf(1, v[K_COUNT]);
            for (int i = 0; i < n; i++) {
                float a = P.aim + PI_F + (i - (n - 1) * 0.5f) * 0.9f;
                Field* f = newField(FD_DECOY, m, P.x + cosf(a) * 50, P.y + sinf(a) * 40); if (!f) break;
                f->life = v[K_DUR]; f->r = v[K_RADIUS];
                fxBurst(f->x, f->y - 8, 0xe8fbff, 8, 90);
            }
            break;
        }
        case MK_BOOM:
            P.hp = fmaxf(1, P.hp * (1 - v[K_COST]));
            fxRing(P.x, P.y, 8, v[K_RADIUS], rgb, 0.35f, 6);
            fxBurst(P.x, P.y - 8, rgb, 30, 260);
            for (int i = 0; i < MAXE; i++) if (gE[i].on && distf(P.x, P.y, gE[i].x, gE[i].y) <= v[K_RADIUS] + gE[i].r)
                hitMove(gE[i], dmg, d.type, d.cat, v, gE[i].x - P.x, gE[i].y - P.y, m.id);
            breakProps(P.x, P.y, v[K_RADIUS], dmg); shake(1); sfxPlay(SFX_BOOM); break;
        case MK_WEATHER: {
            int k = (int)v[K_WX];
            if (k < 1 || k > 5) break;
            gWx = k; gWxT = 0; gWxDur = v[K_DUR];
            fxRing(P.x, P.y - 8, 8, 70, rgb, 0.5f, 3); sfxPlay(SFX_PICK); break;
        }
        default: break;
    }
    return true;
}

static void breakProp(int tx, int ty, int kind) {
    if (gNBroken < 512) { gBroken[gNBroken][0] = (u8)(tx & 255); gBroken[gNBroken][1] = (u8)(ty & 255); gNBroken++; }
    float x, y; propPos(tx, ty, &x, &y);
    fxBurst(x, y - 8, kind == PR_ROCK ? 0x9a9488 : 0xf2c443, kind == PR_BIG ? 30 : 12, 130);
    if (kind == PR_ROCK) {
        float r = frand();
        if (r < 0.4f) dropPick(0, x, y, 6);
        if (r > 0.75f) dropPick(1, x + 6, y, 2);
        if (r > 0.94f) dropPick(2, x - 6, y, 1);
    } else if (kind == PR_PUMPKIN) {
        fxBurst(x, y - 8, 0xff8a1f, 10, 110);
        dropPick(0, x, y, 8);
        if (frand() < 0.5f) { dropPick(1, x - 6, y, 2); dropPick(1, x + 6, y, 2); }
        if (takeCandy(1)) dropPick(8, x, y - 8, 1);
    } else if (kind == PR_CHEST) {
        gChests++;
        int n = 4 + rnd() % 4;
        for (int i = 0; i < n; i++) dropPick(1, x + frange(-14, 14), y + frange(-10, 10), 3);
        dropPick(frand() < 0.5f ? 2 : 4, x, y, 1);
        if (frand() < 0.08f) dropPick(5, x + 12, y - 8, (float)itemRoll());
        orbDrop(x - 10, y - 6, 0.35f);
        dropPick(0, x, y, 20);
        fxRing(x, y - 8, 6, 46, 0xf2c443, 0.45f, 4);
    } else if (kind == PR_BIG) {
        gChests++;
        for (int i = 0; i < 9; i++) dropPick(1, x + frange(-22, 22), y + frange(-14, 14), 4);
        int tk = 1 + rnd() % 3;
        for (int i = 0; i < tk; i++) dropPick(3, x + frange(-16, 16), y + frange(-10, 10), 1);
        if (frand() < 0.15f) dropPick(3, x, y - 10, 10);
        if (frand() < 0.5f) dropPick(5, x + 14, y - 10, (float)itemRoll());
        dropPick(9,x,y-14,treatRoll());
        orbDrop(x - 14, y - 8, 0.6f);
        dropPick(0, x, y, xpFor(P.level));
        fxRing(x, y - 8, 6, 80, 0xf2c443, 0.6f, 5);
        shake(0.3f);
    }
    sfxPlay(SFX_BOOM);
}
static void breakProps(float x, float y, float r, float dmg) {
    (void)dmg;
    int tx0 = (int)floorf((x - r) / TS), tx1 = (int)floorf((x + r) / TS), ty0 = (int)floorf((y - r) / TS), ty1 = (int)floorf((y + r) / TS);
    for (int ty = ty0; ty <= ty1; ty++)
        for (int tx = tx0; tx <= tx1; tx++) {
            int k = propAt(tx, ty, nullptr);
            if (!breakable(k)) continue;
            float px, py; propPos(tx, ty, &px, &py);
            if (distf(x, y, px, py) <= r + propR(k)) breakProp(tx, ty, k);
        }
}

// ---------------------------------------------------------------- hazards y disparos enemigos
static Haz* newHaz() { for (int i = 0; i < MAXH; i++) if (!gH[i].on) { memset(&gH[i], 0, sizeof gH[i]); gH[i].on = true;gH[i].type=gDamageSource.type;gH[i].cat=gDamageSource.category;gH[i].source=gDamageSource.species; gH[i].tru = gHazTru; return &gH[i]; } return nullptr; }
static void hazCircle(float x, float y, float r, float delay, float dmg, u32 col,bool bomber=false) {
    Haz* h = newHaz(); if (!h) return;h->bomber=bomber; h->x = x; h->y = y; h->r = r; h->delay = delay; h->dmg = dmg; h->col = col; h->post = 0.2f;
}
static void hazLine(float x, float y, float ang, float len, float w, float delay, float dmg, u32 col) {
    Haz* h = newHaz(); if (!h) return; h->line = true; h->x = x; h->y = y; h->ang = ang; h->len = len; h->w = w; h->delay = delay; h->dmg = dmg; h->col = col; h->post = 0.3f;
}
static void eshot(float x, float y, float a, float sp, float dmg, u32 col, float r = 5) {
    for (int i = 0; i < MAXES; i++) if (!gES[i].on) { gES[i] = {(signed char)gDamageSource.type,(signed char)gDamageSource.category,(short)gDamageSource.species,true, x, y, cosf(a) * sp, sinf(a) * sp, 3.0f, dmg, r, col}; return; }
}

static void hurtPlayer(float dmg, int cat, int srcDi, bool tru = false,int attackType=-1) {
    if (P.invuln > 0 || P.hp <= 0) return;
    int species=DEX_NUM[P.di];
    if(!P.formBroken&&!P.powerOn&&(species==778||species==875)) {P.formBroken=true;P.invuln=.6f;fxRing(P.x,P.y-8,6,50,0xe8f4ff,.4f,4);return;}

    float g = cat>=0&&!tru ? guardMul(cat == 1 ? gCur->ms.sd : gCur->ms.df) : 1;
    if(!tru&&gCur->abil>=0){const AbilE& a=ABIL[gCur->abil];
      if(AbilityRules::absorbs(a,attackType)){healPlayer(P.maxHp*.03f);P.invuln=.3f;return;}
      if(frand()<AbilityRules::dodge(a,gWx)){P.invuln=.3f;return;}
      int ext=a.ext;
      if((ext==AX_TANGLED_FEET&&P.slowT>0&&frand()<.2f)||(ext==AX_MAGIC_BOUNCE&&cat==1&&frand()<.1f)){P.invuln=.3f;return;}
      if(ext==AX_MAGIC_BOUNCE&&cat==1)g*=.85f;
      if(ext==AX_WATER_VEIL&&attackType==1)g*=.5f;
      if(ext==AX_LEAF_GUARD&&gWx==1)g*=.85f;
      if(ext==AX_STANCE_CHANGE&&((int)(gTime/8)%2))g*=.8f;
      if(ext==AX_MOODY&&P.abilityMood==3)g*=.9f;
      float effectiveness=attackType>=0?typeMult(attackType,pdex().t1,pdex().t2):1;
      g*=AbilityRules::incoming(a,attackType,cat,P.hp/fmaxf(1,P.maxHp),effectiveness);
    }
    float red = tru ? 0 : clampf(P.dmgReduce + P.itemReduce + P.gainAmt[4] + (P.buffDefT > 0 ? P.buffDef : 0)
                                   + (cat >= 0 && cat < 2 && P.screenT[cat] > 0 ? P.screenK[cat] : 0), 0, 0.8f);
    if (P.mega >= 0 && srcDi >= 0 && !tru) {
        const MegaDef& mega = MEGAS[P.mega]; const DexE& base = DEX[P.di];
        g *= cat == 1 ? guardMul(mega.sd) / guardMul(base.sd) : guardMul(mega.df) / guardMul(base.df);
    }
    if(P.powerOn&&P.power==3&&P.powerType<18&&attackType>=0&&!tru)g*=typeMult(attackType,P.powerType,255);
    float d = dmg * g * (1 - red)*(tru?DIFFICULTY[gDifficulty].damage:1);
    if(!tru)d=fminf(d,P.maxHp*(gDifficulty==0?.25f:gDifficulty==1?.3f:.33f));
    for (int i = 0; i < MAXF; i++) if (gF[i].on && gF[i].own == gCi && gF[i].kind == FD_MODERN && MOVES[gF[i].mid].kind == MK_COUNTER) gF[i].a += fminf(d, P.hp);
    if(!tru){int ext=abilityExt();
      if((ext==AX_WEAK_ARMOR&&cat==0)||ext==AX_STEADFAST||(ext==AX_RATTLED&&(attackType==11||attackType==13||attackType==15))){float boost=ext==AX_RATTLED?.25f:ext==AX_WEAK_ARMOR?.2f:fminf(.2f,P.buffSpd+.1f);P.buffSpd=fmaxf(P.buffSpd,boost);P.buffSpdT=fmaxf(P.buffSpdT,ext==AX_RATTLED?4:3);}
      if(ext==AX_PICKPOCKET&&frand()<.12f)dropPick(1,P.x,P.y,2);
    }
    P.hp -= d; P.invuln = 0.55f; P.flash = 0.2f;
    char b[12]; snprintf(b, sizeof b, "-%d", (int)(d + 0.5f));
    fxText(P.x, P.y - 28, b, 0xff6060, 0.55f);
    shake(0.2f);
    sfxPlay(SFX_HURT);
    if(P.hp<=0&&!tru&&gCur->abil>=0&&AbilityRules::sturdy(ABIL[gCur->abil])&&gTime-P.abilitySashT>=90){P.abilitySashT=gTime;P.hp=1;P.invuln=1.2f;return;}
    if (P.hp <= 0 && hasItem(3) && gTime - gSashT > 60) {
        gSashT = gTime; P.hp = 1; P.invuln = 1.2f;
        fxText(P.x, P.y - 40, "¡Banda Focus!", 0xff9a3d, 0.7f);
        fxRing(P.x, P.y - 8, 6, 70, 0xff9a3d, 0.5f, 4);
        return;
    }
    if(P.hp<=0&&gChaseActive){P.hp=0;gChaseReset=.01f;return;}
    if (P.hp <= 0) {
        if (gArena && !gJ) {
            P.hp = 1; P.invuln = 99; gCur->adead = true;
            bool all = true; for (int i = 0; i < gNP; i++) if (!gC[i].adead) all = false;
            if (all) gArenaDead = true;
            return;
        }
        P.hp = 0;
        if (gNP > 1) {
            gCur->dead = true;
            fxRing(P.x, P.y - 8, 8, 50, 0xff6060, 0.5f, 4);
            if (gC[0].dead && gC[1].dead) { gPS = PS_OVER; sfxPlay(SFX_OVER); }
            return;
        }
        gPS = PS_OVER; sfxPlay(SFX_OVER);
    }
}
static int enemyCat(const Enemy& e) { return DEX[e.di].sa > DEX[e.di].pa ? 1 : 0; }

static int nearPlayer(float x, float y) {
    int b = -1; float bd = 1e18f;
    for (int i = 0; i < gNP; i++) {
        if (gC[i].dead) continue;
        float dx = gC[i].p.x - x, dy = gC[i].p.y - y, d = dx * dx + dy * dy;
        if (d < bd) { bd = d; b = i; }
    }
    return b < 0 ? 0 : b;
}

static void updateHazards(float dt) {
    for (int i = 0; i < MAXH; i++) {
        Haz& h = gH[i]; if (!h.on) continue;
        h.t += dt;
        if (!h.fired && h.t >= h.delay) {
            h.fired = true;
            if (h.line) {
                float ca = cosf(h.ang), sa = sinf(h.ang);
                for (int pi = 0; pi < gNP; pi++) {
                    if (gC[pi].dead) continue;
                    Sc sc(pi);
                    float px = P.x - h.x, py = P.y - 8 - h.y, along = px * ca + py * sa;
                    if (along > 0 && along < h.len && fabsf(-px * sa + py * ca) < h.w / 2 + 6) hurtPlayer(h.dmg*(hasItem(18)?.7f:1), h.cat,h.source,h.tru,h.type);
                }
                fxBeam(h.x, h.y, h.x + ca * h.len, h.y + sa * h.len, h.w, h.col, 0.3f);
            } else {
                for (int pi = 0; pi < gNP; pi++) {
                    if (gC[pi].dead) continue;
                    Sc sc(pi);if(h.bomber&&abilityExt()==AX_DAMP)continue;
                    if (distf(P.x, P.y, h.x, h.y) < h.r + 6) hurtPlayer(h.dmg*(hasItem(18)?.7f:1), h.cat,h.source,h.tru,h.type);
                }
                fxRing(h.x, h.y, 4, h.r, h.col, 0.3f, 4);
                fxFlash(h.x, h.y, h.r, h.col, 0.2f);
                fxBurst(h.x, h.y - 4, h.col, 6, 100);
            }
            sfxPlay(SFX_BOOM);
        }
        if (h.t >= h.delay + h.post) h.on = false;
    }
    for (int i = 0; i < MAXES; i++) {
        EShot& s = gES[i]; if (!s.on) continue;
        s.x += s.vx * dt; s.y += s.vy * dt; s.life -= dt;
        if (s.life <= 0) { s.on = false; continue; }
        bool hit = false;
        for (int pi = 0; pi < gNP && !hit; pi++) {
            if (gC[pi].dead) continue;
            Sc sc(pi);
            if (distf(s.x, s.y, P.x, P.y - 8) < s.r + 7) { hurtPlayer(s.dmg,s.cat,s.source,false,s.type); hit = true; }
        }
        if (hit) { s.on = false; fxBurst(s.x, s.y, s.col, 4, 60); }
    }
}

// ---------------------------------------------------------------- IA de enemigos
static void moveEnemy(Enemy& e, float dirx, float diry, float spd, float dt) {
    float k = spd * (1 - e.slow) * dt;
    e.x += dirx * k; e.y += diry * k;
}
static void spawnMinions(Enemy& e) {
    if (!e.minion || !sprHas(e.minion)) return;
    int di = dexIndexOf(e.minion); if (di < 0) return;
    int ti = gTierNow;
    Def d = defFor(di, ti); d.beh = B_CHASE; d.hp *= 0.6f;
    for (int k = 0; k < 2; k++) {
        int s = spawnEnemy(d, e.x + frange(-20, 20), e.y + frange(-14, 14), false, false, gTime);
        if (s >= 0) gE[s].xp *= 0.3f;
    }
    fxRing(e.x, e.y - 8, 6, 36, 0xd8d060, 0.4f, 3);
}

static void quadLine(float,float,float,float,float,u32,float);
static void ringDraw(float,float,float,float,u32,float);
static void circle(float,float,float,u32,float);
#include "play_eterna.inc"

#include "play_rift.inc"

static void bossAI(Enemy& e, float dt, float dx, float dy, float dist, float ux, float uy) {
    if (e.eterna) {
        eternaAI(e,dt,dx,dy);return;
    }
    if(e.legend){riftBossAI(e,dt,dx,dy,dist,ux,uy);return;}
    const DexE& dp = DEX[e.di];
    u32 col = TYPE_RGB[dp.t1];
    if (!e.binit) { e.binit = true; e.bmodeT = frange(3, 6); e.bcd = 1.0f; e.bside = rnd() & 1; }
    if (!e.fury && e.hp < e.maxHp * 0.5f) {
        e.fury = true;
        char b[64]; snprintf(b, sizeof b, T("¡%s se ha enfurecido!"), pname(e.di)); banner(b, 3.0f);
        fxRing(e.x, e.y - 8, 8, 150, 0xff4030, 0.7f, 6); gShake = fmaxf(gShake, 0.5f); sfxPlay(SFX_BOSS);
    }
    float fm = e.fury ? 0.8f : 1.0f;
    float spd = e.spd * wxSpeed(dp.t1, dp.t2) * (e.fury ? 1.25f : 1.1f);
    float base = e.dmg * 0.8f;
    bool mv = false;
    int t1 = dp.t1;
    int pref = (t1 == 1 || t1 == 8 || t1 == 7 || t1 == 12 || t1 == 4) ? 3 : (t1 == 3 || t1 == 10 || t1 == 14 || t1 == 5 || t1 == 16) ? 4 : (t1 == 17 || t1 == 13 || t1 == 2 || t1 == 9) ? 6 : 5;
    int ranged[4] = {3, 4, 5, 6}, pi = pref - 3;
    int second = ranged[(pi + 1 + e.di % 3) % 4];
    int melee2 = ((e.di * 7 + 3) % 2) ? 1 : 2;
    if (e.bst == 0) {
        e.bmodeT -= dt;
        if (e.bmodeT <= 0) { e.bmode ^= 1; e.bmodeT = frange(4, 9); }
        if (e.bmode == 0) { moveEnemy(e, ux, uy, spd, dt); mv = true; }
        else {
            if (dist > 240) moveEnemy(e, ux, uy, spd, dt);
            else if (dist < 150) moveEnemy(e, -ux, -uy, spd * 0.9f, dt);
            else moveEnemy(e, e.bside ? -uy : uy, e.bside ? ux : -ux, spd * 0.6f, dt);
            mv = true;
        }
        e.bcd -= dt;
        if (e.bcd <= 0 && dist < 470) {
            int a = e.bmode == 0 ? ((rnd() % 100) < 45 ? 0 : melee2) : ((rnd() % 100) < 60 ? pref : second);
            float ang = atan2f(dy, dx);
            e.batk = (u8)a; e.bst = 1;
            switch (a) {
                case 0: e.bt = 0.85f * fm; hazCircle(e.x, e.y, 96 + e.r, e.bt, base * 1.3f, col); break;
                case 1: e.bt = 0.75f * fm; e.bdx = cosf(ang); e.bdy = sinf(ang); hazLine(e.x, e.y - 8, ang, 330, e.r * 2 + 16, e.bt, base * 1.2f, col); break;
                case 2: e.bt = 1.1f * fm; e.bax = P.x; e.bay = P.y; hazCircle(P.x, P.y, 82, e.bt, base * 1.25f, col); break;
                case 3: {
                    e.bt = 0.55f * fm; int n = e.fury ? 6 : 4;
                    for (int i = 0; i < n; i++) hazCircle(P.x + (i ? frange(-90, 90) : 0), P.y + (i ? frange(-70, 70) : 0), 50, 1.05f * fm + i * 0.12f, e.shotDmg * 1.15f, col);
                    break;
                }
                case 4: {
                    e.bt = 0.6f * fm; int n = e.fury ? 5 : 3;
                    for (int i = 0; i < n; i++) hazLine(e.x, e.y - 8, ang + (n == 1 ? 0 : ((float)i / (n - 1) - 0.5f) * 0.9f), 400, 26, 1.0f * fm, e.shotDmg * 1.2f, col);
                    break;
                }
                default: e.bt = 0.5f * fm; break;
            }
        }
    } else if (e.bst == 1) {
        e.bt -= dt;
        if (e.bt <= 0) {
            bool chain = e.fury && frand() < 0.35f;
            e.bcd = chain ? 0.3f : frange(1.3f, 2.0f);
            float ang = atan2f(dy, dx);
            e.bst = 0;
            if (e.batk == 1) { e.bst = 2; e.bt = 0.32f; }
            else if (e.batk == 2) { e.x = e.bax; e.y = e.bay; fxRing(e.x, e.y - 8, 6, 60, col, 0.3f, 4); gShake = fmaxf(gShake, 0.25f); }
            else if (e.batk == 5) { int n = e.fury ? 9 : 7; for (int i = 0; i < n; i++) eshot(e.x, e.y - 12, ang + ((float)i / (n - 1) - 0.5f) * 0.9f, 150, e.shotDmg, col, 6); }
            else if (e.batk == 6) { int n = e.fury ? 18 : 14; for (int i = 0; i < n; i++) eshot(e.x, e.y - 12, i * 6.2832f / n, 120, e.shotDmg, col, 6); }
        }
    } else {
        e.bt -= dt; mv = true;
        moveEnemy(e, e.bdx, e.bdy, 330 / 0.32f, dt);
        if (e.bt <= 0) e.bst = 0;
    }
    e.moving = mv;
    if (fabsf(ux) > fabsf(uy)) e.dir = ux > 0 ? 1 : 3; else e.dir = uy > 0 ? 0 : 2;
}
static bool giftThiefStep(Enemy& e,float dt);
static void enemyAI(Enemy& e, float dt) {
    if(gChaseActive&&gChaseSlot>=0&&&e==&gE[gChaseSlot])return;
    DamageSourceScope damageSource(gDamageSource,DEX[e.di].t1,enemyCat(e),e.di);
    if(e.beh==98){giftThiefStep(e,dt);return;}
    if (e.ecore) {
        Enemy* boss = nullptr;
        for (int i = 0; i < MAXE; i++) if (gE[i].on && gE[i].eterna) { boss = &gE[i]; break; }
        if (!boss) { e.on = false; return; }
        float a = fmaxf(0,gEt.wallT) * (6.283185f/26) + e.coreSlot * PI_F * 0.5f + PI_F * 0.25f;
        e.x = boss->x + (e.coreSlot == 4 ? 0 : cosf(a) * 240);
        e.y = boss->y + (e.coreSlot == 4 ? -70 : sinf(a) * 192);
        e.kx = e.ky = 0; e.moving = false;
        return;
    }
    float dx = P.x - e.x, dy = P.y - e.y;
    if (!e.boss && e.beh != B_THIEF&&e.beh!=98) {
        float best = dx * dx + dy * dy;
        for (int k = 0; k < MAXF; k++) {
            const Field& f = gF[k]; if (!f.on || f.kind != FD_DECOY) continue;
            float ax = f.x - e.x, ay = f.y - e.y, dd = ax * ax + ay * ay;
            if (dd < f.r * f.r && dd < best) { best = dd; dx = ax; dy = ay; }
        }
    }
    float dist = sqrtf(dx * dx + dy * dy);
    float ux = dist > 0.01f ? dx / dist : 0, uy = dist > 0.01f ? dy / dist : 0;
    float spd = e.spd * wxSpeed(DEX[e.di].t1, DEX[e.di].t2);
    e.t += dt;
    if (e.stun > 0) { e.moving = false; return; }
    if (e.beh == B_THIEF) {
        float a = atan2f(-dy, -dx) + sinf(e.t * 2.2f) * 0.7f;
        float ax = cosf(a), ay = sinf(a);
        moveEnemy(e, ax, ay, dist < 300 ? e.spd : e.spd * 0.35f, dt);
        e.moving = true;
        if (fabsf(ax) > fabsf(ay)) e.dir = ax > 0 ? 1 : 3; else e.dir = ay > 0 ? 0 : 2;
        if (e.t > 15) {
            e.on = false;
            fxBurst(e.x, e.y - 8, 0xffd23f, 10, 110);
            char b[48]; snprintf(b, sizeof b, T("¡%s se ha escapado!"), pname(e.di)); banner(b);
        }
        return;
    }
    if (e.boss && !e.judge) { bossAI(e, dt, dx, dy, dist, ux, uy); return; }
    bool mv = true;
    switch (e.beh) {
        case B_CHASE: case B_TANK: moveEnemy(e, ux, uy, spd, dt); break;
        case B_RUNNER: {
            float tx = P.x + P.vx * 0.7f - e.x, ty = P.y + P.vy * 0.7f - e.y, l = sqrtf(tx * tx + ty * ty);
            if (l > 0.01f) moveEnemy(e, tx / l, ty / l, spd, dt);
            break;
        }
        case B_CHARGER: {
            if (e.st == 0) { moveEnemy(e, ux, uy, spd, dt); if (dist < 170 && dist > 60 && e.t > 2.2f) { e.st = 1; e.t = 0; e.tx = ux; e.ty = uy; } }
            else if (e.st == 1) { mv = false; e.tx = ux; e.ty = uy; if (e.t > 0.75f) { e.st = 2; e.t = 0; } }
            else if (e.st == 2) { moveEnemy(e, e.tx, e.ty, spd * 3.6f, dt); if (e.t > 0.5f) { e.st = 3; e.t = 0; } }
            else { mv = false; if (e.t > 0.7f) { e.st = 0; e.t = 0; } }
            break;
        }
        case B_RANGED: case B_FAN: {
            if (dist > e.range * 0.9f) moveEnemy(e, ux, uy, spd, dt);
            else if (dist < e.range * 0.6f) moveEnemy(e, -ux, -uy, spd * 0.8f, dt);
            else { moveEnemy(e, -uy, ux, spd * 0.5f, dt); }
            e.t2 -= dt;
            if (e.t2 <= 0 && dist < e.range + 70) {
                e.t2 = e.shotCd * frange(0.9f, 1.15f);
                float a = atan2f(dy, dx);
                int n = e.beh == B_FAN ? e.fanN : 1;
                for (int i = 0; i < n; i++) eshot(e.x, e.y - 8, a + (n == 1 ? 0 : ((float)i / (n - 1) - 0.5f) * 0.32f * n), 130, e.shotDmg, TYPE_RGB[DEX[e.di].t1]);
            }
            break;
        }
        case B_BEAMER: {
            if (e.st == 0) {
                if (dist > e.range) moveEnemy(e, ux, uy, spd, dt); else if (dist < e.range * 0.6f) moveEnemy(e, -ux, -uy, spd * 0.8f, dt);
                e.t2 -= dt;
                if (e.t2 <= 0 && dist < e.range + 60) { e.t2 = e.shotCd; e.st = 1; e.t = 0; hazLine(e.x, e.y - 8, atan2f(dy, dx), 340, 22, 0.95f, e.shotDmg * 1.6f, TYPE_RGB[DEX[e.di].t1]); }
            } else { mv = false; if (e.t > 1.2f) e.st = 0; }
            break;
        }
        case B_ZONER: {
            if (dist > e.range * 0.8f) moveEnemy(e, ux, uy, spd, dt); else if (dist < e.range * 0.45f) moveEnemy(e, -ux, -uy, spd * 0.7f, dt);
            e.t2 -= dt;
            if (e.t2 <= 0 && dist < e.range + 100) {
                e.t2 = e.shotCd;
                for (int i = 0; i < e.zones; i++) hazCircle(P.x + (i ? frange(-60, 60) : 0), P.y + (i ? frange(-45, 45) : 0), 38, 1.0f, e.shotDmg * 1.5f, TYPE_RGB[DEX[e.di].t1]);
            }
            break;
        }
        case B_JUMPER: {
            if (e.st == 0) { moveEnemy(e, ux, uy, spd, dt); if (e.t > 3 && dist < 220 && dist > 60) { e.st = 1; e.t = 0; e.tx = P.x; e.ty = P.y; hazCircle(e.tx, e.ty, 34, 0.7f, e.dmg * 1.3f, 0xffd070); } }
            else { mv = false; if (e.t > 0.7f) { e.x = e.tx; e.y = e.ty; e.st = 0; e.t = 0; } }
            break;
        }
        case B_BOMBER: {
            if (e.st == 0) { moveEnemy(e, ux, uy, spd, dt); if (dist < 36) { e.st = 1; e.t = 0; } }
            else {
                mv = false;
                if (e.t > 0.55f) { hazCircle(e.x, e.y, 58, 0.01f, e.dmg * 1.5f, 0xff9a3d,true); killEnemy(e); return; }
            }
            break;
        }
        case B_HEALER: case B_SHIELDER: case B_SUMMONER: {
            float want = e.range > 0 ? e.range : 200;
            if (dist > want) moveEnemy(e, ux, uy, spd, dt); else if (dist < want * 0.7f) moveEnemy(e, -ux, -uy, spd * 0.8f, dt); else moveEnemy(e, -uy, ux, spd * 0.4f, dt);
            e.t2 -= dt;
            float cd = e.beh == B_SHIELDER ? 5.0f : e.beh == B_SUMMONER ? 7.0f : 3.5f;
            if (e.t2 <= 0) {
                e.t2 = cd;
                if (e.beh == B_SUMMONER) { int n = 0; for (int i = 0; i < MAXE; i++) if (gE[i].on) n++; if (n < CAPE + 8) spawnMinions(e); }
                else {
                    bool heal = e.beh == B_HEALER;
                    fxRing(e.x, e.y - 8, 8, 90, heal ? 0x60e080 : 0x70b0ff, 0.5f, 3);
                    for (int i = 0; i < MAXE; i++) {
                        Enemy& o = gE[i]; if (!o.on || cloakBlocks(o.x,o.y) || distf(o.x, o.y, e.x, e.y) > 95) continue;
                        if (heal) o.hp = fminf(o.maxHp, o.hp + o.maxHp * 0.2f);
                        else o.shield = fminf(o.maxHp * 0.35f, o.shield + o.maxHp * 0.25f);
                    }
                }
            }
            break;
        }
        default: moveEnemy(e, ux, uy, spd, dt); break;
    }
    e.moving = mv;
    if (fabsf(ux) > fabsf(uy)) e.dir = ux > 0 ? 1 : 3; else e.dir = uy > 0 ? 0 : 2;
    // los jefes añaden ataques con aviso
    if (e.boss) {
        e.hitCd -= 0;
        static float bt; (void)bt;
        e.t2 -= (e.beh == B_RANGED ? 0 : dt);
        if (e.beh != B_RANGED && e.t2 <= 0 && dist < 320) {
            e.t2 = 4.5f;
            int k = rnd() % 3;
            if (k == 0) for (int i = 0; i < 3; i++) hazCircle(P.x + (i ? frange(-70, 70) : 0), P.y + (i ? frange(-50, 50) : 0), 40, 1.0f, e.shotDmg * 1.4f, TYPE_RGB[DEX[e.di].t1]);
            else if (k == 1) { for (int i = 0; i < 8; i++) eshot(e.x, e.y - 12, i * 0.785f, 120, e.shotDmg, TYPE_RGB[DEX[e.di].t1], 6); }
            else hazLine(e.x, e.y - 8, atan2f(dy, dx), 380, 26, 1.0f, e.shotDmg * 1.8f, TYPE_RGB[DEX[e.di].t1]);
        }
    }
}

// ---------------------------------------------------------------- actualización de la partida
static void spawnWave(float dt) {
    int count = 0; bool bossAlive = false;
    for (int i = 0; i < MAXE; i++) if (gE[i].on) { count++; if (gE[i].boss) bossAlive = true; }
    if (gNextBoss < 5 && gTime >= BOSS_SLOTS[gNextBoss].at) {
        float a = frand() * 6.283f;
        int s = spawnEnemy(gBossDef[gNextBoss], P.x + cosf(a) * 230, P.y + sinf(a) * 200, true, false, gTime);
        if (s >= 0) { char b[48]; snprintf(b, sizeof b, T("¡%s salvaje apareció!"), pname(gBossDef[gNextBoss].di)); banner(b, 3.4f); shake(0.8f); sfxPlay(SFX_BOSS); }
        gNextBoss++;
        musicPlay(MUS_BOSS);
    }
    if (!gEternaSpawned && gTime >= 1200 && gTime < WIN_TIME && sprHas(890)) {
        int di = dexIndexOf(890);
        if (di >= 0) {
            Def d = {};
            d.di = di; d.beh = B_CHARGER; d.hp = 24000; d.spd = 75;
            d.dmg = 85; d.shotDmg = 54; d.shotCd = 1.1f; d.range = 300; d.xp = 2400;
            float a = frand() * 6.283f;
            int s = spawnEnemy(d, P.x + cosf(a) * 245, P.y + sinf(a) * 210, true, false, gTime);
            if (s >= 0) {
                gEternaSpawned = true; gEternaFightT = 0;
                gE[s].r = 46; gE[s].eterna = true; gE[s].shiny = false; gE[s].ephase = 1; gE[s].ecast = 3.0f;
                if(!playWeeklyActive())gSave.eternaSeen=ProgressRules::add(gSave.eternaSeen,1);
                eternaBegin(s);
                banner(T("¡Apareció Eternatus Eternamax!"), 4.0f); shake(1.0f);
                musicPlay(MUS_BOSS); sfxPlay(SFX_BOSS);
            }
        }
    }
    float rate = WebBalance::rate(gTime,gNP);
    gSpawnAcc += rate * (bossAlive ? 0.25f : 1) * dt;
    gTierNow = 0; for (int t = 0; t < 6; t++) if (gTime >= TIERS[t].from) gTierNow = t;
    auto spawnOne = [&](float ang) {
        static Def* bag[6 * 8 * 10]; int nb = 0;
        for (int t = 0; t < 6; t++) {
            if (gTime < TIERS[t].from) continue;
            int w = gTime - TIERS[t].from > 260 ? 3 : 10;
            for (int k = 0; k < gNCast[t]; k++) for (int i = 0; i < w && nb < 480; i++) bag[nb++] = &gCast[t][k];
        }
        if (!nb) return;
        Def* d = bag[rnd() % nb];Def horde;
        if(gWorldKind==1&&gHordeCount){horde=defFor(gHordePool[rnd()%gHordeCount],gTierNow);d=&horde;}

        int sup = 0;
        if (isSupport(d->beh)) { for (int i = 0; i < MAXE; i++) if (gE[i].on && gE[i].beh == d->beh) sup++; if (sup >= 3) d = bag[rnd() % nb]; if (sup >= 3 && isSupport(d->beh)) return; }
        for (int tries = 0; tries < 6; tries++) {
            float a = tries ? ang + frange(-0.9f, 0.9f) : ang, dd = 230 + frange(10, 70);
            float x = P.x + cosf(a) * dd, y = P.y + sinf(a) * dd * 0.75f;
            if (liquidTile((int)floorf(x / TS), (int)floorf(y / TS))) continue;
            if (spawnEnemy(*d, x, y, false, count >= CAPE * 0.85f, gTime) >= 0) count++;
            return;
        }
    };
    if (count < CAPE) {
        while (gSpawnAcc >= 1) { gSpawnAcc -= 1; spawnOne(frand() * 6.283f); }
    }
    if (!bossAlive) gSurgeT -= dt;
    if (gSurgeT <= 0) {
        gSurgeT = frange(38, 56);
        float base = frand() * 6.283f;
        int n = (int)((14 + floorf(gTime / 22)) * 0.4f);
        for (int i = 0; i < n && count < CAPE; i++) spawnOne(base + frange(-0.55f, 0.55f));
        banner("¡Marea de Pokémon!", 2.2f);
    }
}

static void updateFields(float dt) {
    for (int i = 0; i < MAXF; i++) {
        Field& f = gF[i]; if (!f.on) continue;
        Sc sc(f.own);
        f.t += dt;
        u32 rgb = TYPE_RGB[f.type];
        const MoveDef& d = MOVES[f.mid];
        switch (f.kind) {
            case FD_MODERN: modernFieldStep(f, dt); break;
            case FD_MINE: {
                bool trig = false;
                if (f.t >= f.next) for (int k = 0; k < MAXE; k++) if (gE[k].on && distf(gE[k].x, gE[k].y, f.x, f.y) < 14 + gE[k].r) { trig = true; break; }
                if (trig || f.t >= f.life) {
                    fxRing(f.x, f.y, 4, f.r, rgb, 0.3f, 4); fxBurst(f.x, f.y - 6, rgb, 10, 150); fxFlash(f.x, f.y, f.r, rgb, 0.15f);
                    blastAt(f, f.r, trig ? 1 : 0.5f); breakProps(f.x, f.y, f.r, f.dmg); sfxPlay(SFX_BOOM); f.on = false;
                }
                break;
            }
            case FD_METEOR:
                if (f.t >= f.life) {
                    fxRing(f.x, f.y, 4, f.r, rgb, 0.35f, 4); fxBurst(f.x, f.y - 6, rgb, 12, 170); fxFlash(f.x, f.y, f.r, rgb, 0.2f);
                    blastAt(f, f.r, 1); breakProps(f.x, f.y, f.r, f.dmg); shake(0.12f); sfxPlay(SFX_BOOM); f.on = false;
                }
                break;
            case FD_TURRET:
                if (f.t >= f.life) { f.on = false; break; }
                f.next -= dt;
                if (f.next <= 0) {
                    int ti = nearestEnemy(f.x, f.y, f.v[K_RANGE] > 0 ? f.v[K_RANGE] : 300);
                    f.next = ti >= 0 ? (f.v[K_RATE] > 0 ? f.v[K_RATE] : 0.6f) : 0.15f;
                    if (ti >= 0) {
                        Shot* s = newShot();
                        if (s) {
                            MoveInst tmp; tmp.id = f.mid; memcpy(tmp.v, f.v, sizeof tmp.v);
                            float a = atan2f(gE[ti].y - f.y, gE[ti].x - f.x);
                            fillShot(s, tmp, f.x, f.y - 8, a, f.v[K_SPEED] > 0 ? f.v[K_SPEED] : 300, f.dmg, 1.4f);
                            s->r = f.v[K_SIZE] > 0 ? f.v[K_SIZE] : 6;
                        }
                    }
                }
                break;
            case FD_PATCH:
                if (f.t >= f.life) { f.on = false; break; }
                f.next -= dt;
                if (f.next <= 0) { f.next = 0.5f; blastAt(f, f.r, 1); }
                break;
            case FD_CHARGE:
                f.x = P.x; f.y = P.y;
                if (f.t >= f.life) {
                    float len = f.v[K_RADIUS], w = f.v[K_WIDTH] > 0 ? f.v[K_WIDTH] : 40;
                    fxBeam(P.x, P.y - 8, P.x + f.ca * len, P.y - 8 + f.sa * len, w, rgb, 0.4f);
                    for (int k = 0; k < MAXE; k++) {
                        Enemy& e = gE[k]; if (!e.on) continue;
                        float px = e.x - P.x, py = e.y - P.y, along = px * f.ca + py * f.sa;
                        if (along < -e.r || along > len + e.r) continue;
                        if (fabsf(-px * f.sa + py * f.ca) <= w / 2 + e.r) hitMove(e, f.dmg, f.type, d.cat, f.v, f.ca, f.sa, f.mid);
                    }
                    shake(0.25f); sfxPlay(SFX_BEAM); f.on = false;
                }
                break;
            case FD_SPIN:
                f.next -= dt;
                if (f.next <= 0) {
                    f.next = 0.13f;
                    fxArc(P.x, P.y - 8, f.r, f.a, 3.6f, rgb, 0.2f);
                    f.a += 2.2f;
                    for (int k = 0; k < MAXE; k++) { Enemy& e = gE[k]; if (e.on && distf(e.x, e.y, P.x, P.y) <= f.r + e.r) hitMove(e, f.dmg, f.type, d.cat, f.v, e.x - P.x, e.y - P.y, f.mid, 40); }
                    breakProps(P.x, P.y, f.r, f.dmg); sfxPlay(SFX_HIT);
                    if (--f.n <= 0) f.on = false;
                }
                break;
            case FD_QUAKE:
                f.next -= dt;
                while (f.next <= 0 && f.i < f.n) {
                    f.next += 0.07f; f.i++;
                    float x = f.x + f.ca * f.i * 34, y = f.y + f.sa * f.i * 34;
                    fxRing(x, y, 4, f.r, rgb, 0.3f, 3); fxBurst(x, y - 4, rgb, 5, 120); fxFlash(x, y, f.r * 0.8f, rgb, 0.12f);
                    Field tmp = f; tmp.x = x; tmp.y = y; blastAt(tmp, f.r, 1); breakProps(x, y, f.r, f.dmg);
                }
                if (f.i >= f.n) f.on = false;
                break;
            case FD_VORTEX: {
                if (f.t >= f.life) { f.on = false; break; }
                for (int k = 0; k < MAXE; k++) {
                    Enemy& e = gE[k]; if (!e.on) continue;
                    float dx = f.x - e.x, dy = f.y - e.y, dd = sqrtf(dx * dx + dy * dy);
                    if (dd > f.r * 1.4f || dd < 4) continue;
                    float kk = fminf(dd, f.a * dt * (e.boss ? 0.25f : 1));
                    e.x += dx / dd * kk; e.y += dy / dd * kk;
                }
                f.next -= dt;
                if (f.next <= 0) { f.next = 0.4f; blastAt(f, f.r, 1); }
                break;
            }
            case FD_STUN:
                if (f.t >= f.life) {
                    fxRing(f.x, f.y, 4, f.r, rgb, 0.35f, 4); fxBurst(f.x, f.y - 6, rgb, 12, 160); fxFlash(f.x, f.y, f.r, rgb, 0.2f);
                    for (int k = 0; k < MAXE; k++) {
                        Enemy& e = gE[k]; if (!e.on || distf(e.x, e.y, f.x, f.y) > f.r + e.r) continue;
                        hitMove(e, f.dmg, f.type, d.cat, f.v, e.x - f.x, e.y - f.y, f.mid);
                        if (e.on) e.stun = fmaxf(e.stun, (f.v[K_STUN] > 0 ? f.v[K_STUN] : 1) * (e.boss ? 0.35f : 1));
                    }
                    breakProps(f.x, f.y, f.r, f.dmg); sfxPlay(SFX_BOOM); f.on = false;
                }
                break;
            case FD_TREMOR: {
                float radius = f.r * clampf(f.t / f.life, 0, 1);
                fxRing(f.x, f.y, radius - 5, radius, rgb, 0.09f, 2);
                for (int k = 0; k < MAXE; k++) {
                    Enemy& e = gE[k]; if (!e.on || !fieldFirstHit(f, e.id)) continue;
                    float dd = distf(e.x, e.y, f.x, f.y);
                    if (dd > radius + e.r || dd < radius - 28 - e.r) { f.nh--; continue; }
                    hitMove(e, f.dmg, f.type, d.cat, f.v, e.x - f.x, e.y - f.y, f.mid);
                }
                if (f.t >= f.life) { breakProps(f.x, f.y, f.r, f.dmg); f.on = false; }
                break;
            }
            case FD_WAVE: {
                f.x += f.ca * f.v[K_SPEED] * dt; f.y += f.sa * f.v[K_SPEED] * dt;
                fxBeam(f.x - f.ca * 12, f.y - f.sa * 12, f.x + f.ca * 12, f.y + f.sa * 12, f.r * 2, rgb, 0.12f);
                for (int k = 0; k < MAXE; k++) {
                    Enemy& e = gE[k]; if (!e.on) continue;
                    float dx = e.x - f.x, dy = e.y - f.y;
                    if (fabsf(dx * f.ca + dy * f.sa) > 24 + e.r || fabsf(-dx * f.sa + dy * f.ca) > f.r + e.r) continue;
                    if (!fieldFirstHit(f, e.id)) continue;
                    hitMove(e, f.dmg, f.type, d.cat, f.v, f.ca, f.sa, f.mid);
                    if (e.on && !e.boss) { e.x += f.ca * 12; e.y += f.sa * 12; }
                }
                breakProps(f.x, f.y, f.r, f.dmg);
                f.a+=f.v[K_SPEED]*dt;
                if(f.v[K_MUD]>0&&f.a>=46){f.a=fmodf(f.a,46);for(int side=-1;side<=1;side+=2){MoveInst tmp={};tmp.id=f.mid;memcpy(tmp.v,f.v,sizeof tmp.v);Field* patch=newField(FD_PATCH,tmp,f.x-f.sa*side*.56f*f.r,f.y+f.ca*side*.56f*f.r);if(patch){patch->life=f.v[K_MUD];patch->r=f.v[K_PR]>0?f.v[K_PR]:30;patch->dmg=f.dmg*.15f;}}}
                if (f.t >= f.life) f.on = false;
                break;
            }
            case FD_CROSS:
                if (f.t >= f.life) {
                    fxRing(f.x, f.y, 4, f.r, rgb, 0.35f, 4);
                    for (int k = 0; k < MAXE; k++) {
                        Enemy& e = gE[k]; if (!e.on) continue;
                        float dx = fabsf(e.x - f.x), dy = fabsf(e.y - f.y);
                        if ((dx <= f.r + e.r && dy <= f.a * 0.5f + e.r) || (dy <= f.r + e.r && dx <= f.a * 0.5f + e.r))
                            hitMove(e, f.dmg, f.type, d.cat, f.v, e.x - f.x, e.y - f.y, f.mid);
                    }
                    breakProps(f.x, f.y, f.r, f.dmg); sfxPlay(SFX_BOOM); f.on = false;
                }
                break;
            case FD_PUNCH:
                f.next -= dt;
                if (f.next <= 0) {
                    f.next = 0.12f; f.i++;
                    float power = f.i >= f.n ? 1.4f : 1;
                    fxArc(P.x, P.y - 8, f.r, atan2f(f.sa, f.ca), f.v[K_ARC], rgb, 0.18f);
                    for (int k = 0; k < MAXE; k++) {
                        Enemy& e = gE[k]; if (!e.on) continue;
                        float dx = e.x - P.x, dy = e.y - P.y, dd = sqrtf(dx * dx + dy * dy);
                        if (dd > f.r + e.r) continue;
                        if (dx * f.ca + dy * f.sa < dd * cosf(f.v[K_ARC] * 0.5f) - e.r) continue;
                        hitMove(e, f.dmg * power, f.type, d.cat, f.v, dx, dy, f.mid);
                        if (e.on && f.v[K_STUN] > 0) e.stun = fmaxf(e.stun, f.v[K_STUN]);
                        if (f.i >= f.n && f.v[K_ZAP] > 0) {
                            int seen[5] = {e.id}, ns = 1;
                            for (int z = 0; z < (int)fminf(4, f.v[K_ZAP]); z++) {
                                int zi = nearestEnemy(e.x, e.y, 130, seen, ns);
                                if (zi < 0) break;
                                Enemy& next = gE[zi]; seen[ns++] = next.id;
                                fxBolt(e.x, e.y - 8, next.x, next.y - 8, rgb);
                                hitMove(next, f.dmg * 0.6f, f.type, d.cat, f.v, next.x - e.x, next.y - e.y, f.mid);
                            }
                        }
                    }
                    breakProps(P.x + f.ca * f.r * 0.5f, P.y + f.sa * f.r * 0.5f, f.r * 0.5f, f.dmg);
                    sfxPlay(SFX_HIT);
                    if (f.i >= f.n) f.on = false;
                }
                break;
            case FD_DECOY:
                if (f.t >= f.life) f.on = false;
                break;
        }
    }
}

static void updateShots(float dt) {
    for (int i = 0; i < MAXS; i++) {
        Shot& s = gS[i]; if (!s.on) continue;
        Sc sc(s.own);
        s.life -= dt;
        if (s.life <= 0) { s.on = false; continue; }
        if(s.grow>0)s.r+=s.grow*dt;
        s.px = s.x; s.py = s.y;
        if (s.boom) {
            s.boomT -= dt;
            if (s.boomT <= 0) {
                s.back = true;
                float dx = P.x - s.x, dy = P.y - 8 - s.y, d = sqrtf(dx * dx + dy * dy);
                if (d < 14) { s.on = false; continue; }
                s.vx = dx / d * s.bsp; s.vy = dy / d * s.bsp;
                s.nh = 0;
            }
        }
        if (s.homing > 0) {
            int t = nearestEnemy(s.x, s.y, 260);
            if (t >= 0) {
                float dx = gE[t].x - s.x, dy = gE[t].y - 8 - s.y, d = sqrtf(dx * dx + dy * dy);
                float sp = sqrtf(s.vx * s.vx + s.vy * s.vy), k = 1 - expf(-s.homing * dt);
                s.vx += (dx / d * sp - s.vx) * k; s.vy += (dy / d * sp - s.vy) * k;
            }
        }
        s.x += s.vx * dt; s.y += s.vy * dt;
        for (int k = 0; k < MAXE; k++) {
            Enemy& e = gE[k]; if (!e.on) continue;
            if (distf(s.x, s.y, e.x, e.y - 6) > s.r + e.r) continue;
            bool seen = false; for (int h = 0; h < s.nh; h++) if (s.hits[h] == e.id) seen = true;
            if (seen) continue;
            if(s.nh>=MAXE){s.on=false;break;}
            hitEnemy(e, s.dmg*(s.grow>0?.6f+fmaxf(0,s.r-s.r0)/fmaxf(1,s.r0)*.5f:1), s.type, s.cat, s.burn, s.poison, s.slow, s.knock, s.vx, s.vy, s.mid);
            if(s.mid>=0&&s.mid<NMOVES){
            const float* payload = MOVES[s.mid].v;
            for (int b = 0; b < 4; b++) if (gMoves[b].id == s.mid) { payload = gMoves[b].v; break; }
            impactExtras(e, payload, s.mid, s.dmg);
            }
            if (s.nh < MAXE) s.hits[s.nh++] = e.id;
            fxRing(s.x, s.y, 3, 14, TYPE_RGB[s.type], 0.18f, 2);
            if (!s.boom && s.pierce == 0) {
                if (s.bounce > 0) {
                    int nt = nearestEnemy(s.x, s.y, 220, s.hits, s.nh);
                    if (nt >= 0) {
                        s.bounce--; float sp = sqrtf(s.vx * s.vx + s.vy * s.vy);
                        float dx = gE[nt].x - s.x, dy = gE[nt].y - s.y, d = sqrtf(dx * dx + dy * dy);
                        s.vx = dx / d * sp; s.vy = dy / d * sp; s.life += 0.5f; break;
                    }
                }
                s.on = false; break;
            } else if (!s.boom && s.pierce > 0) s.pierce--;
            if (!s.on) break;
        }
        if (s.on) {
            int tx = (int)floorf(s.x / TS), ty = (int)floorf(s.y / TS);
            int k = propAt(tx, ty, nullptr);
            if (k >= PR_ROCK) { float px, py; propPos(tx, ty, &px, &py); if (distf(s.x, s.y, px, py) < propR(k) + s.r) { if (breakable(k)) breakProp(tx, ty, k); if (k != PR_BIG) s.on = false; } }
        }
    }
}

static void orbitsUpdate(float dt) {
    for (int b = 0; b < 4; b++) {
        MoveInst& m = gMoves[b];
        if (m.id < 0 || MOVES[m.id].kind != MK_ORBIT || !inActive(b)) continue;
        const MoveDef& d = MOVES[m.id];
        P.orbA[b] += m.v[K_SPEED] * dt;
        int n = (int)fmaxf(1, m.v[K_COUNT]);if(hasItem(20)&&n>=2)n++;
        float dmg = m.v[K_DMG] * atkBase(d), rad = m.v[K_RADIUS], sz = m.v[K_SIZE] > 0 ? m.v[K_SIZE] : 8, rehit = fmaxf(0.12f, m.v[K_CD]);
        for (int i = 0; i < n; i++) {
            float a = P.orbA[b] + (float)i / n * 6.283f;
            float ox = P.x + cosf(a) * rad, oy = P.y - 8 + sinf(a) * rad * 0.85f;
            for (int k = 0; k < MAXE; k++) {
                Enemy& e = gE[k]; if (!e.on) continue;
                if (e.orbCd[b + 4 * gCi] > 0) continue;
                if (distf(ox, oy, e.x, e.y - 6) <= sz + e.r) {
                    e.orbCd[b + 4 * gCi] = rehit;
                    hitMove(e, dmg, d.type, d.cat, m.v, e.x - P.x, e.y - P.y, m.id);
                    fxRing(ox, oy, 3, 16, TYPE_RGB[d.type], 0.2f, 2);
                }
            }
        }
    }
}
static void orbitsCool(float dt) {
    for (int k = 0; k < MAXE; k++) if (gE[k].on) for (int b = 0; b < 8; b++) if (gE[k].orbCd[b] > 0) gE[k].orbCd[b] -= dt;
}

static void updateEnemies(float dt) {
    for (int i = 0; i < MAXE; i++) {
        Enemy& e = gE[i]; if (!e.on) continue;
        Sc sc(nearPlayer(e.x, e.y));
        if (e.arceus) {
            e.x = gJX; e.y = gJY; e.kx = e.ky = 0; e.burn = e.poison = e.slow = e.stun = 0;
            e.hp = fminf(e.maxHp, e.hp + e.maxHp * 0.01f * dt);
            if (e.flash > 0) e.flash -= dt;
            continue;
        }
        if (e.flash > 0) e.flash -= dt;
        if (e.shredT > 0) e.shredT = fmaxf(0, e.shredT - dt);
        if (e.stun > 0) e.stun -= dt;
        if (e.slowT > 0) { e.slowT -= dt; if (e.slowT <= 0) e.slow = 0; }
        if (e.burn > 0) {
            e.burnT -= dt; e.burnTick -= dt;
            if (e.burnTick <= 0) { e.burnTick = 0.5f; float d = 1.6f * e.burn * (1 + P.level * 0.06f); damageEnemyRaw(e, d); if (!e.on) continue; fxBurst(e.x, e.y - 10, 0xff8a3d, 1, 40); }
            if (e.burnT <= 0) e.burn = 0;
        }
        if (e.poison > 0) {
            e.poiT -= dt; e.poiTick -= dt;
            if (e.poiTick <= 0) { e.poiTick = 0.6f; damageEnemyRaw(e, e.maxHp * 0.012f * e.poison + 1); if (!e.on) continue; }
            if (e.poiT <= 0) e.poison = 0;
        }
        enemyAI(e, dt);
        if (!e.on) continue;
        e.x += e.kx * dt; e.y += e.ky * dt; e.kx *= expf(-8 * dt); e.ky *= expf(-8 * dt);
        if (fabsf(e.x - P.x) < 300 && fabsf(e.y - P.y) < 260) pushOut(e.x, e.y, e.r * 0.5f);   // fuera de pantalla no hace falta
        // contacto con el jugador
        e.hitCd -= dt;
        if (!(gChaseActive&&gChaseSlot==i)&&e.hitCd <= 0 && distf(e.x, e.y, P.x, P.y) < e.r + 9 && e.beh != B_BOMBER && e.beh != B_THIEF&&e.beh!=98) {
            e.hitCd = 0.8f;
            float beforeHp=P.hp;hurtPlayer(e.dmg * wxMult(DEX[e.di].t1), enemyCat(e), e.di,false,DEX[e.di].t1);
            if(P.hp<beforeHp&&e.on){int ext=abilityExt();
              if(ext==AX_STAMINA){P.buffDef=fminf(.15f,P.buffDef+.03f);P.buffDefT=6;}
              if(ext==AX_STATIC||ext==AX_CUTE_CHARM||(ext==AX_EFFECT_SPORE&&frand()<.5f)||(ext==AX_CURSED_BODY&&frand()<.3f)){e.slow=fmaxf(e.slow,ext==AX_CUTE_CHARM?.4f:ext==AX_EFFECT_SPORE?.45f:.5f);e.slowT=fmaxf(e.slowT,2.5f);}
              else if(ext==AX_POISON_POINT||ext==AX_EFFECT_SPORE){e.poison=fminf(8,e.poison+2);e.poiT=4;}
              if(ext==AX_FLAME_BODY){e.burn=fminf(8,e.burn+2);e.burnT=3;}
              if(ext==AX_ROUGH_SKIN||ext==AX_IRON_BARBS)damageEnemyRaw(e,10+P.level*3);
              if(ext==AX_SYNCHRONIZE)damageEnemyRaw(e,6+P.level*2);
            }
            if (hasItem(9) && !e.judge) damageEnemyRaw(e, 15 + P.level * 4.0f);
        }
        // lejos de todo: reaparece por delante
        if (distf(e.x, e.y, P.x, P.y) > 520 && !e.boss && e.beh != B_THIEF&&e.beh!=98) {
            float a = atan2f(P.vy, P.vx) + frange(-0.9f, 0.9f);
            if (fabsf(P.vx) + fabsf(P.vy) < 5) a = frand() * 6.283f;
            e.x = P.x + cosf(a) * 250; e.y = P.y + sinf(a) * 200;
        }
    }
    // separación entre enemigos (cuadrícula espacial: sólo se comparan vecinos)
    static short head[256], nxt[MAXE];
    memset(head, -1, sizeof head);
    for (int i = 0; i < MAXE; i++) {
        if (!gE[i].on) continue;
        int h = ((int)floorf(gE[i].x / 24) * 73 + (int)floorf(gE[i].y / 24) * 151) & 255;
        nxt[i] = head[h]; head[h] = (short)i;
    }
    for (int i = 0; i < MAXE; i++) {
        Enemy& a = gE[i]; if (!a.on) continue;
        int cx = (int)floorf(a.x / 24), cy = (int)floorf(a.y / 24);
        for (int oy = -1; oy <= 1; oy++) for (int ox = -1; ox <= 1; ox++)
            for (int j = head[((cx + ox) * 73 + (cy + oy) * 151) & 255]; j >= 0; j = nxt[j]) {
                if (j <= i) continue;
                Enemy& b = gE[j];
                float dx = b.x - a.x; if (dx > 24 || dx < -24) continue;
                float dy = b.y - a.y; if (dy > 24 || dy < -24) continue;
                float d2 = dx * dx + dy * dy, m = (a.r + b.r) * 0.7f;
                if (d2 < m * m && d2 > 0.01f) {
                    float d = sqrtf(d2), push = (m - d) * 0.35f;
                    a.x -= dx / d * push; a.y -= dy / d * push; b.x += dx / d * push; b.y += dy / d * push;
                }
            }
    }
}

static void levelUpCheck() {
    if (gNP > 1) {
        if (gCur->dead) return;
        while (P.xp >= P.xpNeed) {
            P.xp -= P.xpNeed; P.level++; P.xpNeed = xpFor(P.level); gCur->pend++;
            sfxPlay(SFX_LEVEL); fxRing(P.x, P.y - 8, 10, 60, 0xffee80, 0.5f, 4);
            for (int j = 0; j < gNP; j++) if (gC[j].dead) {
                gC[j].dead = false; gC[j].p.hp = gC[j].p.maxHp * 0.5f; gC[j].p.invuln = 2.5f;
                fxRing(gC[j].p.x, gC[j].p.y - 8, 10, 70, 0x80ff80, 0.6f, 4); fxText(gC[j].p.x, gC[j].p.y - 30, "¡Revivido!", 0x80ff80, 0.7f);
            }
        }
        return;
    }
    if (P.xp >= P.xpNeed && gPS == PS_RUN) {
        P.xp -= P.xpNeed; P.level++; P.xpNeed = xpFor(P.level);gCur->pend++;
        gPS = PS_LEVELUP; sfxPlay(SFX_LEVEL);
        fxRing(P.x, P.y - 8, 10, 60, 0xffee80, 0.5f, 4);
    }
}

static void itemApply(int id, bool on) {
    if (id < 0) return;
    float k = on ? 1 : -1;
    switch (id) {
        case 0: break; // percentage regeneration is evaluated every frame
        case 1: if (on) P.atkMul *= 1.4f; else P.atkMul /= 1.4f; break;
        case 2: if (on) P.cdMul *= 0.8f; else P.cdMul /= 0.8f; break;
        case 5: if (on) P.coinMul *= 1.5f; else P.coinMul /= 1.5f; break;
        case 6: if (on) P.xpMul *= 1.3f; else P.xpMul /= 1.3f; break;
        case 7: if (on) P.atkMul *= 1.3f; else P.atkMul /= 1.3f; break;
        case 8: if (on) P.spdMul *= 1.35f; else P.spdMul /= 1.35f; break;
        case 22: if(on){P.xpMul*=1.2f;P.coinMul*=1.1f;}else{P.xpMul/=1.2f;P.coinMul/=1.1f;}break;
        case 23:if(on){P.coinMul*=1.6f;P.atkMul*=.85f;}else{P.coinMul/=1.6f;P.atkMul/=.85f;}break;
        case 10: P.itemReduce += 0.2f * k; break;   // aparte: no cuenta para el tope del 70 % de Coraza
        default: break;
    }
}
#include "play_forms.inc"

static void abilityStartTerms(int ability,bool on){if(ability<0||ability>=NABIL)return;const AbilE& a=ABIL[ability];for(int i=0;i<a.nt;i++){const AbTerm& t=a.t[i];float k=on?t.k:1/fmaxf(.001f,t.k);switch(t.op){case AO_SPEED:P.spdMul*=k;break;case AO_CRIT:P.crit+=on?t.k:-t.k;break;case AO_MAGNET:P.magnet*=k;break;case AO_COINS:P.coinMul*=k;break;case AO_CD:P.cdMul*=k;break;default:break;}}}
static void megaEnd() {
    if (P.mega < 0) return;
    P.atkMul /= P.megaAtk;
    P.spdMul /= P.megaSpd;
    P.cdMul /= P.megaCdScale;
    P.dmgReduce -= P.megaArmor;

    P.maxHp = fmaxf(1, P.maxHp - P.megaHp);
    P.hp = fminf(P.hp, P.maxHp);
    abilityStartTerms(gCur->abil,false);gCur->abil=P.megaPreviousAbility;abilityStartTerms(gCur->abil,true);P.abilityWeatherT=0;
    P.mega = -1; P.megaT = 0;
    if (P.power == 0) { P.powerOn = false; P.powerCd = 90; P.megaCd = 0; }
    else P.megaCd = P.power == 4 ? 35 : 40;
    fxRing(P.x, P.y - 8, 60, 8, 0xffffff, 0.4f, 3);
}
static void megaStart() {
    if (P.mega >= 0 || P.megaCd > 0 || P.hp <= 0) return;
    bool fromPower = P.power == 0;
    if (fromPower && P.powerCd > 0) return;
    if(!fromPower&&megaStone()<0)return;
    int k = megaIndex(DEX_NUM[P.di], fromPower ? P.powerMegaSlot : megaStone()-11);
    if (k < 0) return;
    const MegaDef& m = MEGAS[k];
    const DexE& b = DEX[P.di];
    P.megaPreviousAbility=gCur->abil;abilityStartTerms(gCur->abil,false);gCur->abil=MEGA_ABILITY[k]>=0?MEGA_ABILITY[k]:P.megaPreviousAbility;abilityStartTerms(gCur->abil,true);P.abilityWeatherT=0;
    P.mega = k;
    size_t len = strlen(m.name);
    bool z = len > 2 && m.name[len - 2] == ' ' && m.name[len - 1] == 'Z';
    P.megaT = fromPower ? 40 : (z ? 15 : 20) + (P.power == 4 ? 10 : 0);
    if (fromPower) {P.powerOn = true;if(!playWeeklyActive()&&gCur==&gC[gLoc])gSave.powerUses=ProgressRules::add(gSave.powerUses,1);}
    if(MEGA_WEATHER[k]>0&&MEGA_WEATHER[k]<5){gWx=MEGA_WEATHER[k];gWxT=0;gWxDur=60;P.abilityWeatherT=180;}
    P.megaHp = 0;
    P.maxHp += P.megaHp;
    P.hp = fminf(P.maxHp, P.hp + fmaxf(0, P.megaHp));
    P.megaAtk = P.power == 4 ? 1.1f : 1;
    P.megaSpd = m.spd / fmaxf(1, b.spd);
    P.megaCdScale = 1;
    P.megaArmor = 0;
    P.atkMul *= P.megaAtk;
    P.spdMul *= P.megaSpd;
    P.cdMul *= P.megaCdScale;
    P.dmgReduce += P.megaArmor;
    P.megaRegen = 0;
    P.invuln = fmaxf(P.invuln, 1.2f);
    for (int i = 0; i < 5; i++) fxRing(P.x, P.y - 8, 110 - i * 17, 8, i & 1 ? 0xffd23f : 0xc47bff, 0.6f, 4);
    fxBurst(P.x, P.y - 8, 0xffffff, 22, 190);
    char msg[80]; snprintf(msg, sizeof msg, "¡%s!", megaDisplayName(k)); banner(msg, 2.4f);
    sfxPlay(SFX_RARE);
}
static float powerAttack(int* category=nullptr){float value=0;int cat=1;for(int b=0;b<4;b++)if(gMoves[b].id>=0){const MoveDef& m=MOVES[gMoves[b].id];float d=gMoves[b].v[K_DMG]*atkBase(m);if(d>value){value=d;cat=m.cat;}}if(category)*category=cat;return value>0?value:10*P.atkMul;}
static void powerWave(float radius, float k, u32 col) {
    fxRing(P.x, P.y - 8, 12, radius, col, 0.6f, 5);
    for (int i = 0; i < MAXE; i++) {
        Enemy& e = gE[i]; if (!e.on || distf(e.x, e.y, P.x, P.y) > radius + e.r) continue;
        if(P.power==2){int cat;float damage=powerAttack(&cat)*k*(1-.4f*fminf(1,distf(e.x,e.y,P.x,P.y)/radius));hitEnemy(e,damage,P.powerType,cat,0,0,0,120,e.x-P.x,e.y-P.y,-1);}else damageEnemyRaw(e, (45 + P.level * 4) * P.atkMul * k);
    }
    shake(0.45f);
}
#include "play_gmax.inc"

static void powerEnd() {
    if (!P.powerOn || P.power <= 0) return;
    if (P.power == 1) {
        P.atkMul /= 1.4f;
        P.maxHp = fmaxf(1, P.maxHp*.5f);
        P.hp = fminf(P.hp, P.maxHp);
        P.powerHp = 0;
    } else if (P.power == 2){powerWave(420,P.zExclusive?36:30,0xffd23f);const ZOnly* z=P.zExclusive?zOnlyFor(DEX_NUM[P.di]):nullptr;banner(T(z?z->name:Z_NAMES[P.powerType]),2.5f);if(z&&z->boost){P.buffAtk=fminf(.6f,P.buffAtk+.2f);P.buffSpd=fminf(.6f,P.buffSpd+.2f);P.buffDef=fminf(.6f,P.buffDef+.2f);P.buffAtkT=P.buffSpdT=P.buffDefT=20;}}
    if(P.power==5)formWear(P.powerPreviousForm);
    P.powerOn = false; P.powerT = 0;
    P.powerCd = P.power==5?90:P.power == 1 ? 80 : P.power == 2 ? 60 : 75;
}
static void powerStart() {
    if (P.hp <= 0 || P.power < 0 || P.powerCd > 0 || P.powerOn) return;
    if (P.power == 0) { megaStart(); return; }
    if(P.mega>=0)return;
    if(P.power==5){
        if(P.powerForm<0||P.powerForm>=NFORMS||!FormPowerRules::eligible(FORMS[P.powerForm].species,FORMS[P.powerForm].key,DEX_NUM[P.di]))return;
        if(!playWeeklyActive()&&gCur==&gC[gLoc])gSave.powerUses=ProgressRules::add(gSave.powerUses,1);P.powerPreviousForm=P.form;formWear(P.powerForm);P.powerOn=true;P.powerT=40;P.invuln=fmaxf(P.invuln,1.2f);sfxPlay(SFX_RARE);return;
    }
    if(!playWeeklyActive()&&gCur==&gC[gLoc])gSave.powerUses=ProgressRules::add(gSave.powerUses,1);
    P.powerOn = true;
    P.powerT = P.power == 1 ? 12 : P.power == 2 ? 15 : 30;
    P.powerTick = 0;
    if (P.power == 1) {
        P.gmax=gmaxFor(DEX_NUM[P.di]);P.gmaxTick=3;
        P.powerHp = P.maxHp; P.maxHp += P.powerHp; P.hp += P.powerHp;
        P.atkMul *= 1.4f;
        banner(T("¡Dinamax!"), 2.5f);
    } else if (P.power == 2) {
        fxRing(P.x,P.y-8,8,90,0xffd23f,.5f,4);
        banner(T("¡Poder Z!"), 2.5f);
    } else banner(T("¡Teracristalización!"), 2.5f);
    sfxPlay(SFX_RARE);
}
static void powerStep(float dt) {
    if (P.powerCd > 0) P.powerCd = fmaxf(0, P.powerCd - dt);
    if (!P.powerOn || P.power <= 0) return;
    P.powerT -= dt;
    if (P.hp <= 0 || P.powerT <= 0) { powerEnd(); return; }
    if (P.power == 1) {
        if(P.gmax>=0&&(P.gmaxTick-=dt)<=0){P.gmaxTick+=3;gmaxPulse();}
        P.powerTick -= dt;
        if (P.powerTick <= 0) {
            P.powerTick = 0.5f;breakProps(P.x,P.y,36,powerAttack()*2);
            for (int i = 0; i < MAXE; i++) {
                Enemy& e = gE[i]; if (!e.on || e.boss || e.legend || e.ecore || e.judge) continue;
                if (distf(e.x, e.y, P.x, P.y) < e.r + 20) damageEnemyRaw(e, (45 + P.level * 4) * P.atkMul * 0.8f);
            }
        }
    } else if (P.power == 2) {
        P.powerTick -= dt;
        if(P.powerTick<=0){int target=nearestEnemy(P.x,P.y,420);if(target<0){P.powerTick=.05f;return;}P.powerTick=.8f;Shot* shot=newShot();if(shot){
            int cat;float value=powerAttack(&cat);float angle=atan2f(gE[target].y-P.y,gE[target].x-P.x);shot->z=true;shot->mid=-1;shot->type=P.powerType;shot->cat=cat;shot->x=P.x;shot->y=P.y-8;
            shot->vx=cosf(angle)*260;shot->vy=sinf(angle)*260;shot->r=18;shot->life=2.4f;shot->pierce=255;shot->dmg=value*1.2f*(P.zExclusive?1.2f:1);
        }}
    }
}
static void itemOffer(int id) {
    if(playWeeklyActive()&&gWeekly.noItems){gCoins+=30;return;}
    if (id < 0 || id >= 26) return;
    if (id >= 11 && id<=12 && megaIndex(DEX_NUM[P.di], id - 11) < 0) id = rnd() % 11;
    if(!playWeeklyActive()&&gCur==&gC[gLoc]&&ItemRules::index(id)>=0)gSave.foundHeldItems|=1u<<ItemRules::index(id);
    if(id<16)gSave.items[id]=1;
    char b[64];
    if(hasItem(id)){snprintf(b,sizeof b,T("Ya llevas %s"),itemName(id));banner(b,2);return;}
    for(int slot=0;slot<gCur->itemCapacity;slot++)if(heldSlot(slot)<0){heldSlot(slot)=id;itemApply(id,true);snprintf(b,sizeof b,T("¡Llevas %s!"),itemName(id));banner(b,2.6f);return;}
    gItemNew = id; if (gNP == 1) gPS = PS_ITEM;
}
int itemCount() { return 26; }
const char* itemName(int i) {
    if (i >= 11 && i < 13) {
        int k = megaIndex(DEX_NUM[P.di], i - 11);
        if (k >= 0) return megaDisplayName(k);
    }
    return T(ITEMS[i].name);
}
const char* itemDesc(int i) { return T(ITEMS[i].desc); }
int playItem() { return gItem; }
int playItemNew() { return gItemNew; }
int playHeldItem(int slot){return slot>=0&&slot<4?heldSlot(slot):-1;}
int playHeldCount(){int n=0;for(int i=0;i<4;i++)if(heldSlot(i)>=0)n++;return n;}
void playStarterEquip(int player,int item){if(player<0||player>=gNP||!ItemRules::purchasable(item))return;Sc sc(player);if(gItem<0){gItem=item;itemApply(item,true);}}
void playItemChooseSlot(int slot){
 if(slot>=0&&slot<gCur->itemCapacity&&gItemNew>=0){
  if(P.mega>=0)megaEnd();itemApply(heldSlot(slot),false);heldSlot(slot)=gItemNew;itemApply(gItemNew,true);
 }
 gItemNew=-1;if(gNP==1)gPS=PS_RUN;
}
void playItemChoose(bool takeNew){playItemChooseSlot(takeNew?0:-1);}

int playOrbType(int slot) { return slot >= 0 && slot < 4 ? gOrbT[slot] : -1; }
int playOrbCount(int slot) { return slot >= 0 && slot < 4 ? gOrbN[slot] : 0; }
const char* playOrbName(int type) { return type >= 0 && type < OB_N ? ORB_NAME[type] : ""; }
u32 playOrbColor(int type) { return type >= 0 && type < OB_N ? ORB_RGB[type] : 0; }
int playOrbBinding(int button) { return button >= 0 && button < 2 ? gOrbBind[button] : -1; }
void playOrbAssign(int slot, int button) {
    if (gNP != 1 || slot < 0 || slot >= 4 || button < 0 || button >= 2 || gOrbT[slot] < 0) return;
    int other = 1 - button;
    if (gOrbBind[other] == slot) gOrbBind[other] = gOrbBind[button];
    gOrbBind[button] = slot;
}
static bool orbCanTake(int t) {
    for (int i = 0; i < 4; i++) if (gOrbT[i] == t) return gOrbN[i] < 3;
    for (int i = 0; i < 4; i++) if (gOrbT[i] < 0) return true;
    return false;
}
static void orbTake(int t) {
    int s = -1;
    for (int i = 0; i < 4; i++) if (gOrbT[i] == t) s = i;
    if (s < 0) for (int i = 0; i < 4; i++) if (gOrbT[i] < 0) { s = i; gOrbT[i] = t; gOrbN[i] = 0; break; }
    if (s < 0 || gOrbN[s] >= 3) return;
    gOrbN[s]++;
    if (gOrbBind[0] < 0 && gOrbBind[1] != s) gOrbBind[0] = s;
    else if (gOrbBind[1] < 0 && gOrbBind[0] != s) gOrbBind[1] = s;
    fxText(P.x, P.y - 30, T(ORB_NAME[t]), ORB_RGB[t], 0.5f); sfxPlay(SFX_RARE);
}
static void orbUse(int s) {
    if (s < 0 || s >= 4) return;
    int t = gOrbT[s];
    if (t < 0 || gOrbN[s] <= 0) return;
    gOrbN[s]--; if (gOrbN[s] <= 0) { gOrbT[s] = -1; for (int i = 0; i < 2; i++) if (gOrbBind[i] == s) gOrbBind[i] = -1; }
    fxRing(P.x, P.y - 8, 8, 280, ORB_RGB[t], 0.6f, 6);
    fxText(P.x, P.y - 34, T(ORB_NAME[t]), ORB_RGB[t], 0.6f);
    sfxPlay(SFX_RARE);
    if (t == OB_FOCUS) { gOrbFocusT = 15; return; }
    if (t == OB_LIGHT) { gOrbLightT = 25; return; }
    if (t == OB_QUICK) { P.buffSpd = fmaxf(P.buffSpd, 0.6f); P.buffSpdT = fmaxf(P.buffSpdT, 12); return; }
    for (int k = 0; k < MAXE; k++) {
        Enemy& o = gE[k]; if (!o.on) continue;
        float ex = o.x - P.x, ey = o.y - P.y, ed = sqrtf(ex * ex + ey * ey);
        if (ed > 300) continue;
        float f = (o.legend || o.judge) ? 0.15f : o.boss ? 0.3f : 1.0f;
        if (t == OB_SLEEP) o.stun = fmaxf(o.stun, 6 * f);
        else if (t == OB_SLOW) { o.slow = fmaxf(o.slow, 0.75f * (f < 1 ? f + 0.15f : 1)); o.slowT = fmaxf(o.slowT, 8 * f); }
        else if (ed > 0.01f) { o.kx += ex / ed * 520 * f; o.ky += ey / ed * 520 * f; }
    }
}
static void updatePickups(float dt) {
    for (int i = 0; i < MAXP; i++) {
        Pick& p = gP[i]; if (!p.on) continue;
        p.t += dt;
        Sc sc(nearPlayer(p.x, p.y));
        float dx = P.x - p.x, dy = P.y - p.y, d = sqrtf(dx * dx + dy * dy);
        bool vac = p.kind == 4;
        if (p.kind == 7 && !orbCanTake((int)p.val)) continue;
        if (d < P.magnet*(P.altarT[2]>0?4:1) * (vac ? 0.5f : 1) || p.t > 25) {
            float sp = 160 + (P.magnet - d) * 3;
            if (d > 1) { p.x += dx / d * sp * dt; p.y += dy / d * sp * dt; }
        }
        if (d < 12) {
            p.on = false;
            switch (p.kind) {
                case 0: P.xp += p.val * P.xpMul; sfxPlay(SFX_PICK); break;
                case 1: gCoins += (int)p.val; sfxPlay(SFX_PICK); break;
                case 2: healPlayer(P.maxHp*.25f); fxText(P.x, P.y - 30, "+PS", 0x60e080, 0.5f); sfxPlay(SFX_PICK); break;
                case 3: if (p.val >= 10) gT10++; else gT1++; if (p.val >= 10) fxText(P.x, P.y - 30, "+10 Tickets", 0xc47bff, 0.6f); else fxText(P.x, P.y - 30, "+Ticket", 0xffd23f, 0.5f); sfxPlay(SFX_PICK); break;
                case 4:
                    for (int k = 0; k < MAXP; k++) if (gP[k].on && gP[k].kind <= 1) { gP[k].t = 30; }
                    fxText(P.x, P.y - 30, "¡Imán!", 0x80c0ff, 0.5f); sfxPlay(SFX_PICK); break;
                case 5: sfxPlay(SFX_RARE); itemOffer((int)p.val); break;
                case 7: orbTake((int)p.val); break;
                case 9:treatTake((int)p.val);break;
                case 8: gCandy++; fxText(P.x, P.y - 30, "+Caramelo", 0xff9a3d, 0.5f); sfxPlay(SFX_PICK); break;
                case 6: {
                    float bd = 60 + P.level * 14;
                    fxRing(P.x, P.y - 8, 10, 270, 0xff9a3d, 0.6f, 6); fxRing(P.x, P.y - 8, 6, 180, 0xffe070, 0.45f, 4);
                    fxText(P.x, P.y - 30, "¡Bomba!", 0xff9a3d, 0.7f); sfxPlay(SFX_BOOM); gShake = fmaxf(gShake, 0.5f);
                    for (int k = 0; k < MAXE; k++) {
                        Enemy& o = gE[k]; if (!o.on) continue;
                        float ex = o.x - P.x, ey = o.y - P.y, ed = sqrtf(ex * ex + ey * ey);
                        if (ed > 270) continue;
                        if (ed > 0.01f) { o.kx += ex / ed * 280; o.ky += ey / ed * 280; }
                        damageEnemyRaw(o, bd);
                    }
                    break;
                }
            }
        }
    }
}

static void updatePlayer(float dt, float jx, float jy) {
    berriesStep(dt);for(float& t:P.altarT)t=fmaxf(0,t-dt);
    if (P.megaCd > 0) P.megaCd = fmaxf(0, P.megaCd - dt);
    if (P.megaT > 0 && (P.megaT -= dt) <= 0) megaEnd();
    powerStep(dt);
    for (int i = 0; i < 6; i++) if (P.gainT[i] > 0 && (P.gainT[i] -= dt) <= 0) P.gainAmt[i] = 0;
    for (int c = 0; c < 2; c++) if (P.screenT[c] > 0) P.screenT[c] = fmaxf(0, P.screenT[c] - dt);
    if (P.restT > 0) { P.restT = fmaxf(0, P.restT - dt); jx = jy = 0; }
    int ext=abilityExt();
    if(ext==AX_STEADY||(ext==AX_HYDRATION&&gWx==2)||(ext==AX_LEAF_GUARD&&gWx==1))P.slowT=0;
    float abilitySpeed=AbilityExtra::speed(ext,gTime,P.slowT>0,playHeldCount()>0,P.abilityMood),abilityRegen=P.mega>=0?P.megaRegen:0;
    P.abilityWeatherT-=dt;
    if(gCur->abil>=0)for(int i=0;i<ABIL[gCur->abil].nt;i++){const AbTerm& t=ABIL[gCur->abil].t[i];
      if(t.op==AO_SPEED_WX&&gWx==t.a)abilitySpeed*=t.k;
      if(t.op==AO_REGEN||(t.op==AO_REGEN_WX&&gWx==t.a))abilityRegen+=t.k;
      if(t.op==AO_SUMMON&&P.abilityWeatherT<=0&&!gWx){gWx=t.a;gWxT=0;gWxDur=60;P.abilityWeatherT=180;}
    }
    if(ext==AX_HYDRATION&&gWx==2)abilityRegen+=.01f;
    if(ext==AX_SHED_SKIN){P.abilityShedT+=dt;if(P.abilityShedT>=5){P.abilityShedT-=5;P.slowT=0;healPlayer(P.maxHp*.02f,true);}}
    if(ext==AX_ANGER_POINT&&P.hp<P.maxHp*.5f)P.abilityAngry=true;
    if(ext==AX_SOLAR_POWER&&gWx==1&&P.hp>P.maxHp*.1f)P.hp=fmaxf(P.maxHp*.1f,P.hp-P.maxHp*.004f*dt);
    if(ext==AX_MOODY){P.abilityMoodT-=dt;if(P.abilityMoodT<=0){P.abilityMoodT=10;P.abilityMood=rnd()%4;}}
    if(ext==AX_AFTERMATH&&!P.abilityBoomed&&P.hp<P.maxHp*.2f&&P.hp>0){P.abilityBoomed=true;fxRing(P.x,P.y,10,140,0xff7b3d,.5f,6);for(Enemy& e:gE)if(e.on&&distf(P.x,P.y,e.x,e.y)<140+e.r)damageEnemyRaw(e,40+P.level*10);}
    float spd = abilitySpeed*(P.altarT[1]>0?1.45f:1)*P.spd * P.spdMul * (1 + P.gainAmt[3]) * (P.buffSpdT > 0 ? 1 + P.buffSpd : 1) *(hasItem(21)?1:wxSpeed(pdex().t1,pdex().t2));
    if (P.slowT > 0) { spd *= 0.5f; P.slowT = fmaxf(0, P.slowT - dt); }
    if (gJ && spd > 130) spd = 130 + (spd - 130) * 0.25f;
    if (P.buffSpdT > 0) P.buffSpdT -= dt;
    if (P.buffAtkT > 0) P.buffAtkT -= dt;
    if (P.buffDefT > 0) P.buffDefT -= dt;
    int tx = (int)floorf(P.x / TS), ty = (int)floorf(P.y / TS);
    bool inLiq = liquidTile(tx, ty);
    if (inLiq&&!hasItem(13)&&ext!=AX_LEVITATE) {
        int k = liquidKind();
        if(ext!=AX_STEADY)spd *= k == 5 ? 0.85f : 0.62f;
        P.liqT -= dt;
        if (P.liqT <= 0) {
            P.liqT = 0.5f;
            bool fire = pdex().t1 == 1 || pdex().t2 == 1; (void)fire;
            if (k == 1 && ext!=AX_MAGIC_GUARD&&ext!=AX_WATER_VEIL&&!(pdex().t1 == 1 || pdex().t2 == 1)) hurtPlayer(P.maxHp * 0.04f, -1, -1);
            if (k == 3 && ext!=AX_MAGIC_GUARD&&!(pdex().t1 == 7 || pdex().t2 == 7)) hurtPlayer(P.maxHp * 0.02f, -1, -1);
            if (k == 4 && ext!=AX_MAGIC_GUARD&&!(pdex().t1 == 3 || pdex().t2 == 3)) hurtPlayer(P.maxHp * 0.02f, -1, -1);
        }
    }
    float l = sqrtf(jx * jx + jy * jy);
    if (l > 1) { jx /= l; jy /= l; l = 1; }
    P.moving = l > 0.12f;
    float vx = P.moving ? jx * spd : 0, vy = P.moving ? jy * spd : 0;
    P.vx += (vx - P.vx) * clampf(dt * 14, 0, 1); P.vy += (vy - P.vy) * clampf(dt * 14, 0, 1);
    P.x += P.vx * dt; P.y += P.vy * dt;
    pushOut(P.x, P.y, 7);
    if (P.moving) {
        if (fabsf(jx) > fabsf(jy)) P.dir = jx > 0 ? 1 : 3; else P.dir = jy > 0 ? 0 : 2;
        gAimX = jx; gAimY = jy;
    }
    if (P.invuln > 0) P.invuln -= dt;
    if (P.flash > 0) P.flash -= dt;
    formStep(dt);
    healPlayer((P.regen + P.maxHp*abilityRegen + P.gainAmt[5]+(hasItem(0)?P.maxHp*.015f:0)) * dt,true);
    gBellT -= dt;
    if (gBellT <= 0) { gBellT = 0.5f; if (gBell > 0) { healPlayer(gBell); gBell = 0; } }
}

void playFireButton(int b) { gManualDown |= 1u << b; }
bool playIsActive(int b) { return inActive(b); }
int playGrp(int b) { return gMoves[b].grp; }
int playGroupSize(int b) { return gMoves[b].id < 0 ? 0 : grpSize(gMoves[b].grp); }
int playBonds() { return gBonds; }
static int bondGrowGrp() { for (int b = 0; b < 4; b++) if (gMoves[b].id >= 0) { int n = grpSize(gMoves[b].grp); if (n > 1 && n < 4) return gMoves[b].grp; } return -1; }
int playBondNeed() {
    int loose = 0; for (int b = 0; b < 4; b++) if (gMoves[b].id >= 0 && grpSize(gMoves[b].grp) == 1) loose++;
    if (bondGrowGrp() >= 0) return loose ? 1 : 0;
    return loose >= 2 ? 2 : 0;
}
bool playBondLoose(int b) { return gMoves[b].id >= 0 && grpSize(gMoves[b].grp) == 1; }
void playBondApply(const int* btns, int n) {
    int need = playBondNeed();
    if (!need || n < need) return;
    int tg = need == 1 ? bondGrowGrp() : gMoves[btns[0]].grp;
    for (int i = 0; i < n; i++) if (playBondLoose(btns[i])) gMoves[btns[i]].grp = (u8)tg;
    if (gNP > 1) for (int i = 0; i < n; i++) if (!playBondLoose(btns[i])) return;
    gBonds--; gActive = btns[0];
    for (int b = 0; b < 4; b++) if (inActive(b)) gMoves[b].cd = 0.2f;
    fxRing(P.x, P.y - 8, 8, 130, 0xff8ad8, 0.8f, 6);
    fxBurst(P.x, P.y - 10, 0xffb3e6, 30, 220);
    sfxPlay(SFX_RARE);
    char b[48]; snprintf(b, sizeof b, T("¡Vínculo! %d movimientos a la vez"), grpSize(tg)); banner(b, 2.6f);
    if (gNP == 1) gPS = PS_RUN;
}
void playBondSkip() { gBondAskN = nMoves(); if (gNP == 1) gPS = PS_RUN; }
int playWeather(float* left) { if (left) *left = gWx ? gWxDur - gWxT : 0; return wxLevel() > 0 ? gWx : 0; }
const char* weatherName(int k) { return k >= 0 && k < 6 ? T(WX_NAMES[k]) : ""; }
const char* weatherHint(int k) { return k >= 0 && k < 6 ? T(WX_HINT[k]) : ""; }
u32 weatherColor(int k) { return WX_COL[k]; }
float playCdFrac(int b) {
    if (gMoves[b].id < 0) return 0;
    float cd = fmaxf(0.05f, gMoves[b].v[K_CD] * P.cdMul);
    return clampf(gMoves[b].cd / cd, 0, 1);
}

static void updateMoves(float dt, u32 down) {
    gCur->sprayCd=fmaxf(0,gCur->sprayCd-dt);gCur->sprayT=fmaxf(0,gCur->sprayT-dt);
    int group=gActive>=0?gMoves[gActive].grp:-1;
    if(group!=gCur->metroGroup){gCur->metroGroup=group;gCur->metroT=0;if(hasItem(19)&&gCur->sprayCd<=0){gCur->sprayT=8;gCur->sprayCd=12;}}else if(group>=0)gCur->metroT+=dt;
    if (P.restT > 0) { gManualDown = 0; return; }
    gTarget = nearestEnemy(P.x, P.y, 520);
    if (gTarget >= 0) {
        float dx = gE[gTarget].x - P.x, dy = gE[gTarget].y - 8 - P.y + 8;
        P.aim = atan2f(dy, dx);
    } else P.aim = atan2f(gAimY, gAimX);
    static const u32 keys[4] = {KEY_X, KEY_Y, KEY_B, KEY_A};
    // pulsar un botón elige ese ataque (o grupo fusionado); sólo el activo se lanza
    for (int b = 0; b < 4; b++) {
        if (!((down & keys[b]) || (gManualDown & (1u << b))) || gMoves[b].id < 0) continue;
        if (!inActive(b)) {
            if (hasItem(1) && gActive >= 0 && gMoves[gActive].id >= 0) continue;
            gActive = b;
            for (int k = 0; k < 4; k++) if (inActive(k)) gMoves[k].cd = fminf(gMoves[k].cd, fmaxf(0.05f, gMoves[k].v[K_CD] * P.cdMul) * 0.35f);
            fxRing(P.x, P.y - 8, 6, 34, TYPE_RGB[MOVES[gMoves[b].id].type], 0.3f, 3);
            sfxPlay(SFX_UI);
        } else gActive = b;
    }
    if (gActive < 0 || gMoves[gActive].id < 0) { gActive = -1; for (int b = 0; b < 4; b++) if (gMoves[b].id >= 0) { gActive = b; break; } }
    for (int b = 0; b < 4; b++) {
        MoveInst& m = gMoves[b]; if (m.id < 0) continue;
        if (MOVES[m.id].kind == MK_ORBIT) continue;
        m.cd -= dt;
        if (!inActive(b)) { if (m.cd < 0) m.cd = 0; continue; }
        if (m.cd > 0) continue;
        bool pressed = false;
        if (needsTarget(MOVES[m.id].kind) && !pressed) {
            if (gTarget < 0 || distf(P.x, P.y, gE[gTarget].x, gE[gTarget].y) > reachOf(m)) { m.cd = 0.05f; continue; }
        } else if (!needsTarget(MOVES[m.id].kind) && !pressed) {
            // los de zona / mejora no se gastan si no hay nadie cerca
            int k = MOVES[m.id].kind;
            if (k != MK_TRAIL && k != MK_BUFF && k != MK_REST && gTarget < 0) { m.cd = 0.1f; continue; }
            if (k == MK_BUFF && (gTarget < 0 || distf(P.x, P.y, gE[gTarget].x, gE[gTarget].y) > 300)) { m.cd = 0.2f; continue; }
        }
        unsigned ramp=P.rampN[b];if(gTime-P.rampAt[b]>2.5f)ramp=0;
        float damageBefore=m.v[K_DMG];if(m.v[K_RAMP]>0)m.v[K_DMG]*=CombatBalance::ramp(ramp,m.v[K_RAMP],m.v[K_RAMPMAX]>0?m.v[K_RAMPMAX]:4);
        float countBefore=m.v[K_COUNT];if(hasItem(20)&&countBefore>=2)m.v[K_COUNT]++;
        bool cast=castMove(b);m.v[K_COUNT]=countBefore;m.v[K_DMG]=damageBefore;
        if (cast) {
            if(DEX_NUM[P.di]==648&&m.id==MOVE_RELIC_SONG){int f=formFind(648,"pirouette");formWear(P.form==f?-1:f);}

            if(m.v[K_RAMP]>0){P.rampN[b]=ramp+1;P.rampAt[b]=gTime;}
            P.castN[b]++;
            if(gJ&&(!strcmp(MOVE_IDS[m.id],"dive")||!strcmp(MOVE_IDS[m.id],"phantom-force")||!strcmp(MOVE_IDS[m.id],"dig")||!strcmp(MOVE_IDS[m.id],"fly"))&&++P.escapeN[b]>=10){
                m.id=-1;P.escapeN[b]=0;P.restT=0;P.invuln=0;gActive=-1;banner(T("¡Arceus ha roto tu movimiento!"),3);continue;
            }
            const float* v = m.v;
            if (v[K_GAINAMOUNT] > 0) {
                int stat = (int)v[K_GAINSTAT];
                if (stat >= 0 && stat < 6) { P.gainAmt[stat] = fminf(v[K_GAINAMOUNT] * fmaxf(1, v[K_GAINSTACKS]), P.gainAmt[stat] + v[K_GAINAMOUNT]); P.gainT[stat] = fmaxf(1, v[K_GAINDUR]); }
            }
            if (v[K_RECOIL] > 0) P.hp = fmaxf(1, P.hp - P.maxHp * v[K_RECOIL]);
            if (v[K_TIRED] > 0) P.restT = v[K_TIRED];
            m.cd = fmaxf(fmaxf(0.05f, m.v[K_MINCD]), m.v[K_CD] * P.cdMul*(P.altarT[3]>0?.6f:1)*((abilityExt()==AX_PRANKSTER&&MOVES[m.id].kind==MK_BUFF)?.7f:1));
            if (m.v[K_BOOST] > 0 && frand() < m.v[K_BOOST]) {
                P.buffAtk = fmaxf(P.buffAtk, 0.08f); P.buffSpd = fmaxf(P.buffSpd, 0.08f);
                P.buffAtkT = fmaxf(P.buffAtkT, 6); P.buffSpdT = fmaxf(P.buffSpdT, 6);
                fxText(P.x, P.y - 30, "¡Ataque y Velocidad suben!", 0xc9d6ff, 0.45f);
            }
            { int ak = actKindOf(MOVES[m.id].kind);
              if (ak >= 0) { P.actK = ak + 1; P.actS = gTime; P.actD = clampf(m.cd * 0.9f, 0.25f, 0.55f);
                  float ax = cosf(P.aim), ay = sinf(P.aim); P.actDir = fabsf(ax) > fabsf(ay) ? (ax > 0 ? 1 : 3) : (ay > 0 ? 0 : 2); } }
            if (hasItem(7) && MOVES[m.id].kind != MK_ORBIT && MOVES[m.id].kind != MK_TRAIL) P.hp = fmaxf(1, P.hp - fmaxf(1, P.maxHp * 0.01f));
        }
        else m.cd = 0.1f;
    }
    gManualDown = 0;
}

// Vista local del mundo procedural. Los marcadores siguen a los eventos activos.
static void mapMark(float wx, float wy, float px, float py, const char* label, u32 color) {
    float x = clampf(160 + (wx - px) * (9.0f / 64), 20, 300);
    float y = clampf(113 + (wy - py) * (9.0f / 64), 38, 188);
    C2D_DrawCircleSolid(x, y, 0.65f, 7, COL(0, 0, 0, 230));
    C2D_DrawCircleSolid(x, y, 0.66f, 5, color);
    text(label, x, y - 8, 0.32f, COL(255, 255, 255, 255), true);
}
void playDrawMap(int localPlayer) {
    int who = localPlayer >= 0 && localPlayer < gNP ? localPlayer : 0;
    float px = gC[who].p.x, py = gC[who].p.y;
    // 32 x 18 muestras, centradas en el jugador, sobre un mundo sin límites fijos.
    for (int j = 0; j < 18; j++) for (int i = 0; i < 32; i++) {
        float wx = px + (i - 15.5f) * 64, wy = py + (j - 8.5f) * 64;
        int tx = (int)floorf(wx / TS), ty = (int)floorf(wy / TS);
        u32 c = liquidTile(tx, ty) ? COL(48, 104, 165, 255) : COL(65, 102, 72, 255);
        if (!liquidTile(tx, ty) && propAt(tx, ty, nullptr) != PR_NONE) c = COL(43, 70, 48, 255);
        C2D_DrawRectSolid(16 + i * 9, 32 + j * 9, 0.3f, 9, 9, c);
    }
    if (gPortal && !gArena) mapMark(gPortalX, gPortalY, px, py, "F", COL(184, 89, 255, 255));
    for (int i = 0; i < MAXE; i++) if (gE[i].on && gE[i].beh == B_THIEF)
        mapMark(gE[i].x, gE[i].y, px, py, gE[i].st == 1 ? "G" : "M", gE[i].st == 1 ? COL(255, 176, 42, 255) : COL(255, 235, 90, 255));
    if (gLost.on && !gArena) {
        mapMark(gLost.tx, gLost.ty, px, py, "D", COL(50, 225, 130, 255));
        mapMark(gLost.x, gLost.y, px, py, "P", COL(120, 255, 185, 255));
    }
    mapMark(px, py, px, py, "", COL(255, 255, 255, 255));
    if (gNP > 1 && !gC[1 - who].dead) mapMark(gC[1 - who].p.x, gC[1 - who].p.y, px, py, "2", COL(90, 200, 255, 255));
}

// ---------------------------------------------------------------- eventos: ladrón de monedas y grieta
static bool freeSpot(float x, float y) {
    int tx = (int)floorf(x / TS), ty = (int)floorf(y / TS);
    return !liquidTile(tx, ty) && propAt(tx, ty, nullptr) == PR_NONE;
}
static void ringPos(float minD, float maxD, float* ox, float* oy) {
    for (int i = 0; i < 14; i++) {
        float a = frand() * 6.283f, d = frange(minD, maxD);
        *ox = P.x + cosf(a) * d; *oy = P.y + sinf(a) * d;
        if (freeSpot(*ox, *oy)) return;
    }
}
static bool anyBoss() { for (int i = 0; i < MAXE; i++) if (gE[i].on && gE[i].boss) return true; return false; }

static void thiefSpawn() {
    bool gold = frand() < 0.25f && dexIndexOf(1000) >= 0 && sprHas(1000);
    int di = dexIndexOf(gold ? 1000 : 52);
    if (di < 0 || !sprHas(DEX_NUM[di])) return;
    Def d; memset(&d, 0, sizeof d); d.di = di; d.beh = B_THIEF;
    float x = P.x + 250, y = P.y; ringPos(230, 300, &x, &y);
    int s = spawnEnemy(d, x, y, false, false, gTime);
    if (s < 0) return;
    Enemy& e = gE[s];
    e.hp = e.maxHp = 60 * (1 + gTime / 95) * (gold ? 1.5f : 1);
    e.spd = 92; e.dmg = 0; e.xp = 0; e.st = gold ? 1 : 0; e.t = 0; e.t2 = 0;
    char b[48]; snprintf(b, sizeof b, T(gold ? "¡%s con tickets! ¡Atrápalo!" : "¡%s con monedas! ¡Atrápalo!"), pname(di)); banner(b, 3.4f);
    sfxPlay(SFX_RARE);
    fxRing(x, y - 8, 6, 50, 0xffd23f, 0.5f, 3);
}
static void thiefLoot(Enemy& e) {
    bool gold = e.st == 1;
    fxBurst(e.x, e.y - 8, 0xffd23f, 16, 140);
    fxRing(e.x, e.y - 8, 6, 70, 0xffd23f, 0.5f, 4);
    sfxPlay(SFX_RARE);
    int n = gold ? 6 : 20;
    if (gold) { dropPick(3, e.x, e.y - 10, 10); fxText(e.x, e.y - 30, "+10 Tickets", 0xffd23f, 0.6f); }
    for (int i = 0; i < n; i++) dropPick(1, e.x + frange(-28, 28), e.y + frange(-20, 20), 5);
}

static void lostSpawn() {
    static short pool[DEX_N]; int n = 0;
    for (int i = 0; i < DEX_N; i++) if (DEX[i].rarity <= 3 && !DEX[i].leg && DEX_NUM[i] < 1000 && sprHas(DEX_NUM[i])) pool[n++] = i;
    if (!n) return;
    float x = P.x + 250, y = P.y, tx = P.x - 250, ty = P.y;
    ringPos(220, 300, &x, &y);
    bool ok = false;
    for (int i = 0; i < 30 && !ok; i++) {
        float a = frand() * 6.283f, d = frange(700, 850);
        tx = x + cosf(a) * d; ty = y + sinf(a) * d * 0.85f;
        ok = freeSpot(tx, ty);
    }
    if (!ok) return;
    gLost = {true, false, false, pool[rnd() % n], 0, 0, x, y, tx, ty, 100, 0, 0, 0, 12};
    char b[56]; snprintf(b, sizeof b, T("¡%s se ha perdido! Llévalo a la marca verde"), pname(gLost.di)); banner(b, 3.6f);
    sfxPlay(SFX_RARE);
}
static void lostEnd(const char* msg) {
    char b[56]; snprintf(b, sizeof b, msg, pname(gLost.di)); banner(b, 3.0f);
    gLost.on = false; gLostT = frange(240, 300);
}
static void lostUpdate(float dt) {
    if (!gLost.on) return;
    gLost.t += dt; gLost.moving = false;
    if (gLost.flash > 0) gLost.flash -= dt;
    if (!gLost.follow) {
        for (int i = 0; i < gNP; i++) {
            Player& q = gC[i].p;
            if (!gC[i].dead && distf(q.x, q.y, gLost.x, gLost.y) < 12 + gLost.r + 18) {
                gLost.follow = true; gLost.who = i;
                char b[56]; snprintf(b, sizeof b, T("¡%s te sigue! Llévalo a la marca verde"), pname(gLost.di)); banner(b, 3.0f);
                sfxPlay(SFX_UI); break;
            }
        }
    } else {
        int w = gC[gLost.who].dead ? (gC[0].dead ? 1 : 0) : gLost.who;
        Player& q = gC[w].p;
        float d = distf(gLost.x, gLost.y, q.x, q.y), keep = 12 + gLost.r + 14;
        if (d > keep) {
            float sp = fminf(d - keep, fmaxf(120, q.spd * 1.15f) * dt), ux = (q.x - gLost.x) / d, uy = (q.y - gLost.y) / d;
            float nx = gLost.x + ux * sp, ny = gLost.y + uy * sp;
            if (freeSpot(nx, gLost.y)) gLost.x = nx;
            if (freeSpot(gLost.x, ny)) gLost.y = ny;
            gLost.moving = true;
            if (fabsf(ux) > fabsf(uy)) gLost.dir = ux > 0 ? 1 : 3; else gLost.dir = uy > 0 ? 0 : 2;
        }
        if (distf(gLost.x, gLost.y, gLost.tx, gLost.ty) < 56) {
            for (int i = 0; i < 12; i++) dropPick(1, gLost.tx + frange(-40, 40), gLost.ty + frange(-30, 30), 5);
            dropPick(3, gLost.tx, gLost.ty - 12, 1);
            for (int i = 0; i < gNP; i++) { Sc sc(i); if (!gC[i].dead) { healPlayer(P.maxHp * 0.5f); fxRing(P.x, P.y, 6, 70, 0x5fe08a, 0.5f, 3); } }
            fxBurst(gLost.tx, gLost.ty - 10, 0x7dffb0, 24, 180);
            sfxPlay(SFX_LEVEL);
            int di = gLost.di; char b[56];
            if (frand() < 0.2f && !gSave.owned[di]) { gSave.owned[di] = 1; snprintf(b, sizeof b, T("¡%s se une a tu colección!"), pname(di)); }
            else snprintf(b, sizeof b, T("¡Has llevado a %s a casa! Te lo agradece"), pname(di));
            banner(b, 3.4f);
            gLost.on = false; gLostT = frange(240, 300);
            return;
        }
    }
    if ((gLost.hitCd -= dt) <= 0) {
        float dmg = 0;
        for (int i = 0; i < MAXE; i++) {
            Enemy& e = gE[i];
            if (e.on && e.beh != B_THIEF && distf(e.x, e.y, gLost.x, gLost.y) < e.r + gLost.r) dmg += 4 + e.dmg * 0.12f;
        }
        if (dmg > 0) {
            gLost.hitCd = 0.5f; gLost.hp -= fminf(30, dmg); gLost.flash = 0.1f;
            fxBurst(gLost.x, gLost.y - 10, 0xff5f6d, 4, 60);
            if (gLost.hp <= 0) { lostEnd("¡%s se ha asustado y ha huido…!"); return; }
        }
    }
    if (gLost.t > 120) lostEnd("%s se ha cansado de esperar y se ha ido…");
}

static void riftOpen() {
    bool any = false;
    for (int i = 0; i < DEX_N; i++) if (DEX[i].leg && sprHas(DEX_NUM[i])) { any = true; break; }
    if (!any) return;
    gPortalX = P.x + 450; gPortalY = P.y;
    ringPos(380, 560, &gPortalX, &gPortalY);
    gPortal = true; gPortalT = 45; gRiftMiss = 0;
    banner("¡Se abrió una grieta!", 3.2f); sfxPlay(SFX_BOSS); gShake = fmaxf(gShake, 0.4f);
}
static void riftEnter() {
    static short leg[DEX_N]; int n = 0;
    for (int i = 0; i < DEX_N; i++) if (DEX[i].leg && sprHas(DEX_NUM[i])) leg[n++] = i;
    if (!n) { gPortal = false; return; }
    memcpy(sE, gE, sizeof gE); memcpy(sP, gP, sizeof gP); memcpy(sF, gF, sizeof gF);
    memset(gE, 0, sizeof gE); memset(gS, 0, sizeof gS); memset(gES, 0, sizeof gES); memset(gH, 0, sizeof gH);
    memset(gP, 0, sizeof gP); memset(gF, 0, sizeof gF);
    gWx = 0;
    gArena = true; gArenaDead = false; gArenaT = 0; gArenaEnd = 0; gPortal = false; gLost.on = false;
    gArenaX = gPortalX; gArenaY = gPortalY;
    for (int i = 0; i < gNP; i++) {
        Ctx& c = gC[i];
        gSavedX[i] = c.p.x; gSavedY[i] = c.p.y;
        c.target = -1; c.adead = false;
        if (c.dead) { c.dead = false; c.p.hp = c.p.maxHp * 0.3f; }
        c.p.x = gArenaX + (gNP > 1 ? (i ? 30 : -30) : 0); c.p.y = gArenaY + 160; c.p.vx = c.p.vy = 0; c.p.invuln = 1.5f;
    }    int di = leg[rnd() % n];
    Def d; memset(&d, 0, sizeof d);
    d.di = di; d.beh = B_CHASE; d.hp = 1; d.spd = 58; d.dmg = 1; d.xp = 0;
    int s = spawnEnemy(d, gArenaX, gArenaY - 120, true, false, 0);
    if (s >= 0) {
        Enemy& e = gE[s];
        e.legend = true; e.hp = e.maxHp = DIFFICULTY[gDifficulty].boss*(5000 + 6 * gTime) * (gNP > 1 ? 1.8f : 1.0f);
        e.spd = 58; e.dmg = (45 + gTime * 0.05f)*DIFFICULTY[gDifficulty].damage; e.shotDmg = e.dmg * 0.55f; e.xp = 0; e.shotCd = 1.1f; e.range = 260;
    }
    char b[48]; snprintf(b, sizeof b, T("¡%s te desafía!"), pname(di)); banner(b, 3.4f);
    musicPlay(MUS_BOSS); sfxPlay(SFX_BOSS); gShake = fmaxf(gShake, 0.6f);
}
static void riftExit(bool won, bool dead) {
    memcpy(gE, sE, sizeof gE); memcpy(gP, sP, sizeof gP); memcpy(gF, sF, sizeof gF);
    memset(gS, 0, sizeof gS); memset(gES, 0, sizeof gES); memset(gH, 0, sizeof gH);
    gArena = false;
    for (int i = 0; i < gNP; i++) {
        Ctx& c = gC[i];
        c.target = -1;
        c.p.x = gSavedX[i]; c.p.y = gSavedY[i]; c.p.vx = c.p.vy = 0; c.p.invuln = 2.5f;
        if (won) { c.p.hp = fminf(c.p.maxHp, c.p.hp + c.p.maxHp * 0.3f); c.bonds++; c.bondAskN = -1; }
        else if (dead || c.adead) c.p.hp = c.p.maxHp * 0.35f;
        c.adead = false;
    }
    if (won) {
        gRifts++;
        for(int ci=0;ci<gNP;ci++){Sc sc(ci);if(formEligible()){gCur->formOffer=true;if(gNP==1)gPS=PS_LEVELUP;}}
        banner("¡Grieta superada! ¡Vínculo!", 2.8f);
        fxRing(P.x, P.y - 8, 8, 90, 0xff8ad8, 0.7f, 5);
    }
    else banner("La grieta se cierra…", 2.8f);
    gRiftChk = 30;
    musicPlay(MUS_BATTLE);
}
static void riftWin(Enemy& e) {
    if(!playWeeklyActive()&&DEX[e.di].t1<18)gSave.arenaTypes|=1u<<DEX[e.di].t1;
    eggOnRift(DEX[e.di].gen);
    gSave.legends[e.di] = 1;
    for (int i = 0; i < MAXE; i++) gE[i].on = false;
    fxBurst(e.x, e.y - 10, 0xe0a0ff, 30, 190);
    fxRing(e.x, e.y - 10, 8, 130, 0xe0a0ff, 0.7f, 5);
    sfxPlay(SFX_BOSS); gShake = 0.8f;
    if (frand() < 0.5f) dropPick(3, e.x, e.y - 10, 10);
    for (int i = 0; i < 10; i++) dropPick(1, e.x + frange(-30, 30), e.y + frange(-20, 20), 8);
    for (int i = 0; i < MAXP; i++) if (gP[i].on) gP[i].t = 30;
    gArenaEnd = 3.5f;
    banner("¡Legendario derrotado!", 3.2f);
}
// ---------------------------------------------------------------- Sentencia de Arceus
#include "play_judgment.inc"
static bool judgeStart() {
    gJArDi = -1;
    for (int i = 0; i < DEX_N; i++) if (DEX_NUM[i] == (gHwRun ? 94 : 493) && sprHas(DEX_NUM[i])) gJArDi = i;
    if (gJArDi < 0) return false;
    memset(gE, 0, sizeof gE); memset(gS, 0, sizeof gS); memset(gES, 0, sizeof gES); memset(gH, 0, sizeof gH);
    memset(gP, 0, sizeof gP); memset(gF, 0, sizeof gF);
    float best = 0; int n = gJNs < 30 ? gJNs : 30;
    float sum = 0; static float tmp[30];
    for (int i = 0; i < n; i++) tmp[i] = gJSamp[i];
    for (int i = 0; i < n; i++) for (int k = i + 1; k < n; k++) if (tmp[k] > tmp[i]) { float x = tmp[i]; tmp[i] = tmp[k]; tmp[k] = x; }
    int m = n < 6 ? n : 6;
    for (int i = 0; i < m; i++) sum += tmp[i];
    best = m ? sum / m : 0;
    gJBase = fmaxf(2000, best * 3);
    gWx = 0; gPortal = false; gLost.on = false;
    gArena = true; gArenaDead = false; gArenaT = 0; gArenaEnd = 0; ARENA_H = 768;
    gArenaX = P.x; gArenaY = P.y;
    for (int i = 0; i < gNP; i++) {
        Ctx& c = gC[i];
        c.target = -1; c.adead = false; c.dead = false;
        if (gNP > 1) { c.p.x = gArenaX + (i ? 30 : -30); c.p.y = gArenaY; c.p.vx = c.p.vy = 0; }
        c.p.invuln = 5; c.p.hp = c.p.maxHp;
    }
    memset(&gJA,0,sizeof gJA);gJA.last=-1;
    gJ = 1; gJT = 0; gJN = 0; gJDowns = 0; gJBossT = 5; gJCast = 3; gJTouch = 0; gJLift = 700;
    gJX = gArenaX; gJY = gArenaY - 140; gJDir = 0; gJMoving = false;
    gSave.stat[SB_JUDGE]++;
    if (gHwRun||gWinterRun) gCandy += 60;
    banner(gHwRun ? "LA NOCHE ESPECTRAL DE GENGAR" : "LA SENTENCIA DE ARCEUS", 3.2f);
    musicPlay(MUS_BOSS); sfxPlay(SFX_BOSS); gShake = fmaxf(gShake, 0.8f);
    return true;
}
static void judgeSpawnLegend() {
    static short leg[DEX_N]; int n = 0;
    for (int i = 0; i < DEX_N; i++) if (DEX[i].leg && DEX_NUM[i] != 493 && sprHas(DEX_NUM[i])) leg[n++] = i;
    if (!n) return;
    int di = leg[rnd() % n];
    float k = powf(2.0f, (float)(gJN < 100 ? gJN : 100));
    Def d; memset(&d, 0, sizeof d);
    d.di = di; d.hp = 1; d.spd = 60; d.dmg = 1;
    u8 t1 = DEX[di].t1, t2 = DEX[di].t2;
    bool rng = false;
    static const u8 R[] = {10, 3, 13, 17, 1, 2, 5, 14};
    for (u8 r : R) if (t1 == r || t2 == r) rng = true;
    d.beh = rng ? B_RANGED : B_CHARGER;
    int s = spawnEnemy(d, P.x, P.y, true, false, 0);
    if (s < 0) return;
    Enemy& e = gE[s];
    float ang = frand() * 6.2832f;
    e.x = clampf(gArenaX + cosf(ang) * (ARENA_H - 30), gArenaX - ARENA_H + 30, gArenaX + ARENA_H - 30);
    e.y = clampf(gArenaY + sinf(ang) * (ARENA_H - 30), gArenaY - ARENA_H + 30, gArenaY + ARENA_H - 30);
    e.judge = true; e.hp = e.maxHp = gJBase * k*DIFFICULTY[gDifficulty].boss;
    e.dmg = (30 + gTime / 20) * k*DIFFICULTY[gDifficulty].damage; e.shotDmg = (16 + gTime / 40) * k*DIFFICULTY[gDifficulty].damage; e.xp = 500 + gTime * 1.2f;
    e.shotCd = 1.3f; e.range = 260;
    e.spd = fmaxf(clampf(48 + (baseSpd(DEX[di]) - 78) * 0.6f, 48, 105), P.spd * P.spdMul * 0.8f);
    gJN++;
}
static void judgeSpawnArceus() {
    gJPlate = gHwRun ? 13 : 1 + (int)(rnd() % 17);
    Def d; memset(&d, 0, sizeof d);
    d.di = gJArDi; d.hp = 1; d.spd = 0; d.dmg = 0; d.beh = B_CHARGER;
    int sl = spawnEnemy(d, gJX, gJY, false, false, 0);
    if (sl >= 0) { Enemy& a = gE[sl]; a.arceus = true; a.maxHp = a.hp = 20000; a.r = 14; a.xp = 0; a.dmg = 0; a.shotDmg = 0; }
    char b[96]; if (gHwRun) snprintf(b, sizeof b, "%s", T("¡El gran Gengar te ha arrastrado a su Noche Espectral!")); else snprintf(b, sizeof b, T("¡Arceus lleva una Placa de tipo %s!"), typeName(gJPlate));
    banner(b, 3.4f);
}
static void judgeUpdate(float dt) {
    DamageSourceScope damageSource(gDamageSource,gJPlate,1,dexIndexOf(493));
    gJT += dt;if(!playWeeklyActive()&&gJT>gSave.bestJudgeSeconds)gSave.bestJudgeSeconds=(u32)gJT;
    if (gJ == 1) {
        gJLift = fmaxf(0, 700 * (1 - gJT / 3.2f));
        for (int i = 0; i < gNP; i++) gC[i].p.invuln = fmaxf(gC[i].p.invuln, 1);
        if (gJT >= 3.2f) { judgeSpawnArceus(); gJ = 2; gJT = 0; gJLift = 0; gShake = 0.6f; sfxPlay(SFX_BOSS); fxRing(gJX, gJY - 10, 8, 160, 0xffe070, 0.8f, 6); }
        return;
    }
    // Arceus persigue al jugador más cercano y cada vez va más rápido
    int tgt = nearPlayer(gJX, gJY); if (tgt < 0) tgt = 0;
    Ctx& tc = gC[tgt];
    float dx = tc.p.x - gJX, dy = tc.p.y - gJY, dl = sqrtf(dx * dx + dy * dy) + 0.001f;
    float sp = fmaxf(70,tc.p.spd*tc.p.spdMul*(fminf(1.22f,.74f+gJT*.013f)+fmaxf(0,gJT-300)*.0015f));
    if(gJA.dashes>0)sp=0;
    gJMoving = dl > 6;
    if (gJMoving) { gJX += dx / dl * sp * dt; gJY += dy / dl * sp * dt; gJDir = (u8)(fabsf(dx) > fabsf(dy) ? (dx > 0 ? 2 : 1) : (dy > 0 ? 0 : 3)); }
    float lo = ARENA_H - 20;
    gJX = clampf(gJX, gArenaX - lo, gArenaX + lo); gJY = clampf(gJY, gArenaY - lo, gArenaY + lo);
    gJTouch -= dt;
    if (gJTouch <= 0) {
        for (int i = 0; i < gNP; i++) {
            if (gC[i].dead || distf(gC[i].p.x, gC[i].p.y, gJX, gJY) >= 26) continue;
            Sc sc(i);
            gJTouch = 0.9f; P.invuln = 0;
            float pct = fminf(1, 0.4f + fmaxf(0, gJT - 420) / 180 * 0.6f);
            hurtPlayer(P.maxHp * pct, 0, -1, true);
            fxRing(P.x, P.y - 8, 6, 60, 0xffe070, 0.4f, 4);
        }
    }
    judgeAdvancedStep(dt);
    gJCast-=dt;
    if(gJCast<=0&&gJA.wind<=0&&gJA.dashes<=0) {
        judgeAdvancedCast(tc);gJCast=fmaxf(1.4f,3.2f-gJT*.025f)+gJA.wind;
    }
    gJBossT -= dt;
    if (gJBossT <= 0) { gJBossT = gNP > 1 ? 4 : 5; judgeSpawnLegend(); }
    if (gNP == 1 && (P.hp <= 0 || gArenaDead)) { gPS = PS_OVER; sfxPlay(SFX_OVER); }
}

// Los mismos efectos que en la web; también afectan a los enemigos cercanos.
static bool trapAbility(const Ctx& c, bool sticky) {
    if (c.abil < 0) return false;
    const char* n = ABIL[c.abil].n[1];
    if (!strcmp(n, "Levitate") || !strcmp(n, "Magic Guard")) return true;
    if (!sticky) return false;
    static const char* const names[] = {"Limber", "Own Tempo", "Oblivious", "Inner Focus", "Clear Body", "White Smoke", "Full Metal Body", "Insomnia", "Vital Spirit", "Early Bird", "Shield Dust", "Sweet Veil"};
    for (const char* name : names) if (!strcmp(n, name)) return true;
    return false;
}
static void triggerTrap(int tx, int ty, int kind) {
    if (gNTrapBroken >= 512) return;
    gTrapBroken[gNTrapBroken][0] = tx; gTrapBroken[gNTrapBroken++][1] = ty;
    float x = tx * TS + 16, y = ty * TS + 19;
    u32 col = kind == 0 ? 0xc86bdc : kind == 1 ? 0x8bd94a : 0xff7b3d;
    fxRing(x, y, 6, 74, col, 0.5f, kind == 2 ? 7 : 4);
    fxBurst(x, y, col, kind == 2 ? 40 : 22, kind == 2 ? 260 : 140);
    sfxPlay(kind == 2 ? SFX_BOOM : SFX_HIT);
    int level = gC[0].p.level;
    for (int i = 0; i < MAXE; i++) {
        Enemy& e = gE[i]; if (!e.on || distf(x, y, e.x, e.y - 8) >= 74) continue;
        Sc sc(nearPlayer(e.x, e.y));
        if (kind == 0) { e.poison = fmaxf(e.poison, 5); e.poiT = fmaxf(e.poiT, 4); damageEnemyRaw(e, 14 + level * 3); }
        else if (kind == 1) { e.slow = fmaxf(e.slow, 0.65f); e.slowT = fmaxf(e.slowT, 4.5f); damageEnemyRaw(e, 4); }
        else damageEnemyRaw(e, 90 + level * 18);
    }
    for (int i = 0; i < gNP; i++) {
        Sc sc(i);
        if (gCur->dead || hasItem(13) || distf(x, y, P.x, P.y) >= 74 * 0.7f || trapAbility(*gCur, kind == 1)) continue;
        if (kind == 1) { P.slowT = 3.5f; fxText(P.x, P.y - 28, T("¡Pegajoso!"), col, 0.6f); }
        else { P.invuln = 0; hurtPlayer(P.maxHp * (kind == 0 ? 0.1f : 0.2f), -1, -1, true); }
    }
}
static void checkTrapAt(float x, float y) {
    int tx = (int)floorf(x / TS), ty = (int)floorf(y / TS);
    for (int j = ty - 1; j <= ty + 1; j++) for (int i = tx - 1; i <= tx + 1; i++) {
        int k = trapAt(i, j); if (k >= 0 && distf(x, y, i * TS + 16, j * TS + 19) < 13) triggerTrap(i, j, k);
    }
}
static void trapsUpdate() {
    if (gArena || gNTrapBroken >= 512) return;
    for (int i = 0; i < gNP; i++) if (!gC[i].dead) checkTrapAt(gC[i].p.x, gC[i].p.y);
    for (int i = 0; i < MAXE; i++) if (gE[i].on && !gE[i].boss && DEX[gE[i].di].t1 != 9 && DEX[gE[i].di].t2 != 9) checkTrapAt(gE[i].x, gE[i].y - 8);
}

struct BigP { int tx, ty; float t; bool used; };
static BigP gBigP[6];
static const float CHEST_TIME = 3.5f;
static BigP* bigFind(int tx, int ty, bool make) {
    for (auto& b : gBigP) if (b.used && b.tx == tx && b.ty == ty) return &b;
    if (!make) return nullptr;
    for (auto& b : gBigP) if (!b.used) { b = {tx, ty, 0, true}; return &b; }
    return nullptr;
}
static void bigChestUpdate(float dt) {
    bool near[6] = {};
    for (int i = 0; i < gNP; i++) {
        Player& q = gC[i].p; if (gC[i].dead) continue;
        int tx0 = (int)floorf(q.x / TS), ty0 = (int)floorf(q.y / TS);
        for (int ty = ty0 - 2; ty <= ty0 + 2; ty++)
            for (int tx = tx0 - 2; tx <= tx0 + 2; tx++) {
                if (propAt(tx, ty, nullptr) != PR_BIG) continue;
                float px, py; propPos(tx, ty, &px, &py);
                if (distf(q.x, q.y, px, py - 6) > 46) continue;
                BigP* b = bigFind(tx, ty, true); if (!b) continue;
                if (b->t <= 0) sfxPlay(SFX_UI);
                near[b - gBigP] = true;
            }
    }
    for (int i = 0; i < 6; i++) {
        BigP& b = gBigP[i]; if (!b.used) continue;
        if (near[i]) {
            b.t += dt;
            if (b.t >= CHEST_TIME) {
                float px, py; propPos(b.tx, b.ty, &px, &py);
                fxText(px, py - 30, "¡Abierto!", 0xf2c443, 0.8f);
                breakProp(b.tx, b.ty, PR_BIG); b.used = false;
            }
        } else { b.t -= dt * 1.5f; if (b.t <= 0) b.used = false; }
    }
}
#include "play_world_events.inc"

static void eventsUpdate(float dt) {
    if (gArena) {
        gArenaT += dt;
        float lo = ARENA_H - 10;
        for (int i = 0; i < gNP; i++) { Player& q = gC[i].p; q.x = clampf(q.x, gArenaX - lo, gArenaX + lo); q.y = clampf(q.y, gArenaY - lo, gArenaY + lo); }
        for (int i = 0; i < MAXE; i++) if (gE[i].on) {
            gE[i].x = clampf(gE[i].x, gArenaX - lo, gArenaX + lo); gE[i].y = clampf(gE[i].y, gArenaY - lo, gArenaY + lo);
        }
        if (gEt.active) {eternaZones(dt);return;}
        if (gJ) { judgeUpdate(dt); return; }
        if (gArenaDead) riftExit(false, true);
        else if (gArenaEnd > 0) { gArenaEnd -= dt; if (gArenaEnd <= 0) riftExit(true, false); }
        else if (gArenaT > 120) riftExit(false, false);
        return;
    }
    if(playWeeklyActive()&&WeeklyRules::weather(gWeekly.condition)){gWx=WeeklyRules::weather(gWeekly.condition);gWxT=3;gWxDur=WIN_TIME+3600;}
    worldEventStep(dt);
    trapsUpdate();
    bigChestUpdate(dt);
    bool boss = anyBoss();
    // clima
    if (gWx) {
        gWxT += dt;
        if (gWxT >= gWxDur) gWx = 0;
    } else if (gTime > 120) {
        gWxChk -= dt;
        if (gWxChk <= 0) {
            gWxChk = 60;
            if (frand() < 0.18f) {
                static const float W[3][6] = {{0, 1.5f, 3, 0.5f, 0.5f, 2}, {0, 1, 1, 1, 2.5f, 3}, {0, 3, 0, 3, 0, 1}};
                const float* w = W[gSet % 3]; float tot = 0; for (int k = 1; k < 6; k++) tot += w[k];
                float r = frand() * tot; int k = 1;
                for (; k < 5; k++) { r -= w[k]; if (r <= 0) break; }
                gWx = k; gWxT = 0; gWxDur = frange(55, 75);
                char b[48]; snprintf(b, sizeof b, "%s", T(WX_NAMES[k])); banner(b, 3.0f);
                sfxPlay(SFX_UI);
            }
        }
    }
    gWxChip -= dt;
    if (gWxChip <= 0) {
        gWxChip = 2;
        if (wxLevel() > 0.5f) {
            for (int pi = 0; pi < gNP; pi++) {
                if (gC[pi].dead) continue;
                Sc sc(pi);
                if(hasItem(21)||!wxHurts(pdex().t1,pdex().t2))continue;
                float d = fmaxf(1, P.maxHp * 0.012f);
                if (P.hp > d + 1) { P.hp -= d; char b[12]; snprintf(b, sizeof b, "-%d", (int)d); fxText(P.x, P.y - 28, b, WX_COL[gWx], 0.5f); }
            }
            for (int i = 0; i < MAXE; i++) {
                Enemy& e = gE[i]; if (!e.on || e.boss || e.beh == B_THIEF || !wxHurts(DEX[e.di].t1, DEX[e.di].t2)) continue;
                e.hp -= e.maxHp * 0.02f + 1; e.flash = 0.05f;
                if (e.hp <= 0) killEnemy(e);
            }
        }
    }
    // vínculo pendiente tras vencer a un legendario
    if (gNP == 1 && gBonds > 0 && gArenaEnd <= 0 && gPS == PS_RUN && nMoves() > gBondAskN && playBondNeed()) gPS = PS_BOND;
    gThiefT -= dt;
    if (gThiefT <= 0) {
        if (boss) gThiefT = 8;
        else { thiefSpawn(); gThiefN++; gThiefT = gThiefN < 2 ? frange(240, 360) : 1e9f; }
    }
    if (gLost.on) lostUpdate(dt);

    if (gPortal) {
        gPortalT -= dt;
        if (gPortalT <= 0) { gPortal = false; banner("La grieta se cerró…", 2.5f); }
        else {
            for (int i = 0; i < gNP; i++) if (!gC[i].dead && distf(gC[i].p.x, gC[i].p.y, gPortalX, gPortalY) < 30) { riftEnter(); break; }
        }
    } else if (gTime >= 75 && gTime <= WIN_TIME - 120 && !boss) {
        gRiftChk -= dt;
        if (gRiftChk <= 0) {
            gRiftChk = 30;
            if (frand() < 0.2f * (1 + gRiftMiss)) riftOpen(); else gRiftMiss++;
        }
    }
}

static void fxStep(float dt) {
    gMs = osGetTime();
    for (int i = 0; i < MAXFX; i++) {
        Fx& f = gFx[i]; if (!f.on) continue;
        f.t += dt; f.x += f.vx * dt; f.y += f.vy * dt;
        if (f.kind == FX_PART) { f.vx *= expf(-4 * dt); f.vy *= expf(-4 * dt); }
        if (f.t >= f.life) f.on = false;
    }
    if (gBannerT > 0) gBannerT -= dt;
    if (gShake > 0) gShake -= dt * 2;
}
static void biomeStep() {
    if (gArena || gJ) return;
    int setNow = ((int)(gTime / 240)) % (gHwRun ? 3 : 21);
    static int lastBiome = -1;
    if (setNow != lastBiome) {
        if (lastBiome >= 0) { gSet = setNow + (gHwRun ? 21 : 0); tilesLoad(gSet); banner(T(TILESET_NAMES[gSet]), 3.0f); }
        lastBiome = setNow;
    }
    if (gTime < 0.05f) lastBiome = -1;
}
static void bossMusicStep() {
    bool boss = false; for (int i = 0; i < MAXE; i++) if (gE[i].on && gE[i].boss) boss = true;
    static bool wasBoss; if (wasBoss && !boss) musicPlay(MUS_BATTLE); wasBoss = boss;
}
static void retireEternatus() {
    for (int i = 0; i < MAXE; i++)
        if (gE[i].on && (gE[i].eterna || gE[i].ecore)) gE[i].on = false;
}

#include "play_chase.inc"

void playUpdate(float dt, u32 down, u32 held, int jx, int jy) {
    (void)held;
    fxStep(dt);
    if (gPS != PS_RUN) return;
    gTime += dt;
    if (!gChaseActive&&gTime >= WIN_TIME && !gJ && !gArena && gArenaEnd <= 0) {
        unsigned serial=gSave.stat[SB_JUDGE]+1;
        if(!playWeeklyActive()&&serial%3==0&&gSave.rocketFor!=serial){gSave.rocketFor=serial;saveWrite();gPS=PS_CASINO;return;}
        retireEternatus();
        if (judgeStart()) {if(gWinterRun&&!playWeeklyActive())boxSeasonalDrop();return;}
        gPS = PS_WIN; sfxPlay(SFX_LEVEL); return;
    }
    if (!gJ) {
        gJSecT += dt;
        if (gJSecT >= 1) {
            gJSecT = 0; float b = 0;
            for (int i = 0; i < MAXE; i++) { if (gE[i].on && gE[i].took > b) b = gE[i].took; gE[i].took = 0; }
            gJSamp[gJNs % 30] = b; gJNs++;
        }
    }

    if(!gChaseActive)biomeStep();
    if (gNP == 1) {
        if (down & KEY_SELECT) { if (P.power >= 0 && P.power != 4) powerStart(); else megaStart(); }
        if (down & KEY_R) orbUse(gOrbBind[1]);
        if (down & KEY_L) orbUse(gOrbBind[0]);
        if (gOrbFocusT > 0) gOrbFocusT -= dt;
        if (gOrbLightT > 0) gOrbLightT -= dt;
        gZoom += ((gOrbLightT > 0 ? 0.7f : 1.0f) - gZoom) * clampf(dt * 4, 0, 1);
        gVW = TOP_W / gZoom; gVH = TOP_H / gZoom;
    }

    updatePlayer(dt, jx / 100.0f, jy / 100.0f);
    updateMoves(dt, down);
    orbitsUpdate(dt);
    orbitsCool(dt);
    if(gChaseActive)chaseStep(dt);else if (!gArena) spawnWave(dt);
    updateEnemies(dt);
    updateShots(dt);
    updateFields(dt);
    updateHazards(dt);
    updatePickups(dt);
    levelUpCheck();
    if(!gChaseActive)eventsUpdate(dt);
    bossMusicStep();
}

// un paso fijo del cooperativo: las dos consolas lo ejecutan con las mismas entradas
void playCoopTick(float dt, const CoopIn* in) {
    if (gPS != PS_RUN) return;
    for (int i = 0; i < 2; i++) {
        Sc sc(i);
        u16 cmd = in[i].cmd;
        if (cmd & 0x8000) {
            Card c; memset(&c, 0, sizeof c); c.kind = (cmd >> 8) & 3; c.arg = coopCardArg(cmd);
            if (gCur->pend > 0 || gCur->powerOffer || gCur->evoOffer || gCur->formOffer) playApplyCard(c);
        } else if (cmd & 0x4000) {
            if (gItemNew >= 0) playItemChooseSlot((cmd&7)-1);
        } else if ((cmd & 0x2000) && gCur->bondWait) {
            int b[4], n = 0;
            for (int k = 0; k < 4; k++) if (cmd >> k & 1) b[n++] = k;
            int need = playBondNeed();
            if (need && n >= need) playBondApply(b, n); else playBondSkip();
            gCur->bondWait = false;
        }
    }
    // el vínculo pausa la partida hasta que los dos hayan elegido
    if (gC[0].bondWait || gC[1].bondWait) return;
    gTickN++;
    gTime += dt;
    int lead0 = gC[0].dead ? 1 : 0;
    if (gTime >= WIN_TIME && !gJ && !gArena && gArenaEnd <= 0) {
        retireEternatus();
        bool started; { Sc sc(lead0); started = judgeStart(); }
        if (started) return;
        gPS = PS_WIN; sfxPlay(SFX_LEVEL); return;
    }
    if (!gJ) {
        gJSecT += dt;
        if (gJSecT >= 1) {
            gJSecT = 0; float b = 0;
            for (int i = 0; i < MAXE; i++) { if (gE[i].on && gE[i].took > b) b = gE[i].took; gE[i].took = 0; }
            gJSamp[gJNs % 30] = b; gJNs++;
        }
    }
    biomeStep();
    for (int i = 0; i < 2; i++) {
        Sc sc(i);
        if (gCur->dead) continue;
        if (in[i].btn & 16) { if (P.power >= 0 && P.power != 4) powerStart(); else megaStart(); }
        if (gCur->pend > 0 || gItemNew >= 0) P.invuln = fmaxf(P.invuln, 0.3f);
        gManualDown |= in[i].btn & 15;
        updatePlayer(dt, in[i].jx / 100.0f, in[i].jy / 100.0f);
        updateMoves(dt, 0);
        orbitsUpdate(dt);
    }
    orbitsCool(dt);
    int lead = (gTickN & 1);
    if (gC[lead].dead) lead ^= 1;
    if (!gArena) { Sc sc(lead); spawnWave(dt); }
    updateEnemies(dt);
    updateShots(dt);
    updateFields(dt);
    updateHazards(dt);
    updatePickups(dt);
    for (int i = 0; i < 2; i++) { Sc sc(i); levelUpCheck(); }
    lead = gC[0].dead ? 1 : 0;
    { Sc sc(lead); eventsUpdate(dt); }
    for (int i = 0; i < 2; i++) {
        Sc sc(i);
        if (!gCur->dead && !gArena && gArenaEnd <= 0 && gBonds > 0 && nMoves() > gBondAskN && playBondNeed()) gCur->bondWait = true;
    }
    bossMusicStep();
}
int playCoopBond() { return (gC[gLoc].bondWait ? 1 : 0) | (gC[gLoc ^ 1].bondWait ? 2 : 0); }
void playCoopFrame(float dt) { fxStep(dt); }
u8 playCoopTakeBtn() { u8 b = (u8)(gC[gLoc].manualDown & 15); gC[gLoc].manualDown = 0; return b; }
u32 playCoopChecksum() {
    u32 h = 2166136261u;
    auto mix = [&](u32 v) { h = (h ^ v) * 16777619u; };
    mix(gTickN); mix(rngGet()); mix((u32)(gTime * 1000));
    for (int i = 0; i < 2; i++) { mix((u32)(int)(gC[i].p.x * 8)); mix((u32)(int)(gC[i].p.y * 8)); mix((u32)(int)(gC[i].p.hp * 8)); mix(gC[i].p.level); }
    int n = 0; for (int i = 0; i < MAXE; i++) if (gE[i].on) n++;
    mix(n); mix(gKills); mix(gArena); mix(gJ); mix(gC[0].bondWait | gC[1].bondWait << 1);
    return h;
}
int playCoopPending() { return gC[gLoc].pend + (gC[gLoc].powerOffer || gC[gLoc].evoOffer || gC[gLoc].formOffer ? 1 : 0); }
const char* playChoiceTitle() { return T(gC[gLoc].formOffer ? "Elige una forma" : gC[gLoc].evoOffer ? "Elige una evolución" : gC[gLoc].powerOffer ? "¡Elige un poder de Eternatus!" : "¡Nivel! Elige una mejora"); }
bool playPowerOffer() { return gC[gLoc].powerOffer || gC[gLoc].evoOffer || gC[gLoc].formOffer; }
bool playCoopDead() { return gC[gLoc].dead; }
void playCoopPartner(float* x, float* y, float* hpFrac, bool* dead) {
    const Ctx& o = gC[gLoc ^ 1];
    *x = o.p.x; *y = o.p.y; *hpFrac = clampf(o.p.hp / o.p.maxHp, 0, 1); *dead = o.dead;
}
int playCoopPartnerDi() { return gC[gLoc ^ 1].p.di; }
bool playCoopActive() { return gNP > 1; }

// ---------------------------------------------------------------- reinicio
static void resetWorld(int charIdx) {
    memset(gE, 0, sizeof gE); memset(gS, 0, sizeof gS); memset(gES, 0, sizeof gES); memset(gH, 0, sizeof gH);
    memset(gP, 0, sizeof gP); memset(gF, 0, sizeof gF); memset(gFx, 0, sizeof gFx);
    memset(gBigP, 0, sizeof gBigP); gNBroken = 0; gNTrapBroken = 0; pcInvalidate(); gTime = 0; gSpawnAcc = 0; gSurgeT = 32; gKills = 0; gBossesDown = 0; gCoins = 0; gT1 = gT10 = 0;
    gAltarLedger={};gHordeCount=0;gWorldKind=gWorldLast=gWorldReplace=0;gWorldClock=frange(240,300);memset(gWorldObjects,0,sizeof gWorldObjects);gRunShinies=0;memset(gKillsType, 0, sizeof gKillsType); gChests = gEvolves = gRifts = 0;
    memset(&gEt,0,sizeof gEt);
    gNextBoss = 0; gEternaSpawned = false; gEternaFightT = 0; gNextId = 0; gPS = PS_RUN; gShake = 0; gBannerT = 0; gTickN = 0;
    gArena = gArenaDead = gPortal = false; gThiefN = 0; gThiefT = frange(120, 240); gLost.on = false; gLostT = frange(150, 210); gRiftChk = 30; gRiftMiss = 0;
    gJ = 0; ARENA_H = 320; gJNs = 0; gJSecT = 0; gHazTru = false;
    gWx = 0; gWxChk = 60; gWxChip = 2;
    gHwRun = !playWeeklyActive()&&gNP <= 1 && hwOn(); gCandy = gCandyDrop = 0;
    gChar = charIdx; gSet = gHwRun ? 21 : 0;
}
#include "play_species.inc"

// jugador nuevo: estadísticas de su Pokémon + sus mejoras permanentes
static void ctxInit(int ci, int di, const u8* perm, const int* startMoves, int nStart, bool shiny, int nat, int abil, int look=0,int prestige=0) {
    Sc sc(ci);
    memset(gCur, 0, sizeof(Ctx));
    gActive = -1; gBondAskN = -1; gItem = gItemNew = -1;gCur->extraItems[0]=gCur->extraItems[1]=gCur->extraItems[2]=-1;gCur->itemCapacity=1+!!perm[PU_ITEM2]+(perm[PU_ITEM2]&&perm[PU_ITEM3]);gCur->critPower=perm[PU_CRITPOWER]*.05f; gSashT = -999;
    gCur->shiny = shiny;gCur->rocketSkin=look==65535&&DEX_NUM[di]==150;
    P.di = di;gCur->startDi=di;P.form=P.lookForm=-1;
    const DexE& p = DEX[di];
    int lv[NPERM]; for (int i = 0; i < NPERM; i++) lv[i] = perm[i];
    P.maxHp = p.hp + lv[PU_HP] * 3; P.hp = P.maxHp; P.spd = p.spd * 0.9f;
    P.atkMul = 1 + lv[PU_ATK] * 0.015f; P.spdMul = 1 + lv[PU_SPD] * 0.015f; P.cdMul = 1 - lv[PU_CD] * 0.01f;
    P.dmgReduce = lv[PU_DEF] * 0.0075f; P.itemReduce = 0; P.regen = lv[PU_REGEN] * 0.1f; P.magnet = 78 * (1 + lv[PU_MAGNET] * 0.12f);
    P.xpMul = 1 + lv[PU_XP] * 0.02f; P.coinMul = 1 + lv[PU_COINS] * 0.08f; P.crit = lv[PU_CRIT] * 0.01f;
    P.abilitySashT=-999;P.abilityMood=-1;P.level = 1; P.xpNeed = xpFor(1); P.rerolls = 0; P.dir = 0; P.actK = 0; P.mega = -1; P.power = -1;
    gRerollsLeft = 1 + lv[PU_REROLL];
    gCur->ms = monStats(di, nat); gCur->abil = abil; gCur->nature=nat;
    P.baseHp=p.hp;speciesBegin();
    P.spd = gCur->ms.spd * 0.9f;
    if (abil >= 0) {
        const AbilE& A = ABIL[abil];
        for (int i = 0; i < A.nt; i++) {
            const AbTerm& t = A.t[i];
            switch (t.op) {
                case AO_HP: P.maxHp *= t.k; P.hp = P.maxHp; break;
                case AO_SPEED: P.spdMul *= t.k; break;
                case AO_REGEN: break; // evaluated against current maxHP each frame
                case AO_CRIT: P.crit += t.k; break;
                case AO_MAGNET: P.magnet *= t.k; break;
                case AO_COINS: P.coinMul *= t.k; break;
                case AO_CD: P.cdMul *= t.k; break;
            }
        }
    }
    if(abilityExt()==AX_IMPOSTER){gCur->ms.pa=gCur->ms.sa=gCur->ms.atk=fmaxf(gCur->ms.atk,1.12f);gCur->ms.df=fmaxf(gCur->ms.df,72);gCur->ms.sd=fmaxf(gCur->ms.sd,72);}
    float bonus=1+.002f*clampf(prestige,0,100);
    P.maxHp*=bonus;P.hp=P.maxHp;P.atkMul*=bonus;P.spdMul*=bonus;P.cdMul/=bonus;P.magnet*=bonus;P.xpMul*=bonus;P.coinMul*=bonus;P.regen*=bonus;P.dmgReduce*=bonus;P.crit*=bonus;gCur->critPower*=bonus;
    for (int b = 0; b < 4; b++) { gMoves[b].id = -1; gMoves[b].cd = 0; gMoves[b].grp = 0; }
    for (int i = 0; i < nStart && i < 4; i++) slotPlace(startMoves[i]);
    if(look>0&&look<=NFORMS&&FORMS[look-1].species==DEX_NUM[di]&&FORMS[look-1].kind==0) {P.lookForm=look-1;formWear(look-1);}
    if(DEX_NUM[di]==1024)formWear(formFind(1024,"terastal"));
    gAimX = 0; gAimY = 1; gTarget = -1;
}
static void finishReset() {
    rollRun();
    tilesLoad(gSet);
    gTierNow = 0;
    banner(T(TILESET_NAMES[gSet]), 3.0f);
}
void playReset(int charIdx, const int* startMoves, int nStart) {
    if(playWeeklyActive())rngSet(gWeekly.seed);
    gDifficulty=playWeeklyActive()?0:difficultyClamp(gSave.difficulty,gSave.unlockDifficulty);
    for (int i = 0; i < 4; i++) { gOrbT[i] = -1; gOrbN[i] = 0; } gOrbBind[0] = gOrbBind[1] = -1; gOrbFocusT = gOrbLightT = 0; gZoom = 1; gVW = TOP_W; gVH = TOP_H;
    gNP = 1; gLoc = 0; gCur = &gC[0]; gCi = 0; gMovesL = gC[0].moves;
    memset(gC, 0, sizeof gC);
    resetWorld(charIdx);gWinterRun=!playWeeklyActive()&&winterOn();
    u8 perm[NPERM]; for (int i = 0; i < NPERM; i++) perm[i] = playWeeklyActive()?0:(u8)permLvOf(charIdx, i);
    ctxInit(0, charIdx, perm, startMoves, nStart, !playWeeklyActive()&&gSave.shinyOn[charIdx] && gSave.shiny[charIdx], playWeeklyActive()?0:monNature(charIdx), playWeeklyActive()?(int)DEX_ABIL[charIdx][0]-1:monAbil(charIdx),playWeeklyActive()?0:gSave.look[charIdx],playWeeklyActive()?0:gSave.prestige[charIdx]);
    if(playWeeklyActive()){if(gWeekly.condition==6){P.maxHp=fmaxf(1,roundf(P.maxHp*.5f));P.hp=P.maxHp;P.atkMul*=1.3f;}int weather=WeeklyRules::weather(gWeekly.condition);if(weather){gWx=weather;gWxT=3;gWxDur=WIN_TIME+3600;}}
    finishReset();gChaseActive=gChaseWanted;if(gChaseActive){gChase.begin();chaseStage();}
}
// cooperativo: el anfitrión (0) define personaje/mundo; todo se genera con la misma semilla en las dos consolas
void playResetCoop(int me, const CoopHello* h, u32 seed) {
    gWeekly={};gChaseActive=gChaseWanted=false;
    gDifficulty=h[0].difficulty<3?h[0].difficulty:0;
    gNP = 2; gLoc = me; gCur = &gC[me]; gCi = me; gMovesL = gC[me].moves;
    memset(gC, 0, sizeof gC);
    rngSet(seed);
    resetWorld(h[0].di);gWinterRun=h[0].winter!=0;
    for (int i = 0; i < 2; i++) {
        int sm[2] = {h[i].start[0], h[i].start[1]};
        ctxInit(i, h[i].di, h[i].perm, sm, h[i].nStart, h[i].shiny != 0, h[i].nat < NNAT ? h[i].nat : 0, h[i].abil < NABIL ? h[i].abil : -1,h[i].look,h[i].prestige);
    }
    { Sc sc(0); finishReset(); }
    gC[1].p.x = gC[0].p.x + 26; gC[1].p.y = gC[0].p.y;
    gCur = &gC[me]; gCi = me;
}

PlayState playState() { return gPS; }
void playSetState(PlayState s) { gPS = s; }
RunStats playStats() {
    RunStats r;
    r.time = gTime; r.kills = gKills; r.level = P.level; r.bosses = gBossesDown; r.t1 = gT1 + (int)(gTime / 300); r.t10 = gT10; r.won = gPS == PS_WIN || gJ > 0; r.jdowns = gJDowns; r.candy = gCandy;r.eterna=gEt.won;r.died=gPS==PS_OVER;r.shinies=gRunShinies;
    float base = floorf(gTime / 5) + floorf(gKills * 0.25f) + gBossesDown * 80 + gCoins;
    r.coins = (int)roundf(base * P.coinMul*DIFFICULTY[gDifficulty].reward);
    r.t1=(int)roundf(r.t1*DIFFICULTY[gDifficulty].reward);r.t10=(int)roundf(r.t10*DIFFICULTY[gDifficulty].reward);
    return r;
}
float playHpFrac() { return clampf(P.hp / P.maxHp, 0, 1); }
MissionRun playMissionStats() {
    MissionRun r;
    memset(&r, 0, sizeof r);
    r.kills = gKills; r.bosses = gBossesDown; r.chests = gChests; r.evolves = gEvolves; r.rifts = gRifts;
    r.coins = gCoins; r.level = P.level; r.minutes = gTime / 60;
    r.ct1 = DEX[P.di].t1; r.ct2 = DEX[P.di].t2;
    memcpy(r.killsByType, gKillsType, sizeof r.killsByType);
    return r;
}
float playXpFrac() { return clampf(P.xp / P.xpNeed, 0, 1); }
int playLevel() { return P.level; }
float playTime() { return gTime; }
int playKills() { return gKills; }
int playCoins() { return gCoins; }
int playCharIdx() { return gC[gLoc].startDi; }
int playRerolls() { return gRerollsLeft; }

// ---------------------------------------------------------------- cartas de nivel
static const char* STAT_NAME[10] = {"Vigor", "Potencia", "Carrera", "Reflejos", "Coraza", "Síntesis", "Imán", "Aprendizaje", "Baya Zidra", "Sabiduría"};
static const char* STAT_DESC[10] = {"+20 de vida máxima (y la recupera).", "+10% de daño con todos los movimientos.", "+7% de velocidad.",
                                   "-8% de recarga en todos los movimientos.", "+6% de reducción de daño recibido.", "+0.9 de vida por segundo.",
                                   "+30% de radio de recogida.", "+12% de experiencia ganada.", "Recupera el 45% de tu vida ahora.", "+15% XP"};
static u32 gUiRng = 88172645u;      // las cartas se sortean con su propio RNG para no desincronizar el cooperativo
void playBuildCards(CardSet& cs) {
    Sc local(gLoc);
    if (!gCur->powerOffer && speciesChoice(cs)) return;
    if(!gCur->powerOffer&&formChoice(cs))return;
    if(gCur->powerOffer&&gCur->powerPicking){
        cs.n=0;int types=gCur->powerPicking==3?19:18;
        for(int t=0;t<types;t++){Card& c=cs.c[cs.n++];memset(&c,0,sizeof c);c.kind=3;c.arg=32+t;c.col=t<18?TYPE_RGB[t]:0xffffff;
            snprintf(c.title,sizeof c.title,"%s",t<18?typeName(t):T("Astral"));
            snprintf(c.desc,sizeof c.desc,"%s",T(gCur->powerPicking==3?"Tipo de Teracristal":"Tipo del poder Z"));}
        if(gCur->powerPicking==2){const ZOnly* z=zOnlyFor(DEX_NUM[P.di]);if(z){Card& c=cs.c[cs.n++];memset(&c,0,sizeof c);c.kind=3;c.arg=51;c.col=TYPE_RGB[z->type];snprintf(c.title,sizeof c.title,"%s",T(z->name));}}
        return;
    }
    if (gCur->powerOffer) {
        cs.n = 0;
        auto add = [&](int kind, const char* name, const char* desc, u32 col) {
            Card& cd = cs.c[cs.n++]; memset(&cd, 0, sizeof cd);
            cd.kind = 3; cd.arg = kind;
            snprintf(cd.title, sizeof cd.title, "%s", T(name));
            snprintf(cd.desc, sizeof cd.desc, "%s", T(desc)); cd.col = col;
        };
        int dex = DEX_NUM[P.di];
        if(megaStone()>=0&&megaIndex(dex,megaStone()-11)>=0)
            add(8, "Megaevolución +", "Mega +10 s, -5 s de recarga y +10% de daño.", 0xff8ad8);
        else if (megaIndex(dex, 0) >= 0)
            add(4, "Megaevolución", "Mega durante 40 s sin piedra. Recarga: 90 s.", 0xff8ad8);
        if(megaIndex(dex,1)>=0&&megaStone()<0)add(9,MEGAS[megaIndex(dex,1)].name,"Mega durante 40 s sin piedra. Recarga: 90 s.",0xff8ad8);
        for(int f=0;f<NFORMS;f++)if(FormPowerRules::eligible(FORMS[f].species,FORMS[f].key,dex)&&(FORMS[f].kind==3||FORMS[f].kind==4))
            add(128+f,FORMS[f].name,"40 s en esta forma. Recarga: 90 s.",TYPE_RGB[FORMS[f].t1]);
        add(5, gmaxFor(dex)>=0?"Gigamax":"Dinamax", "12 s: doble vida, +40% daño y pisotón. Recarga: 80 s.", 0xff526e);
        add(6, "Pulsera Z", "15 s de ondas Z; gran explosión final. Recarga: 60 s.", 0xffd23f);
        add(7, "Teracristal", "30 s: +80% a ataques del mismo tipo. Recarga: 75 s.", 0x7fe8ff);
        return;
    }
    u32 svR = rngGet();
    if (gNP > 1) rngSet(gUiRng);
    struct Cand { int kind, arg, w; };
    Cand c[NMOVES + 32]; int n = 0;
    if (nMoves() < 4) {
        const DexE& p = pdex();
        static bool seen[NMOVES]; memset(seen, 0, sizeof seen);
        const NaturalRef& natural = NATURAL_REF[P.di];
        for (int i = 0; i < natural.n; i++) {
            int mid = NATURAL_ALL[natural.off + i];
            if (seen[mid] || ownsMove(mid) || (!playWeeklyActive()&&moveBanned(P.di, mid)) || MOVE_ONLY[mid][0]) continue;
            seen[mid] = true; c[n++] = {0, mid, 6};
        }
        if (P.level >= 10) {
            int dex = DEX_NUM[P.di];
            for (int mid = 0; mid < NMOVES; mid++) {
                if (!MOVE_ONLY[mid][0] || seen[mid] || ownsMove(mid) || (!playWeeklyActive()&&moveBanned(P.di, mid))) continue;
                for (int k = 0; k < 3; k++) if (MOVE_ONLY[mid][k] == dex) {
                    seen[mid] = true;
                    if (n < NMOVES) c[n++] = {0, mid, 30};
                    break;
                }
            }
        }
        if (gNP == 1&&!playWeeklyActive()) {     // MT enseñadas (en cooperativo no: las dos consolas deben ver las mismas cartas)
            int tg[NTM], nt = monTaughtMoves(P.di, tg);
            for (int i = 0; i < nt; i++) { int mid = tg[i]; if (seen[mid] || ownsMove(mid) || (!playWeeklyActive()&&moveBanned(P.di, mid))) continue; seen[mid] = true; if (n < NMOVES) c[n++] = {0, mid, 6}; }
        }
    }
    if(gCur->itemCapacity==3&&playHeldCount()==3)c[n++]={2,10,1};
    int waitStat[10] = {}; int forced[4], nf = 0;
    for (int b = 0; b < 4; b++) if (gMoves[b].id >= 0 && gMoves[b].lvl < 5) c[n++] = {1, b, 9};
    for (int b = 0; b < 4; b++) {
        const MoveInst& m = gMoves[b];
        if (m.id < 0 || m.evo || m.lvl < 5 || EVO_NEED[m.id] < 0 || !EVO_MOVE_MODS[m.id].n) continue;
        if (gStatTaken[EVO_NEED[m.id]] > 0) forced[nf++] = b; else waitStat[EVO_NEED[m.id]] = b + 1;
    }
    for (int s = 0; s < 10; s++) {
        if (s == 7 && gStatTaken[7] >= 15) continue;
        if (s == 9 && gStatTaken[9]) continue;
        c[n++] = {2, s, s == 9 ? 1 : waitStat[s] ? 14 : nMoves() < 4 ? 2 : 4};
    }
    cs.n = 0;
    for (int pick = 0; pick < 4 && (n > 0 || pick < nf); pick++) {
        if (pick < nf) {
            Card& cd = cs.c[cs.n++]; memset(&cd, 0, sizeof cd);
            const MoveInst& m = gMoves[forced[pick]];
            cd.kind = 3; cd.arg = forced[pick];
            snprintf(cd.title, sizeof cd.title, "%s -> %s", T(MOVES[m.id].name), T(EVO_NAME[m.id]));
            snprintf(cd.desc, sizeof cd.desc, "%s", T(EVO_MOVE_MODS[m.id].text)); cd.col = 0xffd23f;
            continue;
        }
        int tot = 0; for (int i = 0; i < n; i++) tot += c[i].w;
        int x = (int)(rnd() % (u32)tot), idx = 0;
        for (; idx < n - 1; idx++) { x -= c[idx].w; if (x < 0) break; }
        Card& cd = cs.c[cs.n++]; memset(&cd, 0, sizeof cd);
        cd.kind = c[idx].kind; cd.arg = c[idx].arg;
        if (cd.kind == 0) {
            const MoveDef& d = MOVES[cd.arg];
            snprintf(cd.title, sizeof cd.title, T("Nuevo: %s"), T(d.name)); snprintf(cd.desc, sizeof cd.desc, "%s", T(d.desc)); cd.col = TYPE_RGB[d.type];
        } else if (cd.kind == 1) {
            const MoveInst& m = gMoves[cd.arg]; const MoveDef& d = MOVES[m.id];
            snprintf(cd.title, sizeof cd.title, T("%s  Nv %d → %d"), T(d.name), m.lvl, m.lvl + 1); snprintf(cd.desc, sizeof cd.desc, "%s", T(d.ups[m.lvl - 1].text)); cd.col = TYPE_RGB[d.type];
        } else {
            snprintf(cd.title, sizeof cd.title, "%s", T(cd.arg==10?"Cuarto objeto":STAT_NAME[cd.arg])); snprintf(cd.desc, sizeof cd.desc, "%s", T(cd.arg==10?"Puedes llevar cuatro objetos":STAT_DESC[cd.arg])); cd.col = 0x8fa3c4;
            if (cd.arg<10&&waitStat[cd.arg]) { snprintf(cd.desc, sizeof cd.desc, T("Evoluciona %s"), T(MOVES[gMoves[waitStat[cd.arg] - 1].id].name)); cd.col = 0xffd23f; }
        }
        c[idx] = c[--n];
    }
    if (gNP > 1) { gUiRng = rngGet(); rngSet(svR); }
}
bool playReroll(CardSet& cs) {
    if (playPowerOffer()) return false;
    if (gRerollsLeft <= 0) return false;
    gRerollsLeft--; playBuildCards(cs); return true;
}
void playApplyCard(const Card& c) {
    bool powerCard = c.kind == 3 && c.arg >= 4 && c.arg <= 9;
    if(c.kind==3&&c.arg==51){
        const ZOnly* z=zOnlyFor(DEX_NUM[P.di]);if(!gCur->powerOffer||gCur->powerPicking!=2||!z)return;
        P.power=2;P.powerType=z->type;P.zExclusive=true;gCur->powerPicking=0;gCur->powerOffer=false;if(gNP==1)gPS=gCur->pend?PS_LEVELUP:PS_RUN;return;
    }
    if(c.kind==3&&c.arg>=32&&c.arg<=50){
        if(!gCur->powerOffer||!gCur->powerPicking||!PowerRules::validType(c.arg-32,gCur->powerPicking==3))return;
        P.zExclusive=false;P.power=gCur->powerPicking;P.powerType=c.arg-32;gCur->powerPicking=0;gCur->powerOffer=false;
        if(gNP==1)gPS=gCur->pend>0?PS_LEVELUP:PS_RUN;return;
    }
    if(c.kind==3&&c.arg>=127){
        int f=c.arg-128;
        if(gCur->powerOffer&&f>=0&&f<NFORMS&&(FORMS[f].kind==3||FORMS[f].kind==4)&&FormPowerRules::eligible(FORMS[f].species,FORMS[f].key,DEX_NUM[P.di])){
            P.power=5;P.powerForm=f;gCur->powerOffer=false;if(gNP==1)gPS=gCur->pend>0?PS_LEVELUP:PS_RUN;return;
        }
        if(!gCur->formOffer)return;
        if(c.arg!=127&&(f<0||f>=NFORMS||FORMS[f].species!=DEX_NUM[P.di]||FORMS[f].kind!=1))return;
        if(f>=0)formWear(f);P.formPicked=true;gCur->formOffer=false;
        if(gNP==1)gPS=gCur->pend>0?PS_LEVELUP:PS_RUN;return;
    }
    if (c.kind == 3 && c.arg >= 64) {
        speciesChoose(c.arg);return;
    }
    if (c.kind == 0) slotPlace(c.arg);
    else if (c.kind == 1) { MoveInst& m = gMoves[c.arg]; if (m.lvl < 5) { m.lvl++; moveRecompute(m); } }
    else if (powerCard) {
        if (!gCur->powerOffer) return;
        if(c.arg==6||c.arg==7){gCur->powerPicking=c.arg==6?2:3;return;}
        P.powerMegaSlot=c.arg==9?1:0;
        P.power = c.arg==9?0:c.arg == 8 ? 4 : c.arg - 4;
        gCur->powerOffer = false;
        banner(T("¡Poder elegido! Pulsa SELECT para usarlo."), 3.5f);
    }
    else if (c.kind == 3) {
        MoveInst& m = gMoves[c.arg]; m.evo = true; if(!playWeeklyActive()&&gCur==&gC[gLoc]&&m.id>=0&&m.id<512)gSave.evolvedMoves[m.id/64]|=1ull<<(m.id%64); moveRecompute(m); gEvolves++;
        fxRing(P.x, P.y - 8, 8, 120, 0xffd23f, 0.8f, 6); fxBurst(P.x, P.y - 14, 0xffe14d, 40, 240); sfxPlay(SFX_RARE);
    }
    else if(c.kind==2&&c.arg==10){if(gCur->itemCapacity==3)gCur->itemCapacity=4;}
    else {
        gStatTaken[c.arg]++;
        switch (c.arg) {
            case 0: P.maxHp += 20; healPlayer(20); break;
            case 1: P.atkMul *= 1.10f; break;
            case 2: P.spdMul *= 1.07f; break;
            case 3: P.cdMul *= 1.0f - 0.08f / (1.0f + 0.08f * (gStatTaken[3] - 1)); break;
            case 4: P.dmgReduce = fminf(0.8f, P.dmgReduce + 0.06f); break;
            case 5: P.regen += 0.9f; break;
            case 6: P.magnet *= 1.3f; break;
            case 7: P.xpMul *= 1.12f; break;
            case 8: healPlayer(P.maxHp * 0.45f); break;
            case 9: P.xpMul *= 1.15f; break;
        }
    }
    if (!powerCard && gCur->pend > 0) gCur->pend--;
    if(gNP==1)gPS=gCur->pend>0?PS_LEVELUP:PS_RUN;
    P.invuln = fmaxf(P.invuln, 0.8f);
    levelUpCheck();
}

// ---------------------------------------------------------------- dibujo
static void quadLine(float x1, float y1, float x2, float y2, float w, u32 col, float z) {
    float dx = x2 - x1, dy = y2 - y1, l = sqrtf(dx * dx + dy * dy);
    if (l < 0.01f) return;
    float nx = -dy / l * w / 2, ny = dx / l * w / 2;
    C2D_DrawTriangle(x1 + nx, y1 + ny, col, x1 - nx, y1 - ny, col, x2 + nx, y2 + ny, col, z);
    C2D_DrawTriangle(x1 - nx, y1 - ny, col, x2 - nx, y2 - ny, col, x2 + nx, y2 + ny, col, z);
}
static void ringDraw(float x, float y, float r, float w, u32 col, float z) {
    int n = r < 20 ? 12 : r < 50 ? 18 : 24;
    float px = x + r, py = y;
    for (int i = 1; i <= n; i++) {
        float a = i * 6.2832f / n, nx = x + cosf(a) * r, ny = y + sinf(a) * r * 0.85f;
        C2D_DrawLine(px, py, col, nx, ny, col, w, z);
        px = nx; py = ny;
    }
}
static void fanDraw(float x, float y, float r, float a0, float a1, u32 col, float z) {
    int n = 8; float px = x + cosf(a0) * r, py = y + sinf(a0) * r * 0.85f;
    for (int i = 1; i <= n; i++) {
        float a = a0 + (a1 - a0) * i / n, nx = x + cosf(a) * r, ny = y + sinf(a) * r * 0.85f;
        C2D_DrawTriangle(x, y, col, px, py, col, nx, ny, col, z);
        px = nx; py = ny;
    }
}
static void circle(float x, float y, float r, u32 col, float z) { C2D_DrawCircleSolid(x, y, z, r, col); }

static void drawFx(float cx, float cy, bool top) {
    for (int i = 0; i < MAXFX; i++) {
        Fx& f = gFx[i]; if (!f.on) continue;
        float p = f.t / f.life, x = f.x - cx, y = f.y - cy;
        int al = (int)(255 * (1 - p));
        u32 hi = lighten(f.rgb, 0.7f);
        const bool trajectory = f.kind == FX_BEAM || f.kind == FX_BOLT;
        StereoLayer effect(y, f.kind == FX_RING || trajectory ? -1 : f.kind == FX_TEXT ? 24 + p * 16 : f.kind == FX_PART ? 6 + p * 18 : 12);
        StereoLayer beam(StereoLayer::Ground, trajectory ? 12 : -1);
        switch (f.kind) {
            case FX_RING: {
                float r = f.r0 + (f.r1 - f.r0) * p;
                ringDraw(x, y, r, f.w + 3, rgbA(darken(f.rgb, 0.5f), al / 2), 0.62f);
                ringDraw(x, y, r, f.w, rgbA(hi, al), 0.64f);
                break;
            }
            case FX_ARC: {
                float r = f.r1 * (0.6f + 0.4f * p), a0 = f.a - f.arc / 2, a1 = f.a + f.arc / 2;
                fanDraw(x, y - 8, r, a0, a1, rgbA(f.rgb, (int)(al * 0.55f)), 0.6f);
                float px = x + cosf(a0) * r, py = y - 8 + sinf(a0) * r * 0.85f;
                for (int k = 1; k <= 8; k++) {
                    float a = a0 + (a1 - a0) * k / 8, nx = x + cosf(a) * r, ny = y - 8 + sinf(a) * r * 0.85f;
                    C2D_DrawLine(px, py, rgbA(0xffffff, al), nx, ny, rgbA(0xffffff, al), 3, 0.66f);
                    px = nx; py = ny;
                }
                break;
            }
            case FX_BEAM: {
                float w = f.w * (1 - p * 0.6f);
                quadLine(x, y, f.x2 - cx, f.y2 - cy, w + 8, rgbA(darken(f.rgb, 0.6f), al / 2), 0.6f);
                quadLine(x, y, f.x2 - cx, f.y2 - cy, w, rgbA(f.rgb, al), 0.62f);
                quadLine(x, y, f.x2 - cx, f.y2 - cy, w * 0.4f, rgbA(0xffffff, al), 0.64f);
                break;
            }
            case FX_BOLT: {
                float x2 = f.x2 - cx, y2 = f.y2 - cy;
                float mx = (x + x2) / 2 + StereoDepth::boltJitter(i, (u32)(gMs / 33), 0);
                float my = (y + y2) / 2 + StereoDepth::boltJitter(i, (u32)(gMs / 33), 1);
                quadLine(x, y, mx, my, 5, rgbA(f.rgb, al), 0.62f); quadLine(mx, my, x2, y2, 5, rgbA(f.rgb, al), 0.62f);
                quadLine(x, y, mx, my, 2, rgbA(0xffffff, al), 0.64f); quadLine(mx, my, x2, y2, 2, rgbA(0xffffff, al), 0.64f);
                break;
            }
            case FX_FLASH: circle(x, y - 6, f.r1 * (0.5f + p * 0.5f), rgbA(hi, al / 2), 0.58f); break;
            case FX_PART: circle(x, y, f.w * (1 - p * 0.5f), rgbA(hi, al), 0.66f); break;
            case FX_BUFF: vfxDraw((int)f.r0, (int)f.r1, (int)(f.t * 12), x, y, 0.66f, 0, 2.0f, 1 - p); break;
            case FX_TEXT: if (top) text(f.txt, x, y - 6, f.w, rgbA(f.rgb, al), true); break;
        }
    }
}

struct DrawItem { float y; u8 kind; short idx; };
static DrawItem gDI[300];
static int diCmp(const void* a, const void* b) { float d = ((const DrawItem*)a)->y - ((const DrawItem*)b)->y; return d < 0 ? -1 : d > 0; }

static void drawFieldsGround(float cx, float cy) {
    for (int i = 0; i < MAXF; i++) {
        Field& f = gF[i]; if (!f.on) continue;
        float x = f.x - cx, y = f.y - cy; u32 rgb = TYPE_RGB[f.type];
        switch (f.kind) {
            case FD_MODERN: {
                int mk = MOVES[f.mid].kind;
                float pulse = 0.6f + 0.4f * sinf(gTime * 5);
                if (mk == MK_COUNTER || mk == MK_DIVE) {
                    ringDraw(x, y, f.r * 0.6f, 3, rgbA(rgb, 200), 0.31f);
                } else if (mk == MK_HAMMER || mk == MK_MARK) {
                    ringDraw(x, y, f.r, 2, rgbA(rgb, 200), 0.31f);
                    quadLine(x - 9, y, x + 9, y, 2, rgbA(rgb, 230), 0.32f);
                    quadLine(x, y - 9, x, y + 9, 2, rgbA(rgb, 230), 0.32f);
                } else {
                    circle(x, y, f.r, rgbA(rgb, 40 + (int)(pulse * 35)), 0.28f);
                    ringDraw(x, y, f.r, 2, rgbA(rgb, 150), 0.29f);
                    if (mk == MK_GEYSER) quadLine(x, y, x, y - 32 * pulse, 9, rgbA(rgb, 180), 0.35f);
                }
                break;
            }
            case FD_MINE: {
                bool armed = f.t >= f.next; float pulse = 0.5f + 0.5f * sinf(f.t * 9);
                circle(x, y, 7, rgbA(darken(rgb, 0.4f), 255), 0.3f); circle(x, y, 5, rgbA(armed ? lighten(rgb, 0.5f * pulse) : rgb, 255), 0.31f);
                ringDraw(x, y, f.r * 0.5f, 1.5f, rgbA(rgb, 70), 0.29f);
                break;
            }
            case FD_METEOR: {
                float p = clampf(f.t / f.life, 0, 1);
                if (f.t < 0) break;
                ringDraw(x, y, f.r * (0.4f + 0.6f * p), 3, rgbA(0xffffff, 150), 0.3f);
                ringDraw(x, y, f.r, 2, rgbA(rgb, 200), 0.3f);
                StereoLayer meteor(y, (1 - p) * 150 + 8);
                circle(x, y - (1 - p) * 150, 10 + p * 4, rgbA(lighten(rgb, 0.5f), 255), 0.7f);
                circle(x, y - (1 - p) * 150, 6, rgbA(0xffffff, 255), 0.71f);
                break;
            }
            case FD_TURRET: {
                circle(x, y, 8, rgbA(darken(rgb, 0.4f), 255), 0.4f);
                StereoLayer turret(y, 8); circle(x, y - 4, 7, rgbA(rgb, 255), 0.41f); circle(x, y - 4, 3, rgbA(0xffffff, 255), 0.42f);
                break;
            }
            case FD_PATCH: {
                int a = (int)(110 * (1 - f.t / f.life) + 40);
                circle(x, y, f.r, rgbA(darken(rgb, 0.6f), a), 0.28f); circle(x, y, f.r * 0.7f, rgbA(rgb, a), 0.29f);
                ringDraw(x, y, f.r, 2, rgbA(lighten(rgb, 0.4f), a + 40), 0.29f);
                break;
            }
            case FD_CHARGE: {
                float p = f.t / f.life;
                StereoLayer charge(y, 12);
                circle(x, y - 8, 6 + p * 18, rgbA(lighten(rgb, 0.4f), 100 + (int)(120 * p)), 0.6f);
                quadLine(x, y - 8, x + f.ca * f.v[K_RADIUS], y - 8 + f.sa * f.v[K_RADIUS], 3, rgbA(rgb, 120), 0.3f);
                break;
            }
            case FD_VORTEX: {
                float ph = f.t * 6;
                circle(x, y, f.r, rgbA(darken(rgb, 0.5f), 70), 0.28f);
                for (int k = 0; k < 3; k++) { float a = ph + k * 2.09f; ringDraw(x + cosf(a) * f.r * 0.3f, y + sinf(a) * f.r * 0.25f, f.r * (0.55f + k * 0.15f), 2.5f, rgbA(lighten(rgb, 0.3f), 170), 0.29f); }
                break;
            }
            case FD_STUN: {
                float p = f.t / f.life;
                ringDraw(x, y, f.r, 3, rgbA(0xffffff, 120 + (int)(100 * p)), 0.3f);
                circle(x, y, f.r * p, rgbA(rgb, 90), 0.29f);
                break;
            }
            case FD_TREMOR:
                ringDraw(x, y, f.r * clampf(f.t / f.life, 0, 1), 5, rgbA(rgb, 190), 0.3f);
                break;
            case FD_CROSS:
                quadLine(x - f.r, y, x + f.r, y, f.a, rgbA(rgb, 90), 0.3f);
                quadLine(x, y - f.r, x, y + f.r, f.a, rgbA(rgb, 90), 0.3f);
                break;
            case FD_DECOY: {
                StereoLayer decoy(y, 12);
                circle(x, y - 8, 9, COL(230, 250, 255, 130), 0.42f);
                ringDraw(x, y, 13, 2, COL(180, 220, 255, 170), 0.43f);
                break;
            }
        }
    }
    for (int i = 0; i < MAXH; i++) {
        Haz& h = gH[i]; if (!h.on || h.fired) continue;
        float p = h.t / h.delay, x = h.x - cx, y = h.y - cy;
        int pulse = ((int)(h.t * 12) & 1) ? 190 : 120;
        if (h.line) {
            float ex = x + cosf(h.ang) * h.len, ey = y + sinf(h.ang) * h.len;
            quadLine(x, y, ex, ey, h.w * p, rgbA(0xff4040, pulse), 0.35f);
            quadLine(x, y, ex, ey, 2, rgbA(0xffffff, 200), 0.36f);
        } else {
            circle(x, y, h.r, rgbA(0xff3030, (int)(60 + 50 * p)), 0.34f);
            circle(x, y, h.r * p, rgbA(0xff6040, pulse), 0.35f);
            ringDraw(x, y, h.r, 2.5f, rgbA(0xffffff, 230), 0.36f);
        }
    }
}

static float vfxAng(int shape, float vx, float vy, float spinRate, float seed) {
    if (VFX_SHAPE[shape].flags & 2) return (gMs / 1000.0f) * spinRate + seed;
    return atan2f(vy, vx);
}

static void drawShot(Shot& s, float cx, float cy) {
    float x = s.x - cx, y = s.y - cy;
    if(s.z){u32 col=rgbA(TYPE_RGB[s.type],255);quadLine(x-13,y-12,x+13,y-12,5,col,.6f);quadLine(x+13,y-12,x-13,y+12,5,col,.6f);quadLine(x-13,y+12,x+13,y+12,5,col,.6f);return;}
    int shape = -1, pal = 0;
    if (s.mid >= 0 && s.mid < NMOVES) { shape = VFX_MOVE[s.mid].proj; pal = VFX_MOVE[s.mid].pal; }
    if (shape >= 0) {
        float sc = s.r >= 8 ? 1.5f : 1.0f;
        int fr = (int)(gMs / 83);
        float ang = s.boom ? (gMs / 1000.0f) * 14 : vfxAng(shape, s.vx, s.vy, 9, s.x * 0.05f);
        circle(x, y + 6, 4 * sc, COL(0, 0, 0, 60), 0.55f);
        StereoLayer projectile(y + 6, 12);
        vfxDraw(shape, pal, fr, x, y, 0.6f, ang, sc);
        return;
    }
    StereoLayer projectile(y + 6, 12);
    u32 rgb = TYPE_RGB[s.type];
    float r = s.r < 5 ? 5.5f : s.r + 1.5f;
    circle(x, y, r + 2.5f, rgbA(darken(rgb, 0.35f), 255), 0.6f);
    circle(x, y, r, rgbA(lighten(rgb, 0.15f), 255), 0.61f);
    circle(x, y, r * 0.5f, rgbA(0xffffff, 255), 0.62f);
}

static void drawWorldTiles(float cx, float cy) {
    const TileSet& T = TILESETS[gSet];
    int tx0 = (int)floorf(cx / TS) - 2, ty0 = (int)floorf(cy / TS) - 1;
    int cols = (int)(gVW / TS) + 5, rows = (int)(gVH / TS) + 3;
    const float margin = 6 / gZoom; // cover the ground parallax at both screen edges
    for (int j = 0; j < rows; j++) for (int i = 0; i < cols; i++) gLiqGrid[j][i] = liquidTile(tx0 + i, ty0 + j);
    int liqAnim = (int)(gMs / 500) & 1;
    for (int j = 1; j < rows - 1; j++) {
        for (int i = 1; i < cols - 1; i++) {
            int tx = tx0 + i, ty = ty0 + j;
            float sx = tx * TS - cx, sy = ty * TS - cy;
            if (sx < -TS - margin || sx > gVW + margin || sy < -TS || sy > gVH) continue;
            u32 h = hash2(tx, ty, wseed());
            if (gLiqGrid[j][i]) {
                tileDraw(T.liquid[((h >> 4) + liqAnim) & 1], sx, sy, 0.1f);
                continue;
            }
            if (gSet == 0 ? vnoise(tx / 7.0f, ty / 7.0f, 31) > 0.65f : (h & 15) == 0) tileDraw(T.dirt[(h >> 8) & 1], sx, sy, 0.1f);
            else tileDraw(T.floor[(h >> 4) & 3], sx, sy, 0.1f);
            if (gLiqGrid[j - 1][i]) tileDraw(T.edge[0], sx + T.edge[0].ax, sy + T.edge[0].ay, 0.12f);
            if (gLiqGrid[j][i + 1]) tileDraw(T.edge[1], sx + T.edge[1].ax, sy + T.edge[1].ay, 0.12f);
            if (gLiqGrid[j + 1][i]) tileDraw(T.edge[2], sx + T.edge[2].ax, sy + T.edge[2].ay, 0.12f);
            if (gLiqGrid[j][i - 1]) tileDraw(T.edge[3], sx + T.edge[3].ax, sy + T.edge[3].ay, 0.12f);
            if (((h >> 12) & 15) < 2) tileDraw(T.deco[(h >> 16) % 6], sx, sy, 0.15f);
        }
    }
}

static void drawTrap(int tx, int ty, int kind, float cx, float cy) {
    static const u32 edge[3] = {0xb45ec4, 0x8bd94a, 0xff7b3d};
    static const u32 light[3] = {0xe6a3f0, 0xd2ff9a, 0xffd08a};
    static const char* const sym[3][9] = {
        {"..####..", ".#....#.", ".#.##.#.", "..#..#..", "..####..", "..#..#..", "........", "........", "........"},
        {".#......", ".#...#..", "#.#..#..", ".#..#.#.", ".....#..", "...#....", "..#.#...", "...#....", "........"},
        {"...##...", "..#..#..", ".#....#.", ".#.##.#.", ".#.##.#.", ".#....#.", "..#..#..", "...##...", "........"},
    };
    float x = tx * TS + 16 - cx - 14, y = ty * TS + 19 - cy - 14;
    for (int py = 0; py < 14; py++) for (int px = 0; px < 14; px++) {
        u32 c;
        if ((px == 0 || px == 13) && (py == 0 || py == 13)) continue;
        if (px == 0 || px == 13 || py == 0 || py == 13) c = 0x0c0812;
        else if (px == 1 || px == 12 || py == 1 || py == 12) c = edge[kind];
        else { c = (px + py) % 2 ? 0x2a2238 : 0x3b3150;
            int sy = py - (kind == 2 ? 3 : 4), sx = px - 3;
            if (sy >= 0 && sy < 9 && sx >= 0 && sx < 8 && sym[kind][sy][sx] == '#') c = light[kind];
        }
        C2D_DrawRectSolid(x + px * 2, y + py * 2, 0.2f, 2, 2, rgbA(c, 255));
    }
}

static void drawProp(int kind, int tx, int ty, float cx, float cy) {
    const TileSet& T = TILESETS[gSet];
    float px, py; propPos(tx, ty, &px, &py);
    float sx = px - cx, sy = py - cy;
    int var = 0; propAt(tx, ty, &var);
    if (kind == PR_TREE) {
        C2D_DrawEllipseSolid(sx - 12, sy - 4, 0.38f, 24, 8, COL(0, 0, 0, 70));
        StereoLayer tree(sy, 0, true, 8);
        tileDraw(T.tree[var], sx - T.tree[var].ax, sy - T.tree[var].ay, 0.5f);
    }
    else if (kind == PR_PUMPKIN) {
        C2D_DrawEllipseSolid(sx - 11, sy - 4, 0.38f, 22, 8, COL(0, 0, 0, 70));
        StereoLayer pumpkin(sy, 14);
        float gl = 0.6f + 0.4f * sinf(gTime * 5 + tx * 1.7f);
        C2D_DrawEllipseSolid(sx - 12, sy - 22, 0.41f, 24, 20, COL(230, 110, 20, 255));
        C2D_DrawEllipseSolid(sx - 8, sy - 22, 0.42f, 16, 20, COL(255, 140, 30, 255));
        C2D_DrawRectSolid(sx - 1.5f, sy - 26, 0.43f, 3, 5, COL(70, 120, 40, 255));
        u32 eye = COL((int)(255 * gl), (int)(220 * gl), 60, 255);
        C2D_DrawTriangle(sx - 6, sy - 15, eye, sx - 2, sy - 15, eye, sx - 4, sy - 19, eye, 0.44f);
        C2D_DrawTriangle(sx + 2, sy - 15, eye, sx + 6, sy - 15, eye, sx + 4, sy - 19, eye, 0.44f);
        C2D_DrawRectSolid(sx - 5, sy - 10, 0.44f, 10, 3, eye);
    }
    else if (kind == PR_ROCK || kind == PR_AROCK) {
        C2D_DrawEllipseSolid(sx - 12, sy - 4, 0.38f, 24, 8, COL(0, 0, 0, 70));
        StereoLayer rock(sy, 0, true, 4);
        tileDraw(T.rock[var], sx - T.rock[var].ax, sy - T.rock[var].ay, 0.5f);
    } else {
        bool big = kind == PR_BIG; float w = big ? 24 : 16, h = big ? 20 : 14;
        float shk = 0, frac = 0, ox = 0;
        if (big) { BigP* b = bigFind(tx, ty, false); if (b) { frac = b->t / CHEST_TIME; shk = frac > 0.05f ? sinf(gTime * 50) * 1.5f * frac : 0; } }
        ox = shk;
        C2D_DrawEllipseSolid(sx - w / 2 - 2, sy - 4, 0.38f, w + 4, 8, COL(0, 0, 0, 70));
        {
            StereoLayer chest(sy, 0, true, 6);
            icon(big ? (frac > 0.8f ? IC_BIGCHEST2 : IC_BIGCHEST) : IC_CHEST, sx - 16 + ox, sy - 16 - h / 2, 1.0f, 0xFFFFFFFF, 0.5f);
        }
        StereoLayer chestGlow(sy, h);
        if (big && frac > 0.02f) {
            float cx2 = sx, cy2 = sy - h / 2, rr = 26; int n = (int)(24 * frac) + 1; float px = cx2, py = cy2 - rr * 0.85f;
            for (int i = 1; i <= n; i++) {
                float a2 = -PI_F / 2 + i * 6.2832f / 24, nx = cx2 + cosf(a2) * rr, ny = cy2 + sinf(a2) * rr * 0.85f;
                C2D_DrawLine(px, py, COL(255, 215, 80, 255), nx, ny, COL(255, 215, 80, 255), 3, 0.9f); px = nx; py = ny;
            }
            if (frac > 0.8f) for (int i = 0; i < 3; i++) { float a3 = gTime * 9 + i * 2.1f; C2D_DrawRectSolid(cx2 + cosf(a3) * 14 - 1, cy2 + sinf(a3) * 12 - 1, 0.91f, 3, 3, COL(255, 250, 170, 255)); }
        }
    }
}

static void edgeArrow(float wx, float wy, float cx, float cy, u32 col) {
    StereoLayer screen;
    float sx = wx - cx, sy = wy - cy;
    if (sx > 0 && sx < gVW && sy > 14 && sy < gVH) return;
    float dx = sx - gVW / 2, dy = sy - gVH / 2, l = sqrtf(dx * dx + dy * dy);
    if (l < 1) return;
    float t = fminf((gVW / 2 - 14) / fmaxf(fabsf(dx), 0.01f), (gVH / 2 - 24) / fmaxf(fabsf(dy), 0.01f));
    float ux = dx / l, uy = dy / l, ax = gVW / 2 + dx * t, ay = gVH / 2 + dy * t;
    C2D_DrawTriangle(ax + ux * 9, ay + uy * 9, col, ax - uy * 6 - ux * 5, ay + ux * 6 - uy * 5, col, ax + uy * 6 - ux * 5, ay - ux * 6 - uy * 5, col, 0.78f);
}
static void drawWeather() {
    float lv = wxLevel();
    if (!gWx || lv <= 0) return;
    static const u8 TINT[6][4] = {{0}, {255, 190, 70, 40}, {40, 80, 170, 62}, {210, 160, 80, 66}, {200, 225, 255, 50}, {185, 190, 205, 84}};
    {
        StereoLayer screen;
        C2D_DrawRectSolid(0, 0, 0.7f, gVW, gVH, COL(TINT[gWx][0], TINT[gWx][1], TINT[gWx][2], (int)(TINT[gWx][3] * lv)));
    }
    int n = (int)((gWx == 2 ? 70 : gWx == 4 ? 60 : gWx == 3 ? 56 : gWx == 1 ? 22 : 0) * lv);
    float T0 = gMs * 0.001f;
    if (gWx == 5) {
        for (int i = 0; i < 5; i++) {
            float x = fmodf(i * 97 + T0 * (8 + i * 3), gVW + 200) - 100, y = 30 + i * 46 + sinf(T0 * 0.5f + i) * 10;
            StereoLayer fog(y, 30 + i * 12);
            C2D_DrawEllipseSolid(x - 90, y - 18, 0.71f, 180, 36, COL(225, 230, 240, (int)(46 * lv)));
        }
    }
    if (gWx == 1) {
        StereoLayer screen;
        C2D_DrawRectSolid(0, 0, 0.7f, gVW, 22, COL(255, 220, 120, (int)(36 * lv)));
        C2D_DrawRectSolid(0, gVH - 22, 0.7f, gVW, 22, COL(255, 150, 40, (int)(34 * lv)));
    }
    for (int i = 0; i < n; i++) {
        u32 h = hash2(i, 7, 99);
        float sx = (h & 1023) / 1023.0f * gVW, sy = ((h >> 10) & 1023) / 1023.0f * gVH, ph = ((h >> 20) & 255) / 255.0f;
        float x, y;
        StereoLayer weather(sy, 24 + (i % 4) * 24);
        if (gWx == 2) { x = fmodf(sx - 150 * T0 + 4000, gVW); y = fmodf(sy + 600 * T0, gVH); C2D_DrawLine(x, y, COL(190, 215, 255, 230), x - 4, y - 12, COL(190, 215, 255, 40), 1.5f, 0.71f); }
        else if (gWx == 4) { x = fmodf(sx + sinf(T0 + ph * 6) * 16 + 4000, gVW); y = fmodf(sy + 60 * T0, gVH); C2D_DrawRectSolid(x, y, 0.71f, 3, 3, COL(255, 255, 255, 230)); }
        else if (gWx == 3) { x = fmodf(sx - 460 * T0 + 8000, gVW); y = fmodf(sy + 30 * T0, gVH); C2D_DrawRectSolid(x, y, 0.71f, 12, 2, COL(232, 200, 130, 190)); }
        else { x = sx; y = fmodf(sy - 20 * T0 + 4000, gVH); C2D_DrawRectSolid(x, y, 0.71f, 3, 3, COL(255, 245, 170, (int)(110 + 100 * sinf(T0 * 2 + ph * 6)))); }
    }
}
static void drawEvents(float cx, float cy) {
    drawWeather();
    if (gPortal) {
        float x = gPortalX - cx, y = gPortalY - cy, p = 0.5f + 0.5f * sinf(gMs * 0.006f);
        circle(x, y, 20 + 3 * p, COL(40, 0, 70, 200), 0.42f);
        ringDraw(x, y, 22 + 4 * p, 3, COL(190, 90, 255, 255), 0.43f);
        ringDraw(x, y, 12 + 3 * (1 - p), 2, COL(235, 190, 255, 255), 0.44f);
        edgeArrow(gPortalX, gPortalY, cx, cy, COL(190, 90, 255, 255));
    }
    for (int i = 0; i < MAXE; i++) if (gE[i].on && gE[i].beh == B_THIEF) edgeArrow(gE[i].x, gE[i].y, cx, cy, COL(255, 215, 60, 255));
    if (gLost.on && !gArena) {
        float p = 0.5f + 0.5f * sinf(gMs * 0.006f), mx = gLost.tx - cx, my = gLost.ty - cy;
        circle(mx, my, 56, COL(40, 200, 110, 50), 0.41f);
        ringDraw(mx, my, 56, 2, COL(125, 255, 176, (int)(150 + 100 * p)), 0.43f);
        ringDraw(mx, my, 24 + 4 * p, 2, COL(125, 255, 176, 255), 0.44f);
        float x = gLost.x - cx, y = gLost.y - cy;
        C2D_DrawEllipseSolid(x - gLost.r, y - gLost.r * 0.35f, 0.4f, gLost.r * 2, gLost.r * 0.7f, COL(0, 0, 0, 80));
        StereoLayer companion(y, 18);
        C2D_ImageTint tint; bool tn = gLost.flash > 0;
        if (tn) C2D_PlainImageTint(&tint, COL(255, 255, 255, 255), 0.85f);
        sprDraw(DEX_NUM[gLost.di], gLost.dir, gMs, gLost.moving, x, y, tn ? &tint : nullptr, 1.0f);
        if (gLost.hp < 100) {
            StereoLayer health(y, 40);
            C2D_DrawRectSolid(x - 14, y - 40, 0.7f, 28, 3, COL(0, 0, 0, 180));
            C2D_DrawRectSolid(x - 14, y - 40, 0.71f, 28 * gLost.hp / 100, 3, COL(95, 224, 138, 255));
        }
        if (!gLost.follow) ringDraw(x, y - 8, 22, 1, COL(125, 255, 176, 200), 0.6f);
        edgeArrow(gLost.follow ? gLost.tx : gLost.x, gLost.follow ? gLost.ty : gLost.y, cx, cy, COL(125, 255, 176, 255));
    }
    if (!gArena) return;
    float aL = gArenaX - ARENA_H - cx, aR = gArenaX + ARENA_H - cx, aT = gArenaY - ARENA_H - cy, aB = gArenaY + ARENA_H - cy;
    u32 dark = COL(12, 0, 28, 235);
    if (aT > 0) C2D_DrawRectSolid(-12 / gZoom, 0, 0.75f, gVW + 24 / gZoom, fminf(aT, gVH), dark);
    if (aB < gVH) C2D_DrawRectSolid(-12 / gZoom, fmaxf(aB, 0), 0.75f, gVW + 24 / gZoom, gVH - fmaxf(aB, 0), dark);
    float y0 = fmaxf(aT, 0), y1 = fminf(aB, gVH);
    if (y1 > y0) {
        if (aL > 0) C2D_DrawRectSolid(-12 / gZoom, y0, 0.75f, fminf(aL, gVW) + 12 / gZoom, y1 - y0, dark);
        if (aR < gVW) C2D_DrawRectSolid(fmaxf(aR, 0), y0, 0.75f, gVW - fmaxf(aR, 0) + 12 / gZoom, y1 - y0, dark);
    }
    u32 pc = gJ ? COL(255, 220, 90, 255) : COL(190, 90, 255, 255);
    C2D_DrawRectSolid(aL - 2, aT - 2, 0.76f, aR - aL + 4, 3, pc); C2D_DrawRectSolid(aL - 2, aB - 1, 0.76f, aR - aL + 4, 3, pc);
    C2D_DrawRectSolid(aL - 2, aT - 2, 0.76f, 3, aB - aT + 4, pc); C2D_DrawRectSolid(aR - 1, aT - 2, 0.76f, 3, aB - aT + 4, pc);
    if (gJ) {
        float ax = gJX - cx, ay = gJY - cy - gJLift;
        circle(ax, gJY - cy + 4, 20, COL(0, 0, 0, 90), 0.4f);
        if (gJ == 1) C2D_DrawRectSolid(ax - 14, fmaxf(0, ay - 40), 0.5f, 28, fmaxf(0, gJY - cy - (ay - 40)), COL(255, 240, 160, 110));
        StereoLayer arceus(gJY - cy, gJLift + 24);
        ringDraw(ax, ay - 12, 30 + 3 * sinf(gMs * 0.006f), 3, COL(255, 220, 90, 200), 0.49f);
        C2D_ImageTint at; C2D_PlainImageTint(&at, rgbA(TYPE_RGB[gJPlate], 255), gJ == 2 ? 0.3f : 0.0f);
        const Enemy* ae = nullptr; for (int q = 0; q < MAXE; q++) if (gE[q].on && gE[q].arceus) ae = &gE[q];
        bool fl = ae && ae->flash > 0;
        if (fl) C2D_PlainImageTint(&at, COL(255, 255, 255, 255), 0.7f);
        {
            StereoLayer volume(gJY - cy, 0, true);
            if (gHwRun) sprDraw(sprHas(3900) ? 3900 : 94, gJDir, gMs, gJMoving, ax, ay, gJ == 2 ? &at : nullptr, 2.4f);
            else sprDraw(493, gJDir, gMs, gJMoving, ax, ay, gJ == 2 ? &at : nullptr, 1.5f);
        }
        if (ae) {
            StereoLayer health(gJY - cy, gJLift + 60);
            float yy = ay - 60;
            C2D_DrawRectSolid(ax - 26, yy, 0.8f, 52, 5, COL(0, 0, 0, 220));
            C2D_DrawRectSolid(ax - 25, yy + 1, 0.85f, 50 * clampf(ae->hp / ae->maxHp, 0, 1), 3, rgbA(TYPE_RGB[gJPlate], 255));
        }
        if (gJ == 1) {
            StereoLayer screen;
            C2D_DrawRectSolid(0, 0, 0.77f, gVW, gVH, COL(0, 0, 0, (int)(160 * (1 - gJT / 3.2f))));
            text(gHwRun ? "LA NOCHE ESPECTRAL DE GENGAR" : "LA SENTENCIA DE ARCEUS", gVW / 2 - 78 - (gHwRun ? 30 : 0), gVH / 2 - 50, 0.7f, COL(255, 230, 120, 255));
        } else {
            StereoLayer screen;
            edgeArrow(gJX, gJY, cx, cy, COL(255, 220, 90, 255));
            char jb[40]; snprintf(jb, sizeof jb, T("Sentencia: %d legendarios"), gJDowns);
            text(jb, gVW - 150, 12, 0.5f, COL(255, 230, 140, 255));
            snprintf(jb, sizeof jb, T("Placa: %s"), typeName(gJPlate));
            text(jb, gVW - 150, 26, 0.42f, rgbA(TYPE_RGB[gJPlate], 255));
        }
        return;
    }
    StereoLayer arenaHud;
    char b[24]; if(gEt.active)snprintf(b,sizeof b,"%02d:%02d",(int)gEternaFightT/60,(int)gEternaFightT%60);else snprintf(b, sizeof b, "%d s", (int)fmaxf(0, 120 - gArenaT));
    if (gArenaEnd <= 0) text(b, gVW - 40, 12, 0.5f, COL(220, 170, 255, 255));
}

#include "cosmetic_trails.inc"

void playDraw(u64 ms, float eye) {
    gMs = ms;
    // Reuse the same shake in both eyes so the two views stay in sync.
    static u64 shakeMs = ~0ull;
    static float shx, shy;
    if (shakeMs != ms) {
        shakeMs = ms;
        shx = gShake > 0 ? vfrange(-1, 1) * gShake * 6 : 0;
        shy = gShake > 0 ? vfrange(-1, 1) * gShake * 6 : 0;
    }
    int camI = gNP > 1 && gC[gLoc].dead ? (gLoc ^ 1) : gLoc;
    const Player& CP = gC[camI].p;
    float cx = floorf(CP.x - gVW / 2 + shx), cy = floorf(CP.y - 10 - gVH / 2 + shy);
    gCamX = cx; gCamY = cy;
    if (gZoom < 0.999f) C2D_ViewScale(gZoom, gZoom);
    C2D_DrawRectSolid(0, 0, 0, gVW, gVH, rgbA(TILESET_FLOOR_RGBA[gSet] >> 8, 255));
    stereoBegin(eye, gZoom, gVH);
    drawWorldTiles(cx, cy);
    drawFieldsGround(cx, cy);eternaDraw(cx,cy);judgeAdvancedDraw(cx,cy);
    int trapX0 = (int)floorf(cx / TS) - 1, trapX1 = (int)floorf((cx + gVW) / TS) + 1;
    int trapY0 = (int)floorf(cy / TS) - 1, trapY1 = (int)floorf((cy + gVH) / TS) + 1;
    for (int ty = trapY0; ty <= trapY1; ty++) for (int tx = trapX0; tx <= trapX1; tx++) {
        int k = trapAt(tx, ty); if (k >= 0) drawTrap(tx, ty, k, cx, cy);
    }

    // objetos ordenados por y
    int n = 0;
    int tx0 = (int)floorf(cx / TS) - 1, tx1 = (int)floorf((cx + gVW) / TS) + 1, ty0 = (int)floorf(cy / TS) - 1, ty1 = (int)floorf((cy + gVH) / TS) + 3;
    static short ptx[256], pty[256]; int np = 0;
    n = 0;
    for (int ty = ty0; ty <= ty1 && np < 250; ty++)
        for (int tx = tx0; tx <= tx1 && np < 250; tx++) {
            int k = propAt(tx, ty, nullptr);
            if (k == PR_NONE) continue;
            float px, py; propPos(tx, ty, &px, &py);
            ptx[np] = (short)tx; pty[np] = (short)ty;
            gDI[n++] = {py, (u8)(10 + k), (short)np}; np++;
        }
    for (int i = 0; i < MAXE && n < 296; i++) if (gE[i].on && fabsf(gE[i].x - CP.x) < gVW / 2 + 80 && fabsf(gE[i].y - CP.y) < gVH / 2 + 80) gDI[n++] = {gE[i].y, 1, (short)i};
    for (int i = 0; i < gNP; i++) if (!gC[i].dead) gDI[n++] = {gC[i].p.y, 2, (short)i};
    qsort(gDI, n, sizeof(DrawItem), diCmp);
    for (int i = 0; i < n; i++) {
        DrawItem& di = gDI[i];
        if (di.kind >= 10) { drawProp(di.kind - 10, ptx[di.idx], pty[di.idx], cx, cy); continue; }
        if (di.kind == 1) {
            Enemy& e = gE[di.idx];
            if (e.arceus||(gChaseActive&&gChaseSlot==di.idx&&gChaseHide>0)) continue;
            float x = e.x - cx, y = e.y - cy, sc = e.boss ? 2.0f : 1.0f;
            C2D_DrawEllipseSolid(x - e.r, y - e.r * 0.35f, 0.4f, e.r * 2, e.r * 0.7f, COL(0, 0, 0, 80));
            StereoLayer enemyBody(y, 14 * sc);
            C2D_ImageTint tint;
            bool tinted = false;
            if (e.flash > 0) { C2D_PlainImageTint(&tint, COL(255, 255, 255, 255), 0.85f); tinted = true; }
            else if(e.gold){C2D_PlainImageTint(&tint,COL(255,215,70,255),.6f);tinted=true;}
            else if (e.stun > 0) { C2D_PlainImageTint(&tint, COL(255, 240, 80, 255), 0.5f); tinted = true; }
            else if (e.st == 1 && (e.beh == B_BOMBER)) { C2D_PlainImageTint(&tint, ((int)(e.t * 16) & 1) ? COL(255, 60, 40, 255) : COL(255, 255, 255, 255), 0.7f); tinted = true; }
            else if (e.burn > 0) { C2D_PlainImageTint(&tint, COL(255, 120, 40, 255), 0.35f); tinted = true; }
            else if (e.poison > 0) { C2D_PlainImageTint(&tint, COL(190, 90, 220, 255), 0.35f); tinted = true; }
            else if (e.slow > 0) { C2D_PlainImageTint(&tint, COL(120, 200, 255, 255), 0.35f); tinted = true; }
            else if (e.beh == B_THIEF && e.st == 1) { C2D_PlainImageTint(&tint, COL(255, 215, 60, 255), 0.4f); tinted = true; }
            if (e.shiny) {
                ringDraw(x, y - 10 * sc, e.r + 4 + sinf(gTime * 6) * 2, 2, COL(110, 240, 255, 230), 0.39f);
                for (int q = 0; q < 3; q++) { float a = gTime * 4 + q * 2.1f; C2D_DrawRectSolid(x + cosf(a) * (e.r + 6), y - 10 * sc + sinf(a) * (e.r + 2), 0.9f, 3, 3, COL(230, 255, 255, 255)); }
            }
            if (e.fury) ringDraw(x, y - 10 * sc, e.r + 6 + sinf(gTime * 8) * 2, 2, COL(255, 60, 40, 220), 0.39f);
            if (e.ecore) {
                circle(x, y - 12, e.r + 4, COL(80, 15, 30, 255), 0.5f);
                circle(x, y - 12, e.r, COL(255, 80, 115, 255), 0.51f);
                ringDraw(x, y - 12, e.r + 6, 2, COL(255, 150, 180, 220), 0.52f);
            } else sprDraw(gChaseActive&&gChaseSlot==di.idx&&sprHas(4634)?4634:e.eterna && sprHas(3800) ? 3800 : DEX_NUM[e.di], e.dir, gMs, e.moving, x, y-(gChaseActive&&gChaseSlot==di.idx?gChaseJump:0), tinted ? &tint : nullptr, e.eterna ? 0.85f : sc, e.shiny);
            if (e.shield > 0) ringDraw(x, y - 12 * sc, e.r + 6, 2, COL(120, 180, 255, 220), 0.7f);
            if (e.beh >= B_HEALER && e.beh <= B_SUMMONER && !e.boss) {}
            if (e.boss) {
                const PokeSpr& s = POKE_SPR[e.eterna && sprHas(3800) ? 3800 : DEX_NUM[e.di]]; float yy = y - s.h * (e.eterna ? 0.85f : sc) - 10;
                StereoLayer health(y, y - yy);
                C2D_DrawRectSolid(x - 26, yy, 0.8f, 52, 5, COL(0, 0, 0, 220));
                C2D_DrawRectSolid(x - 25, yy + 1, 0.85f, 50 * clampf(e.hp / e.maxHp, 0, 1), 3, e.fury ? COL(255, 130, 40, 255) : COL(230, 60, 60, 255));
                char hb[24]; snprintf(hb, sizeof hb, "%d", (int)ceilf(fmaxf(e.hp, 0))); text(hb, x, yy - 9, 0.4f, COL(255, 255, 255, 255), true);
            } else if (e.hp < e.maxHp) {
                float yy = y - 4;
                C2D_DrawRectSolid(x - 10, yy, 0.8f, 20, 3, COL(0, 0, 0, 170));
                C2D_DrawRectSolid(x - 9, yy + 0.5f, 0.85f, 18 * clampf(e.hp / e.maxHp, 0, 1), 2, COL(230, 80, 80, 255));
            }
        } else {
            const Ctx& pc = gC[di.idx]; const Player& PP = pc.p;
            float x = PP.x - cx, y = PP.y - cy;
            C2D_DrawEllipseSolid(x - 10, y - 4, 0.4f, 20, 8, COL(0, 0, 0, 90));
            StereoLayer playerBody(y, 12);
            if(di.idx==gLoc&&PP.moving&&gSave.cosmeticTrail[pc.startDi]&&cosmeticOwned(1,gSave.cosmeticTrail[pc.startDi]-1))cosmeticTrailDraw(gSave.cosmeticTrail[pc.startDi]-1,x,y,PP.vx,PP.vy,gTime);
            if(di.idx==gLoc&&!gSave.cosmeticTrail[pc.startDi]&&(gSave.chaseFlags&2)&&!(gSave.cosmeticOff&1)&&PP.moving)for(int tail=1;tail<=3;tail++){float tx=x-PP.vx*.12f*tail,ty=y-PP.vy*.12f*tail;circle(tx,ty,3,rgbA(0xe4f7ff,180-tail*35),.42f);circle(tx+7,ty-3,3,rgbA(0xe4f7ff,180-tail*35),.42f);}
            if(di.idx==gLoc&&(gSave.rocketFlags&1)&&PP.moving)for(int tail=1;tail<=3;tail++)text("R",x-PP.vx*.12f*tail,y-PP.vy*.12f*tail-10,.3f,rgbA(0xff3d55,190-tail*40),true);
            if(gSave.mastery[pc.startDi]>=100000&&!(gSave.masteryAuraOff[pc.startDi/64]&(1ull<<(pc.startDi%64)))&&di.idx==gLoc)ringDraw(x,y-8,20+2*sinf(gTime*3),2,rgbA(0xffd23f,180),.45f);
            if (PP.invuln <= 0 || ((int)(gTime * 14) & 1)) {
                C2D_ImageTint tint; bool t = false;
                if(pc.rocketSkin&&PP.form<0&&PP.mega<0&&!PP.powerOn){C2D_PlainImageTint(&tint,COL(38,25,60,255),.75f);t=true;}
                if (PP.flash > 0) { C2D_PlainImageTint(&tint, COL(255, 80, 80, 255), 0.7f); t = true; }
                float at = PP.actK ? (gTime - PP.actS) / PP.actD : 2;
                if (!(!(PP.powerOn&&PP.power==1&&PP.gmax>=0) && PP.form<0 && PP.mega < 0 && at >= 0 && at < 1 && (di.idx != gLoc || skinNum(PP.di) == DEX_NUM[PP.di]&&cosmeticSprite(PP.di,DEX_NUM[PP.di],pc.startDi)==DEX_NUM[PP.di]) && actDraw(DEX_NUM[PP.di], PP.actK - 1, PP.actDir, at, x, y, t ? &tint : nullptr, PP.powerOn && PP.power == 1 ? 1.8f : 1.0f, pc.shiny))) {
                    int sn = PP.powerOn&&PP.power==1&&PP.gmax>=0?GMAX[PP.gmax].sprite:PP.mega >= 0 && MEGAS[PP.mega].own ? MEGAS[PP.mega].sprite : PP.form>=0 ? FORMS[PP.form].sprite : di.idx == gLoc ? skinNum(PP.di) : DEX_NUM[PP.di];
                    if(di.idx==gLoc)sn=cosmeticSprite(PP.di,sn,pc.startDi);
                    sprDraw(sn, PP.dir, gMs, PP.moving, x, y, t ? &tint : nullptr, PP.powerOn && PP.power == 1 ? 1.8f : 1.0f, pc.shiny);
                }
            }
            C2D_DrawRectSolid(x - 15, y - 4, 0.8f, 30, 4, COL(0, 0, 0, 200));
            C2D_DrawRectSolid(x - 14, y - 3, 0.85f, 28 * clampf(PP.hp / PP.maxHp, 0, 1), 2, di.idx == gLoc ? COL(90, 230, 90, 255) : COL(90, 170, 255, 255));
        }
    }
    for (int pi = 0; pi < gNP; pi++) {
    if (gC[pi].dead) continue;
    Sc sc(pi);
    for (int b = 0; b < 4; b++) {
        MoveInst& m = gMoves[b]; if (m.id < 0 || MOVES[m.id].kind != MK_ORBIT || !inActive(b)) continue;
        int cnt = (int)fmaxf(1, m.v[K_COUNT]);if(hasItem(20)&&cnt>=2)cnt++;float rad = m.v[K_RADIUS], sz = m.v[K_SIZE] > 0 ? m.v[K_SIZE] : 8; u32 rgb = TYPE_RGB[MOVES[m.id].type];
        for (int i = 0; i < cnt; i++) {
            float a = P.orbA[b] + (float)i / cnt * 6.283f;
            float ox = P.x - cx + cosf(a) * rad, oy = P.y - cy - 8 + sinf(a) * rad * 0.85f;
            StereoLayer orbit(oy + 8, 14);
            int sh = VFX_MOVE[m.id].proj;
            if (sh >= 0 && vfxDraw(sh, VFX_MOVE[m.id].pal, (int)(gMs / 83), ox, oy, 0.6f, vfxAng(sh, -sinf(a), cosf(a), 8, a), sz >= 8 ? 1.5f : 1.0f)) continue;
            circle(ox, oy, sz + 3, rgbA(darken(rgb, 0.35f), 255), 0.6f); circle(ox, oy, sz, rgbA(lighten(rgb, 0.15f), 255), 0.61f); circle(ox, oy, sz * 0.5f, rgbA(0xffffff, 255), 0.62f);
        }
    }
    }
    for (int i = 0; i < MAXS; i++) if (gS[i].on) drawShot(gS[i], cx, cy);
    for (int i = 0; i < MAXES; i++) if (gES[i].on) {
        float x = gES[i].x - cx, y = gES[i].y - cy;
        StereoLayer enemyShot(y + 6, 12);
        circle(x, y, gES[i].r + 2.5f, COL(30, 0, 30, 255), 0.6f); circle(x, y, gES[i].r, rgbA(gES[i].col, 255), 0.61f); circle(x, y, gES[i].r * 0.45f, COL(255, 255, 255, 255), 0.62f);
    }
    for (int i = 0; i < MAXP; i++) {
        Pick& p = gP[i]; if (!p.on) continue;
        float x = p.x - cx, y = p.y - cy - 4 + sinf(p.t * 5) * 1.5f;
        if (x < -10 || x > gVW + 10 || y < -10 || y > gVH + 10) continue;
        StereoLayer pickup(p.y - cy, p.y - cy - y + 6, true, 4);
        switch (p.kind) {
            case 0: circle(x, y, 4.5f, COL(20, 60, 120, 255), 0.45f); circle(x, y, 3.5f, COL(90, 200, 255, 255), 0.46f); circle(x - 1, y - 1, 1.2f, COL(255, 255, 255, 255), 0.47f); break;
            case 1: circle(x, y, 5, COL(120, 80, 0, 255), 0.45f); circle(x, y, 4, COL(255, 210, 50, 255), 0.46f); break;
            case 2: circle(x, y, 6, COL(255, 255, 255, 255), 0.45f); C2D_DrawRectSolid(x - 1.5f, y - 4, 0.47f, 3, 8, COL(230, 50, 80, 255)); C2D_DrawRectSolid(x - 4, y - 1.5f, 0.47f, 8, 3, COL(230, 50, 80, 255)); break;
            case 3: if (p.val >= 10) icon(IC_TICKET10, x - 12, y - 12, 0.75f); else icon(IC_TICKET, x - 8, y - 8, 0.5f); break;
            case 4: circle(x, y, 6, COL(60, 90, 230, 255), 0.45f); circle(x, y, 3, COL(230, 60, 60, 255), 0.46f); break;
            case 6: icon(IC_BOMB, x - 10, y - 12, 0.62f); break;
            case 8: circle(x, y, 5, COL(255, 138, 31, 255), 0.45f); C2D_DrawTriangle(x - 5, y, COL(255, 255, 255, 255), x - 9, y - 4, COL(255, 255, 255, 255), x - 9, y + 4, COL(255, 255, 255, 255), 0.45f); C2D_DrawTriangle(x + 5, y, COL(255, 255, 255, 255), x + 9, y - 4, COL(255, 255, 255, 255), x + 9, y + 4, COL(255, 255, 255, 255), 0.45f); circle(x - 1, y - 1, 2, COL(255, 210, 120, 255), 0.46f); break;
            case 7: { u32 c = ORB_RGB[(int)p.val % OB_N]; circle(x, y, 7, rgbA(darken(c, 0.4f), 255), 0.45f); circle(x, y, 5.5f, rgbA(c, 255), 0.46f); circle(x - 2, y - 2, 1.8f, COL(255, 255, 255, 230), 0.47f); ringDraw(x, y, 8 + sinf(p.t * 6) * 1.5f, 1, rgbA(c, 160), 0.44f); break; }
            case 9:circle(x,y,6,COL(255,200,90,255),.45f);circle(x-2,y-2,2,COL(255,255,255,255),.46f);break;
            case 5: C2D_DrawRectSolid(x - 7, y - 7, 0.45f, 14, 14, COL(255, 255, 255, 255)); C2D_DrawRectSolid(x - 6, y - 6, 0.46f, 12, 12, COL(255, 120, 200, 255)); C2D_DrawRectSolid(x - 2, y - 2, 0.47f, 4, 4, COL(255, 230, 90, 255)); break;
        }
    }
    drawFx(cx, cy, true);
    drawEvents(cx, cy);worldEventDraw(cx,cy);giftEventDraw(cx,cy);

    stereoEnd();chaseDraw(cx,cy);
    if(playWeeklyActive()&&gWeekly.condition==8){float x=gC[gLoc].p.x-cx,y=gC[gLoc].p.y-cy;u32 dark=COL(4,6,20,225);C2D_DrawRectSolid(0,0,.86f,TOP_W,fmaxf(0,y-80),dark);C2D_DrawRectSolid(0,y+80,.86f,TOP_W,fmaxf(0,TOP_H-y-80),dark);C2D_DrawRectSolid(0,fmaxf(0,y-80),.86f,fmaxf(0,x-95),160,dark);C2D_DrawRectSolid(x+95,fmaxf(0,y-80),.86f,fmaxf(0,TOP_W-x-95),160,dark);}
    radarDraw();
    if (gHwRun) C2D_DrawRectSolid(0, 0, 0.72f, TOP_W, TOP_H, COL(14, 6, 40, 110));   // noche
    // HUD superior mínimo
    float bx = TOP_W / 2;
    char b[48];
    C2D_DrawRectSolid(0, 0, 0.8f, TOP_W, 14, COL(0, 0, 0, 120));
    snprintf(b, sizeof b, T("Nv %d"), P.level); text(b, 4, -2, 0.45f, COL(255, 255, 255, 255));
    for (int i = 0; i < gNP; i++) {
        const Player& q = gC[i].p; float by = 2 + i * 13, w = 86, fr = clampf(q.hp / q.maxHp, 0, 1);
        if (i) C2D_DrawRectSolid(46, by - 2, 0.8f, w + 4, 12, COL(0, 0, 0, 120));
        C2D_DrawRectSolid(48, by, 0.82f, w, 9, COL(0, 0, 0, 220));
        C2D_DrawRectSolid(49, by + 1, 0.83f, (w - 2) * fr, 7, i == gLoc ? COL(70, 200, 80, 255) : COL(80, 150, 240, 255));
        char hb[24]; snprintf(hb, sizeof hb, "%d / %d", (int)ceilf(fmaxf(q.hp, 0)), (int)q.maxHp); text(hb, 48 + w / 2, by - 3, 0.4f, COL(255, 255, 255, 255), true);
    }
    int sec = (int)gTime; snprintf(b, sizeof b, "%02d:%02d", sec / 60, sec % 60); text(b, bx, -2, 0.45f, COL(255, 255, 255, 255), true);
    snprintf(b, sizeof b, T("KO %d"), gKills); text(b, TOP_W - 52, -2, 0.45f, COL(255, 230, 120, 255));
    const Player& localPower = gC[gLoc].p;
    if (localPower.power >= 0) {
        static const char* const names[6] = {"Megaevolución", "Dinamax", "Pulsera Z", "Teracristal", "Megaevolución +","Forma de poder"};
        char status[96];
        if (localPower.power == 4) snprintf(status, sizeof status, "%s · %s", T(localPower.power==5?FORMS[localPower.powerForm].name:names[localPower.power]), T("SELECT"));
        else if (localPower.powerOn) snprintf(status, sizeof status, "%s · %ds", T(localPower.power==5?FORMS[localPower.powerForm].name:names[localPower.power]), (int)ceilf(localPower.power == 0 ? localPower.megaT : localPower.powerT));
        else if (localPower.powerCd > 0) snprintf(status, sizeof status, "%s · %ds", T(localPower.power==5?FORMS[localPower.powerForm].name:names[localPower.power]), (int)ceilf(localPower.powerCd));
        else snprintf(status, sizeof status, "%s · %s", T(localPower.power==5?FORMS[localPower.powerForm].name:names[localPower.power]), T("SELECT"));
        text(status, 5, TOP_H - 18, 0.38f, COL(245, 200, 255, 255));
    }
    if (gHwRun) { snprintf(b, sizeof b, "%s %d", T("Caramelos"), gCandy); text(b, TOP_W - 96, TOP_H - 16, 0.42f, COL(255, 150, 50, 255)); }
    if (gBannerT > 0) text(gBanner, bx, 30, strlen(gBanner) > 30 ? 0.5f : 0.7f, COL(255, 240, 160, 255), true);
    if (gWx) {
        static const int WI[6] = {0, IC_WSUN, IC_WRAIN, IC_WSAND, IC_WSNOW, IC_WFOG};
        int left = (int)fmaxf(0, gWxDur - gWxT);
        char label[96];
        snprintf(label, sizeof label, "%s %d:%02d", weatherName(gWx), left / 60, left % 60);
        float scale = 0.4f;
        while (scale > 0.32f && textW(label, scale) > 150) scale -= 0.02f;
        float width = fmaxf(110, textW(label, scale) + 31);
        float x = TOP_W - width - 5;
        C2D_DrawRectSolid(x, 15, 0.8f, width, 19, COL(0, 0, 0, 170));
        icon(WI[gWx], x + 3, 17, 0.5f);
        text(label, x + 23, 17, scale, rgbA(weatherColor(gWx), 255));
    }
}

int playDamageList(int* out) {
    const Ctx& c = gC[gLoc]; int n = 0;
    for (int i = 0; i < NMOVES; i++) if (c.damage[i] > 0) out[n++] = i;
    for (int i = 1; i < n; i++) { int v = out[i], j = i; while (j > 0 && c.damage[out[j - 1]] < c.damage[v]) { out[j] = out[j - 1]; j--; } out[j] = v; }
    return n;
}
float playDamage(int mid, bool arceus) { return mid >= 0 && mid < NMOVES ? (arceus ? gC[gLoc].arceusDamage[mid] : gC[gLoc].damage[mid]) : 0; }

int playDifficulty(){return gDifficulty;}
