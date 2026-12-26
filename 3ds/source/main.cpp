// PokéSurvivor 3DS — bucle principal y pantallas (superior: mundo / información; táctil: controles y menús).
#include "game.h"
#include "display_mode.h"
#include "account.h"
#include "calendar_rules.h"
#include <time.h>

enum State { ST_MENU, ST_DEX, ST_STARTMOVE, ST_LOADOUT, ST_PLAY, ST_PAUSE, ST_LEVELUP, ST_OVER, ST_SHOP, ST_GACHA, ST_BAN, ST_LOADING, ST_LANG, ST_MISSIONS, ST_BOND, ST_ACH, ST_ITEM, ST_COOP, ST_COOPWAIT, ST_KECLEON, ST_BLACK, ST_ONLINE, ST_COOPSEL, ST_OPTIONS, ST_QUIZ, ST_BAG, ST_MUSIC, ST_STATS,ST_DIFFICULTY,ST_ACCOUNT,ST_ROCKET,ST_WEEKLY,ST_CHASE_WIN,ST_BOX_RESULT,ST_WARDROBE,ST_KBUY,ST_MAX_UPGRADE,ST_ADVENT,ST_COSMETIC_DETAIL,ST_CONNECTED,ST_TM_REFRESH };
static State gState = ST_MENU;
static const u32 BTN_KEYS[4] = {KEY_X, KEY_Y, KEY_B, KEY_A};
static const char* BTN_NAMES[4] = {"X", "Y", "B", "A"};
static const u32 BG = COL(14, 24, 56, 255), PANEL = COL(34, 66, 140, 255), EDGE = COL(61, 103, 192, 255), WHITE = COL(255, 255, 255, 255);
static const u32 GOLD = COL(255, 210, 63, 255), GOLD_BTN = COL(240, 175, 40, 255);

static touchPosition gTp;
static bool gTap, gTouching;
static int gSel;
static int gPage, gShopPage, gGen = 1, gBanPage;
static bool gPick2;
static int gMisPage;
static int gStatsPage,gItemPage;
static State gStatsReturn = ST_PAUSE;
static int gBuyId,gBuyQty,gAdventPage;
static BoxResult gLastBox;static int gWardPage,gWardCat,gCosID;
static int gBagTab, gBagPage, gMusicPage, gOptionsPage;
static int gKecPage, gKecSel = -1;
static int partner();
static void coopCancel();
static int gMonMode, gMonPage;   // detalles del Pokémon: 0 = acciones · 1 = menta · 2 = habilidad · 3 = MT
static int gDexGen = 1, gDexPage, gDexSel, gDexTop, gDexSort;
static int gStartChoice[2], gNStart;
static int gSelBtn = 3, gSelMove = -1;
static CardSet gCards;
static int gCardPage;
static float gMsgT;
static char gMsg[64];
static PullResult gPulls[10];
static int gNPulls;
static RunStats gRun;
static bool gNewBest, gAfterPause;
static char gTmp[96];
static int gAchNew, gAchCat, gAchPage;
static bool gBondSel[4];
static int gBottomPage; // 0 ataques, 1 objeto y orbes, 2 mapa
// cooperativo local
static bool gCoop, gJoining, gCoopCards;
static int gCoopMe, gCoopErr, gCoopEnd;          // gCoopErr: 1 versiones distintas · 2 conexión perdida; gCoopEnd: 1 compañero salió · 2 desincronizado · 3 sin conexión
static CoopHello gCH[2];
static u32 gCoopSeed;
static float gAcc, gStall;
static u8 gCoopBtn;

static void msg(const char* s) { snprintf(gMsg, sizeof gMsg, "%s", s); gMsgT = 2.2f; }
// Navegación con botones: cada zona táctil se registra al dibujarse; la cruceta mueve el foco y A pulsa.
struct FocR { float x, y, w, h; };
static FocR gFoc[96], gFocPrev[96];
static int gFocN, gFocPrevN, gFocIdx = -1;
static bool gFocShow, gFocOn, gFocAct, gBotScene, gBackReq;
static u64 gFocMs;
static bool tapIn(float x, float y, float w, float h) {
    bool hit = gTap && inRect(gTp.px, gTp.py, x, y, w, h);
    if (!gBotScene || !gFocOn || gFocN >= 96) return hit;
    int i = gFocN++;
    gFoc[i] = {x, y, w, h};
    if (gFocShow && i == gFocIdx) {
        int a = 120 + (int)(110 * (0.5f + 0.5f * sinf(gFocMs * 0.012f)));
        u32 c = COL(255, 235, 90, 255), f = COL(255, 235, 90, 40);
        C2D_DrawRectSolid(x, y, 0.95f, w, h, f);
        C2D_DrawRectSolid(x - 2, y - 2, 0.96f, w + 4, 3, c);
        C2D_DrawRectSolid(x - 2, y + h - 1, 0.96f, w + 4, 3, c);
        C2D_DrawRectSolid(x - 2, y - 2, 0.96f, 3, h + 4, c);
        C2D_DrawRectSolid(x + w - 1, y - 2, 0.96f, 3, h + 4, c);
        C2D_DrawRectSolid(x + 1, y + 1, 0.97f, w - 2, 1, COL(255, 255, 255, a));
        C2D_DrawRectSolid(x + 1, y + h - 2, 0.97f, w - 2, 1, COL(255, 255, 255, a));
        if (gFocAct) { gFocAct = false; return true; }
    }
    return hit;
}
static void focusMove(u32 down) {
    int dx = (down & KEY_DRIGHT) ? 1 : (down & KEY_DLEFT) ? -1 : 0, dy = (down & KEY_DDOWN) ? 1 : (down & KEY_DUP) ? -1 : 0;
    if (!dx && !dy) return;
    gFocShow = true;
    if (gFocPrevN <= 0) return;
    if (gFocIdx < 0 || gFocIdx >= gFocPrevN) { gFocIdx = 0; return; }
    const FocR& a = gFocPrev[gFocIdx];
    float ax = a.x + a.w / 2, ay = a.y + a.h / 2, best = 1e9f;
    int bi = -1;
    for (int i = 0; i < gFocPrevN; i++) {
        if (i == gFocIdx) continue;
        float bx = gFocPrev[i].x + gFocPrev[i].w / 2 - ax, by = gFocPrev[i].y + gFocPrev[i].h / 2 - ay;
        float pri = dx ? bx * dx : by * dy, per = dx ? fabsf(by) : fabsf(bx);
        if (pri < 4) continue;
        float sc = pri + per * 2.5f;
        if (sc < best) { best = sc; bi = i; }
    }
    if (bi >= 0) gFocIdx = bi;
}
static u32 shade(u32 c, float k) {
    int r = (int)((c & 255) * k), g = (int)(((c >> 8) & 255) * k), b = (int)(((c >> 16) & 255) * k);
    return COL(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b, c >> 24);
}
static void gradRect(float x, float y, float w, float h, float z, u32 top, u32 bot) { C2D_DrawRectangle(x, y, z, w, h, top, top, bot, bot); }
// Caja azul con borde blanco/dorado, como las del juego web.
static const u32 INK = COL(27, 21, 40, 255);     // el contorno oscuro de los iconos y cajas de la web
// Caja pixel art como las de la web: contorno oscuro, marco de color, relleno degradado y esquinas cortadas.
static void panel(float x, float y, float w, float h, u32 edge, u32 fill = PANEL) {
    C2D_DrawRectSolid(x + 2, y, 0.08f, w - 4, h, INK);
    C2D_DrawRectSolid(x, y + 2, 0.08f, w, h - 4, INK);
    C2D_DrawRectSolid(x + 2, y + 1, 0.1f, w - 4, h - 2, edge);
    C2D_DrawRectSolid(x + 1, y + 2, 0.1f, w - 2, h - 4, edge);
    gradRect(x + 3, y + 3, w - 6, h - 6, 0.2f, shade(fill, 1.1f), shade(fill, 0.6f));
    C2D_DrawRectSolid(x + 3, y + 3, 0.21f, w - 6, 1, COL(255, 255, 255, 40));
}
// Botón con relieve (barra inferior más oscura) e icono opcional delante de la etiqueta.
static bool button(float x, float y, float w, float h, const char* label, u32 bg, float sc = 0.5f, int ic = -1) {
    bool press = gTouching && inRect(gTp.px, gTp.py, x, y, w, h);
    float dy = press ? 2 : 0;
    C2D_DrawRectSolid(x + 2, y, 0.09f, w - 4, h, INK);
    C2D_DrawRectSolid(x, y + 2, 0.09f, w, h - 4, INK);
    C2D_DrawRectSolid(x + 1, y + 1 + dy, 0.1f, w - 2, h - 2 - dy, shade(bg, 0.55f));
    gradRect(x + 2, y + 2 + dy, w - 4, h - 7 - dy, 0.12f, shade(bg, 1.3f), shade(bg, 1.0f));
    C2D_DrawRectSolid(x + 2, y + 2 + dy, 0.15f, w - 4, 1, COL(255, 255, 255, 90));
    float tx = x + w / 2, ty = y + (h - 4 - textH(label, sc)) / 2 + dy;
    if (ic >= 0) {
        float isc = h >= 50 ? 1.0f : h >= 34 ? 0.75f : 0.5f, isz = 32 * isc;
        icon(ic, x + 6, y + (h - isz) / 2 + dy - 2, isc);
        tx += isz / 2 - 2;
    }
    text(label, tx, ty, sc, WHITE, true);
    if (gBackReq && (!strcmp(label, "Volver") || !strcmp(label, "Atrás"))) { gBackReq = false; return true; }
    return tapIn(x, y, w, h);
}
// Flecha ◀ / ▶ para pasar de página.
static bool arrowBtn(float x, float y, float w, float h, bool right, bool on = true) {
    bool press = on && gTouching && inRect(gTp.px, gTp.py, x, y, w, h);
    u32 bg = on ? EDGE : COL(40, 54, 96, 255);
    C2D_DrawRectSolid(x + 2, y, 0.09f, w - 4, h, INK);
    C2D_DrawRectSolid(x, y + 2, 0.09f, w, h - 4, INK);
    C2D_DrawRectSolid(x + 1, y + 1, 0.1f, w - 2, h - 2, shade(bg, 0.55f));
    gradRect(x + 2, y + 2 + (press ? 2 : 0), w - 4, h - 7, 0.12f, shade(bg, 1.3f), shade(bg, 1.0f));
    float isc = h >= 28 ? 0.75f : 0.5f, isz = 32 * isc;
    icon(right ? IC_RIGHT : IC_LEFT, x + (w - isz) / 2, y + (h - isz) / 2 - 2 + (press ? 2 : 0), isc, on ? 0xFFFFFFFF : COL(140, 140, 160, 255));
    return on && tapIn(x, y, w, h);
}
// Barra de título de una pantalla: icono + nombre sobre franja oscura.
static void headerBar(const char* title, int ic) {
    gradRect(0, 0, 320, 24, 0.3f, COL(8, 14, 36, 255), COL(20, 36, 84, 255));
    C2D_DrawRectSolid(0, 24, 0.31f, 320, 2, INK);
    C2D_DrawRectSolid(0, 22, 0.31f, 320, 2, EDGE);
    if (ic >= 0) icon(ic, 6, -3, 0.75f);
    text(title, ic >= 0 ? 34 : 10, -1, 0.55f, COL(120, 60, 0, 255));
    text(title, ic >= 0 ? 33 : 9, -2, 0.55f, GOLD);
}
// Monedas y tickets (icono + cifra), centrados en y.
static void currencyBar(float y, bool coins = true) {
    char a[16], b[16], c[16];
    snprintf(a, sizeof a, "%d", gSave.coins); snprintf(b, sizeof b, "%d", gSave.t1); snprintf(c, sizeof c, "%d", gSave.t10);
    float x = coins ? 12 : 60;
    if (coins) { icon(IC_COIN, x, y - 8, 0.5f); text(a, x + 18, y - textH(a, 0.42f) / 2, 0.42f, GOLD); x += 100; }
    icon(IC_TICKET, x, y - 8, 0.5f); text(b, x + 18, y - textH(b, 0.42f) / 2, 0.42f, WHITE); x += 70;
    icon(IC_TICKET10, x, y - 8, 0.5f); text(c, x + 18, y - textH(c, 0.42f) / 2, 0.42f, COL(220, 170, 255, 255));
}
static void bgFill() { gradRect(0, 0, 320, 240, 0, COL(10, 20, 48, 255), COL(26, 48, 104, 255)); }
static void topBg() { gradRect(0, 0, TOP_W, TOP_H, 0, COL(10, 20, 48, 255), COL(26, 48, 104, 255)); }
// Suelo de la "Pradera Eterna" como fondo de las pantallas superiores.
static bool gTileBgOk;                  // los tiles de la pradera están cargados para el fondo
static void tileBg() {
    if (!gTileBgOk) { tilesLoad(3); gTileBgOk = true; }
    const TileSet& ts = TILESETS[3];
    for (int j = 0; j < 8; j++) for (int i = 0; i < 13; i++) {
        u32 h = hash2(i, j, 5);
        tileDraw(ts.floor[(h >> 4) & 3], (float)(i * 32), (float)(j * 32), 0.05f);
    }
    C2D_DrawRectangle(0, 0, 0.06f, TOP_W, TOP_H, COL(0, 10, 40, 150), COL(0, 10, 40, 150), COL(0, 10, 40, 60), COL(0, 10, 40, 60));
}
static void logo(float cx, float y, float sc) {
    text("PokéSurvivor", cx + 2, y + 3, sc, COL(120, 60, 0, 255), true);
    text("PokéSurvivor", cx, y, sc, GOLD, true);
}
static void typeChip(float x, float y, int t) {
    if (t == 255) return;
    C2D_DrawRectSolid(x, y, 0.3f, 56, 14, typeColorDark(t));
    C2D_DrawRectSolid(x + 1, y + 1, 0.35f, 54, 12, typeColor(t));
    text(typeName(t), x + 28, y - 3, 0.36f, WHITE, true);
}

static int ownedList(int* out) {
    int n = 0;
    for (int i = 0; i < DEX_N; i++) if (gSave.owned[i] && sprHas(DEX_NUM[i])) out[n++] = i;
    return n;
}
static int poolFor(int di, int* out) {
    static bool seen[NMOVES];
    memset(seen, 0, sizeof seen);
    int n = 0;
    const NaturalRef& r = NATURAL_REF[di];
    for (int i = 0; i < r.n; i++) { int m = NATURAL_ALL[r.off + i]; if (!seen[m] && !moveBanned(di, m) && !MOVE_ONLY[m][0]) { seen[m] = true; out[n++] = m; } }
    int tg[NTM], nt = monTaughtMoves(di, tg);
    for (int i = 0; i < nt; i++) if (!seen[tg[i]] && !moveBanned(di, tg[i])) { seen[tg[i]] = true; out[n++] = tg[i]; }
    return n;
}
// Segundo movimiento elegido (Mejoras → Segundo movimiento inicial, necesita Repertorio), o -1 = al azar.
static int pick2Of(int di, int first) {
    int m = gSave.startMove2[di] - 1;
    if (m < 0 || m == first || m >= NMOVES || !permLvOf(di, PU_START2) || !permLvOf(di, PU_MOVES) || MOVES[m].kind == MK_ORBIT) return -1;
    int pool[NMOVES], np = poolFor(di, pool);
    for (int i = 0; i < np; i++) if (pool[i] == m) return m;
    return -1;
}
static int defaultStart(int di) {
    if (gSave.startMove[di] && permLv(PU_START) > 0) return gSave.startMove[di] - 1;
    return DEX[di].start;
}

// El orden elegido en la pantalla de movimientos (puesto de cada ataque en X/Y/B/A).
static int gOrder[4] = {0, 1, 2, 3};
// Antes de enseñar los movimientos del compañero elegido: se prepara su partida (si no, saldrían los de la anterior).
static void prepareLoadout() {
    int n = 1;
    gStartChoice[1] = -1;
    int p2 = permLv(PU_MOVES) > 0 ? pick2Of(gSel, gStartChoice[0]) : -1;
    if (p2 >= 0) { gStartChoice[1] = p2; n = 2; }
    else if (permLv(PU_MOVES) > 0) {
        int pool[NMOVES];
        int np = poolFor(gSel, pool);
        for (int tries = 0; tries < 30 && np; tries++) {
            int m = pool[rnd() % np];
            if (m != gStartChoice[0] && MOVES[m].kind != MK_ORBIT) { gStartChoice[1] = m; n = 2; break; }
        }
    }
    gNStart = n;
    playReset(gSel, gStartChoice, gNStart);
    for (int i = 0; i < 4; i++) gOrder[i] = i;
    gSelBtn = 3; gSelMove = -1; gAfterPause = false;
}
static int starterChoice(int di){if(playWeeklyActive())return -1;int id=(int)gSave.startItem[di]-1,idx=ItemRules::index(id);return permLvOf(di,PU_STARTITEM)&&ItemRules::purchasable(id)&&gSave.heldBag[idx]>0?id:-1;}
static void beginRun() {
    if (gCoop) {
        CoopHello h; memset(&h, 0, sizeof h);
        h.di = gSel; h.shiny = gSave.shinyOn[gSel] && gSave.shiny[gSel]; h.nStart = gNStart;
        h.start[0] = gStartChoice[0]; h.start[1] = gStartChoice[1];
        for (int i = 0; i < NPERM; i++) h.perm[i] = (u8)permLvOf(gSel, i);
        h.winter=winterOn();h.starter=starterChoice(gSel)+1;h.look=gSave.look[gSel];h.prestige=gSave.prestige[gSel];h.difficulty=gSave.difficulty;
        h.nat = (u8)monNature(gSel); h.abil = (s16)monAbil(gSel);
        coopHelloSet(h);
        gCoopErr = 0;
        gState = ST_COOPWAIT;
        return;
    }
    gState = ST_LOADING;
}
static void doLoadRun() {
    gBottomPage = 0;
    sprFreeAll();
    gTileBgOk = false;
    if (gCoop) {
        playResetCoop(gCoopMe, gCH, gCoopSeed);
        coopRunBegin(gCoopMe);
        gAcc = gStall = 0; gCoopBtn = 0; gCoopCards = false; gCoopEnd = 0;
    } else
    {
        playReset(gSel, gStartChoice, gNStart);
        MoveInst keep[4];
        for (int i = 0; i < 4; i++) keep[i] = gMoves[i];
        for (int i = 0; i < 4; i++) gMoves[i] = keep[gOrder[i]];
    }
    // Selection screens call playReset too; spend stock only when a run starts.
    if(gCoop){for(int i=0;i<2;i++)if(gCH[i].starter&&gCH[i].perm[PU_STARTITEM])playStarterEquip(i,gCH[i].starter-1);}
    else playStarterEquip(0,starterChoice(gSel));
    int starter=gCoop?(int)gCH[gCoopMe].starter-1:starterChoice(gSel);int stock=ItemRules::index(starter);
    if(!playChaseActive()&&stock>=0&&gSave.heldBag[stock]){gSave.heldBag[stock]--;saveWrite();}
    playPreloadSprites();
    gSave.lastChar = gSel;
    musicPlay(MUS_BATTLE);
    gState = ST_PLAY;
}

// ---------------------------------------------------------------- tienda de Kecleon (menta, cápsulas y las MT del día)
static int kecPer() { return gSave.bigUI ? 2 : 3; }
static int kecObjPages() { return (3 + kecPer() - 1) / kecPer(); }
static float gKecFx;                  // destello al comprar
static u64 gKecFxT;
static bool kecSkins() { if (hwOn()||winterOn()||(gSave.winterSkins&64)) return true; for (int k = 0; k < 3; k++) if (gSave.skin[k]) return true; return false; }
static int kecTmPages() { return (8 + kecPer() - 1) / kecPer(); }
static int kecHeldPages(){return (22+kecPer()-1)/kecPer();}
static int kecSkinCount(){return winterOn()||(gSave.winterSkins&64)?4:3;}
static int kecPages() { return kecObjPages() + kecTmPages() + kecHeldPages() + (kecSkins() ? (kecSkinCount() + kecPer() - 1) / kecPer() : 0); }
#define SKIN_PRICE 300
static void kecSkinRow(float y, int k) {
    if(k==3){
        int santa=COS_OLD_WINTER[6],santaDex=dexIndexOf(143);bool have=cosmeticOwned(0,santa)||(gSave.winterSkins&64),on=have&&santaDex>=0&&gSave.cosmeticSkin[santaDex]==santa+1,big=gSave.bigUI;
        float h=big?76:50;panel(6,y,308,h,on?GOLD:EDGE,PANEL);
        textWrap(T("Snorlax Papá Noel"),12,y+2,198,big?.58f:.48f,WHITE);
        text(have?(on?"Equipado":"Disponible"):"200 caramelos",12,y+(big?48:30),big?.44f:.35f,GOLD);
        if(button(216,y+6,92,h-12,have?(on?"Quitar":"Poner"):"Comprar",EDGE,big?.48f:.4f)){
            if(!have){if(!shopBuyWinterSkin())msg("Compra no disponible");else{cosmeticsSync();if(!cosmeticEquip(0,santa))msg("No se pudo guardar");else sfxPlay(SFX_LEVEL);}}
            else{if(!cosmeticEquip(0,santa))msg("No se pudo guardar");else sfxPlay(SFX_UI);}
        }
        return;
    }
    bool big = gSave.bigUI;
    float h = big ? 76 : 50, f = big ? 1.3f : 1.0f;
    int di = dexIndexOf(SKIN_BASE[k]);
    panel(6, y, 308, h, gSave.skinOn[k] && gSave.skin[k] ? GOLD : EDGE, COL(26, 49, 112, 255));
    snprintf(gTmp, sizeof gTmp, "%s %s", T("Bruja"), di >= 0 ? pname(di) : "");
    text(gTmp, 14, y + 1, 0.5f * f, WHITE);
    textWrap("Disfraz de Halloween", 14, y + 19 * f, 200, 0.33f * f, COL(210, 225, 255, 255));
    float bx = big ? 212 : 228, bw = big ? 96 : 80, bh = big ? 48 : 38;
    if (!gSave.skin[k]) {
        bool can = gSave.candy >= SKIN_PRICE && hwOn();
        snprintf(gTmp, sizeof gTmp, "%d", SKIN_PRICE);
        if (button(bx, y + 6, bw, bh, gTmp, can ? COL(230, 120, 30, 255) : COL(80, 84, 110, 255), 0.5f)) {
            if (!hwOn()) { msg("Sólo durante Halloween"); sfxPlay(SFX_HURT); }
            else if (gSave.candy < SKIN_PRICE) { msg("No tienes suficientes Caramelos"); sfxPlay(SFX_HURT); }
            else { gSave.candy -= SKIN_PRICE; gSave.skin[k] = gSave.skinOn[k] = 1;cosmeticsSync();if(di>=0)gSave.cosmeticSkin[di]=COS_OLD_HALLOWEEN[k]+1; saveWrite(); sfxPlay(SFX_LEVEL); gKecFx = 1; gKecFxT = osGetTime(); }
        }
    } else if (button(bx, y + 6, bw, bh, gSave.skinOn[k] ? "Quitar" : "Poner", gSave.skinOn[k] ? COL(150, 90, 90, 255) : COL(70, 150, 90, 255), 0.5f)) {
        gSave.skinOn[k] ^= 1;if(di>=0)gSave.cosmeticSkin[di]=gSave.skinOn[k]?COS_OLD_HALLOWEEN[k]+1:0; saveWrite(); sfxPlay(SFX_UI);
    }
}

static void kecRow(float y, const char* name, const char* desc, int price, int owned, int tmMoveType, int cat, bool canLearn, u32 col, int id) {
    bool sel = gKecSel == id, big = gSave.bigUI;
    float h = big ? 76 : 50, f = big ? 1.3f : 1.0f;
    panel(6, y, 308, h, sel ? GOLD : EDGE, COL(26, 49, 112, 255));
    text(name, 14, y + 1, 0.5f * f, WHITE);
    float nx = 14 + textW(name, 0.5f * f) + 6;
    if (tmMoveType != 255) { typeChip(nx, y + 6 * f, tmMoveType); nx += 60; }
    if (cat >= 0 && !big) text(T(cat == 0 ? "Físico" : cat == 1 ? "Especial" : "Estado"), nx, y + 3, 0.34f, COL(170, 200, 255, 255));
    textWrap(desc, 14, y + 19 * f, big ? 196 : 210, 0.33f * f, COL(210, 225, 255, 255));
    if (owned > 0) { snprintf(gTmp, sizeof gTmp, "×%d", owned); if (big) text(gTmp, 270, y + h - 20, 0.5f, COL(255, 255, 160, 255), true); else text(gTmp, 206, y + 1, 0.4f, COL(255, 255, 160, 255)); }
    if (canLearn) text(T("Puede aprenderla"), 14, y + h - 12 * f, 0.3f * f, COL(120, 255, 140, 255));
    bool can = gSave.coins >= price;
    snprintf(gTmp, sizeof gTmp, "%d", price);
    if (button(big ? 212 : 228, y + 6, big ? 96 : 80, big ? 48 : 38, gTmp, can ? col : COL(80, 84, 110, 255), 0.5f * (big ? 1.2f : 1), IC_COIN)) {
        gKecSel = id;
        gBuyId=id;gBuyQty=1;gState=ST_KBUY;
    }
}
static void drawKecleon() {
    bgFill();
    headerBar("Kecleon", IC_COIN);
    icon(IC_COIN, 232, 3, 0.5f);
    snprintf(gTmp, sizeof gTmp, "%d", gSave.coins);
    text(gTmp, 252, 1, 0.5f, GOLD);
    if(button(124,0,96,24,"Cambiar MT",EDGE,.36f))gState=ST_TM_REFRESH;
    int pages = kecPages(), per = kecPer(), op = kecObjPages();
    float step = gSave.bigUI ? 82 : 52;
    if (gKecPage < 0) gKecPage = 0;
    if (gKecPage >= pages) gKecPage = pages - 1;
    int tm[8], n = tmDaily(tm);
    int di = partner();
    int tp = kecTmPages();
    if (gKecPage >= op + tp+kecHeldPages()) {
        for (int k = 0; k < per; k++) {
            int i = (gKecPage - op - tp-kecHeldPages()) * per + k; if (i >= kecSkinCount()) break;
            kecSkinRow(30 + k * step, i);
        }
    } else if(gKecPage>=op+tp){
        int ids[24],n=0;for(int i=0;i<ItemRules::count;i++)if(ItemRules::purchasable(ItemRules::item(i)))ids[n++]=ItemRules::item(i);
        for(int k=0;k<per;k++){int i=(gKecPage-op-tp)*per+k;if(i>=n)break;int id=ids[i];kecRow(30+k*step,itemName(id),itemDesc(id),500,gSave.heldBag[ItemRules::index(id)],255,-1,false,COL(70,140,130,255),2000+id);}
    } else if (gKecPage < op) {
        static const u32 bc[3] = {COL(70, 150, 90, 255), COL(70, 110, 190, 255), COL(150, 90, 190, 255)};
        for (int k = 0; k < per; k++) {
            int i = gKecPage * per + k; if (i >= 3) break;
            kecRow(30 + k * step, BAG_NAME[i], BAG_DESC[i], BAG_PRICE[i], gSave.bag[i], 255, -1, false, bc[i], 1000 + i);
        }
    } else {
        for (int k = 0; k < per; k++) {
            int idx = (gKecPage - op) * per + k;
            if (idx >= n) break;
            int t = tm[idx];
            const MoveDef& m = MOVES[TM_MOVE[t]];
            kecRow(30 + k * step, T(m.name), T(m.desc), TM_PRICE[t], gSave.tms[t], m.type, m.cat, monCanLearn(di, t), typeColor(m.type), t);
        }
    }
    if (arrowBtn(6, 198, 40, 36, false, gKecPage > 0)) { gKecPage--; sfxPlay(SFX_UI); }
    if (arrowBtn(52, 198, 40, 36, true, gKecPage < pages - 1)) { gKecPage++; sfxPlay(SFX_UI); }
    snprintf(gTmp, sizeof gTmp, "%s  %d/%d", gKecPage < op ? T("Objetos") : gKecPage < op + tp ? T("MT del día") : gKecPage<op+tp+kecHeldPages()?T("Objeto inicial"):T("Disfraces"), gKecPage + 1, pages);
    if (gKecPage >= op + tp+kecHeldPages()) { snprintf(gTmp + strlen(gTmp), 40, "  (%u)", (unsigned)gSave.candy); }
    text(gTmp, 100, 200, 0.42f, GOLD);
    if (gMsgT > 0) text(gMsg, 100, 218, 0.34f, COL(255, 120, 120, 255));
    if (button(232, 198, 82, 36, "Volver", COL(180, 80, 80, 255), 0.5f)) gState = ST_MENU;
}

// Escena de la tienda: toldo a rayas, estantes, mostrador y dos Kecleon.
static void drawKecleonTop(u64 now) {
    // cielo y suelo
    gradRect(0, 0, TOP_W, 150, 0.02f, COL(120, 190, 250, 255), COL(200, 235, 255, 255));
    C2D_DrawRectSolid(0, 150, 0.02f, TOP_W, 90, COL(96, 170, 84, 255));
    for (int i = 0; i < 3; i++) {
        float cx = fmodf(40 + i * 150 + now * 0.004f, 480) - 40;
        C2D_DrawRectSolid(cx, 12 + i * 8, 0.03f, 50, 12, COL(255, 255, 255, 230));
        C2D_DrawRectSolid(cx + 8, 6 + i * 8, 0.03f, 30, 8, COL(255, 255, 255, 230));
    }
    // árboles
    for (int s = 0; s < 2; s++) {
        float tx = s ? 352 : 10;
        C2D_DrawRectSolid(tx + 14, 110, 0.04f, 10, 50, COL(110, 70, 40, 255));
        C2D_DrawRectSolid(tx, 70, 0.05f, 38, 46, COL(50, 130, 60, 255));
        C2D_DrawRectSolid(tx + 6, 60, 0.05f, 26, 14, COL(60, 150, 70, 255));
    }
    // pared de ladrillo y estantes
    C2D_DrawRectSolid(64, 48, 0.1f, 272, 112, INK);
    C2D_DrawRectSolid(68, 52, 0.11f, 264, 108, COL(150, 80, 70, 255));
    for (int r = 0; r < 9; r++) {
        C2D_DrawRectSolid(68, 52 + r * 12, 0.12f, 264, 1, COL(110, 56, 52, 255));
        for (int c = (r & 1) * 12; c < 264; c += 24) C2D_DrawRectSolid(68 + c, 52 + r * 12, 0.12f, 1, 12, COL(110, 56, 52, 255));
    }
    static const u32 ic[8] = {COL(110, 220, 170, 255), COL(240, 90, 90, 255), COL(240, 210, 80, 255), COL(120, 160, 255, 255),
                              COL(230, 120, 230, 255), COL(255, 255, 255, 255), COL(255, 150, 60, 255), COL(90, 210, 90, 255)};
    for (int row = 0; row < 2; row++) {
        float sy = 92 + row * 38;
        C2D_DrawRectSolid(76, sy + 12, 0.2f, 248, 5, COL(110, 74, 40, 255));
        for (int k = 0; k < 8; k++) {
            float ix = 84 + k * 29;
            C2D_DrawRectSolid(ix, sy - 2, 0.21f, 14, 14, INK);
            C2D_DrawRectSolid(ix + 1, sy - 1, 0.22f, 12, 12, ic[(k + row * 3) & 7]);
        }
    }
    // toldo a rayas
    for (int i = 0; i < 14; i++) {
        float x = 54 + i * 21.5f;
        u32 c = (i & 1) ? COL(250, 250, 250, 255) : COL(80, 190, 90, 255);
        C2D_DrawRectSolid(x, 26, 0.7f, 21.5f, 22, c);
        C2D_DrawRectSolid(x, 48, 0.7f, 21.5f, 5, (i & 1) ? c : COL(60, 150, 70, 255));
    }
    C2D_DrawRectSolid(54, 22, 0.71f, 301, 4, INK);
    C2D_DrawRectSolid(54, 53, 0.71f, 301, 2, INK);

    // Kecleon: verde y morado (mismo sprite teñido) paseando detrás del mostrador
    const int KD = hwOn() && sprHas(3903) ? 3903 : 352;
    if (sprHas(KD)) {
        float t = now / 1000.0f;
        for (int k = 0; k < 2; k++) {
            float ph = t * (k ? 0.5f : 0.4f) + k * 2.5f;
            float x = (k ? 262 : 138) + sinf(ph) * 40;
            bool right = cosf(ph) > 0;
            bool hop = fmodf(t + k * 1.7f, 5.0f) < 0.6f;
            float y = 176 - (hop ? fabsf(sinf(fmodf(t + k * 1.7f, 5.0f) * 16.0f)) * 10 : 0);
            C2D_ImageTint tint;
            if (k) C2D_PlainImageTint(&tint, COL(170, 90, 230, 255), 0.5f);
            sprDraw(KD, right ? 1 : 3, now, true, x, y, k ? &tint : nullptr, 1.6f);
        }
    }
    // mostrador
    C2D_DrawRectSolid(44, 168, 0.8f, 312, 34, INK);
    C2D_DrawRectSolid(48, 170, 0.81f, 304, 28, COL(190, 130, 70, 255));
    C2D_DrawRectSolid(48, 170, 0.82f, 304, 5, COL(230, 175, 100, 255));
    C2D_DrawRectSolid(130, 176, 0.83f, 140, 18, INK);
    C2D_DrawRectSolid(132, 178, 0.84f, 136, 14, COL(40, 60, 120, 255));
    text("Tienda Kecleon", 200, 174, 0.42f, GOLD, true);
    // monedas, lámparas y suelo
    for (int i = 0; i < 4; i++) C2D_DrawRectSolid(60 + i * 8, 162 - (i & 1) * 3, 0.85f, 6, 4, GOLD);
    C2D_DrawRectSolid(330, 160, 0.85f, 4, 8, INK);
    C2D_DrawRectSolid(327, 150, 0.86f, 10, 10, (now / 400) & 1 ? COL(255, 240, 150, 255) : COL(255, 210, 90, 255));
    for (int i = 0; i < 10; i++) C2D_DrawRectSolid(hash2(i, 3, 9) % 390, 208 + hash2(i, 4, 9) % 28, 0.05f, 4, 3, COL(70, 140, 70, 255));
    // globo de diálogo
    const char* line = ((now / 5000) & 1) ? "¡Hola! Echa un vistazo, ¿eh?" : "¡Bienvenido a la Tienda Kecleon!";
    const char* tl = T(line);
    float bw = textW(tl, 0.42f) + 16;
    C2D_DrawRectSolid(200 - bw / 2 - 2, 2, 0.85f, bw + 4, 22, INK);
    C2D_DrawRectSolid(200 - bw / 2, 4, 0.86f, bw, 18, COL(255, 255, 255, 255));
    text(tl, 200, 3, 0.42f, INK, true);
    // monedas
    icon(IC_COIN, 318, 214, 0.5f);
    snprintf(gTmp, sizeof gTmp, "%d", gSave.coins);
    text(gTmp, 338, 212, 0.5f, GOLD);
    if (gKecFx > 0) {
        float a = 1.0f - (osGetTime() - gKecFxT) / 700.0f;
        if (a <= 0) gKecFx = 0;
        else for (int i = 0; i < 6; i++) C2D_DrawRectSolid(150 + i * 20, 120 - (1 - a) * 40 - (i & 1) * 8, 0.95f, 6, 6, COL(255, 240, 120, (u8)(255 * a)));
    }
}

// ---------------------------------------------------------------- mercado negro (épicos y legendarios a precio de oro)
static int gBmGen = 1, gBmPage, gBmRes = -1; static bool gBmShiny; static u64 gBmT;
static int bmList(int gen, int* out) {
    int n = 0;
    for (int i = 0; i < DEX_N; i++) if (DEX[i].gen == gen && DEX[i].rarity >= 4) out[n++] = i;
    return n;
}
static int bmPrice(int di) { return DEX_NUM[di] == 150 || DEX_NUM[di] == 151 ? 500000 : DEX[di].rarity >= 5 ? 100000 : 50000; }
static void bmBuy(int di) {
    int pr = bmPrice(di);
    if (gSave.coins < pr) { msg("No tienes suficientes Pokémonedas"); sfxPlay(SFX_HURT); return; }
    gSave.coins -= pr;
    bool sh = rnd() % 4092 == 0 && sprHasShiny(DEX_NUM[di]);
    gSave.owned[di] = 1;
    if (sh) gSave.shiny[di] = 1;
    saveWrite();
    gBmRes = di; gBmShiny = sh; gBmT = osGetTime();
    sfxPlay(sh ? SFX_GACHA : SFX_LEVEL);
}
static void drawBlack() {
    bgFill();
    for (int g = 1; g <= 9; g++) {
        static const char* ab[9] = {"Kan", "Joh", "Hoe", "Sin", "Tes", "Kal", "Alo", "Gal", "Pal"};
        if (button(4 + (g - 1) * 34, 2, 32, 20, ab[g - 1], g == gBmGen ? GOLD_BTN : EDGE, 0.34f) && g != gBmGen) { gBmGen = g; gBmPage = 0; sfxPlay(SFX_UI); }
    }
    icon(IC_COIN, 8, 26, 0.5f);
    snprintf(gTmp, sizeof gTmp, "%d", gSave.coins);
    text(gTmp, 28, 24, 0.5f, GOLD);
    int list[48], n = bmList(gBmGen, list);
    int pages = (n + 2) / 3;
    if (gBmPage >= pages) gBmPage = pages - 1;
    if (gBmPage < 0) gBmPage = 0;
    for (int k = 0; k < 3; k++) {
        int idx = gBmPage * 3 + k;
        if (idx >= n) break;
        int di = list[idx]; float y = 44 + k * 49;
        panel(6, y, 308, 47, gBmRes == di ? GOLD : EDGE, COL(40, 26, 70, 255));
        text(pname(di), 14, y + 3, 0.5f, WHITE);
        text(DEX[di].rarity >= 5 ? "Legendario" : "Épico", 14, y + 24, 0.36f, rarityColor(DEX[di].rarity));
        if (gSave.owned[di]) text("✓", 112, y + 3, 0.5f, COL(120, 255, 160, 255));
        if (gSave.shiny[di]) icon(IC_SHINY, 128, y + 4, 0.5f);
        int pr = bmPrice(di);
        snprintf(gTmp, sizeof gTmp, "%d", pr);
        if (button(176, y + 5, 132, 37, gTmp, gSave.coins >= pr ? COL(150, 60, 150, 255) : COL(80, 84, 110, 255), 0.5f, IC_COIN)) bmBuy(di);
    }
    if (arrowBtn(6, 198, 40, 36, false, gBmPage > 0)) { gBmPage--; sfxPlay(SFX_UI); }
    if (arrowBtn(52, 198, 40, 36, true, gBmPage < pages - 1)) { gBmPage++; sfxPlay(SFX_UI); }
    snprintf(gTmp, sizeof gTmp, "%d/%d", gBmPage + 1, pages);
    text(gTmp, 100, 200, 0.45f, WHITE);
    text("Shiny 1/4092", 100, 218, 0.34f, COL(255, 130, 130, 255));
    if (gMsgT > 0) text(gMsg, 160, 26, 0.34f, COL(255, 120, 120, 255));
    if (button(232, 198, 82, 36, "Volver", COL(180, 80, 80, 255), 0.5f)) gState = ST_MENU;
}
static void drawBlackTop(u64 now) {
    float t = now / 1000.0f;
    gradRect(0, 0, TOP_W, 170, 0.02f, COL(10, 8, 26, 255), COL(40, 24, 64, 255));
    C2D_DrawRectSolid(0, 170, 0.02f, TOP_W, 70, COL(24, 20, 34, 255));
    for (int i = 0; i < 12; i++) C2D_DrawRectSolid(hash2(i, 1, 5) % 400, hash2(i, 2, 5) % 90, 0.03f, 2, 2, COL(255, 255, 255, (u8)(120 + 100 * sinf(t * 2 + i))));
    // muros de callejón y farola parpadeante
    for (int r = 0; r < 7; r++) {
        C2D_DrawRectSolid(0, 60 + r * 16, 0.1f, 80, 15, COL(44, 36, 56, 255));
        C2D_DrawRectSolid(320, 60 + r * 16, 0.1f, 80, 15, COL(44, 36, 56, 255));
    }
    C2D_DrawRectSolid(358, 40, 0.12f, 4, 120, INK);
    bool lit = fmodf(t, 6.0f) > 0.4f;
    C2D_DrawRectSolid(350, 34, 0.13f, 20, 10, lit ? COL(255, 220, 120, 255) : COL(90, 80, 60, 255));
    if (lit) C2D_DrawRectSolid(340, 44, 0.04f, 40, 120, COL(255, 220, 120, 28));
    // lona con cartel
    C2D_DrawRectSolid(96, 28, 0.2f, 208, 22, INK);
    C2D_DrawRectSolid(98, 30, 0.21f, 204, 18, COL(120, 30, 120, 255));
    text("MERCADO NEGRO", 200, 31, 0.5f, GOLD, true);
    // Meowth
    bool shinyAnim = gBmRes >= 0 && gBmShiny;
    float since = gBmRes >= 0 ? (now - gBmT) / 1000.0f : 99;
    float x = 200 + sinf(t * 0.6f) * 22;
    float y = 166 - (shinyAnim && since < 2.4f ? fabsf(sinf(since * 9)) * 18 : 0);
    if (sprHas(52)) sprDraw(52, cosf(t * 0.6f) > 0 ? 1 : 3, now, true, x, y, nullptr, 1.7f);
    if (shinyAnim && since < 2.4f) {
        C2D_DrawRectSolid(x - 5, y - 74, 0.9f, 10, 22, COL(255, 80, 80, 255));
        C2D_DrawRectSolid(x - 5, y - 48, 0.9f, 10, 8, COL(255, 80, 80, 255));
    }
    // mostrador
    C2D_DrawRectSolid(70, 168, 0.8f, 260, 30, INK);
    C2D_DrawRectSolid(74, 170, 0.81f, 252, 24, COL(70, 40, 90, 255));
    C2D_DrawRectSolid(74, 170, 0.82f, 252, 4, COL(130, 80, 160, 255));
    // Pokémon comprado sobre el mostrador
    if (gBmRes >= 0) {
        float px = 290, py = 190 - (since < 0.5f ? (0.5f - since) * -60 : 0);
        if (py > 190) py = 190;
        sprDraw(DEX_NUM[gBmRes], 0, now, true, px, py, nullptr, 1.2f, gBmShiny);
        if (gBmShiny) for (int i = 0; i < 8; i++) {
            float a = t * 3 + i * 0.8f;
            C2D_DrawRectSolid(px + cosf(a) * 38 - 2, py - 30 + sinf(a) * 30 - 2, 0.95f, 5, 5, ((int)(t * 8) + i) & 1 ? COL(255, 255, 255, 255) : COL(255, 230, 90, 255));
        }
    }
    // globo
    const char* line = gBmRes < 0 ? (((now / 5000) & 1) ? "Psst... ¿buscas algo muy raro?" : "Todo tiene su precio, amigo.")
                     : gBmShiny ? "¡Vaya! No es su color habitual..." : "Un placer hacer negocios.";
    const char* tl = T(line);
    float bw = textW(tl, 0.42f) + 16;
    C2D_DrawRectSolid(200 - bw / 2 - 2, 2, 0.85f, bw + 4, 22, INK);
    C2D_DrawRectSolid(200 - bw / 2, 4, 0.86f, bw, 18, shinyAnim ? COL(255, 245, 170, 255) : COL(255, 255, 255, 255));
    text(tl, 200, 3, 0.42f, INK, true);
    if (shinyAnim && since < 2.4f) C2D_DrawRectSolid(0, 0, 0.99f, TOP_W, 240, COL(255, 255, 255, (u8)(110 * (1 - since / 2.4f))));
    icon(IC_COIN, 318, 214, 0.5f);
    snprintf(gTmp, sizeof gTmp, "%d", gSave.coins);
    text(gTmp, 338, 212, 0.5f, GOLD);
}

// ---------------------------------------------------------------- online comunitario (servidor por dirección, favoritos y clasificaciones)
static int gOnView, gOnCat, gOnPage, gKbd, gRoomMode; static char gOnAddr[48], gOnPend[48];
static int favCount() { int n = 0; for (int i = 0; i < 6; i++) if (gSave.fav[i][0]) n++; return n; }
static int favFind(const char* a) { for (int i = 0; i < 6; i++) if (!strcmp(gSave.fav[i], a)) return i; return -1; }
static void startOnlineRoom(int mode, const char* code) {
    gRoomMode = mode;
    if (coopOnlineStart(gOnAddr, mode, code, gSave.nick)) { gState = ST_COOP; gJoining = false; sfxPlay(SFX_UI); }
    else msg(T("No se pudo conectar"));
}
static void onConnect(const char* addr, int cat) {
    if (addr != gOnAddr) snprintf(gOnAddr, sizeof gOnAddr, "%s", addr);
    if (!gSave.nick[0]) { snprintf(gOnPend, sizeof gOnPend, "%s", addr); gKbd = 1; return; }
    gOnCat = cat;
    if (!onlineQuery(addr, cat)) { msg(onlineError()); onlineFinish(); }
}
static void onlinePoll() {
    int st = onlineState();
    if (st == 2) { if (onlineFinish()) { if (gOnView != 2) gOnView = 1; } else msg(onlineError()); }
    else if (st == 3) { msg(onlineError()); onlineFinish(); }
}
// El teclado del sistema se abre fuera del fotograma
static void kbdRun() {
    if (!gKbd) return;
    int k = gKbd; gKbd = 0;
    SwkbdState kb; char buf[64] = {0};
    swkbdInit(&kb, SWKBD_TYPE_WESTERN, 2, k == 1 ? 12 : k == 3 ? 6 : 40);
    swkbdSetHintText(&kb, k == 1 ? T("Pseudo") : k == 3 ? T("Código de sala") : "192.168.1.20:25570");
    swkbdSetInitialText(&kb, k == 1 ? gSave.nick : k == 3 ? "" : gOnAddr);
    if (swkbdInputText(&kb, buf, sizeof buf) != SWKBD_BUTTON_CONFIRM) { gOnPend[0] = 0; return; }
    char o[48]; int n = 0;
    for (char* c = buf; *c && n < (k == 1 ? 12 : k == 3 ? 6 : 40); c++) {
        bool ok = ((*c >= '0' && *c <= '9') || (*c >= 'A' && *c <= 'Z') || (*c >= 'a' && *c <= 'z')) || *c == '_' || *c == '-' || (k == 2 && (*c == '.' || *c == ':'));
        if (ok) o[n++] = *c;
    }
    o[n] = 0;
    if (k == 1) {
        if (n < 2) { msg("Pseudo no válido"); gOnPend[0] = 0; return; }
        snprintf(gSave.nick, sizeof gSave.nick, "%s", o); saveWrite();
        if (gOnPend[0]) { char a[48]; snprintf(a, sizeof a, "%s", gOnPend); gOnPend[0] = 0; onConnect(a, gOnCat); }
    } else if (k == 3) {
        for (int i = 0; i < n; i++) if (o[i] >= 'a' && o[i] <= 'z') o[i] -= 'a' - 'A';
        if (n != 6) msg(T("Código no válido")); else startOnlineRoom(1, o);
    } else if (n) onConnect(o, gOnCat);
}
static void drawOnline() {
    bgFill();
    headerBar("Online", IC_FRIENDS);
    static const char* tabs[4] = {"Tiempo", "Bajas", "Nivel", "Victorias"};
    bool busy = onlineBusy();
    if (gOnView == 0) {
        panel(6, 26, 308, 30, EDGE, COL(26, 49, 112, 255));
        snprintf(gTmp, sizeof gTmp, T("Pseudo: %s"), gSave.nick[0] ? gSave.nick : "—");
        text(gTmp, 14, 33, 0.5f, WHITE);
        if (button(222, 29, 88, 24, "Cambiar", EDGE, 0.42f) && !busy) { gKbd = 1; gOnPend[0] = 0; }
        if (button(6, 60, 308, 34, busy ? "Conectando..." : "Escribir dirección", COL(40, 160, 170, 255), 0.5f, IC_FRIENDS) && !busy) { gKbd = 2; gOnPend[0] = 0; }
        text("Favoritos", 8, 98, 0.4f, GOLD);
        int ids[6], n = 0;
        for (int i = 0; i < 6; i++) if (gSave.fav[i][0]) ids[n++] = i;
        int pages = (n + 2) / 3;
        if (gOnPage >= pages) gOnPage = pages > 0 ? pages - 1 : 0;
        if (!n) text("Sin favoritos", 160, 140, 0.4f, COL(150, 170, 220, 255), true);
        for (int k = 0; k < 3; k++) {
            int idx = gOnPage * 3 + k; if (idx >= n) break;
            int f = ids[idx]; float y = 114 + k * 30;
            panel(6, y, 308, 28, EDGE, COL(26, 49, 112, 255));
            text(gSave.fav[f], 14, y + 4, 0.45f, WHITE);
            if (button(214, y + 2, 64, 24, "Entrar", COL(60, 170, 80, 255), 0.4f) && !busy) onConnect(gSave.fav[f], gOnCat);
            if (button(282, y + 2, 28, 24, "x", COL(180, 80, 80, 255), 0.45f)) { gSave.fav[f][0] = 0; saveWrite(); }
        }
        if (arrowBtn(6, 206, 40, 28, false, gOnPage > 0)) { gOnPage--; sfxPlay(SFX_UI); }
        if (arrowBtn(52, 206, 40, 28, true, gOnPage < pages - 1)) { gOnPage++; sfxPlay(SFX_UI); }
    } else if (gOnView == 1) {
        text(gOnAddr, 160, 27, 0.42f, WHITE, true);
        if (button(20, 51, 280, 32, "Crear sala privada", COL(60, 170, 80, 255), 0.46f) && !busy) startOnlineRoom(0, "");
        if (button(20, 88, 280, 32, "Unirse a sala privada", EDGE, 0.46f) && !busy) gKbd = 3;
        if (button(20, 125, 280, 32, "Unirse a sala pública", EDGE, 0.46f) && !busy) startOnlineRoom(2, "");
        if (button(20, 162, 280, 32, "Clasificaciones", EDGE, 0.46f) && !busy) { gOnView = 2; onConnect(gOnAddr, gOnCat); }
    } else if (gOnView == 2) {
        for (int c = 0; c < 4; c++)
            if (button(4 + c * 78, 28, 76, 24, tabs[c], c == gOnCat ? GOLD_BTN : EDGE, 0.38f) && c != gOnCat && !busy) { gOnCat = c; onConnect(gOnAddr, c); }
        panel(6, 58, 308, 34, EDGE, COL(26, 49, 112, 255));
        text(gOnAddr, 14, 62, 0.4f, COL(170, 200, 255, 255));
        if (gOnMyRank > 0) snprintf(gTmp, sizeof gTmp, "%s · #%d/%d", gSave.nick, gOnMyRank, gOnTotal);
        else snprintf(gTmp, sizeof gTmp, "%s", gSave.nick);
        text(gTmp, 14, 76, 0.4f, WHITE);
        bool fv = favFind(gOnAddr) >= 0;
        if (button(6, 98, 150, 34, fv ? "Quitar favorito" : "Añadir favorito", fv ? COL(160, 120, 40, 255) : COL(200, 140, 40, 255), 0.4f)) {
            if (fv) gSave.fav[favFind(gOnAddr)][0] = 0;
            else { int e = -1; for (int i = 0; i < 6; i++) if (!gSave.fav[i][0]) { e = i; break; } if (e < 0) msg("Favoritos llenos"); else snprintf(gSave.fav[e], sizeof gSave.fav[e], "%s", gOnAddr); }
            saveWrite();
        }
        if (button(164, 98, 150, 34, busy ? "Conectando..." : "Actualizar", COL(40, 160, 170, 255), 0.45f) && !busy) onConnect(gOnAddr, gOnCat);
        if (button(6, 138, 150, 34, "Cambiar pseudo", EDGE, 0.4f) && !busy) { gKbd = 1; gOnPend[0] = 0; }
    }
    if (gMsgT > 0) text(gMsg, 160, 180, 0.38f, COL(255, 120, 120, 255), true);
    if (button(214, 206, 100, 28, gOnView == 2 ? "Volver" : gOnView == 1 ? "Servidores" : "Volver", COL(180, 80, 80, 255), 0.45f)) { if (gOnView == 2) gOnView = 1; else if (gOnView == 1) gOnView = 0; else gState = ST_COOPSEL; sfxPlay(SFX_UI); }
}
static void drawOnlineTop() {
    topBg();
    text("Clasificación", 200, 8, 0.7f, GOLD, true);
    static const char* tabs[4] = {"Tiempo", "Bajas", "Nivel", "Victorias"};
    if (gOnView != 2 || !gOnN) {
        text(onlineBusy() ? "Conectando..." : "Elige un servidor por su dirección", 200, 110, 0.5f, WHITE, true);
        return;
    }
    text(tabs[gOnCat], 200, 34, 0.5f, COL(170, 200, 255, 255), true);
    for (int i = 0; i < gOnN; i++) {
        float y = 56 + i * 17;
        bool me = !strcmp(gOnRows[i].nick, gSave.nick);
        if (me) C2D_DrawRectSolid(60, y - 1, 0.2f, 280, 16, COL(60, 90, 170, 200));
        u32 c = i == 0 ? GOLD : i == 1 ? COL(210, 215, 225, 255) : i == 2 ? COL(220, 150, 80, 255) : WHITE;
        snprintf(gTmp, sizeof gTmp, "%d", i + 1); text(gTmp, 84, y, 0.45f, c, true);
        text(gOnRows[i].nick, 110, y, 0.45f, c);
        if (gOnCat == 0) snprintf(gTmp, sizeof gTmp, "%d:%02d", gOnRows[i].val / 60, gOnRows[i].val % 60);
        else snprintf(gTmp, sizeof gTmp, "%d", gOnRows[i].val);
        text(gTmp, 320, y, 0.45f, c, true);
    }
}

// ---------------------------------------------------------------- idioma
// ---------------------------------------------------------------- compte PokéSurvivor web (séparé du serveur communautaire)
static bool gAccountKeyboard, gAccountConfirm;
static char gAccountInput[65];
static void accountKeyboardRun() {
    if (!gAccountKeyboard) return;
    gAccountKeyboard = false;
    SwkbdState kb;
    swkbdInit(&kb, SWKBD_TYPE_WESTERN, 2, 16);
    swkbdSetHintText(&kb, "Pseudo du jeu web");
    swkbdSetInitialText(&kb, gAccountInput);
    if (swkbdInputText(&kb, gAccountInput, sizeof gAccountInput) != SWKBD_BUTTON_CONFIRM) return;
    if (AccountJson::email(gAccountInput).empty()) { msg("Pseudo web invalide (3 à 16 caractères)."); return; }
    char pass[257] = {};
    swkbdInit(&kb, SWKBD_TYPE_WESTERN, 2, 64);
    swkbdSetHintText(&kb, "Mot de passe du jeu web");
    swkbdSetPasswordMode(&kb, SWKBD_PASSWORD_HIDE);
    if (swkbdInputText(&kb, pass, sizeof pass) == SWKBD_BUTTON_CONFIRM) accountLogin(gAccountInput, pass);
    volatile char* wipe = pass;
    for (size_t i = 0; i < sizeof pass; ++i) wipe[i] = 0;
}
static void drawAccountTop() {
    topBg();
    text("Compte PokéSurvivor", 200, 8, 0.7f, GOLD, true);
    if (accountHasPreview()) {
        AccountPreview p = accountPreview();
        snprintf(gTmp, sizeof gTmp, T("%d Pokémon · %d chromatiques"), p.owned, p.shiny);
        text(gTmp, 200, 62, 0.5f, WHITE, true);
        snprintf(gTmp, sizeof gTmp, T("%d pièces"), p.coins); text(gTmp, 200, 91, 0.5f, GOLD, true);
        snprintf(gTmp, sizeof gTmp, T("Tickets : %d ×1 · %d ×10"), p.t1, p.t10); text(gTmp, 200, 120, 0.45f, WHITE, true);
        if (p.unsupported) { snprintf(gTmp, sizeof gTmp, T("%d formes absentes du port : ignorées"), p.unsupported); text(gTmp, 200, 155, 0.37f, WHITE, true); }
    } else textWrap(accountMessage()[0] ? accountMessage() : "Retrouve ta progression du jeu web sur ta 3DS.", 25, 75, 350, 0.48f, WHITE);
    text("Import web vers 3DS · Sauvegarde locale", 200, 207, 0.38f, COL(170, 200, 255, 255), true);
}
static void drawAccount() {
    bgFill(); headerBar("Compte PokéSurvivor", IC_FRIENDS);
    bool busy = accountState() == ACCOUNT_BUSY;
    if (gAccountConfirm) {
        textWrap("Importer les soldes du web ? Pièces, tickets, sac et CT remplaceront les soldes 3DS. Pokémon et améliorations seront réunis. Une copie de secours sera créée sur la SD.", 14, 35, 292, 0.42f, WHITE);
        if (button(14, 166, 142, 34, "Confirmer l'import", COL(60, 170, 80, 255), 0.4f)) {
            if (accountApply()) { gSel = gSave.lastChar; sprFreeAll(); }
            gAccountConfirm = false;
        }
        if (button(164, 166, 142, 34, "Annuler", COL(180, 80, 80, 255), 0.45f)) gAccountConfirm = false;
        return;
    }
    textWrap(busy ? "Connexion en cours..." : accountLoggedIn() ? accountName() : "Pseudo et mot de passe du jeu web", 14, 30, 292, 0.43f, GOLD);
    if (button(14, 61, 292, 34, busy ? "Connexion..." : accountLoggedIn() ? "Changer de compte" : "Se connecter", EDGE, 0.48f) && !busy) gAccountKeyboard = true;
    if (accountLoggedIn()) {
        if (button(14, 101, 142, 32, "Actualiser", EDGE, 0.43f) && !busy) accountRefresh();
        if (button(164, 101, 142, 32, "Se déconnecter", EDGE, 0.4f) && !busy) accountLogout();
    }
    if (accountHasPreview() && button(14, 141, 292, 34, "Importer la progression", COL(60, 170, 80, 255), 0.47f)) gAccountConfirm = true;
    if(accountLoggedIn()&&button(10,208,198,26,"Services connectés",EDGE,.4f)&&!busy)gState=ST_CONNECTED;
    if (!busy) textWrap(accountMessage(), 14, 178, 292, 0.33f, WHITE);
    if (button(214, 208, 94, 26, "Volver", COL(180, 80, 80, 255), 0.45f) && !busy) { gState = ST_MENU; gOptionsPage = 0; }
}
// ---------------------------------------------------------------- test de personalidad (primera partida)
static int gQzIdx, gQzPhase, gQzRes, gQzPick, gQzPage, gQzTrait;
static int gQzScore[NTRAITS];
static void quizStart() { gQzIdx = 0; gQzPhase = 0; gQzRes = -1; gQzPick = -1; gQzPage = 0; memset(gQzScore, 0, sizeof gQzScore); gState = ST_QUIZ; }
static void quizResult() {
    int tr = 0; for (int i = 1; i < NTRAITS; i++) if (gQzScore[i] > gQzScore[tr]) tr = i;
    int best = -1, nb = 0, bs[NSTARTERS];
    for (int s = 0; s < NSTARTERS; s++) {
        int v = gQzScore[STARTER_TRAITS[s][0]] * 2 + gQzScore[STARTER_TRAITS[s][1]];
        if (v > best) { best = v; nb = 0; }
        if (v == best) bs[nb++] = s;
    }
    gQzTrait = tr; gQzRes = bs[(int)(frand() * nb) % nb]; gQzPick = gQzRes; gQzPhase = 1;
}
static void quizFinish(int s) {
    int di = STARTERS_IDX[s];
    gSave.owned[di] = 1; gSave.lastChar = di; gSel = di; gSave.quizPending = 0;
    saveWrite(); sprFreeAll(); gState = ST_MENU; sfxPlay(SFX_UI);
}
static void quizInfoTop(int s, u64 now) {
    int di = STARTERS_IDX[s];
    sprLoad(DEX_NUM[di]);
    text(DEX[di].name, 200, 20, 0.9f, WHITE, true);
    typeChip(144, 58, DEX[di].t1); typeChip(204, 58, DEX[di].t2);
    sprDraw(DEX_NUM[di], 0, now, true, 200, 150, nullptr, 2.4f);
    snprintf(gTmp, sizeof gTmp, "%s: %s", T("Movimiento inicial"), T(MOVES[DEX[di].start].name));
    text(gTmp, 200, 176, 0.5f, typeColorLight(MOVES[DEX[di].start].type), true);
    snprintf(gTmp, sizeof gTmp, "%s · %s", T(TRAIT_NAME[STARTER_TRAITS[s][0]]), T(TRAIT_NAME[STARTER_TRAITS[s][1]]));
    text(gTmp, 200, 202, 0.55f, COL(170, 200, 255, 255), true);
}
static void drawQuizTop(u64 now) {
    topBg();
    if (gQzPhase == 0) {
        snprintf(gTmp, sizeof gTmp, "%s %d / %d", T("Pregunta"), gQzIdx + 1, NQUIZ);
        text(gTmp, 200, 14, 0.55f, GOLD, true);
        C2D_DrawRectSolid(60, 38, 0.3f, 280, 8, COL(10, 14, 36, 255));
        C2D_DrawRectSolid(61, 39, 0.35f, 278.0f * gQzIdx / NQUIZ, 6, GOLD);
        textWrap(QUIZ[gQzIdx].q, 30, 80, 340, 0.7f, WHITE);
    } else if (gQzPhase == 1) {
        text("Tu personalidad", 200, 12, 0.5f, COL(170, 200, 255, 255), true);
        text(TRAIT_NAME[gQzTrait], 200, 32, 0.9f, GOLD, true);
        textWrap(TRAIT_TXT[gQzTrait], 40, 70, 320, 0.5f, WHITE);
        int di = STARTERS_IDX[gQzRes]; sprLoad(DEX_NUM[di]);
        sprDraw(DEX_NUM[di], 0, now, true, 200, 175, nullptr, 2.0f);
        text(DEX[di].name, 200, 196, 0.7f, WHITE, true);
    } else quizInfoTop(gQzPick, now);
}
static void drawQuiz() {
    bgFill();
    if (gQzPhase == 0) {
        for (int a = 0; a < 4; a++) {
            float y = 14 + a * 56;
            if (button(10, y, 300, 48, QUIZ[gQzIdx].a[a].t, COL(60, 100, 200, 255), 0.42f)) {
                for (int k = 0; k < NTRAITS; k++) gQzScore[k] += QUIZ[gQzIdx].a[a].p[k];
                sfxPlay(SFX_UI);
                if (++gQzIdx >= NQUIZ) quizResult();
            }
        }
    } else if (gQzPhase == 1) {
        text("Tu compañero será", 160, 30, 0.6f, COL(255, 230, 120, 255), true);
        text(DEX[STARTERS_IDX[gQzRes]].name, 160, 60, 0.9f, WHITE, true);
        if (button(30, 120, 120, 50, "OK", COL(60, 170, 80, 255), 0.7f)) quizFinish(gQzRes);
        if (button(170, 120, 120, 50, "Otro", COL(200, 110, 40, 255), 0.7f)) { gQzPhase = 2; gQzPage = gQzPick / 12; sfxPlay(SFX_UI); }
    } else {
        int pages = (NSTARTERS + 11) / 12;
        u64 ms = osGetTime();
        for (int k = 0; k < 12; k++) {
            int s = gQzPage * 12 + k; if (s >= NSTARTERS) break;
            int di = STARTERS_IDX[s];
            float x = 8 + (k % 4) * 76, y = 6 + (k / 4) * 56;
            sprLoad(DEX_NUM[di]);
            panel(x, y, 72, 52, s == gQzPick ? GOLD : EDGE, s == gQzPick ? COL(90, 70, 20, 255) : PANEL);
            { const PokeSpr& ps = POKE_SPR[DEX_NUM[di]]; sprDraw(DEX_NUM[di], 0, ms, false, x + 36, y + 26 + (ps.ay - ps.h / 2.0f) * 0.75f, nullptr, 0.75f); }
            if (tapIn(x, y, 72, 52)) { gQzPick = s; sfxPlay(SFX_UI); }
        }
        if (arrowBtn(6, 178, 40, 28, false, gQzPage > 0)) { gQzPage--; sfxPlay(SFX_UI); }
        if (arrowBtn(52, 178, 40, 28, true, gQzPage < pages - 1)) { gQzPage++; sfxPlay(SFX_UI); }
        if (button(100, 174, 100, 34, "Atrás", COL(180, 80, 80, 255), 0.5f)) { gQzPick = gQzRes; gQzPhase = 1; }
        if (button(208, 174, 104, 34, "Elegir", COL(60, 170, 80, 255), 0.55f)) quizFinish(gQzPick);
        snprintf(gTmp, sizeof gTmp, "%d/%d", gQzPage + 1, pages); text(gTmp, 160, 214, 0.4f, WHITE, true);
    }
}

static void drawLang() {
    bgFill();
    text("Idioma · Language · Langue", 160, 14, 0.6f, COL(255, 220, 90, 255), true);
    static const u32 cols[LANG_N] = {COL(200, 60, 60, 255), COL(60, 100, 200, 255), COL(60, 140, 200, 255), COL(60, 150, 90, 255), COL(60, 150, 70, 255)};
    for (int i = 0; i < LANG_N; i++) {
        float x = 12 + (i & 1) * 152, y = 36 + (i >> 1) * 44;
        bool cur = gSave.langSet && gSave.lang == i;
        C2D_DrawRectSolid(x - 2, y - 2, 0.05f, 148, 40, cur ? COL(255, 255, 255, 255) : COL(10, 20, 50, 255));
        if (button(x, y, 144, 36, LANG_NAMES[i], cols[i], 0.5f)) {
            gSave.lang = (u8)i; gSave.langSet = 1; textSetLang(); saveWrite(); sfxPlay(SFX_UI);
            if (gSave.quizPending) quizStart(); else gState = ST_MENU;
        }
    }
    if (gSave.langSet && button(100, 212, 120, 24, "Volver", COL(180, 80, 80, 255), 0.45f)) gState = ST_MENU;
}

static void drawOptions() {
    bgFill(); headerBar("Opciones", IC_GEAR);
    if (gOptionsPage == 0) {
        text("Idioma · Language · Langue", 160, 28, 0.45f, GOLD, true);
        static const u32 cols[LANG_N] = {COL(200, 60, 60, 255), COL(60, 100, 200, 255), COL(60, 140, 200, 255), COL(60, 150, 90, 255), COL(60, 150, 70, 255)};
        for (int i = 0; i < LANG_N; i++) {
            float x = 12 + (i & 1) * 152, y = 50 + (i >> 1) * 44;
            bool cur = gSave.lang == i;
            C2D_DrawRectSolid(x - 2, y - 2, 0.05f, 148, 40, cur ? WHITE : COL(10, 20, 50, 255));
            if (button(x, y, 144, 36, LANG_NAMES[i], cols[i], 0.5f) && !cur) { gSave.lang = (u8)i; textSetLang(); saveWrite(); sfxPlay(SFX_UI); }
        }
        if (button(164, 138, 144, 36, "Compte PokéSurvivor", COL(40, 160, 170, 255), 0.35f, IC_FRIENDS)) { gAccountConfirm = false; gState = ST_ACCOUNT; sfxPlay(SFX_UI); }
    } else {
        text("Visualización", 160, 35, 0.5f, GOLD, true);
        for (int k = 0; k < 2; k++) {
            float x = 12 + k * 152;
            bool cur = gSave.bigUI == k;
            C2D_DrawRectSolid(x - 2, 60, 0.05f, 148, 44, cur ? WHITE : COL(10, 20, 50, 255));
            if (button(x, 62, 144, 40, k ? "Legibilidad mejorada" : "Normal", k ? COL(160, 100, 40, 255) : COL(60, 100, 160, 255), 0.4f) && !cur) { gSave.bigUI = (u8)k; saveWrite(); sfxPlay(SFX_UI); }
        }
        if (button(35, 119, 250, 48, "Música", COL(145, 75, 190, 255), 0.6f, IC_SOUND)) { gMusicPage = 0; gState = ST_MUSIC; sfxPlay(SFX_UI); }
        if (button(35, 173, 250, 28, gSave.musicPad[0] != 2 ? "3D sin gafas: sí" : "3D sin gafas: no",
                   COL(75, 135, 165, 255), 0.43f)) {
            // Existing saves contain 0 (old default) or 1 (enabled).
            // Both now let the physical slider control stereoscopy directly.
            gSave.musicPad[0] = gSave.musicPad[0] == 2 ? 1 : 2;
            saveWrite(); sfxPlay(SFX_UI);
        }
    }
    if (arrowBtn(8, 207, 48, 28, false, gOptionsPage > 0)) { gOptionsPage = 0; sfxPlay(SFX_UI); }
    if (arrowBtn(60, 207, 48, 28, true, gOptionsPage < 1)) { gOptionsPage = 1; sfxPlay(SFX_UI); }
    snprintf(gTmp, sizeof gTmp, "%d/2", gOptionsPage + 1); text(gTmp, 160, 208, 0.43f, WHITE, true);
    if (button(218, 207, 94, 28, "Volver", COL(180, 80, 80, 255), 0.45f)) gState = ST_MENU;
}

static bool validPartner(int d) { return d >= 0 && d < DEX_N && gSave.owned[d] && sprHas(DEX_NUM[d]); }
static int partner() {
    if (validPartner(gSave.lastChar)) return gSave.lastChar;
    int l[DEX_N];
    int n = ownedList(l);
    return n ? l[0] : 0;
}
static void startRunReady() {                       // «Jugar»: sale con el compañero elegido en «Pokémon»
    gSel = partner();
    gStartChoice[0] = defaultStart(gSel);
    if (permLv(PU_START) > 0 || (permLv(PU_START2) > 0 && permLv(PU_MOVES) > 0)) { gState = ST_STARTMOVE; gBanPage = 0; gPick2 = false; }
    else { prepareLoadout(); gState = ST_LOADOUT; }
    sfxPlay(SFX_UI);
}
static void startRun(){playWeeklyConfigure({});playChaseConfigure(false);gState=ST_DIFFICULTY;}
static void drawDifficulty(){
 bgFill();headerBar("Dificultad",IC_BALL);
 for(int i=0;i<3;i++) {
  bool unlocked=i<=gSave.unlockDifficulty;
  float y=40+i*49;
  if(button(10,y,300,44,unlocked?DIFFICULTY[i].name:"Derrota a Eternatus para desbloquear",unlocked?COL(70+i*40,110,150-i*35,255):EDGE,unlocked?.6f:.36f)&&unlocked){gSave.difficulty=i;playChaseConfigure(false);saveWrite();startRunReady();}
 }
 if(!gCoop&&button(10,187,145,23,"Desafío semanal",COL(100,90,170,255),.36f))gState=ST_WEEKLY;
 if(!gCoop&&winterOn()&&button(161,187,149,23,"Persecución navideña",COL(150,60,70,255),.32f)){playChaseConfigure(true);startRunReady();}
 if(button(100,211,120,25,"Volver",EDGE,.45f)){if(gCoop)coopCancel();else gState=ST_MENU;}
}
static WeeklyRules::Config weeklyConfig(){time_t now=time(nullptr);int ids[DEX_N],n=0;for(auto num:WEEKLY_SPECIES){int di=dexIndexOf(num);if(di>=0&&sprHas(num))ids[n++]=di;}auto c=WeeklyRules::select(CalendarRules::madridWeek(now),n);c.species=n?ids[c.species]:-1;return c;}
static void drawWeekly(){bgFill();headerBar("Desafío semanal",IC_CROWN);auto c=weeklyConfig();static const char* names[]={"Siempre llueve","Sol abrasador","Niebla","Nevada","Tormenta de arena","Enemigos veloces","Cañón de cristal","Sin curaciones","Noche cerrada","Un solo tipo","Sin objetos"};if(c.species<0)return;
 text(pname(c.species),160,38,.7f,WHITE,true);text(T(names[c.condition]),160,75,.6f,GOLD,true);if(c.type>=0)text(typeName(c.type),160,100,.5f,WHITE,true);text(T(c.noItems?"Sin objetos":"Objetos permitidos"),160,125,.5f,WHITE,true);
 textWrap(T("Un intento por semana. Aguanta 3 minutos: un ticket x10. Variante local 3DS."),12,149,296,.4f,WHITE);
 bool used=gSave.weeklyAttempt==c.week;if(button(10,195,195,36,used?"Ya intentado":"Empezar desafío",used?EDGE:GOLD_BTN,.5f)&&!used){uint32_t old=gSave.weeklyAttempt;gSave.weeklyAttempt=c.week;saveWrite();if(!saveLastWriteOK()){gSave.weeklyAttempt=old;return;}playChaseConfigure(false);playWeeklyConfigure(c);gCoop=false;gSel=c.species;gNStart=1;gStartChoice[0]=DEX[gSel].start;gStartChoice[1]=-1;for(int i=0;i<4;i++)gOrder[i]=i;gState=ST_LOADING;}
 if(button(215,195,95,36,"Volver",EDGE,.5f))gState=ST_DIFFICULTY;
}
static bool missionClaimable() {
    for (int i = 0; i < 3; i++) if (!gSave.md[i].claimed && missionDone(gSave.md[i], false)) return true;
    for (int i = 0; i < 2; i++) if (!gSave.mw[i].claimed && missionDone(gSave.mw[i], true)) return true;
    return false;
}
static void shopEnter();
static void drawMenu() {
    bgFill();
    panel(8, 4, 304, 26, EDGE, COL(20, 36, 84, 255));
    currencyBar(17);
    if (button(20, 38, 184, 48, "¡Jugar!", GOLD_BTN, 0.95f, IC_BALL)) { gCoop = false; gCoopEnd = 0; startRun(); }
    if (button(210, 38, 90, 48, "Coop", COL(40, 160, 170, 255), 0.6f, IC_FRIENDS)) { gState = ST_COOPSEL; sfxPlay(SFX_UI); }
    if (button(20, 90, 136, 40, "Pokémon", EDGE, 0.55f, IC_BOOK)) { gState = ST_DEX; gDexSel = partner(); gDexGen = DEX[gDexSel].gen; gDexPage = 0; sprFreeAll(); sfxPlay(SFX_UI); }
    if (button(164, 90, 136, 40, "Mejoras", EDGE, 0.55f, IC_UP)) { shopEnter(); gState = ST_SHOP; sfxPlay(SFX_UI); }
    if (button(20, 136, 88, 40, "Gacha", COL(150, 80, 200, 255), 0.42f, IC_BALL4)) { gState = ST_GACHA; gNPulls = 0; slotStart(nullptr, 0); sfxPlay(SFX_UI); }
    if (button(116, 136, 88, 40, "Trofeos", COL(200, 140, 40, 255), 0.38f, IC_TROPHY)) { missionsRefresh(); gMisPage = 0; gState = ST_MISSIONS; sfxPlay(SFX_UI); }
    if (button(212, 136, 88, 40, "Kecleon", COL(110, 170, 70, 255), 0.4f, IC_COIN)) { gKecPage = 0; gState = ST_KECLEON; sfxPlay(SFX_UI); }
    if (missionClaimable()) { C2D_DrawCircleSolid(194, 154, 0.5f, 8, COL(255, 255, 255, 255)); C2D_DrawCircleSolid(194, 154, 0.55f, 6, COL(230, 40, 40, 255)); text("!", 194, 145, 0.45f, WHITE, true); }
    if (button(20, 182, 100, 24, "Mercado Negro", COL(90, 40, 120, 255), 0.33f)) { gBmRes = -1; gBmPage = 0; gState = ST_BLACK; sfxPlay(SFX_UI); }
    if (button(124, 182, 70, 24, "Mochila", COL(130, 95, 65, 255), 0.4f)) { gBagTab = gBagPage = 0; sprFreeAll(); gState = ST_BAG; sfxPlay(SFX_UI); }
    if (button(198, 182, 102, 24, "Opciones", COL(60, 80, 140, 255), 0.4f, IC_GEAR)) { gOptionsPage = 0; gState = ST_OPTIONS; sfxPlay(SFX_UI); }
    if (button(20, 210, 280, 24, "Compte PokéSurvivor - TEST 0.1.2", COL(40, 160, 170, 255), 0.48f)) { gAccountConfirm = false; gState = ST_ACCOUNT; sfxPlay(SFX_UI); }
}
static void drawMenuTop(u64 ms) {
    adventObserve();cosmeticsSync();
    if(gSave.cosmeticPhoto&&!profilePhotoCurrent(gSave.cosmeticPhoto,gSave.cosmeticExpr,gSave.cosmeticPhotoShiny))profilePhotoLoad(gSave.cosmeticPhoto,gSave.cosmeticExpr,gSave.cosmeticPhotoShiny);
    topBg();
    tileBg();
    if (hwOn()) C2D_DrawRectSolid(0, 0, 0.02f, TOP_W, TOP_H, COL(40, 10, 70, 120));
    if(gSave.profileFrame==1&&(gSave.chaseFlags&1))panel(6,5,388,230,GOLD,COL(0,0,0,0));
    if(gSave.profileFrame==2&&(gSave.boxFrames&1))panel(6,5,388,230,COL(145,220,255,255),COL(0,0,0,0));
    if(gSave.masteryFrame)masteryFrameDraw(18,95,96);else if(gSave.cosmeticFrame)cosmeticFrameDraw(gSave.cosmeticFrame-1,18,95,96);
    profilePhotoDraw(34,111,64);
    logo(200, 8, 1.3f);
    text("MUNDO MISTERIOSO", 200, 52, 0.5f, COL(255, 255, 255, 255), true);
    int di = partner();
    C2D_DrawEllipseSolid(150, 178, 0.3f, 100, 24, COL(0, 0, 0, 90));
    C2D_DrawEllipseSolid(156, 180, 0.31f, 88, 18, COL(255, 255, 255, 40));
    { int sn = skinNum(di); sprLoad(sn); sprDraw(sn, 0, ms, true, 200, 182, nullptr, 2.0f, sn == DEX_NUM[di] && gSave.shinyOn[di] && gSave.shiny[di]); }
    text(pname(di), 200, 190, 0.5f, WHITE, true);
    text(progressionTitle(),200,204,.33f,GOLD,true);
    int own = 0;
    for (int i = 0; i < DEX_N; i++) own += gSave.owned[i];
    snprintf(gTmp, sizeof gTmp, T("Mejor tiempo %02d:%02d · Partidas %d · Colección %d/%d"), gSave.best / 60, gSave.best % 60, gSave.runs, own, DEX_N);
    text(gTmp, 200, 218, 0.38f, WHITE, true);
    char hw[64];
    if (hwCountdown(hw, sizeof hw)) text(hw, 200, 66, 0.45f, COL(255, 150, 50, 255), true);
}

// ---------------------------------------------------------------- Pokémon (Pokédex por regiones)
static int dexOfGen(int gen, int* out) {
    int n = 0;
    for (int i = 0; i < DEX_N; i++) if (DEX[i].gen == gen && (gDexSort != 2 || (gSave.owned[i] && gSave.favoriteMon[i]))) out[n++] = i;
    if (gDexSort == 1)  // por rareza (la más alta primero), estable
        for (int i = 1; i < n; i++) { int v = out[i], j = i; while (j > 0 && DEX[out[j - 1]].rarity < DEX[v].rarity) { out[j] = out[j - 1]; j--; } out[j] = v; }
    return n;
}
static void drawMonBottom(int di);
static void drawDex(u64 ms) {
    bgFill();
    if (gDexTop == 1 && gSave.owned[gDexSel] && sprHas(DEX_NUM[gDexSel])) { drawMonBottom(gDexSel); return; }
    static const char* ab[9] = {"Kan", "Joh", "Hoe", "Sin", "Tes", "Kal", "Alo", "Gal", "Pal"};
    for (int g = 1; g <= 9; g++) {
        float x = 4 + (g - 1) * 34;
        if (button(x, 2, 32, 20, ab[g - 1], g == gDexGen ? GOLD_BTN : EDGE, 0.34f) && g != gDexGen) { gDexGen = g; gDexPage = 0; sprFreeAll(); sfxPlay(SFX_UI); }
    }
    static int list[DEX_N];
    int n = dexOfGen(gDexGen, list);
    if (gDexSort == 2 && n > 0 && (DEX[gDexSel].gen != gDexGen || !gSave.owned[gDexSel] || !gSave.favoriteMon[gDexSel])) gDexSel = list[0];
    if (gDexSort == 2 && !n) text("Sin favoritos", 160, 83, 0.52f, WHITE, true);
    int pages = (n + 17) / 18;
    if (gDexPage >= pages) gDexPage = pages - 1;
    if (gDexPage < 0) gDexPage = 0;
    for (int k = 0; k < 18; k++) {
        int idx = gDexPage * 18 + k;
        if (idx >= n) break;
        int di = list[idx];
        float x = 5 + (k % 6) * 52, y = 28 + (k / 6) * 46;
        bool own = gSave.owned[di] && sprHas(DEX_NUM[di]);
        panel(x, y, 50, 44, di == gDexSel ? GOLD : (own ? WHITE : COL(80, 100, 150, 255)), own ? PANEL : COL(20, 32, 70, 255));
        if (own) {
            { const PokeSpr& ps = POKE_SPR[DEX_NUM[di]]; sprDraw(DEX_NUM[di], 0, ms, false, x + 25, y + 22 + (ps.ay - ps.h / 2.0f) * 0.75f, nullptr, 0.75f); }
            if (gSave.shiny[di]) icon(IC_SHINY, x + 32, y + 1, 0.5f);
            if (di == gSave.lastChar) icon(IC_HEART, x + 1, y + 1, 0.5f);
        } else text("?", x + 25, y + 8, 0.7f, COL(110, 130, 180, 255), true);
        if (tapIn(x, y, 50, 44)) { gDexSel = di; sfxPlay(SFX_UI); }
    }
    bool own = (gDexSort != 2 || n > 0) && gSave.owned[gDexSel] && sprHas(DEX_NUM[gDexSel]);
    if (own && button(6, 168, 100, 26, validPartner(gDexSel) && gSave.lastChar == gDexSel ? "Compañero actual" : "Elegir compañero", GOLD_BTN, 0.34f)) {
        gSave.lastChar = gDexSel; saveWrite(); sfxPlay(SFX_LEVEL);
    }
    if (own && gSave.shiny[gDexSel]) {
        bool on = gSave.shinyOn[gDexSel];
        if (button(110, 168, 100, 26, on ? "Aspecto: Shiny ★" : "Aspecto: Normal", on ? COL(200, 70, 90, 255) : EDGE, 0.34f)) { gSave.shinyOn[gDexSel] ^= 1; saveWrite(); sprFreeAll(); sfxPlay(SFX_UI); }
    }
    if (own && button(214, 168, 100, 26, "Detalles", COL(90, 110, 190, 255), 0.4f)) { gDexTop = 1; gMonMode = 0; gMonPage = 0; sfxPlay(SFX_UI); }
    if (arrowBtn(6, 204, 50, 30, false, gDexPage > 0)) { gDexPage--; sprFreeAll(); sfxPlay(SFX_UI); }
    if (arrowBtn(264, 204, 50, 30, true, gDexPage < pages - 1)) { gDexPage++; sprFreeAll(); sfxPlay(SFX_UI); }
    if (button(60, 204, 98, 30, gDexSort == 2 ? "Orden: Favoritos" : gDexSort == 1 ? "Orden: Rareza" : "Orden: N.º", gDexSort ? COL(200, 110, 40, 255) : EDGE, 0.35f)) { gDexSort = (gDexSort + 1) % 3; gDexPage = 0; sprFreeAll(); sfxPlay(SFX_UI); }
    if (button(162, 204, 98, 30, "Volver", COL(180, 80, 80, 255), 0.4f)) { gState = ST_MENU; sprFreeAll(); }
    int have = 0;
    for (int i = 0; i < n; i++) have += gSave.owned[list[i]];
    snprintf(gTmp, sizeof gTmp, "%s %d/%d", GACHA_GEN_NAMES[gDexGen - 1], have, n);
    char pg[16]; snprintf(pg, sizeof pg, " · %d/%d", gDexPage + 1, pages > 0 ? pages : 1);
    strncat(gTmp, pg, sizeof gTmp - strlen(gTmp) - 1);
    text(gTmp, 160, 184 + 12, 0.34f, COL(170, 200, 255, 255), true);
}
// Página 2: naturaleza, habilidad y todos los movimientos que puede aprender (por sus tipos y MT), con el inicial primero.
static void drawDexMoves(int di) {
    const DexE& p = DEX[di];
    panel(8, 28, 384, 196, WHITE, COL(26, 49, 112, 255));
    snprintf(gTmp, sizeof gTmp, T("Movimientos de %s"), pname(di));
    text(gTmp, 200, 28, 0.5f, GOLD, true);
    const NatureE& nt = NATURES[monNature(di)];
    static const char* SN[5] = {"Ataque", "Atq.Esp", "Defensa", "Def.Esp", "Velocidad"};
    char nb[96];
    if (nt.up >= 0) snprintf(nb, sizeof nb, T("Naturaleza: %s (+%s −%s)"), natureName(monNature(di)), T(SN[nt.up]), T(SN[nt.down]));
    else snprintf(nb, sizeof nb, T("Naturaleza: %s"), natureName(monNature(di)));
    text(nb, 18, 44, 0.52f, WHITE);
    int ab = monAbil(di);
    snprintf(gTmp, sizeof gTmp, T("Habilidad: %s"), abilName(ab));
    text(gTmp, 18, 62, 0.52f, GOLD);
    char dsc[200]; abilDesc(ab, di, dsc, sizeof dsc);
    textWrap(dsc, 18, 81, 360, 0.42f, COL(170, 200, 255, 255));
    int list[60], n = 0; list[n++] = p.start;
    int ts[2] = {p.t1, p.t2};
    for (int k = 0; k < 2; k++) {
        if (ts[k] == 255) continue;
        const PoolRef& r = POOL_BY_TYPE[ts[k]];
        for (int i = 0; i < r.n && n < 40; i++) { int m = POOL_ALL[r.off + i], dup = 0; for (int j = 0; j < n; j++) dup |= list[j] == m; if (!dup) list[n++] = m; }
    }
    int nNat = n, tg[NTM], nT = monTaughtMoves(di, tg);
    for (int i = 0; i < nT && n < 60; i++) list[n++] = tg[i];
    for (int i = 0; i < n && i < 21; i++) {
        float x = 16 + (i / 7) * 126, y = 118 + (i % 7) * 13;
        C2D_DrawRectSolid(x, y + 3, 0.3f, 7, 7, typeColor(MOVES[list[i]].type));
        text(MOVES[list[i]].name, x + 11, y - 3, 0.42f, i == 0 ? GOLD : i >= nNat ? COL(140, 230, 160, 255) : WHITE);
    }
    text("L: página 1", 20, 208, 0.42f, COL(170, 200, 255, 255));
}
// Pantalla táctil de los detalles: menta (naturaleza), cápsulas (habilidad) y MT (movimientos extra).
static void drawMonBottom(int di) {
    bgFill();
    headerBar("Detalles", IC_BOOK);
    snprintf(gTmp, sizeof gTmp, "%s", pname(di));
    text(gTmp, 160, 28, 0.5f, WHITE, true);
    if (button(214, 204, 100, 30, "Volver", COL(180, 80, 80, 255), 0.5f)) { if (gMonMode) gMonMode = 0; else gDexTop = 0; return; }
    if (gMonMode == 0) {
        snprintf(gTmp, sizeof gTmp, T("Menta ×%d"), gSave.bag[BAG_MINT]);
        if (button(10, 46, 300, 26, gTmp, COL(70, 150, 90, 255), 0.5f)) { if (gSave.bag[BAG_MINT]) { gMonMode = 1; sfxPlay(SFX_UI); } else msg("No tienes Mentas: cómpralas a Kecleon"); }
        snprintf(gTmp, sizeof gTmp, T("Cápsula ×%d  ·  Parche ×%d"), gSave.bag[BAG_CAP], gSave.bag[BAG_CAPH]);
        if (button(10, 76, 300, 26, gTmp, COL(150, 90, 190, 255), 0.42f)) {
            int s[3];
            if ((gSave.bag[BAG_CAP] || gSave.bag[BAG_CAPH]) && monAbilChoices(di, s, gSave.bag[BAG_CAPH] > 0)) { gMonMode = 2; sfxPlay(SFX_UI); }
            else msg("Sin cápsulas o sin habilidades que elegir");
        }
        int tm = 0; for (int i = 0; i < NTM; i++) tm += gSave.tms[i] && monCanLearn(di, i);
        snprintf(gTmp, sizeof gTmp, T("Enseñar una MT (%d disponibles)"), tm);
        if (button(10, 106, 300, 26, gTmp, COL(200, 130, 50, 255), 0.45f)) { if (tm) { gMonMode = 3; gMonPage = 0; sfxPlay(SFX_UI); } else msg("Ninguna MT que pueda aprender"); }
        if (button(10, 136, 300, 26, gSave.favoriteMon[di] ? "Quitar favorito" : "Añadir favorito", gSave.favoriteMon[di] ? COL(160, 120, 40, 255) : COL(70, 120, 180, 255), 0.45f, IC_STAR)) {
            gSave.favoriteMon[di] ^= 1; saveWrite(); sfxPlay(SFX_UI);
        }
        if(button(10,204,94,30,"Maestría",COL(100,90,170,255),.4f)){gMonMode=4;gMonPage=0;}
        if(button(110,204,94,30,"Aspecto",COL(70,130,160,255),.4f)){gMonMode=5;gMonPage=0;}
        if (permLvOf(gDexSel, PU_BAN) > 0 && button(10, 166, 300, 26, "Vetar movimientos", COL(160, 80, 80, 255), 0.42f, IC_BAN)) { gState = ST_BAN; gBanPage = 0; sfxPlay(SFX_UI); }
    } else if (gMonMode == 1) {
        text("Elige la nueva naturaleza", 160, 44, 0.42f, GOLD, true);
        for (int i = 0; i < NNAT; i++) {
            float x = 6 + (i % 5) * 62, y = 60 + (i / 5) * 28;
            if (button(x, y, 60, 26, natureName(i), i == monNature(di) ? COL(120, 120, 60, 255) : EDGE, 0.32f) && i != monNature(di)) {
                if (gSave.bag[BAG_MINT]) { gSave.bag[BAG_MINT]--; gSave.pnat[di] = (u8)(i + 1); saveWrite(); gMonMode = 0; sfxPlay(SFX_LEVEL); }
            }
        }
    } else if (gMonMode == 2) {
        text("Elige la nueva habilidad", 160, 44, 0.42f, GOLD, true);
        int s[3], n = monAbilChoices(di, s, gSave.bag[BAG_CAPH] > 0);
        for (int k = 0; k < n; k++) {
            float y = 62 + k * 44;
            int a = (int)DEX_ABIL[di][s[k]] - 1;
            bool hid = s[k] == 2;
            snprintf(gTmp, sizeof gTmp, "%s%s", abilName(a), hid ? " (oculta)" : "");
            if (button(10, y, 300, 38, gTmp, hid ? COL(150, 90, 190, 255) : COL(70, 110, 190, 255), 0.45f)) {
                int b = hid ? BAG_CAPH : (gSave.bag[BAG_CAP] ? BAG_CAP : BAG_CAPH);
                if (gSave.bag[b]) { gSave.bag[b]--; gSave.pabil[di] = (u8)(s[k] + 1); saveWrite(); gMonMode = 0; sfxPlay(SFX_LEVEL); }
            }
        }
    } else if(gMonMode==4) {
        const MonCareer& c=gSave.career[di];
        const char* labels[]={"Maestría","Premios de maestría","Partidas","Tiempo total (min)","KO","Jefes","Grietas","Eternatus","Sentencias","Mejor tiempo (s)"};
        u32 values[]={gSave.mastery[di],(u32)ProgressRules::tier(gSave.mastery[di]),c.runs,c.seconds/60,c.kills,c.bosses,c.rifts,c.eterna,c.arceus,c.bestSeconds};
        int per=gSave.bigUI?2:3,pages=(10+per-1)/per;gMonPage=gMonPage<pages?gMonPage:0;
        for(int k=0;k<per;k++){int n=gMonPage*per+k;if(n>=10)break;float y=49+k*(gSave.bigUI?70:48);
            panel(10,y,300,gSave.bigUI?64:44,EDGE,COL(24,38,78,255));
            if(n==1&&button(214,y+4,84,gSave.bigUI?56:36,"Ver",EDGE,.45f)){gMonMode=11;gMonPage=0;}
            text(n==1?"Recompensas":labels[n],22,y+4,gSave.bigUI?.58f:.48f,GOLD);snprintf(gTmp,sizeof gTmp,"%u",(unsigned)values[n]);text(gTmp,22,y+(gSave.bigUI?30:22),gSave.bigUI?.7f:.52f,WHITE);
        }
        if(arrowBtn(6,204,50,30,false,gMonPage>0))gMonPage--;
        if(arrowBtn(60,204,50,30,true,gMonPage<pages-1))gMonPage++;
        if(button(116,204,88,30,"Prestigio",COL(140,90,140,255),.38f)){gMonMode=7;gMonPage=0;}
    } else if(gMonMode==11){
        static const char* labels[]={"Foto de maestría","Título de maestro","Marco de maestría","Aura de maestro"};static const unsigned goals[]={10000,25000,50000,100000};int per=gSave.bigUI?2:3,pages=(4+per-1)/per;if(gMonPage>=pages)gMonPage=0;
        for(int k=0;k<per;k++){int i=gMonPage*per+k;if(i>=4)break;float y=49+k*(gSave.bigUI?70:48),h=gSave.bigUI?64:44;bool have=gSave.mastery[di]>=goals[i];panel(10,y,300,h,have?GOLD:EDGE,PANEL);text(labels[i],18,y+3,gSave.bigUI?.5f:.42f,WHITE);snprintf(gTmp,sizeof gTmp,"%u / %u",gSave.mastery[di],goals[i]);text(gTmp,18,y+24,.36f,GOLD);if(have&&button(218,y+4,84,h-8,i==3?(gSave.masteryAuraOff[di/64]&(1ull<<(di%64))?"Activar":"Desactivar"):"Poner",EDGE,.4f)){if(!progressionEquipMastery(di,i))msg("No se pudo guardar");else sfxPlay(SFX_UI);}}
        if(arrowBtn(6,204,50,30,false,gMonPage>0))gMonPage--;if(arrowBtn(60,204,50,30,true,gMonPage+1<pages))gMonPage++;if(button(116,204,88,30,"Atrás",EDGE,.42f)){gMonMode=4;gMonPage=0;}
    } else if(gMonMode==7) {
        int stage=gSave.prestige[di],target=prestigeTarget(di);
        snprintf(gTmp,sizeof gTmp,T("Prestigio %d / 100"),stage);text(gTmp,160,45,.55f,GOLD,true);
        if(stage>=100)text("Máximo alcanzado",160,100,.65f,WHITE,true);
        else {
            int per=gSave.bigUI?2:3,pages=(3+per-1)/per;gMonPage=gMonPage<pages?gMonPage:0;
            const char* labels[]={"Sentencia de Arceus","Grietas","Caer en el minuto","Minutos en una partida","KO","Jefes en una partida","Shinies"};
            for(int k=0;k<per;k++){int i=gMonPage*per+k;if(i>=3)break;const PrestigeReq& req=PRESTIGE_REQ[stage][i];float y=64+k*(gSave.bigUI?57:39);
                snprintf(gTmp,sizeof gTmp,"%s%s",T(labels[req.kind]),req.value?"":"");text(gTmp,12,y,gSave.bigUI?.5f:.42f,GOLD);
                snprintf(gTmp,sizeof gTmp,"%s · %u/%u%s%d",pname(req.other&&target>=0?target:di),(unsigned)gSave.prestigeHave[di][i],req.count,req.value?" · ":"",req.value);if(!req.value){size_t n=strlen(gTmp);if(n)gTmp[n-1]=0;}
                text(gTmp,12,y+(gSave.bigUI?24:18),gSave.bigUI?.5f:.38f,WHITE);
            }
            if(arrowBtn(6,204,50,30,false,gMonPage>0))gMonPage--;
            if(arrowBtn(60,204,50,30,true,gMonPage<pages-1))gMonPage++;
            bool ready=prestigeReady(di);
            if(button(116,204,88,30,ready?"Prestigio +1":"Mejoras al máximo",ready?COL(160,100,30,255):EDGE,.3f)&&ready)gMonMode=8;
        }
    } else if(gMonMode==8) {
        textWrap("Se reinician las mejoras permanentes de este Pokémon. Conserva su colección y gana +0,2% de estadísticas por prestigio.",12,60,296,.5f,WHITE);
        if(button(30,150,260,40,"Confirmar prestigio",COL(170,90,40,255),.5f)){if(prestigeClaim(di)){sfxPlay(SFX_RARE);gMonMode=7;}else msg("No se pudo guardar");}
    } else if(gMonMode==5) {
        int ids[NFORMS+2],n=1;ids[0]=-1;if(DEX_NUM[di]==150&&(gSave.rocketFlags&2))ids[n++]=-2;
        for(int i=0;i<NFORMS;i++)if(FORMS[i].species==DEX_NUM[di]&&FORMS[i].kind==0&&sprHas(FORMS[i].sprite))ids[n++]=i;
        int per=gSave.bigUI?2:3,pages=(n+per-1)/per;gMonPage=gMonPage<pages?gMonPage:0;
        for(int k=0;k<per;k++){int idx=gMonPage*per+k;if(idx>=n)break;int f=ids[idx];
            const char* label=f==-2?T("Mewtwo Obsidiana"):f<0?T("Aspecto original"):T(FORMS[f].name);
            if(button(10,49+k*(gSave.bigUI?70:48),300,gSave.bigUI?64:44,label,gSave.look[di]==(u16)(f+1)?COL(100,130,60,255):EDGE,gSave.bigUI?.58f:.48f)){
                gSave.look[di]=f+1;saveWrite();sfxPlay(SFX_UI);
            }
        }
        if(arrowBtn(6,204,50,30,false,gMonPage>0))gMonPage--;
        if(arrowBtn(60,204,50,30,true,gMonPage<pages-1))gMonPage++;
        if(button(116,204,88,30,"Objeto inicial",COL(100,130,90,255),.34f)){gMonMode=10;gMonPage=0;}
    } else if(gMonMode==10){
        if(!permLvOf(di,PU_STARTITEM)){textWrap(T("Desbloquea Objeto inicial en Mejoras"),12,66,296,.6f,WHITE);}
        else{
          int ids[25],n=1;ids[0]=-1;for(int i=0;i<ItemRules::count;i++)if(gSave.heldBag[i]&&ItemRules::purchasable(ItemRules::item(i)))ids[n++]=ItemRules::item(i);
          int per=gSave.bigUI?2:3,pages=(n+per-1)/per;if(gMonPage>=pages)gMonPage=0;
          for(int k=0;k<per;k++){int i=gMonPage*per+k;if(i>=n)break;int id=ids[i];char label[120];if(id<0)snprintf(label,sizeof label,"%s",T("Ninguno"));else snprintf(label,sizeof label,"%s ×%u",itemName(id),(unsigned)gSave.heldBag[ItemRules::index(id)]);
            if(button(10,49+k*(gSave.bigUI?70:48),300,gSave.bigUI?64:44,label,gSave.startItem[di]==id+1?COL(100,130,60,255):EDGE,gSave.bigUI?.58f:.48f)){gSave.startItem[di]=id+1;saveWrite();sfxPlay(SFX_UI);}
          }
          if(arrowBtn(6,204,50,30,false,gMonPage>0))gMonPage--;if(arrowBtn(60,204,50,30,true,gMonPage<pages-1))gMonPage++;
        }
    } else {
        text("Elige la MT a enseñar", 160, 44, 0.42f, GOLD, true);
        int l[NTM], n = 0;
        for (int i = 0; i < NTM; i++) if (gSave.tms[i] && monCanLearn(di, i)) l[n++] = i;
        int pages = (n + 7) / 8;
        if (gMonPage >= pages) gMonPage = pages ? pages - 1 : 0;
        for (int k = 0; k < 8; k++) {
            int idx = gMonPage * 8 + k;
            if (idx >= n) break;
            int t = l[idx];
            float x = 6 + (k % 2) * 158, y = 60 + (k / 2) * 34;
            snprintf(gTmp, sizeof gTmp, "%s ×%d", T(MOVES[TM_MOVE[t]].name), gSave.tms[t]);
            if (button(x, y, 154, 30, gTmp, typeColor(MOVES[TM_MOVE[t]].type), 0.36f) && monTeach(di, t)) { sfxPlay(SFX_LEVEL); msg("¡Movimiento aprendido!"); }
        }
        if (arrowBtn(6, 204, 50, 30, false, gMonPage > 0)) gMonPage--;
        if (arrowBtn(60, 204, 50, 30, true, gMonPage < pages - 1)) gMonPage++;
    }
    if (gMsgT > 0) text(gMsg, 160, 190, 0.38f, COL(255, 120, 120, 255), true);
}
static void drawDexTop(u64 ms) {
    topBg();
    tileBg();
    const DexE& p = DEX[gDexSel];
    if (gDexSort == 2 && (p.gen != gDexGen || !gSave.owned[gDexSel] || !gSave.favoriteMon[gDexSel]) && gDexTop == 0) {
        text("Sin favoritos", 200, 100, 0.65f, WHITE, true); return;
    }
    bool own = gSave.owned[gDexSel] && sprHas(DEX_NUM[gDexSel]);
    snprintf(gTmp, sizeof gTmp, T("Pokédex — %s"), GACHA_GEN_NAMES[p.gen - 1]);
    text(gTmp, 200, 2, 0.6f, GOLD, true);
    if (own && gDexTop == 1) {
        if(gMonMode==5){int f=gSave.look[gDexSel]-1;bool valid=f>=0&&f<NFORMS;
            bool rocket=gSave.look[gDexSel]==65535&&DEX_NUM[gDexSel]==150;C2D_ImageTint tint;if(rocket)C2D_PlainImageTint(&tint,COL(38,25,60,255),.75f);
            text(rocket?T("Mewtwo Obsidiana"):valid?T(FORMS[f].name):T("Aspecto original"),200,40,.6f,GOLD,true);
            sprDraw(valid?FORMS[f].sprite:DEX_NUM[gDexSel],0,ms,true,200,165,rocket?&tint:nullptr,2,gSave.shinyOn[gDexSel]);
        }else drawDexMoves(gDexSel);return;
    }
    panel(14, 28, 160, 196, WHITE, COL(26, 49, 112, 255));
    if (own) {
        bool sh = gSave.shinyOn[gDexSel] && gSave.shiny[gDexSel];
        sprDraw(DEX_NUM[gDexSel], 0, ms, true, 94, 160, nullptr, 2.0f, sh);
        text(pname(gDexSel), 94, 176, 0.55f, WHITE, true);
        snprintf(gTmp, sizeof gTmp, "N.º %d", DEX_NUM[gDexSel]);
        text(gTmp, 94, 196, 0.38f, COL(170, 200, 255, 255), true);
    } else {
        text("?", 94, 80, 2.0f, COL(110, 130, 180, 255), true);
        text("Aún no lo tienes: consíguelo en el Gacha", 94, 180, 0.34f, COL(170, 200, 255, 255), true);
    }
    if (!own) return;
    static const char* rn[6] = {"", "Común", "Poco común", "Raro", "Épico", "Legendario"};
    panel(182, 28, 204, 196, WHITE, COL(26, 49, 112, 255));
    typeChip(192, 38, p.t1);
    typeChip(254, 38, p.t2);
    text(rn[p.rarity], 192, 58, 0.45f, rarityColor(p.rarity));
    snprintf(gTmp, sizeof gTmp, T("PS %d    Velocidad %d"), p.hp, p.spd); text(gTmp, 192, 80, 0.42f, WHITE);
    snprintf(gTmp, sizeof gTmp, T("Ataque %d    Atq.Esp %d"), (int)(p.pa * 100), (int)(p.sa * 100)); text(gTmp, 192, 98, 0.42f, WHITE);
    snprintf(gTmp, sizeof gTmp, T("Defensa %d    Def.Esp %d"), p.df, p.sd); text(gTmp, 192, 116, 0.42f, WHITE);
    int dm = p.start;
    snprintf(gTmp, sizeof gTmp, T("Mov. inicial: %s"), T(MOVES[dm].name)); text(gTmp, 192, 140, 0.42f, typeColorLight(MOVES[dm].type));
    textWrap(MOVES[dm].desc, 192, 160, 188, 0.36f, COL(170, 200, 255, 255));
    text("R: movimientos", 284, 204, 0.46f, COL(170, 200, 255, 255), true);
    if (gSave.shiny[gDexSel]) text("★ Shiny conseguido", 192, 186, 0.42f, COL(255, 120, 120, 255));
}

// Se eligen directamente los dos ataques de inicio: 1) y 2) aparecen sobre los elegidos.
static void drawStartMove() {
    bgFill();
    bool has1 = permLv(PU_START) > 0, has2 = permLv(PU_START2) > 0 && permLv(PU_MOVES) > 0;
    bool two = has2;
    text(two ? "Elige tus dos ataques de inicio" : "Elige tu movimiento inicial", 160, 0, 0.55f, COL(255, 230, 120, 255), true);
    int pool[NMOVES];
    int np = poolFor(gSel, pool);
    int pages = (np + 9) / 10;
    if (gBanPage >= pages) gBanPage = pages - 1;
    if (gBanPage < 0) gBanPage = 0;
    int first = gStartChoice[0], second = pick2Of(gSel, first);
    for (int k = 0; k < 10; k++) {
        int idx = gBanPage * 10 + k;
        if (idx >= np) break;
        int m = pool[idx];
        float x = 6 + (k % 2) * 158, y = 22 + (k / 2) * 34;
        int rank = m == first ? 1 : m == second ? 2 : 0;
        panel(x, y, 154, 30, rank ? GOLD : typeColor(MOVES[m].type), rank ? COL(50, 70, 130, 255) : PANEL);
        float nameScale = 0.45f;
        while (nameScale > 0.30f && textW(MOVES[m].name, nameScale) > (rank ? 111 : 142)) nameScale -= 0.01f;
        text(MOVES[m].name, x + 6, y + 4, nameScale, WHITE);
        if (rank) { snprintf(gTmp, sizeof gTmp, "%d)", rank); text(gTmp, x + 147 - textW(gTmp, 0.5f), y + 4, 0.5f, GOLD); }
        if (tapIn(x, y, 154, 30)) {
            sfxPlay(SFX_UI);
            if (rank == 1) {                         // quitar el 1): el 2) pasa a ser el primero
                if (two && second >= 0 && has1) { gStartChoice[0] = second; gSave.startMove[gSel] = (u16)(second + 1); gSave.startMove2[gSel] = 0; }
            } else if (rank == 2) gSave.startMove2[gSel] = 0;
            else if (two) gSave.startMove2[gSel] = (u16)(m + 1);
            else { gStartChoice[0] = m; gSave.startMove[gSel] = (u16)(m + 1); }
            saveWrite();
        }
    }
    if (arrowBtn(6, 204, 50, 30, false, gBanPage > 0)) { gBanPage--; sfxPlay(SFX_UI); }
    if (arrowBtn(60, 204, 50, 30, true, gBanPage < pages - 1)) { gBanPage++; sfxPlay(SFX_UI); }
    if (button(116, 204, 90, 30, "Volver", COL(180, 80, 80, 255), 0.5f)) gState = ST_MENU;
    if (button(212, 204, 100, 30, "Continuar", COL(60, 170, 80, 255), 0.5f)) { prepareLoadout(); gState = ST_LOADOUT; }
}
static void drawStartTop() {
    topBg();
    int m = gStartChoice[0];
    text(MOVES[m].name, 200, 30, 0.8f, typeColorLight(MOVES[m].type), true);
    textWrap(MOVES[m].desc, 40, 90, 320, 0.5f, WHITE);
    snprintf(gTmp, sizeof gTmp, T("Tipo %s · %s"), typeName(MOVES[m].type), T(MOVES[m].cat == 0 ? "Físico" : MOVES[m].cat == 1 ? "Especial" : "Estado"));
    text(gTmp, 200, 160, 0.5f, COL(170, 200, 255, 255), true);
}

// Asignación de movimientos a los botones X/Y/B/A (antes de la partida o en pausa).
static void drawLoadoutBottom() {
    bgFill();
    if (gAfterPause) {
    if (gAfterPause && button(230, 0, 82, 22, "Stats", EDGE, 0.4f)) { gStatsPage = 0; gStatsReturn = ST_PAUSE; gState = ST_STATS; return; }
        text("Intercambiar ataques", 112, 0, 0.4f, GOLD, true);
    } else text("Toca dos botones para intercambiarlos", 160, 0, 0.45f, COL(255, 230, 120, 255), true);
    for (int i = 0; i < 4; i++) {
        float x = 5 + i * 78, y = 22;
        bool has = gMoves[i].id >= 0;
        u32 c = has ? typeColor(MOVES[gMoves[i].id].type) : EDGE;
        panel(x, y, 75, 72, i == gSelMove ? COL(255, 255, 255, 255) : c);
        text(BTN_NAMES[i], x + 5, y + 1, 0.65f, c);
        if (has) {
            textWrap(moveName(gMoves[i]), x + 6, y + 27, 64, 0.39f, WHITE);
            snprintf(gTmp, sizeof gTmp, T("Nv %d"), gMoves[i].lvl);
            text(gTmp, x + 67, y + 1, 0.42f, COL(255, 230, 120, 255), true);
        } else text("vacío", x + 36, y + 24, 0.4f, COL(120, 140, 190, 255), true);
        if (tapIn(x, y, 75, 72)) {
            if (gSelMove >= 0 && gSelMove != i) { playSwapSlots(gSelMove, i); if (!gAfterPause) { int t = gOrder[gSelMove]; gOrder[gSelMove] = gOrder[i]; gOrder[i] = t; } gSelMove = -1; }
            else gSelMove = gSelMove == i ? -1 : i;
            gSelBtn = i;
            sfxPlay(SFX_UI);
        }
    }
    if (gMoves[gSelBtn].id >= 0) {
        const MoveDef& d = MOVES[gMoves[gSelBtn].id];
        text(moveName(gMoves[gSelBtn]), 160, 102, 0.57f, typeColorLight(d.type), true);
        textWrap(d.desc, 20, 125, 280, 0.44f, WHITE);
        snprintf(gTmp, sizeof gTmp, T("Recarga %.1f s · %s"), gMoves[gSelBtn].v[K_CD], T(d.cat == 0 ? "Físico" : d.cat == 1 ? "Especial" : "Estado"));
        text(gTmp, 160, 171, 0.42f, COL(170, 200, 255, 255), true);
    }
    if (gAfterPause && button(8, 196, 98, 36, gSave.musicPad[0] != 2 ? "3D: sí" : "3D: no", COL(75, 135, 165, 255), 0.48f)) {
        gSave.musicPad[0] = gSave.musicPad[0] == 2 ? 1 : 2;
        saveWrite(); sfxPlay(SFX_UI);
    }
    if (button(114, 196, 100, 36, gAfterPause ? "Seguir" : "¡Jugar!", COL(60, 170, 80, 255), 0.6f)) {
        if (gAfterPause) { gState = ST_PLAY; gAfterPause = false; }
        else beginRun();
    }
    if (button(222, 196, 90, 36, gAfterPause ? "Abandonar" : "Volver", COL(180, 80, 80, 255), 0.45f)) {
        if (gAfterPause) { gRun = playStats(); gNewBest = false; gAfterPause = false; gState = ST_OVER; musicPlay(MUS_MENU); }
        else if (gCoop) coopCancel();
        else gState = ST_MENU;
    }
}
static void drawLoadoutTop(u64 ms) {
    topBg();
    text(gAfterPause ? "Pausa" : "Tus movimientos", 200, -2, 0.6f, COL(255, 220, 90, 255), true);
    sprDraw(DEX_NUM[gSel], 0, ms, true, 75, 140, nullptr, 2.0f, gSave.shinyOn[gSel] && gSave.shiny[gSel]);
    for (int i = 0; i < 4; i++) {
        float y = 30 + i * 44;
        if (gMoves[i].id < 0) continue;
        const MoveDef& d = MOVES[gMoves[i].id];
        C2D_DrawRectSolid(150, y, 0.2f, 240, 38, typeColorDark(d.type));
        C2D_DrawRectSolid(152, y + 2, 0.25f, 236, 34, COL(14, 26, 50, 255));
        text(BTN_NAMES[i], 158, y + 6, 0.55f, typeColorLight(d.type));
        text(moveName(gMoves[i]), 184, y + 2, 0.5f, WHITE);
        snprintf(gTmp, sizeof gTmp, T("Nv %d · %s"), gMoves[i].lvl, T(d.cat == 0 ? "Físico" : d.cat == 1 ? "Especial" : "Estado"));
        text(gTmp, 184, y + 20, 0.36f, COL(170, 200, 255, 255));
    }
    if (gAfterPause) {
        snprintf(gTmp, sizeof gTmp, T("%s · Nv %d · %02d:%02d"), pname(gSel), playLevel(), (int)playTime() / 60, (int)playTime() % 60);
        text(gTmp, 75, 200, 0.4f, WHITE, true);
    }
}

// ---------------------------------------------------------------- partida
static void readJoy(int& jx, int& jy, u32 held) {
    circlePosition cp;
    hidCircleRead(&cp);
    float x = cp.dx / 140.0f, y = -cp.dy / 140.0f;
    if (held & KEY_DLEFT) x = -1;
    if (held & KEY_DRIGHT) x = 1;
    if (held & KEY_DUP) y = -1;
    if (held & KEY_DDOWN) y = 1;
    jx = (int)(clampf(x, -1, 1) * 100);
    jy = (int)(clampf(y, -1, 1) * 100);
}
static void drawPlayBottom() {
    bgFill();
    static const char* const pages[3] = {"Ataques", "Objeto y orbes", "Mapa"};
    const float widths[3] = {96, 126, 86};
    const float xs[3] = {4, 101, 229};
    for (int i = 0; i < 3; i++) {
        if (button(xs[i], 2, widths[i], 23, pages[i], i == gBottomPage ? GOLD_BTN : EDGE, 0.37f)) {
            if (gBottomPage != i) { gBottomPage = i; sfxPlay(SFX_UI); }
        }
    }
    if (gBottomPage == 2) {
        playDrawMap(gCoop ? gCoopMe : 0);
        text("F Grieta  M Meowth  G Gholdengo", 12, 195, 0.34f, WHITE);
        text("P Perdido  D Destino  Blanco: tú", 12, 214, 0.34f, WHITE);
        return;
    }
    char b[64];
    if (gBottomPage == 0) {
        snprintf(b, sizeof b, T("Nv %d"), playLevel()); text(b, 8, 25, 0.42f, WHITE);
        int secs = (int)playTime();
        snprintf(b, sizeof b, "%02d:%02d", secs / 60, secs % 60); text(b, 160, 25, 0.42f, WHITE, true);
        snprintf(b, sizeof b, T("KO %d"), playKills()); text(b, 312 - textW(b, 0.42f), 25, 0.42f, COL(255, 230, 120, 255));
        C2D_DrawRectSolid(8, 45, 0.1f, 304, 8, COL(0, 0, 0, 160));
        C2D_DrawRectSolid(8, 45, 0.2f, 304 * clampf(playXpFrac(), 0, 1), 8, COL(80, 180, 255, 255));
        C2D_DrawRectSolid(8, 57, 0.1f, 304, 8, COL(0, 0, 0, 160));
        C2D_DrawRectSolid(8, 57, 0.2f, 304 * clampf(playHpFrac(), 0, 1), 8, COL(90, 220, 90, 255));
        for (int i = 0; i < 4; i++) {
            float x = 8 + (i % 2) * 154, y = 70 + (i / 2) * 76;
            bool has = gMoves[i].id >= 0;
            bool act = has && playIsActive(i);
            panel(x, y, 150, 70, act ? WHITE : (has ? typeColorDark(MOVES[gMoves[i].id].type) : EDGE), has ? typeColorDark(MOVES[gMoves[i].id].type) : PANEL);
            if (!has) { text("vacío", x + 75, y + 22, 0.43f, COL(150, 170, 220, 255), true); continue; }
            u32 c = typeColor(MOVES[gMoves[i].id].type);
            text(BTN_NAMES[i], x + 7, y + 1, 0.62f, c);
            snprintf(b, sizeof b, T("Nv %d"), gMoves[i].lvl);
            text(b, x + 126, y + 3, 0.4f, COL(255, 230, 120, 255), true);
            if (playGroupSize(i) > 1) text("+", x + 91, y + 2, 0.45f, COL(255, 140, 220, 255), true);
            textWrap(moveName(gMoves[i]), x + 8, y + 25, 134, 0.46f, WHITE);
            float rdy = 1 - playCdFrac(i);
            C2D_DrawRectSolid(x + 5, y + 62, 0.2f, 140, 4, COL(0, 0, 0, 150));
            C2D_DrawRectSolid(x + 5, y + 62, 0.3f, 140 * clampf(rdy, 0, 1), 4, rdy >= 1 ? WHITE : c);
            if (tapIn(x, y, 150, 70)) playFireButton(i);
        }
        if (!gCoop) text("START: pausa / ordenar ataques", 160, 224, 0.34f, COL(150, 170, 220, 255), true);
        return;
    }
    panel(8, 30, 304, 46, EDGE, PANEL);
    text("Objeto equipado", 16, 31, 0.38f, COL(170, 195, 245, 255));
    if(!playHeldCount())text("Ninguno",16,48,.5f,WHITE);
    for(int slot=0;slot<4;slot++)if(playHeldItem(slot)>=0){const char* label=itemName(playHeldItem(slot));float size=playHeldCount()>1?.32f:.5f;float width=playHeldCount()>1?140:204;while(size>.22f&&textW(label,size)>width)size-=.01f;text(label,16+(slot%2)*148,45+(slot/2)*14,size,WHITE);}
    if (playItem() >= 11 && playItem() <=12 &&playHeldCount()==1) text(T("SELECT: Mega"), 224, 48, 0.38f, GOLD);
    if (gCoop) {
        text("Orbes no disponibles en cooperativo", 160, 120, 0.4f, COL(170, 195, 245, 255), true);
        return;
    }
    for (int i = 0; i < 4; i++) {
        float x = 8 + (i % 2) * 154, y = 82 + (i / 2) * 70;
        int type = playOrbType(i);
        panel(x, y, 150, 64, type >= 0 ? (playOrbColor(type) | 0xff000000u) : EDGE, PANEL);
        if (type < 0) { text("vacío", x + 75, y + 19, 0.42f, COL(150, 170, 220, 255), true); continue; }
        textWrap(playOrbName(type), x + 6, y + 3, 86, 0.4f, WHITE);
        snprintf(b, sizeof b, "x%d", playOrbCount(i)); text(b, x + 8, y + 40, 0.45f, WHITE);
        for (int k = 0; k < 2; k++) {
            float bx = x + 87 + k * 30;
            bool selected = playOrbBinding(k) == i;
            panel(bx, y + 34, 27, 23, selected ? WHITE : EDGE, selected ? (playOrbColor(type) | 0xff000000u) : PANEL);
            text(k == 0 ? "L" : "R", bx + 13, y + 34, 0.42f, WHITE, true);
            if (tapIn(bx, y + 34, 27, 23)) { playOrbAssign(i, k); sfxPlay(SFX_UI); }
        }
    }
    text("Toca L o R para asignar", 160, 224, 0.36f, COL(150, 170, 220, 255), true);
}
static void drawRunStats() {
    bgFill(); text("Estadísticas de la partida", 160, 4, 0.6f, GOLD, true);
    static int list[NMOVES]; int n = playDamageList(list), rows = gSave.bigUI ? 2 : 3;
    float total = 0, arc = 0;
    for (int i = 0; i < n; i++) { total += playDamage(list[i], false); arc += playDamage(list[i], true); }
    snprintf(gTmp, sizeof gTmp, T("Daño %.0f · Arceus %.0f"), total, arc); text(gTmp, 160, 29, 0.4f, WHITE, true);
    gStatsPage = (int)clampf(gStatsPage, 0, n > 0 ? (n - 1) / rows : 0);
    for (int i = 0; i < rows && gStatsPage * rows + i < n; i++) {
        int mid = list[gStatsPage * rows + i]; float y = 55 + i * (132.0f / rows);
        panel(8, y, 304, 125.0f / rows, EDGE);
        text(T(MOVES[mid].name), 16, y + 3, 0.48f, WHITE);
        snprintf(gTmp, sizeof gTmp, T("Daño %.0f · DPS %.1f · Arceus %.0f"), playDamage(mid, false), playDamage(mid, false) / fmaxf(1, playTime()), playDamage(mid, true));
        text(gTmp, 16, y + 23, 0.36f, COL(180, 210, 255, 255));
    }
    if (arrowBtn(8, 205, 45, 28, false, gStatsPage > 0)) gStatsPage--;
    if (arrowBtn(60, 205, 45, 28, true, (gStatsPage + 1) * rows < n)) gStatsPage++;
    if (button(215, 205, 97, 28, "Volver", EDGE, 0.45f)) gState = gStatsReturn;
}

static void drawLevelUp() {
    bgFill();
    if (playPowerOffer()) snprintf(gTmp, sizeof gTmp, "%s", playChoiceTitle());
    else snprintf(gTmp, sizeof gTmp, T("¡Nivel %d! Elige una mejora"), playLevel());
    text(gTmp, 160, 0, 0.6f, COL(255, 230, 120, 255), true);
    for (int k = 0; k < 2; k++) {
        int i = gCardPage * 2 + k; if (i >= gCards.n) break;
        float y = 27 + k * 77;
        panel(8, y, 304, 70, gCards.c[i].col | 0xFF000000u);
        text(gCards.c[i].title, 18, y + 5, 0.56f, WHITE);
        textWrap(gCards.c[i].desc, 18, y + 32, 286, 0.43f, COL(170, 200, 255, 255));
        if (tapIn(8, y, 304, 70)) { playApplyCard(gCards.c[i]); sfxPlay(SFX_LEVEL); gState = ST_PLAY; return; }
    }
    if (arrowBtn(8, 185, 44, 22, false, gCardPage > 0)) gCardPage--;
    if (arrowBtn(58, 185, 44, 22, true, (gCardPage + 1) * 2 < gCards.n)) gCardPage++;
    snprintf(gTmp, sizeof gTmp, "%d/%d", gCardPage + 1, (gCards.n + 1) / 2); text(gTmp, 160, 187, 0.42f, WHITE, true);
    snprintf(gTmp, sizeof gTmp, T("Cambiar cartas (%d)"), playRerolls());
    if (!playPowerOffer() && button(60, 212, 200, 24, gTmp, playRerolls() > 0 ? EDGE : COL(60, 60, 80, 255), 0.45f) && playRerolls() > 0) { playReroll(gCards); gCardPage = 0; sfxPlay(SFX_UI); }
}

static void finishRun() {
    gRun = playStats();
    if(playWeeklyActive()){auto week=playWeeklyKey();if(gSave.weeklyBestKey!=week){gSave.weeklyBestKey=week;gSave.weeklyBestSeconds=0;}if(gRun.time>gSave.weeklyBestSeconds)gSave.weeklyBestSeconds=(u32)gRun.time;if(gRun.time>=180&&gSave.weeklyReward!=week){gSave.weeklyReward=week;gSave.t10++;}}
    gNewBest = (int)gRun.time > gSave.best;
    gSave.coins += gRun.coins;
    gSave.t1 += gRun.t1;
    gSave.t10 += gRun.t10;
    if (gNewBest) gSave.best = (int)gRun.time;
    if (gRun.level > gSave.bestLevel) gSave.bestLevel = gRun.level;
    gSave.runs++;
    if (gRun.won) gSave.wins++;
    if(gRun.eterna&&playDifficulty()<2&&gSave.unlockDifficulty<=playDifficulty())gSave.unlockDifficulty=playDifficulty()+1;
    gSave.kills += gRun.kills;
    gSave.candy += gRun.candy;
    MissionRun mr = playMissionStats();
    gSave.stat[SB_BOSS] += mr.bosses; gSave.stat[SB_EVO] += mr.evolves; gSave.stat[SB_RIFT] += mr.rifts;
    int di=playCharIdx();
    if(!playWeeklyActive()){
    if(gCoop)gSave.groupRuns=ProgressRules::add(gSave.groupRuns,1);
    gSave.mastery[di]=ProgressRules::add(gSave.mastery[di],ProgressRules::mastery(gRun.kills,gRun.time));
    MonCareer& career=gSave.career[di];
    career.runs=ProgressRules::add(career.runs,1);career.seconds=ProgressRules::add(career.seconds,(u32)gRun.time);
    career.kills=ProgressRules::add(career.kills,gRun.kills);career.bosses=ProgressRules::add(career.bosses,gRun.bosses);
    career.rifts=ProgressRules::add(career.rifts,mr.rifts);career.eterna=ProgressRules::add(career.eterna,gRun.eterna);
    career.arceus=ProgressRules::add(career.arceus,gRun.won);if(gRun.time>career.bestSeconds)career.bestSeconds=(u32)gRun.time;
    progressRun(di,gRun,mr);
    }
    missionsReport(mr);
    gAchNew = achCheck();
    saveWrite();
    musicPlay(MUS_MENU);
}
static void drawOver() {
    bgFill();
    text(gRun.won ? "¡Victoria!" : "¡Has caído!", 160, 14, 0.9f, gRun.won ? COL(120, 255, 140, 255) : COL(255, 100, 100, 255), true);
    snprintf(gTmp, sizeof gTmp, T("Tiempo %02d:%02d · Nivel %d · KO %d"), (int)gRun.time / 60, (int)gRun.time % 60, gRun.level, gRun.kills);
    text(gTmp, 160, 60, 0.5f, WHITE, true);
    snprintf(gTmp, sizeof gTmp, T("Jefes derrotados: %d"), gRun.bosses);
    text(gTmp, 160, 84, 0.5f, WHITE, true);
    snprintf(gTmp, sizeof gTmp, T("+%d Pokémonedas  +%d tickets"), gRun.coins, gRun.t1 + gRun.t10 * 10);
    text(gTmp, 160, 112, 0.55f, COL(255, 220, 90, 255), true);
    if (gRun.candy > 0) { snprintf(gTmp, sizeof gTmp, T("+%d Caramelos (total %u)"), gRun.candy, (unsigned)gSave.candy); text(gTmp, 160, 98, 0.5f, COL(255, 150, 50, 255), true); }
    if (gRun.jdowns > 0) { snprintf(gTmp, sizeof gTmp, T("Legendarios de la Sentencia: %d"), gRun.jdowns); text(gTmp, 160, 138, 0.5f, COL(255, 230, 140, 255), true); }
    if (gCoopEnd) text(gCoopEnd == 1 ? "Compañero desconectado" : gCoopEnd == 2 ? "Partida desincronizada" : "Conexión perdida", 160, 138, 0.5f, COL(255, 140, 140, 255), true);
    if (gNewBest) text("¡Nuevo récord!", 160, 156 - 0, 0.6f, COL(120, 255, 140, 255), true);
    if (gAchNew > 0) { snprintf(gTmp, sizeof gTmp, T("¡Logros nuevos: %d!"), gAchNew); text(gTmp, 160, 160, 0.5f, COL(255, 200, 80, 255), true); }
    if (button(60, 180, 200, 40, "Continuar", COL(60, 170, 80, 255), 0.7f)) { if (gCoop) { coopClose(); gCoop = false; } gState = ST_MENU; sprFreeAll(); tilesFree(); gTileBgOk = false; }
}

// ---------------------------------------------------------------- mejoras permanentes
static const u8 PERM_ICON[NPERM] = {IC_HEART, IC_FIST, IC_BOOT, IC_CLOCK, IC_SHIELD, IC_SPROUT, IC_MAGNET, IC_BOOK, IC_COIN, IC_CARDS, IC_STAR, IC_UP, IC_BAN, IC_CURSOR, IC_CURSOR,IC_CARDS,IC_CROWN,IC_STAR,IC_CURSOR};
static int gUpgList[DEX_N], gUpgN, gUpgI;
static int pokeLevels(int di) { int t = 0; for (int i = 0; i < NPERM; i++) t += permLvOf(di, i); return t; }
// Cada Pokémon tiene sus mejoras: el compañero va primero, luego los que ya tienen niveles.
static void shopEnter() {
    gUpgN = ownedList(gUpgList);
    int p = partner();
    for (int i = 1; i < gUpgN; i++) {
        int v = gUpgList[i], j = i - 1;
        auto key = [&](int d) { return d == p ? 100000 : pokeLevels(d) * 1000 - d; };
        while (j >= 0 && key(gUpgList[j]) < key(v)) { gUpgList[j + 1] = gUpgList[j]; j--; }
        gUpgList[j + 1] = v;
    }
    gUpgI = 0; gShopPage = 0;
    sprFreeAll();
}
static int upgDex() { return gUpgN ? gUpgList[gUpgI] : partner(); }
static void drawShop() {
    bgFill();
    int di = upgDex();
    headerBar("Mejoras", IC_UP);
    icon(IC_COIN, 232, 3, 0.5f);
    snprintf(gTmp, sizeof gTmp, "%d", gSave.coins);
    text(gTmp, 252, 1, 0.5f, GOLD);
    // selector de Pokémon
    if (arrowBtn(6, 29, 36, 22, false, gUpgN > 1)) { gUpgI = (gUpgI + gUpgN - 1) % gUpgN; gShopPage = 0; sprFreeAll(); sfxPlay(SFX_UI); }
    if (arrowBtn(278, 29, 36, 22, true, gUpgN > 1)) { gUpgI = (gUpgI + 1) % gUpgN; gShopPage = 0; sprFreeAll(); sfxPlay(SFX_UI); }
    panel(46, 29, 228, 22, WHITE, COL(26, 49, 112, 255));
    static const char* const LV[LANG_N] = {"Nv", "Lvl", "Nv", "Liv", "Nv"};
    snprintf(gTmp, sizeof gTmp, "%s%s  %s %d", pname(di), di == partner() ? " ♥" : "", LV[gSave.lang], pokeLevels(di));
    text(gTmp, 160, 29 + (22 - textH(gTmp, 0.45f)) / 2 - 2, 0.45f, WHITE, true);
    bool big = gSave.bigUI;
    int per = big ? 2 : 3;
    float f = big ? 1.3f : 1.0f, rh = big ? 70 : 47, step = big ? 74 : 49;
    for (int k = 0; k < per; k++) {
        int i = gShopPage * per + k;
        if (i > NPERM) break;
        float y = 55 + k * step;
        if(i==NPERM){
            uint64_t cost=permMaxCost(di);panel(6,y,308,rh,EDGE,PANEL);
            text("Mejora máxima",14,y+3,.5f*f,WHITE);
            snprintf(gTmp,sizeof gTmp,"%llu",(unsigned long long)cost);
            text(gTmp,14,y+25,.4f*f,GOLD);
            if(button(205,y+5,103,rh-10,"Ver precio",cost&&cost<=gSave.coins?GOLD_BTN:EDGE,.4f*f))gState=ST_MAX_UPGRADE;
            continue;
        }
        int lv = permLvOf(di, i);
        bool locked = (i == PU_START2 && !permLvOf(di, PU_MOVES))||(i==PU_ITEM3&&!permLvOf(di,PU_ITEM2));   // el segundo movimiento inicial necesita Repertorio
        bool maxed = lv >= PERM[i].max;
        int cost = maxed ? 0 : permCost(i, lv);
        bool can = !maxed && !locked && gSave.coins >= cost;
        panel(6, y, 308, rh, maxed ? COL(90, 200, 120, 255) : EDGE, COL(26, 49, 112, 255));
        icon(PERM_ICON[i], 9, y + (rh - 32 * f) / 2, 1.0f * f);
        const char* unit = i == PU_START2 ? "Elige tu segundo ataque inicial (necesita Repertorio)" : PERM[i].unit;
        float nf = 0.5f * f;
        float th = textH(PERM[i].name, nf);
        float blockH = th + 2 + textH(unit, 0.36f * f) * 2;
        float ty = y + (rh - 14 - blockH) / 2 + 2; if (ty < y + 2) ty = y + 2;
        float tx2 = big ? 62 : 46;
        text(PERM[i].name, tx2, ty, nf, WHITE);
        textWrap(unit, tx2, ty + th + 1, big ? 150 : 170, 0.36f * f, COL(190, 215, 255, 255));
        char b[16];
        if (locked) snprintf(b, sizeof b, "Bloq.");
        else if (maxed) snprintf(b, sizeof b, "Máx.");
        else snprintf(b, sizeof b, "%d", cost);
        if (button(big ? 218 : 226, y + 5, big ? 90 : 82, big ? 34 : 26, b, maxed ? COL(70, 130, 90, 255) : locked ? COL(60, 64, 90, 255) : can ? GOLD_BTN : COL(80, 84, 110, 255), 0.46f * (big ? 1.2f : 1), maxed ? -1 : IC_COIN) && !maxed) {
            if (locked) { msg("Necesita Repertorio"); sfxPlay(SFX_HURT); }
            else if (can) { gSave.coins -= cost; permSetLv(di, i, lv + 1); saveWrite(); sfxPlay(SFX_LEVEL); }
            else { msg("No tienes suficientes Pokémonedas"); sfxPlay(SFX_HURT); }
        }
        int mx = PERM[i].max, pw = mx > 8 ? 6 : mx > 5 ? 8 : 12, tw = mx * (pw + 2) - 2;
        for (int q = 0; q < mx; q++) {
            float px = 267 - tw / 2.0f + q * (pw + 2);
            C2D_DrawRectSolid(px, y + rh - 12, 0.3f, pw, 6, INK);
            C2D_DrawRectSolid(px + 1, y + rh - 11, 0.35f, pw - 2, 4, q < lv ? COL(255, 210, 63, 255) : COL(46, 60, 110, 255));
        }
    }
    int pages = (NPERM + 1 + per - 1) / per;
    if (gShopPage >= pages) gShopPage = pages - 1;
    if (arrowBtn(6, 204, 60, 30, false, gShopPage > 0)) { gShopPage--; sfxPlay(SFX_UI); }
    snprintf(gTmp, sizeof gTmp, "%d/%d", gShopPage + 1, pages);
    text(gTmp, 100, 210, 0.42f, WHITE, true);
    if (arrowBtn(134, 204, 60, 30, true, gShopPage < pages - 1)) { gShopPage++; sfxPlay(SFX_UI); }
    if (button(220, 204, 94, 30, "Volver", COL(180, 80, 80, 255), 0.5f)) gState = ST_MENU;
    if (gMsgT > 0) text(gMsg, 160, 192, 0.38f, COL(255, 120, 120, 255), true);
}
static void drawShopTop(u64 ms) {
    topBg();
    tileBg();
    int di = upgDex();
    panel(14, 28, 150, 196, WHITE, COL(26, 49, 112, 255));
    sprDraw(DEX_NUM[di], 0, ms, true, 89, 150, nullptr, 2.0f, gSave.shinyOn[di] && gSave.shiny[di]);
    text(pname(di), 89, 170, 0.5f, WHITE, true);
    snprintf(gTmp, sizeof gTmp, T("Niveles: %d"), pokeLevels(di));
    text(gTmp, 89, 192, 0.38f, COL(170, 200, 255, 255), true);
    text("Mejoras", 280, 4, 0.7f, GOLD, true);
    textWrap("Cada Pokémon tiene sus propias mejoras: sólo cuentan cuando juegas con él. Consigue Pokémonedas jugando y con los duplicados del gacha.", 182, 40, 206, 0.42f, WHITE);
    if (upgDex() != partner()) textWrap("Para jugar con él, elígelo como compañero en «Pokémon».", 182, 140, 206, 0.38f, COL(255, 220, 120, 255));
}

// ---------------------------------------------------------------- gacha
static u32 rarCol(int r) { return rarityColor(r); }
static void drawGacha() {
    bgFill();
    bool hw=hwOn(),winter=winterOn();
    if((!hw&&gGen==10)||(!winter&&gGen==11))gGen=1;
    int banners[11],count=0;for(int g=1;g<=9;g++)banners[count++]=g;if(hw)banners[count++]=10;if(winter)banners[count++]=11;
    static const char* ab[11]={"Kan","Joh","Hoe","Sin","Tes","Kal","Alo","Gal","Pal","HW","NO"};
    for(int k=0;k<count;k++){int g=banners[k],width=312/count;
        if(button(4+k*width,2,width-2,20,ab[g-1],g==gGen?GOLD_BTN:g==10?COL(120,60,170,255):g==11?COL(40,140,190,255):EDGE,.34f)&&g!=gGen&&!slotBusy()){gGen=g;sfxPlay(SFX_UI);}
    }
    // tickets que tienes
    panel(6, 26, 308, 24, EDGE, COL(20, 36, 84, 255));
    const int currencyIcons[3] = {IC_COIN, IC_TICKET, IC_TICKET10};
    const int currencyValues[3] = {gSave.coins, gSave.t1, gSave.t10};
    const float currencyX[3] = {12, 102, 170};
    for (int i = 0; i < 3; i++) {
        snprintf(gTmp, sizeof gTmp, "%d", currencyValues[i]);
        icon(currencyIcons[i], currencyX[i], 29, 0.5f);
        float sc = 0.40f, maxw = i == 0 ? 68 : 45;
        while (sc > 0.25f && textW(gTmp, sc) > maxw) sc -= 0.02f;
        text(gTmp, currencyX[i] + 18, 38 - textH(gTmp, sc) / 2, sc, i == 0 ? GOLD : WHITE);
    }
    const char* region = T(GACHA_GEN_NAMES[gGen - 1]);
    float regionScale = 0.40f;
    while (regionScale > 0.25f && textW(region, regionScale) > 69) regionScale -= 0.02f;
    text(region, 275, 38 - textH(region, regionScale) / 2, regionScale, GOLD, true);
    // probabilidades
    panel(6, 54, 308, 101, WHITE, COL(26, 49, 112, 255));
    static const char* rn[6] = {"", "Común", "Poco común", "Raro", "Épico", "Legendario"};
    static const u8 BALLS[6] = {0, IC_BALL, IC_BALL2, IC_BALL3, IC_BALLLUX, IC_BALL4};
    for (int r = 5; r >= 1; r--) {
        float y = 59 + (5 - r) * 15;
        icon(BALLS[r], 12, y - 2, 0.5f);
        text(rn[r], 32, y - 3, 0.36f, rarCol(r));
        snprintf(gTmp, sizeof gTmp, "%.1f%%", GACHA_RATES[r - 1]);
        text(gTmp, 190, y - 3, 0.36f, rarCol(r), true);
    }
    icon(IC_SHINY, 12, 59 + 75 - 2, 0.5f);
    text("Shiny", 32, 59 + 75 - 3, 0.36f, COL(255, 130, 130, 255));
    snprintf(gTmp, sizeof gTmp, "%.0f%%", shinyRate(gGen));
    text(gTmp, 190, 59 + 75 - 3, 0.36f, COL(255, 130, 130, 255), true);
    int own = 0, tot = 0;
    for (int i = 0; i < DEX_N; i++) if (BannerRules::contains(DEX[i].t1,DEX[i].t2,DEX[i].gen,gGen)) { tot++; if (gSave.owned[i]) own++; }
    text("Poseídos", 252, 62, 0.4f, COL(170, 200, 255, 255), true);
    snprintf(gTmp, sizeof gTmp, "%d/%d", own, tot);
    text(gTmp, 252, 78, 0.5f, WHITE, true);
    if(gGen==11)textWrap("Hielo de todas las regiones · Shiny ×3",211,99,94,.29f,COL(140,225,255,255));
    else if (gGen == 10) text("Sólo en Halloween: shiny ×2", 252, 96, 0.3f, COL(255, 150, 50, 255), true);
    else if (charmHas(gGen)) {
        icon(IC_SHINY, 207, 99, 0.45f);
        const char* charm = T("Amuleto Cromático");
        float sc = 0.34f;
        while (sc > 0.23f && textW(charm, sc) > 84) sc -= 0.01f;
        text(charm, 226, 103, sc, COL(255, 210, 90, 255));
    } else textWrap("Dex completo = Amuleto Cromático", 211, 99, 94, 0.29f, COL(150, 150, 170, 255));
    bool ok1 = gSave.t1 >= 1, ok10 = gSave.t1 >= 10, okP = gSave.t10 >= 1;
    bool idle = !slotBusy();
    u32 off = COL(70, 60, 90, 255);
    if (button(6, 161, 100, 36, "Tirar ×1", ok1 ? COL(150, 80, 200, 255) : off, 0.4f, IC_TICKET) && idle) {
        if (ok1) { sprFreeAll(); gNPulls = gachaPull(gGen, 1, gPulls); slotStart(gPulls, gNPulls); sfxPlay(SFX_GACHA); } else { msg("Sin tickets"); sfxPlay(SFX_HURT); }
    }
    if (button(110, 161, 100, 36, "Tirar ×10", ok10 ? COL(200, 90, 150, 255) : off, 0.4f, IC_TICKET) && idle) {
        if (ok10) { sprFreeAll(); gNPulls = gachaPull(gGen, 10, gPulls, false); slotStart(gPulls, gNPulls); sfxPlay(SFX_GACHA); } else { msg("Necesitas 10 tickets"); sfxPlay(SFX_HURT); }
    }
    if (button(214, 161, 100, 36, "Tirar ×10", okP ? COL(130, 70, 210, 255) : off, 0.4f, IC_TICKET10) && idle) {
        if (okP) { sprFreeAll(); gNPulls = gachaPull(gGen, 10, gPulls, true); slotStart(gPulls, gNPulls); sfxPlay(SFX_GACHA); } else { msg("Sin tickets ×10"); sfxPlay(SFX_HURT); }
    }
    if (gMsgT > 0) text(gMsg, 160, 196, 0.38f, COL(255, 120, 120, 255), true);
    if (slotBusy()) { if (button(100, 210, 120, 26, "Saltar", GOLD_BTN, 0.5f)) slotSkip(); }
    else if (button(100, 210, 120, 26, "Volver", COL(180, 80, 80, 255), 0.5f)) { gState = ST_MENU; slotStart(nullptr, 0); sprFreeAll(); }
}

// ---------------------------------------------------------------- misiones
static void drawMission(float y, MSlot& m, bool weekly) {
    int goal = missionGoal(m, weekly);
    bool done = missionDone(m, weekly);
    bool big = gSave.bigUI;
    float h = big ? 76 : 50, f = big ? 1.3f : 1.0f;
    panel(6, y, 308, h, m.claimed ? COL(90, 200, 120, 255) : done ? GOLD : EDGE, COL(26, 49, 112, 255));
    char b[96];
    missionText(m, weekly, b, sizeof b);
    textWrap(b, 12, y + 3, 205, 0.42f * f, WHITE);
    float frac = goal > 0 ? (float)m.prog / goal : 0;
    float by = y + h - 12 * f;
    C2D_DrawRectSolid(12, by, 0.3f, 140, 6 * f, COL(10, 20, 48, 255));
    C2D_DrawRectSolid(12, by, 0.35f, 140 * clampf(frac, 0, 1), 6 * f, done ? COL(120, 255, 140, 255) : COL(80, 160, 255, 255));
    snprintf(b, sizeof b, "%d/%d", m.prog, goal);
    text(b, 158, by - 6 * f, 0.4f * f, WHITE);
    int t1, t10, coins;
    missionReward(m, weekly, &t1, &t10, &coins);
    if (m.claimed) text("✔", 266, y + 8, 1.0f * f, COL(120, 255, 160, 255), true);
    else if (done) {
        if (button(222, y + 5, 86, h - 10, "Cobrar", GOLD_BTN, 0.5f * f) && missionClaim(m, weekly)) { sfxPlay(SFX_LEVEL); }
    } else {
        if (t10) snprintf(b, sizeof b, "+1 ×10"); else snprintf(b, sizeof b, T("+%d tickets"), t1);
        text(b, 266, y + 6, 0.4f * f, COL(255, 220, 120, 255), true);
        snprintf(b, sizeof b, "+%d", coins);
        text(b, 266, y + 24 * f, 0.4f * f, COL(255, 220, 120, 255), true);
    }
}
static void drawMissions() {
    bgFill();
    headerBar("Trofeos", IC_TROPHY);
    bool big = gSave.bigUI;
    int pages = big ? 3 : 2;
    if (gMisPage >= pages) gMisPage = pages - 1;
    if (big) {
        // 5 misiones (3 diarias + 2 semanales) de 2 en 2
        bool wk = gMisPage * 2 >= 3;
        text(wk ? "Semanales" : "Diarias", 8, 26, 0.42f, GOLD);
        for (int k = 0; k < 2; k++) {
            int i = gMisPage * 2 + k; if (i >= 5) break;
            drawMission(46 + k * 78, i < 3 ? gSave.md[i] : gSave.mw[i - 3], i >= 3);
        }
    } else {
        int n = gMisPage ? 2 : 3;
        text(gMisPage ? "Semanales" : "Diarias", 8, 26, 0.42f, GOLD);
        for (int i = 0; i < n; i++) drawMission(46 + i * 52, gMisPage ? gSave.mw[i] : gSave.md[i], gMisPage != 0);
    }
    if (arrowBtn(6, 204, 44, 30, false, gMisPage > 0)) { gMisPage--; sfxPlay(SFX_UI); }
    if (arrowBtn(54, 204, 44, 30, true, gMisPage < pages - 1)) { gMisPage++; sfxPlay(SFX_UI); }
    snprintf(gTmp, sizeof gTmp, "%d/%d", gMisPage + 1, pages);
    text(gTmp, 118, 208, 0.45f, WHITE, true);
    if (button(146, 204, 64, 30, "Logros", COL(200, 140, 40, 255), 0.4f, IC_TROPHY)) { achCheck(); gState = ST_ACH; gAchCat = 0; gAchPage = 0; sfxPlay(SFX_UI); }
    if (button(214, 204, 100, 30, "Volver", COL(180, 80, 80, 255), 0.5f)) gState = ST_MENU;
}
static void drawMissionsTop() {
    topBg();
    tileBg();
    text("Misiones", 200, 6, 0.9f, GOLD, true);
    textWrap("Las misiones diarias se renuevan cada día y las semanales cada lunes. El progreso se cuenta al terminar cada partida.", 40, 70, 320, 0.45f, WHITE);
    int done = 0;
    for (int i = 0; i < 3; i++) done += gSave.md[i].claimed;
    snprintf(gTmp, sizeof gTmp, T("Diarias cobradas hoy: %d/3"), done);
    text(gTmp, 200, 160, 0.5f, COL(120, 255, 160, 255), true);
}
// ---------------------------------------------------------------- vínculo / fusión
static void coopSend(u16 cmd);
static void drawBond() {
    bgFill();
    int need = playBondNeed();
    text("¡Vínculo!", 160, 0, 0.7f, COL(255, 140, 220, 255), true);
    snprintf(gTmp, sizeof gTmp, need == 1 ? "Elige 1 movimiento para unirlo al grupo" : "Elige 2 movimientos para fusionarlos");
    text(gTmp, 160, 28, 0.4f, WHITE, true);
    int sel = 0;
    for (int i = 0; i < 4; i++) {
        float x = 8 + (i % 2) * 154, y = 50 + (i / 2) * 56;
        bool has = gMoves[i].id >= 0, loose = playBondLoose(i);
        if (!has) { panel(x, y, 150, 52, EDGE, COL(20, 32, 70, 255)); continue; }
        if (!loose) gBondSel[i] = false;
        if (loose && tapIn(x, y, 150, 52)) {
            if (gBondSel[i]) gBondSel[i] = false;
            else { int c = 0; for (int k = 0; k < 4; k++) c += gBondSel[k]; if (c < need) gBondSel[i] = true; }
            sfxPlay(SFX_UI);
        }
        if (gBondSel[i]) sel++;
        u32 edge = gBondSel[i] ? GOLD : (loose ? WHITE : COL(255, 120, 200, 255));
        panel(x, y, 150, 52, edge, loose ? typeColorDark(MOVES[gMoves[i].id].type) : COL(40, 40, 70, 255));
        text(BTN_NAMES[i], x + 6, y + 2, 0.6f, typeColor(MOVES[gMoves[i].id].type));
        textWrap(moveName(gMoves[i]), x + 34, y + 6, 112, 0.42f, loose ? WHITE : COL(150, 150, 180, 255));
        if (!loose) text("+", x + 134, y + 30, 0.5f, COL(255, 140, 220, 255));
    }
    bool ok = sel == need;
    if (button(8, 170, 150, 36, "Fusionar", ok ? COL(60, 170, 80, 255) : COL(60, 60, 80, 255), 0.55f) && ok) {
        int b[2], n = 0;
        for (int i = 0; i < 4; i++) if (gBondSel[i] && n < 2) b[n++] = i;
        if (gCoop) {
            int mask = 0; for (int i = 0; i < n; i++) mask |= 1 << b[i];
            for (int i = 0; i < 4; i++) gBondSel[i] = false;
            coopSend(0x2000 | mask);
            return;
        }
        playBondApply(b, n);
        for (int i = 0; i < 4; i++) gBondSel[i] = false;
        gState = ST_PLAY;
    }
    if (button(162, 170, 150, 36, "Más tarde", COL(180, 80, 80, 255), 0.5f)) {
        for (int i = 0; i < 4; i++) gBondSel[i] = false;
        if (gCoop) { coopSend(0x2000); return; }
        playBondSkip();
        gState = ST_PLAY;
    }
}

// ---------------------------------------------------------------- objeto equipable
static void drawItem() {
 bgFill();int nw=playItemNew();if(nw<0){if(!gCoop)gState=ST_PLAY;return;}
 text("¡Objeto nuevo!",160,2,.65f,GOLD,true);text(itemName(nw),160,25,.5f,WHITE,true);
 int count=playHeldCount(),per=gSave.bigUI?2:3,pages=(count+per)/per;
 if(gItemPage>=pages)gItemPage=0;
 for(int k=0;k<per;k++){int i=gItemPage*per+k;if(i>count)break;float y=49+k*(gSave.bigUI?66:44);
  char label[100];if(i==count)snprintf(label,sizeof label,"%s",T("Dejar el objeto"));else snprintf(label,sizeof label,"%s: %s",T("Cambiar"),itemName(playHeldItem(i)));
  if(button(8,y,304,gSave.bigUI?60:40,label,i==count?EDGE:COL(80,110,160,255),gSave.bigUI?.5f:.42f)){
   int slot=i==count?-1:i;if(gCoop)coopSend(0x4000|(slot+1));else{playItemChooseSlot(slot);gState=ST_PLAY;}sfxPlay(SFX_UI);return;
  }
 }
 if(arrowBtn(8,210,48,25,false,gItemPage>0))gItemPage--;
 if(arrowBtn(64,210,48,25,true,gItemPage+1<pages))gItemPage++;
}

// ---------------------------------------------------------------- cooperativo local
static void coopCancel() {
    coopLeave(); coopClose();
    gCoop = false; gJoining = false;
    gState = ST_MENU; sprFreeAll(); tilesFree(); gTileBgOk = false;
    musicPlay(MUS_MENU);
}
static void drawCoopSel() {
    bgFill();
    headerBar("Cooperativo", IC_FRIENDS);
    if (button(30, 44, 260, 56, "Salón local", COL(60, 170, 80, 255), 0.7f, IC_FRIENDS)) {
        if (coopOpen()) { gState = ST_COOP; gJoining = false; sfxPlay(SFX_UI); } else msg("No se pudo iniciar la red local");
    }
    text("Dos consolas cercanas, sin internet", 160, 104, 0.36f, COL(170, 195, 245, 255), true);
    if (button(30, 124, 260, 56, "Servidores comunitarios", COL(40, 130, 160, 255), 0.55f, IC_FRIENDS)) { gOnView = 0; gOnPage = 0; gState = ST_ONLINE; sfxPlay(SFX_UI); }
    text("Clasificaciones y partidas para dos", 160, 184, 0.36f, COL(170, 195, 245, 255), true);
    if (gMsgT > 0) text(gMsg, 160, 198, 0.38f, COL(255, 120, 120, 255), true);
    if (button(100, 208, 120, 26, "Atrás", COL(160, 80, 80, 255), 0.5f)) { gState = ST_MENU; sfxPlay(SFX_UI); }
}
static void drawCoopLobby() {
    bgFill();
    text(coopOnlineActive() ? "Cooperativo en línea · 2 jugadores" : "Cooperativo local · 2 jugadores", 160, 6, 0.5f, GOLD, true);
    if (coopOnlineActive()) {
        bool failed = coopOnlineFailed();
        const char* err = coopOnlineError() == 1 ? "Sala no encontrada" : coopOnlineError() == 2 ? "Versiones del juego distintas" : "Conexión perdida";
        text(failed ? err : gRoomMode == 0 ? "Esperando a tu amigo…" : "Buscando compañero…", 160, 58, 0.55f, WHITE, true);
        if (!failed && gRoomMode == 0 && coopOnlineCode()[0]) {
            text("Código de sala", 160, 96, 0.4f, WHITE, true);
            text(coopOnlineCode(), 160, 116, 0.9f, GOLD, true);
        } else if (!failed) text("Ambos deben elegir el mismo servidor", 160, 110, 0.4f, COL(170, 195, 245, 255), true);
        if (button(80, 198, 160, 30, "Atrás", COL(160, 80, 80, 255), 0.55f)) { coopClose(); gState = ST_ONLINE; sfxPlay(SFX_UI); }
        return;
    }
    int mode = coopMode();
    if (mode == CN_OFF && !gJoining) {
        if (button(40, 40, 240, 48, "Crear sala", COL(60, 170, 80, 255), 0.7f)) { if (coopHost()) sfxPlay(SFX_UI); else msg("No se pudo crear la sala"); }
        if (button(40, 98, 240, 48, "Unirse a una sala", EDGE, 0.7f)) { gJoining = true; sfxPlay(SFX_UI); }
        text("Las dos consolas, con la misma versión del juego,", 160, 156, 0.36f, COL(170, 195, 245, 255), true);
        text("cerca una de otra. Sin internet ni servidores.", 160, 172, 0.36f, COL(170, 195, 245, 255), true);
    } else if (mode == CN_HOST) {
        text("Sala creada", 160, 60, 0.7f, WHITE, true);
        text("Esperando a tu amigo… (que pulse «Unirse»)", 160, 100, 0.42f, COL(170, 195, 245, 255), true);
    } else {
        text("Buscando sala…", 160, 70, 0.7f, WHITE, true);
        text("El anfitrión debe pulsar «Crear sala»", 160, 110, 0.42f, COL(170, 195, 245, 255), true);
    }
    if (button(80, 198, 160, 30, "Atrás", COL(160, 80, 80, 255), 0.55f)) { coopClose(); gJoining = false; gState = ST_COOPSEL; sfxPlay(SFX_UI); }
}
static void drawCoopWait() {
    bgFill();
    if (gCoopErr == 1) text("Versiones del juego distintas", 160, 80, 0.55f, COL(255, 120, 120, 255), true);
    else if (gCoopErr == 2) text("Conexión perdida", 160, 80, 0.6f, COL(255, 120, 120, 255), true);
    else {
        text("Conectado", 160, 60, 0.7f, COL(120, 255, 140, 255), true);
        if (coopOnlineActive() && coopOnlinePeer()[0]) { snprintf(gTmp, sizeof gTmp, "%s: %s", T("Compañero"), coopOnlinePeer()); text(gTmp, 160, 80, 0.4f, WHITE, true); }
        text("Esperando al compañero…", 160, 100, 0.5f, WHITE, true);
    }
    if (button(80, 180, 160, 36, "Cancelar", COL(160, 80, 80, 255), 0.6f)) coopCancel();
}
static void coopSend(u16 cmd) { coopQueueCmd(cmd); sfxPlay(SFX_LEVEL); gCoopCards = false; }
static void drawCoopCards() {
    bgFill();
    snprintf(gTmp, sizeof gTmp, "%s", playChoiceTitle());
    text(gTmp, 160, 0, 0.6f, COL(255, 230, 120, 255), true);
    for (int k = 0; k < 2; k++) {
        int i = gCardPage * 2 + k; if (i >= gCards.n) break;
        float y = 27 + k * 77;
        panel(8, y, 304, 70, gCards.c[i].col | 0xFF000000u);
        text(gCards.c[i].title, 18, y + 5, 0.56f, WHITE);
        textWrap(gCards.c[i].desc, 18, y + 32, 286, 0.43f, COL(170, 200, 255, 255));
        if (tapIn(8, y, 304, 70)) { coopSend(coopCardCommand(gCards.c[i].kind, gCards.c[i].arg)); return; }
    }
    if (arrowBtn(8, 185, 44, 22, false, gCardPage > 0)) gCardPage--;
    if (arrowBtn(58, 185, 44, 22, true, (gCardPage + 1) * 2 < gCards.n)) gCardPage++;
    snprintf(gTmp, sizeof gTmp, "%d/%d", gCardPage + 1, (gCards.n + 1) / 2); text(gTmp, 160, 187, 0.42f, WHITE, true);
    snprintf(gTmp, sizeof gTmp, T("Cambiar cartas (%d)"), playRerolls());
    if (!playPowerOffer() && button(60, 212, 200, 24, gTmp, playRerolls() > 0 ? EDGE : COL(60, 60, 80, 255), 0.45f) && playRerolls() > 0) { playReroll(gCards); gCardPage = 0; sfxPlay(SFX_UI); }
}
static void drawCoopItem(){drawItem();}
// ¿qué debe mostrarse en la pantalla inferior? 0 nada · 1 cartas · 2 objeto · 3 vínculo
static int coopOverlay() {
    if (coopInFlight() > 0) return 0;
    if (playCoopBond() & 1) return 3;
    if (playItemNew() >= 0) return 2;
    if (playCoopPending() > 0 && !playCoopDead()) return 1;
    return 0;
}

// ---------------------------------------------------------------- musique de la partie
static const char* const MUSIC_NAMES[7] = {"Música original", "Route 101", "Surf Theme", "New Bark Town", "Pokémon League Night", "Pallet Town", "Littleroot Town"};
static void drawMusicTop(u64 now) {
    topBg(); tileBg();
    text("Música", 200, 8, 0.85f, GOLD, true);
    text("Elige la música de la partida", 200, 43, 0.46f, WHITE, true);
    C2D_DrawEllipseSolid(200, 181, 0.3f, 70, 16, COL(0, 0, 0, 90));
    sprDraw(39, 0, now, true, 200, 170, nullptr, 2.2f);
    text("Rondoudou", 200, 181, 0.43f, WHITE, true);
    int selected = gSave.musicChoice <= 6 ? gSave.musicChoice : 0;
    text(MUSIC_NAMES[selected], 200, 202, 0.50f, GOLD, true);
}
static void drawMusic() {
    bgFill(); headerBar("Música", IC_SOUND);
    int per = gSave.bigUI ? 2 : 3, pages = (7 + per - 1) / per;
    if (gMusicPage >= pages) gMusicPage = pages - 1;
    for (int k = 0; k < per; k++) {
        int i = gMusicPage * per + k; if (i >= 7) break;
        float y = 30 + k * (gSave.bigUI ? 80 : 52), h = gSave.bigUI ? 74 : 46;
        float sc = gSave.bigUI ? 0.56f : 0.48f;
        while (sc > 0.34f && textW(MUSIC_NAMES[i], sc) > 250) sc -= 0.02f;
        if (button(8, y, 304, h, MUSIC_NAMES[i], gSave.musicChoice == i ? COL(160, 120, 40, 255) : EDGE, sc)) { musicChoose(i); sfxPlay(SFX_UI); }
    }
    if (arrowBtn(6, 190, 50, 20, false, gMusicPage > 0)) { gMusicPage--; sfxPlay(SFX_UI); }
    if (arrowBtn(60, 190, 50, 20, true, gMusicPage + 1 < pages)) { gMusicPage++; sfxPlay(SFX_UI); }
    snprintf(gTmp, sizeof gTmp, "%d/%d", gMusicPage + 1, pages); text(gTmp, 160, 189, 0.45f, WHITE, true);
    if (button(204, 212, 108, 24, "Volver", COL(180, 80, 80, 255), 0.45f)) { musicPlay(MUS_MENU); gOptionsPage = 1; gState = ST_OPTIONS; sfxPlay(SFX_UI); }
}

#include "menu_connected.inc"
#include "menu_rewards.inc"

// ---------------------------------------------------------------- mochila
static void drawBagTop(u64 now) {
    topBg(); tileBg();
    text("Mochila", 200, 8, 0.85f, GOLD, true);
    text("Tu inventario y tus amuletos", 200, 42, 0.48f, WHITE, true);
    C2D_DrawEllipseSolid(110, 185, 0.3f, 58, 14, COL(0, 0, 0, 90));
    C2D_DrawEllipseSolid(290, 185, 0.3f, 58, 14, COL(0, 0, 0, 90));
    sprLoad(225); sprLoad(991);
    sprDraw(225, 0, now, true, 110, 178, nullptr, 2.0f);
    sprDraw(991, 0, now, true, 290, 178, nullptr, 2.0f);
    int a = dexIndexOf(225), b = dexIndexOf(991);
    if (a >= 0) text(pname(a), 110, 198, 0.45f, WHITE, true);
    if (b >= 0) text(pname(b), 290, 198, 0.45f, WHITE, true);
}
static void drawBag() {
    bgFill();
    static const char* tabs[5] = {"Objetos", "MT", "Amuletos", "Huevos", "Cajas"};
    for (int i = 0; i < 5; i++) {
        if (button(3 + i * 63, 2, 61, 22, tabs[i], i == gBagTab ? GOLD_BTN : EDGE, 0.44f)) {
            if (gBagTab != i) { gBagTab = i; gBagPage = 0; sfxPlay(SFX_UI); }
        }
    }
    int tm[NTM], n = 0;
    if (gBagTab == 0) n = 3;
    else if (gBagTab == 1) { for (int i = 0; i < NTM; i++) if (gSave.tms[i]) tm[n++] = i; }
    else if(gBagTab==2)n=9;else if(gBagTab==3)n=eggCount();else n=6;
    bool big = gSave.bigUI;
    int per = big ? 2 : 3, pages = (n + per - 1) / per;
    if (pages < 1) pages = 1;
    if (gBagPage >= pages) gBagPage = pages - 1;
    float step = big ? 80 : 52, rh = big ? 76 : 50, f = big ? 1.3f : 1.0f;
    if (!n) text(gBagTab==3?"No tienes huevos":"No tienes MT", 160, 90, 0.55f * f, WHITE, true);
    for (int k = 0; k < per; k++) {
        int idx = gBagPage * per + k; if (idx >= n) break;
        float y = 27 + k * step;
        panel(6, y, 308, rh, EDGE, COL(26, 49, 112, 255));
        const char* name = nullptr; const char* desc = nullptr;
        char title[96], value[32], detail[80];
        if (gBagTab == 0) {
            name = T(BAG_NAME[idx]); desc = T(BAG_DESC[idx]);
            snprintf(value, sizeof value, "×%u", (unsigned)gSave.bag[idx]);
        } else if (gBagTab == 1) {
            int t = tm[idx];
            snprintf(title, sizeof title, "%s %s", T("MT"), T(MOVES[TM_MOVE[t]].name));
            name = title; desc = T("Se usa desde la colección");
            snprintf(value, sizeof value, "×%u", (unsigned)gSave.tms[t]);
        } else if(gBagTab==3) {
            EggSave& e=gSave.eggs[idx];bool ready=idx<3&&e.done>=e.need;
            snprintf(title,sizeof title,T("Huevo %d"),idx+1);name=title;
            snprintf(value,sizeof value,"%u/%u",e.done,e.need);
            desc=T(idx>=3?"En espera":ready?"Toca para eclosionar":"Incubando: derrota Pokémon");
            if(ready&&tapIn(6,y,308,rh)){int born=eggHatch(idx);if(born>=0){snprintf(gTmp,sizeof gTmp,T("¡Ha nacido %s!"),pname(born));msg(gTmp);sfxPlay(SFX_RARE);}return;}
        } else if(gBagTab==4&&idx==5){
            name=T("Calendario de adviento");desc=T("Cajas locales · Diciembre de 2026");value[0]=0;
            if(tapIn(6,y,308,rh)){gAdventPage=0;sprFreeAll();gState=ST_ADVENT;return;}
        } else if(gBagTab==4){
            name=T(RewardBoxes::boxNames[idx]);desc=T(boxCount(idx)?"Toca para abrir":"Consigue cajas en Navidad");
            snprintf(value,sizeof value,"×%d",boxCount(idx));
            if(boxCount(idx)&&tapIn(6,y,308,rh)){
                if(boxOpen(idx,gLastBox)){sprFreeAll();gState=ST_BOX_RESULT;sfxPlay(SFX_RARE);}else msg("No se pudo abrir la caja");return;
            }
        } else {
            int gen = idx + 1, have = 0, total = 0;
            for (int i = 0; i < DEX_N; i++) if (DEX[i].gen == gen) { total++; have += !!gSave.owned[i]; }
            snprintf(title, sizeof title, "%s - %s", T("Amuleto Iris"), T(GACHA_GEN_NAMES[idx]));
            name = title;
            snprintf(detail, sizeof detail, "%s", T(charmHas(gen) ? "Shiny: 2 %" : "Completa la Pokédex"));
            desc = detail;
            snprintf(value, sizeof value, "%d/%d", have, total);
        }
        float tx=gBagTab==4?(big?66:52):14;
        if(gBagTab==4&&idx<5)boxIcon(idx,12,y+6,big?1.2f:.8f);
        float scale = 0.50f * f;
        while (scale > 0.30f && textW(name, scale) > 226-tx) scale -= 0.02f;
        text(name, tx, y + 2, scale, WHITE);
        text(value, 306 - textW(value, 0.45f * f), y + 2, 0.45f * f, GOLD);
        textWrap(desc, tx, y + 20 * f, 302-tx, 0.34f * f, COL(190, 215, 255, 255));
    }
    if((gBagTab==3||gBagTab==4)&&gMsgT>0)text(gMsg,160,174,.38f,GOLD,true);
    if (arrowBtn(6, 188, 48, 22, false, gBagPage > 0)) { gBagPage--; sfxPlay(SFX_UI); }
    if (arrowBtn(58, 188, 48, 22, true, gBagPage + 1 < pages)) { gBagPage++; sfxPlay(SFX_UI); }
    snprintf(gTmp, sizeof gTmp, "%d/%d", gBagPage + 1, pages);
    text(gTmp, 130, 188, 0.45f, WHITE, true);
    if(gBagTab==4){if(button(8,213,138,23,"Vestidor",EDGE,.48f)){gWardPage=0;sprFreeAll();gState=ST_WARDROBE;}}
    else if (button(8, 213, 138, 23, "Colección", EDGE, 0.42f)) {
        gDexSel = partner(); gDexGen = DEX[gDexSel].gen; gDexPage = 0; gDexTop = 0;
        sprFreeAll(); gState = ST_DEX; sfxPlay(SFX_UI);
    }
    if (button(190, 213, 122, 23, "Volver", COL(180, 80, 80, 255), 0.45f)) {
        sprFreeAll(); gState = ST_MENU; sfxPlay(SFX_UI);
    }
}

// ---------------------------------------------------------------- logros
static void drawAch() {
    bgFill();
    static const char* ab[6] = {"Col", "Sup", "Com", "Grie", "Leg", "Otr"};
    for (int c = 0; c < 6; c++)
        if (button(4 + c * 52, 2, 50, 20, ab[c], c == gAchCat ? GOLD_BTN : EDGE, 0.36f) && c != gAchCat) { gAchCat = c; gAchPage = 0; sfxPlay(SFX_UI); }
    static int list[256];
    int n = achInCat(gAchCat, list, 256);
    bool big = gSave.bigUI;
    int per = big ? 2 : 3;
    float f = big ? 1.3f : 1.0f, rh = big ? 76 : 50, step = big ? 80 : 52;
    int pages = (n + per - 1) / per;
    if (gAchPage >= pages) gAchPage = pages - 1;
    if (gAchPage < 0) gAchPage = 0;
    static const u32 MED[4] = {0, COL(205, 127, 50, 255), COL(200, 205, 215, 255), COL(255, 210, 63, 255)};
    for (int k = 0; k < per; k++) {
        int idx = gAchPage * per + k;
        if (idx >= n) break;
        int i = list[idx], tier; long val, goal; bool done;
        char nm[96], ds[192];
        achInfo(i, nm, ds, sizeof nm, sizeof ds, &tier, &val, &goal, &done);
        float y = 26 + k * step;
        panel(6, y, 308, rh, done ? COL(90, 200, 120, 255) : EDGE);
        icon(tier == 1 ? IC_MEDAL1 : tier == 2 ? IC_MEDAL2 : IC_MEDAL3, 4, y + 6, 0.9f * f, done ? 0xFFFFFFFF : COL(150, 160, 190, 255));
        float tx = big ? 56 : 44;
        text(nm, tx, y, 0.5f * f, WHITE);
        textWrap(ds, tx, y + 17 * f, 274 - tx, 0.38f * f, COL(170, 200, 255, 255));
        if (done) text("✓", 292, y + 10, 1.0f, COL(120, 255, 160, 255), true);
        else {
            float by = y + rh - 9;
            C2D_DrawRectSolid(tx, by, 0.6f, 190, 5 * f, COL(0, 0, 0, 160));
            C2D_DrawRectSolid(tx, by, 0.65f, 190 * clampf(goal > 0 ? (float)val / goal : 0, 0, 1), 5 * f, MED[tier]);
            snprintf(gTmp, sizeof gTmp, "%ld/%ld", val, goal);
            text(gTmp, 306, by - 8, 0.4f * f, WHITE, true);
        }
    }
    if (pages > 1) {
        if (arrowBtn(6, 184, 60, 24, false)) { gAchPage = (gAchPage + pages - 1) % pages; sfxPlay(SFX_UI); }
        if (arrowBtn(254, 184, 60, 24, true)) { gAchPage = (gAchPage + 1) % pages; sfxPlay(SFX_UI); }
        snprintf(gTmp, sizeof gTmp, "%d/%d", gAchPage + 1, pages);
        text(gTmp, 160, 186, 0.5f, WHITE, true);
    }
    if (button(6, 212, 110, 24, "Misiones", COL(60, 150, 90, 255), 0.42f, IC_MEDAL3)) { missionsRefresh(); gMisPage = 0; gState = ST_MISSIONS; sfxPlay(SFX_UI); }
    if (button(204, 212, 110, 24, "Volver", COL(180, 80, 80, 255), 0.5f)) gState = ST_MENU;
}
static void drawAchTop() {
    topBg();
    tileBg();
    text("Logros", 200, 6, 0.9f, GOLD, true);
    snprintf(gTmp, sizeof gTmp, T("Conseguidos: %d/%d"), achDoneCount(), achCount());
    text(gTmp, 200, 90, 0.6f, COL(120, 255, 160, 255), true);
    text("Los premios se cobran solos al cumplirlos.", 200, 130, 0.42f, WHITE, true);
}
static void drawGachaTop(u64 ms) {
    slotDraw(ms);
}

// ---------------------------------------------------------------- vetar movimientos
static void drawBan() {
    bgFill();
    int di = gDexSel, cap = permLvOf(di, PU_BAN);
    if (cap > 5) cap = 5;
    int used = 0;
    for (int k = 0; k < 5; k++) used += savedBan(gSave,di,k) != 0;
    snprintf(gTmp, sizeof gTmp, T("Vetar movimientos %d/%d"), used, cap);
    headerBar(gTmp, IC_BAN);
    int pages = (NMOVES + 11) / 12;
    for (int k = 0; k < 12; k++) {
        int m = gBanPage * 12 + k;
        if (m >= NMOVES) break;
        float x = 6 + (k % 2) * 158, y = 30 + (k / 2) * 28;
        panel(x, y, 154, 26, moveBanned(di, m) ? COL(230, 60, 60, 255) : typeColor(MOVES[m].type));
        text(MOVES[m].name, x + 6, y + 2, 0.4f, WHITE);
        if (moveBanned(di, m)) icon(IC_BAN, x + 126, y - 2, 0.75f);
        if (tapIn(x, y, 154, 26)) {
            int slot = -1;
            for (int k = 0; k < 5; k++) if (savedBan(gSave,di,k) == m + 1) slot = k;
            if (slot >= 0) savedBan(gSave,di,slot) = 0;
            else if (used < cap) { for (int k = 0; k < 5; k++) if (!savedBan(gSave,di,k)) { savedBan(gSave,di,k) = (u16)(m + 1); break; } }
            else msg("Sin vetos libres");
            saveWrite();
        }
    }
    if (arrowBtn(6, 206, 50, 28, false, gBanPage > 0)) { gBanPage--; sfxPlay(SFX_UI); }
    if (arrowBtn(60, 206, 50, 28, true, gBanPage < pages - 1)) { gBanPage++; sfxPlay(SFX_UI); }
    if (button(220, 206, 94, 28, "Volver", COL(180, 80, 80, 255), 0.5f)) { gState = ST_DEX; gDexTop = 1; gMonMode = 0; sprFreeAll(); }
    if (gMsgT > 0) text(gMsg, 160, 190, 0.4f, COL(255, 120, 120, 255), true);
}

#include "menu_rocket.inc"

int main() {
    osSetSpeedupEnable(true);   // New 3DS: CPU a 804 MHz (no afecta a la Old 3DS)
    gfxInitDefault();
    gfxSet3D(true);              // reserve enough buffers for stereo or wide rendering
    romfsInit();
    C3D_Init(2 * C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(2 * C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    C3D_RenderTarget* top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget* topRight = C2D_CreateScreenTarget(GFX_TOP, GFX_RIGHT);
    C3D_RenderTarget* bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    textInit();
    iconsLoad();
    vfxLoad();
    saveLoad();
    textSetLang();
    missionsRefresh();
    audioInit();
    musicPlay(MUS_MENU);
    gSel = gSave.lastChar >= 0 && gSave.lastChar < DEX_N ? gSave.lastChar : 0;
    if (!gSave.langSet) gState = ST_LANG;
    else if (gSave.quizPending) quizStart();

    u64 last = osGetTime();
    bool quit = false;
    bool stereoActive = true,wideActive=false;
    u8 model=0;CFGU_GetSystemModel(&model);
    while (aptMainLoop() && !quit) {
        hidScanInput();
        u32 down = hidKeysDown(), held = hidKeysHeld();
        gTouching = held & KEY_TOUCH;
        gTap = down & KEY_TOUCH;
        if (gTouching || gTap) hidTouchRead(&gTp);
        u64 now = osGetTime();
        float dt = clampf((now - last) / 1000.0f, 0.0f, 0.05f);
        last = now;
        if (gMsgT > 0) gMsgT -= dt;
        {
            static int prevSt = -1;
            if (prevSt != (int)gState) { gFocIdx = -1; gFocShow = false; prevSt = (int)gState; }
            gFocMs = now;
            gFocOn = !(gState == ST_PLAY && !(gCoop && coopOverlay()));
            if (gTap) gFocShow = false;
            bool padKeys = gState == ST_LOADOUT || gState == ST_PAUSE;
            if (gFocOn) focusMove(down);
            gFocAct = gFocOn && gFocShow && (down & (padKeys ? KEY_SELECT : KEY_A));
            gBackReq = gFocOn && !padKeys && (down & KEY_B);
            gFocN = 0;
            gBotScene = false;
        }

        if (gState == ST_MENU) {
            if (down & KEY_START) quit = true;
            if (down & KEY_L) gSave.vol = clampf(gSave.vol - 0.1f, 0, 1);
            if (down & KEY_R) gSave.vol = clampf(gSave.vol + 0.1f, 0, 1);
        }
        if (gState == ST_PLAY && !gCoop && (down & KEY_START)) { gState = ST_PAUSE; gAfterPause = true; gSelBtn = 3; gSelMove = -1; }
        else if (gState == ST_PAUSE && (down & KEY_START)) { gState = ST_PLAY; gAfterPause = false; }
        if (gState == ST_DEX) { if (down & KEY_R) gDexTop = 1; if (down & KEY_L) gDexTop = 0; }
        if (gState == ST_LOADOUT || gState == ST_PAUSE)
            for (int i = 0; i < 4; i++) if (down & BTN_KEYS[i]) {
                if (gSelMove >= 0 && gSelMove != i) { playSwapSlots(gSelMove, i); if (gState == ST_LOADOUT) { int t = gOrder[gSelMove]; gOrder[gSelMove] = gOrder[i]; gOrder[i] = t; } gSelMove = -1; }
                else gSelMove = gSelMove == i ? -1 : i;
                gSelBtn = i;
            }

        if (gState == ST_COOP && coopMode() != CN_OFF && coopLinked()) { gCoop = true; gJoining = false; startRun(); }
        if (gState == ST_COOPWAIT && !gCoopErr) {
            int r = coopHandshake(&gCoopMe, gCH, &gCoopSeed);
            if (r == 1) gState = ST_LOADING;
            else if (r < 0) gCoopErr = 1;
            else if (!coopLinked()) gCoopErr = 2;
        }

        if (gState == ST_PLAY && gCoop) {
            int ov = coopOverlay();
            if (ov == 1 && !gCoopCards) { playBuildCards(gCards); gCardPage = 0; gCoopCards = true; }
            if (ov != 1) gCoopCards = false;
            int jx = 0, jy = 0;
            bool ts = gTouching;
            if (ov) { gTouching = false; }
            readJoy(jx, jy, held);
            gTouching = ts;
            gCoopBtn |= playCoopTakeBtn();
            for (int i = 0; i < 4; i++) if (down & BTN_KEYS[i]) gCoopBtn |= 1 << i;
            if (!ov && (down & KEY_SELECT)) gCoopBtn |= 16;
            gAcc = fminf(gAcc + dt, 0.1f);
            const float TICK = 1.0f / 30;
            bool stalled = false;
            for (int steps = 0; gAcc >= TICK && steps < 2 && playState() == PS_RUN; steps++) {
                int t = coopExec();
                while (coopSched() <= t + coopDelay()) { coopPushLocal((s8)jx, (s8)jy, gCoopBtn); gCoopBtn = 0; }
                if (!coopReady(t)) { stalled = true; break; }
                CoopIn in[2];
                coopInputs(t, in);
                playCoopTick(TICK, in);
                coopDone(t, t % 60 == 0 ? playCoopChecksum() : 0);
                gAcc -= TICK;
            }
            gStall = stalled ? gStall + dt : 0;
            playCoopFrame(dt);
            int st = coopPump();
            if (st) { gCoopEnd = st; finishRun(); coopLeave(); gState = ST_OVER; }
            else if (playState() == PS_OVER || playState() == PS_WIN) { finishRun(); coopLeave(); gState = ST_OVER; }
        } else if (gState == ST_PLAY) {
            int jx = 0, jy = 0;
            readJoy(jx, jy, held);
            playUpdate(dt, down, held, jx, jy);
            if (playState() == PS_LEVELUP) { playBuildCards(gCards); gCardPage = 0; gState = ST_LEVELUP; }
            else if(playState()==PS_CHASE_WIN){gState=ST_CHASE_WIN;}
            else if (playState() == PS_BOND) { gState = ST_BOND; for (int i = 0; i < 4; i++) gBondSel[i] = false; }
            else if (playState() == PS_ITEM) { gState = ST_ITEM; }
            else if(playState()==PS_CASINO){rocketBegin();gState=ST_ROCKET;}
            else if (playState() == PS_OVER || playState() == PS_WIN) { finishRun(); gState = ST_OVER; }
        }
        if(gState==ST_ROCKET)rocketStep(dt);
        audioUpdate();
        if (gState == ST_GACHA) slotUpdate(dt);

        kbdRun();
        accountKeyboardRun();
        accountPoll();
        onlinePoll();
        // The slider is the default control. Only an explicit opt-out disables 3D.
        const float stereoSlider=osGet3DSliderState();
        DisplayMode mode=displayMode(gSave.musicPad[0]!=2,osGet3DSliderState(),model);
        bool stereo=mode.stereo;
        bool wide=mode.wide;
        if(stereo!=stereoActive||wide!=wideActive){
            C3D_FrameSync();C3D_RenderTargetDelete(top);if(topRight)C3D_RenderTargetDelete(topRight);
            gfxSet3D(stereo);if(!stereo)gfxSetWide(wide);
            top=C2D_CreateScreenTarget(GFX_TOP,GFX_LEFT);
            topRight=stereo?C2D_CreateScreenTarget(GFX_TOP,GFX_RIGHT):nullptr;
            if(!top||(stereo&&!topRight))break;
            stereoActive=stereo;wideActive=wide;
        }
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        textFrame();
        C2D_TargetClear(top, COL(0, 0, 0, 255));
        if (stereo) C2D_TargetClear(topRight, COL(0, 0, 0, 255));
        C2D_TargetClear(bot, COL(0, 0, 0, 255));
        for (int eyeIndex = 0; eyeIndex < (stereo ? 2 : 1); eyeIndex++) {
        C2D_SceneBegin(eyeIndex ? topRight : top);
        if(wideActive)C2D_SceneSize(240,400,true); // 400 logical columns on 800 physical columns: unchanged framing
        switch (gState) {
            case ST_MENU: drawMenuTop(now); break;
            case ST_BAG: drawBagTop(now); break;
            case ST_COSMETIC_DETAIL:case ST_BOX_RESULT:case ST_WARDROBE:drawRewardTop(now);break;
            case ST_KBUY:case ST_ADVENT:drawBagTop(now);break;
            case ST_MAX_UPGRADE:drawShopTop(now);break;
            case ST_MUSIC: drawMusicTop(now); break;
            case ST_DEX: drawDexTop(now); break;
            case ST_MISSIONS: drawMissionsTop(); break;
            case ST_STARTMOVE: drawStartTop(); break;
            case ST_LOADOUT: case ST_PAUSE: drawLoadoutTop(now); break;
            case ST_SHOP: drawShopTop(now); break;
            case ST_KECLEON: drawKecleonTop(now); break;
            case ST_BLACK: drawBlackTop(now); break;
            case ST_ONLINE: drawOnlineTop(); break;
            case ST_TM_REFRESH:drawKecleonTop(now);break;
            case ST_CONNECTED:case ST_ACCOUNT: drawAccountTop(); break;
            case ST_WEEKLY:case ST_CHASE_WIN:topBg();logo(200,70,1.3f);break;
            case ST_ROCKET:drawRocketTop(now);break;
            case ST_GACHA: drawGachaTop(now); break;
            case ST_BAN: topBg(); text("Elige los movimientos que no quieres ver", 200, 100, 0.5f, WHITE, true); break;
            case ST_QUIZ: drawQuizTop(now); break;
            case ST_LANG: case ST_OPTIONS: topBg(); tileBg(); logo(200, 70, 1.3f); break;
            case ST_LOADING: topBg(); text("Cargando…", 200, 100, 0.8f, WHITE, true); break;
            case ST_PLAY: case ST_LEVELUP: case ST_BOND: case ST_ITEM: case ST_STATS:
                playDraw(now, stereo ? (eyeIndex ? 3.0f : -3.0f) * osGet3DSliderState() : 0);
                if (gCoop && gState == ST_PLAY && gStall > 0.4f) text("Esperando al compañero…", 200, 10, 0.5f, COL(255, 220, 90, 255), true);
                else if (gCoop && gState == ST_PLAY && playCoopBond()) text("Vínculo: partida en pausa", 200, 10, 0.5f, COL(255, 160, 220, 255), true);
                break;
            case ST_COOP: case ST_COOPWAIT: case ST_COOPSEL: topBg(); tileBg(); logo(200, 70, 1.3f); break;
            case ST_ACH: drawAchTop(); break;
            case ST_OVER: topBg(); text(gRun.won ? "¡Victoria!" : "Fin de la partida", 200, 100, 0.9f, WHITE, true); break;
        }
        }
        C2D_SceneBegin(bot);
        gBotScene = true;
        switch (gState) {
            case ST_MENU: drawMenu(); break;
            case ST_STATS: drawRunStats(); break;
            case ST_BAG: drawBag(); break;
            case ST_BOX_RESULT:drawBoxResult();break;
            case ST_KBUY:drawQuantityBuy();break;
            case ST_ADVENT:drawAdvent();break;
            case ST_MAX_UPGRADE:drawMaxBuy();break;
            case ST_WARDROBE:drawWardrobe();break;
            case ST_COSMETIC_DETAIL:drawCosmeticDetail();break;
            case ST_DIFFICULTY:drawDifficulty();break;
            case ST_WEEKLY:drawWeekly();break;
            case ST_CHASE_WIN:bgFill();if(gSave.chaseFlags&1)panel(4,4,312,232,GOLD,PANEL);text(T("¡Victoria!"),160,45,.8f,GOLD,true);if(button(10,100,300,45,"Continuar sin fin",GOLD_BTN,.6f)){playChaseEndless();gState=ST_PLAY;}if(button(10,165,300,45,"Terminar la carrera",EDGE,.6f)){playSetState(PS_WIN);finishRun();gState=ST_OVER;}break;
            case ST_MUSIC: drawMusic(); break;
            case ST_DEX: drawDex(now); break;
            case ST_MISSIONS: drawMissions(); break;
            case ST_STARTMOVE: drawStartMove(); break;
            case ST_LOADOUT: case ST_PAUSE: drawLoadoutBottom(); break;
            case ST_SHOP: drawShop(); break;
            case ST_KECLEON: drawKecleon(); break;
            case ST_BLACK: drawBlack(); break;
            case ST_ONLINE: drawOnline(); break;
            case ST_ACCOUNT: drawAccount(); break;
            case ST_CONNECTED:drawConnected();break;
            case ST_TM_REFRESH:bgFill();text("Cambiar las MT del día",160,12,.65f,GOLD,true);textWrap(T("Otras 8 MT por 50.000 monedas. Máximo 3 cambios al día."),12,55,296,.55f,WHITE);snprintf(gTmp,sizeof gTmp,"%d / 3",shopTmRefreshes());text(gTmp,160,119,.7f,WHITE,true);if(button(10,166,146,38,"Confirmar",GOLD_BTN,.5f)){if(shopRefreshTms()){gKecPage=kecObjPages();gState=ST_KECLEON;sfxPlay(SFX_LEVEL);}else msg("Compra no disponible");}if(button(164,166,146,38,"Cancelar",EDGE,.5f))gState=ST_KECLEON;if(gMsgT>0)text(gMsg,160,215,.36f,GOLD,true);break;
            case ST_ROCKET:drawRocket();break;
            case ST_GACHA: drawGacha(); break;
            case ST_BAN: drawBan(); break;
            case ST_QUIZ: drawQuiz(); break;
            case ST_LANG: drawLang(); break;
            case ST_OPTIONS: drawOptions(); break;
            case ST_LOADING: bgFill(); text("Cargando…", 160, 100, 0.8f, WHITE, true); break;
            case ST_PLAY: {
                int ov = gCoop ? coopOverlay() : 0;
                if (ov == 1) drawCoopCards(); else if (ov == 2) drawCoopItem(); else if (ov == 3) drawBond();
                else { drawPlayBottom(); if (gCoop && (playCoopBond() & 2)) text("Vínculo: esperando al compañero…", 160, 70, 0.45f, COL(255, 220, 90, 255), true); }
                break;
            }
            case ST_COOP: drawCoopLobby(); break;
            case ST_COOPSEL: drawCoopSel(); break;
            case ST_COOPWAIT: drawCoopWait(); break;
            case ST_LEVELUP: drawLevelUp(); break;
            case ST_BOND: drawBond(); break;
            case ST_ITEM: drawItem(); break;
            case ST_ACH: drawAch(); break;
            case ST_OVER: drawOver(); break;
        }
        C3D_FrameEnd(0);
        gBackReq = false;
        memcpy(gFocPrev, gFoc, sizeof(FocR) * gFocN);
        gFocPrevN = gFocN;
        if (gFocIdx >= gFocN) gFocIdx = gFocN - 1;

        if (gState == ST_LOADING) { doLoadRun(); last = osGetTime(); }
        if (gState == ST_COOP && gJoining && coopMode() == CN_OFF) { coopScanStep(); last = osGetTime(); }
    }
    coopClose();
    profilePhotoExit();
    accountExit();
    onlineExit();
    saveWrite();
    audioExit();
    sprFreeAll();
    tilesFree();
    cosmeticFree();
    iconsFree();
    C2D_Fini();
    C3D_Fini();
    romfsExit();
    gfxExit();
    return 0;
}
