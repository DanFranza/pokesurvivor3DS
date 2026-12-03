#include "stereo.h"
// Utilidades, sprites, tilesets, guardado y gacha.
#include "game.h"
#include "account_storage.h"
#include <time.h>
#include <initializer_list>
#include <sys/stat.h>

// ---------------------------------------------------------------- util
static u32 rngState = 2463534242u;
u32 rnd() { rngState ^= rngState << 13; rngState ^= rngState >> 17; rngState ^= rngState << 5; return rngState; }
u32 rngGet() { return rngState; }
void rngSet(u32 s) { rngState = s ? s : 1; }
float frand() { return (rnd() & 0xFFFFFF) / 16777216.0f; }
float frange(float a, float b) { return a + (b - a) * frand(); }
u32 hash2(int x, int y, int s) {
    u32 h = (u32)x * 374761393u + (u32)y * 668265263u + (u32)s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
static u32 shade(u32 rgb, float k, int a) {
    int r = (rgb >> 16) & 255, g = (rgb >> 8) & 255, b = rgb & 255;
    if (k < 1) { r = (int)(r * k); g = (int)(g * k); b = (int)(b * k); }
    else { float t = k - 1; r += (int)((255 - r) * t); g += (int)((255 - g) * t); b += (int)((255 - b) * t); }
    return COL(r, g, b, a);
}
u32 typeColor(int t, int a) { return shade(TYPE_RGB[t], 1.0f, a); }
u32 typeColorDark(int t, int a) { return shade(TYPE_RGB[t], 0.55f, a); }
u32 typeColorLight(int t, int a) { return shade(TYPE_RGB[t], 1.55f, a); }

// ---------------------------------------------------------------- idioma
#include "lang.h"
#include "vfxmeta.h"
#include "actmeta.h"
extern Save gSave;
#include "pkname.h"
#undef snprintf
const char* pname(int di) {
    if (di < 0 || di >= DEX_N || gSave.lang == LANG_ES) return di >= 0 && di < DEX_N ? DEX[di].name : "";
    const char* r = PK_NAMES[di][gSave.lang - 1];
    return *r ? r : DEX[di].name;
}
const char* T(const char* es) {
    if (!es || gSave.lang == LANG_ES || !*es) return es;
    int lo = 0, hi = LANG_N_STR - 1;
    while (lo <= hi) {
        int mid = (lo + hi) >> 1;
        int c = strcmp(es, LANG_STR[mid].es);
        if (c == 0) { const char* r = LANG_STR[mid].tr[gSave.lang - 1]; return *r ? r : es; }
        if (c < 0) hi = mid - 1; else lo = mid + 1;
    }
    return es;
}
bool charmHas(int gen) {
    int n = 0;
    for (int i = 0; i < DEX_N; i++) if (DEX[i].gen == gen) { n++; if (!gSave.owned[i]) return false; }
    return n > 0;
}
float shinyRate(int gen) { return gen == 10 || charmHas(gen) ? SHINY_RATE * 2 : SHINY_RATE; }
const char* typeName(int t) {
    static const char* N[18] = {"Normal", "Fuego", "Agua", "Eléctrico", "Planta", "Hielo", "Lucha", "Veneno", "Tierra", "Volador", "Psíquico", "Bicho", "Roca", "Fantasma", "Dragón", "Siniestro", "Acero", "Hada"};
    return t >= 0 && t < 18 ? T(N[t]) : "";
}

// ---------------------------------------------------------------- texto
static C2D_TextBuf gTxt;
static C2D_Font gFont;
void textSetLang() {}
void textInit() {
    gTxt = C2D_TextBufNew(8192);
    gFont = C2D_FontLoad("romfs:/pixel.bcfnt");   // Pixelify Sans, la misma tipografía de la versión web
}
void textFrame() { C2D_TextBufClear(gTxt); }
void text(const char* s, float x, float y, float sc, u32 col, bool center) {
    C2D_Text t;
    C2D_TextFontParse(&t, gFont, gTxt, T(s));
    C2D_TextOptimize(&t);
    if (center) { float w, h; C2D_TextGetDimensions(&t, sc, sc, &w, &h); x -= w / 2; }
    C2D_DrawText(&t, C2D_WithColor, floorf(x), floorf(y), 0.9f, sc, sc, col);
}
float textW(const char* s, float sc) {
    C2D_Text t; C2D_TextFontParse(&t, gFont, gTxt, T(s)); float w, h; C2D_TextGetDimensions(&t, sc, sc, &w, &h); return w;
}
float textH(const char* s, float sc) {
    C2D_Text t; C2D_TextFontParse(&t, gFont, gTxt, T(s)); float w, h; C2D_TextGetDimensions(&t, sc, sc, &w, &h); return h;
}
void textWrap(const char* s, float x, float y, float w, float sc, u32 col) {
    C2D_Text t;
    C2D_TextFontParse(&t, gFont, gTxt, T(s));
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor | C2D_WordWrap, floorf(x), floorf(y), 0.9f, sc, sc, col, w);
}

// ---------------------------------------------------------------- sprites
static C2D_SpriteSheet gSheets[POKE_MAX], gSheetsS[POKE_MAX];
static int gDexIdx[POKE_MAX];
static bool gIdxReady;
static void buildIdx() {
    for (int i = 0; i < POKE_MAX; i++) gDexIdx[i] = -1;
    for (int i = 0; i < DEX_N; i++) gDexIdx[DEX_NUM[i]] = i;
    gIdxReady = true;
}
int dexIndexOf(int d) { if (!gIdxReady) buildIdx(); return d >= 0 && d < POKE_MAX ? gDexIdx[d] : -1; }
bool sprHas(int d) { return d > 0 && d < POKE_MAX && POKE_SPR[d].w > 0; }
bool sprHasShiny(int d) { return sprHas(d) && POKE_SPR[d].sh; }
void sprLoad(int d) {
    if (!sprHas(d) || gSheets[d]) return;
    char p[48]; snprintf(p, sizeof p, "romfs:/gfx/p%04d.t3x", d);
    gSheets[d] = C2D_SpriteSheetLoad(p);
}
static void sprLoadShiny(int d) {
    if (!sprHasShiny(d) || gSheetsS[d]) return;
    char p[48]; snprintf(p, sizeof p, "romfs:/gfx/p%04ds.t3x", d);
    gSheetsS[d] = C2D_SpriteSheetLoad(p);
}
// animaciones de ataque del jugador (Attack / Shoot / Charge), carga perezosa
static C2D_SpriteSheet gAct[POKE_MAX][3], gActS[POKE_MAX][3];
static const char ACT_SUF[3] = {'a', 'h', 'c'};
bool actHas(int d, int k) { return d > 0 && d < POKE_MAX && k >= 0 && k < 3 && ACT_SPR[d][k].w > 0; }
bool actDraw(int d, int k, int dir, float t01, float x, float y, const C2D_ImageTint* tint, float sc, bool shiny) {
    if (!actHas(d, k)) return false;
    const ActSpr& s = ACT_SPR[d][k];
    bool sh = shiny && s.sh;
    if (shiny && !s.sh) return false;
    C2D_SpriteSheet& slot = sh ? gActS[d][k] : gAct[d][k];
    if (!slot) {
        char p[48]; snprintf(p, sizeof p, "romfs:/gfx/p%04d%c%s.t3x", d, ACT_SUF[k], sh ? "s" : "");
        slot = C2D_SpriteSheetLoad(p);
    }
    if (!slot) return false;
    int f = (int)(t01 * s.n); if (f < 0) f = 0; if (f >= s.n) f = s.n - 1;
    C2D_Image img = C2D_SpriteSheetGetImage(slot, 0);
    Tex3DS_SubTexture st;
    st.width = s.w; st.height = s.h;
    st.left = (float)(f * s.w) / s.tw; st.right = (float)(f * s.w + s.w) / s.tw;
    st.top = 1.0f - (float)(dir * s.h) / s.th; st.bottom = 1.0f - (float)(dir * s.h + s.h) / s.th;
    img.subtex = &st;
    stereoActorImage(img, floorf(x - s.ax * sc), floorf(y - s.ay * sc), y, 0.5f, tint, sc);
    return true;
}
void sprFreeAll() {
    for (int i = 0; i < POKE_MAX; i++) for (int k = 0; k < 3; k++) {
        if (gAct[i][k]) { C2D_SpriteSheetFree(gAct[i][k]); gAct[i][k] = nullptr; }
        if (gActS[i][k]) { C2D_SpriteSheetFree(gActS[i][k]); gActS[i][k] = nullptr; }
    }
    for (int i = 0; i < POKE_MAX; i++) {
        if (gSheets[i]) { C2D_SpriteSheetFree(gSheets[i]); gSheets[i] = nullptr; }
        if (gSheetsS[i]) { C2D_SpriteSheetFree(gSheetsS[i]); gSheetsS[i] = nullptr; }
    }
}
void sprDraw(int d, int dir, u64 ms, bool moving, float x, float y, const C2D_ImageTint* tint, float sc, bool shiny) {
    if (!sprHas(d)) return;
    C2D_SpriteSheet sh;
    if (shiny && sprHasShiny(d)) { if (!gSheetsS[d]) sprLoadShiny(d); sh = gSheetsS[d]; }
    else { if (!gSheets[d]) sprLoad(d); sh = gSheets[d]; }
    if (!sh) return;
    const PokeSpr& s = POKE_SPR[d];
    int f = (moving && s.n > 1) ? (int)((ms / (u64)(s.ms > 0 ? s.ms : 100)) % s.n) : 0;
    C2D_Image img = C2D_SpriteSheetGetImage(sh, 0);
    Tex3DS_SubTexture st;
    st.width = s.w; st.height = s.h;
    st.left = (float)(f * s.w) / s.tw;
    st.right = (float)(f * s.w + s.w) / s.tw;
    st.top = 1.0f - (float)(dir * s.h) / s.th;
    st.bottom = 1.0f - (float)(dir * s.h + s.h) / s.th;
    img.subtex = &st;
    stereoActorImage(img, floorf(x - s.ax * sc), floorf(y - s.ay * sc), y, 0.5f, tint, sc);
}

// ---------------------------------------------------------------- tilesets
static C2D_SpriteSheet gTiles;
void tilesLoad(int set) {
    tilesFree();
    char p[40]; snprintf(p, sizeof p, "romfs:/gfx/tiles%02d.t3x", set);
    gTiles = C2D_SpriteSheetLoad(p);
}
void tilesFree() { if (gTiles) { C2D_SpriteSheetFree(gTiles); gTiles = nullptr; } }
void tileDraw(const TCell& c, float x, float y, float z, const C2D_ImageTint* tint, float sc) {
    if (!gTiles || c.w <= 0) return;
    C2D_Image img = C2D_SpriteSheetGetImage(gTiles, 0);
    Tex3DS_SubTexture st;
    st.width = c.w; st.height = c.h;
    st.left = c.x / 256.0f; st.right = (c.x + c.w) / 256.0f;
    st.top = 1.0f - c.y / 256.0f; st.bottom = 1.0f - (c.y + c.h) / 256.0f;
    img.subtex = &st;
    stereoWorldImage(img, floorf(x), floorf(y), z, tint, sc);
}


// ---------------------------------------------------------------- efectos de ataque (formas de la web)
static C2D_SpriteSheet gVfx;
void vfxLoad() {
    gVfx = C2D_SpriteSheetLoad("romfs:/gfx/vfx.t3x");
    if (gVfx) { C2D_Image im = C2D_SpriteSheetGetImage(gVfx, 0); C3D_TexSetFilter(im.tex, GPU_NEAREST, GPU_NEAREST); }
}
// ang < 0 y forma direccional: usa 'dir' (radianes). Las formas que giran usan 'spin' (radianes).
bool vfxDraw(int shape, int pal, int frame, float x, float y, float z, float ang, float sc, float alpha) {
    if (!gVfx || shape < 0 || shape >= VFX_NSHAPE || pal < 0 || pal >= VFX_NPAL) return false;
    const VfxShape& S = VFX_SHAPE[shape];
    C2D_Image img = C2D_SpriteSheetGetImage(gVfx, 0);
    Tex3DS_SubTexture st;
    int cx = (S.col + frame % S.frames) * 16, cy = pal * 16;
    st.width = S.w; st.height = S.h;
    st.left = cx / 1024.0f; st.right = (cx + S.w) / 1024.0f;
    st.top = 1.0f - cy / 512.0f; st.bottom = 1.0f - (cy + S.h) / 512.0f;
    img.subtex = &st;
    C2D_ImageTint t; C2D_PlainImageTint(&t, 0xFFFFFFFF, 1.0f);
    for (int i = 0; i < 4; i++) t.corners[i].blend = 0;
    t.corners[0].color = t.corners[1].color = t.corners[2].color = t.corners[3].color = C2D_Color32(255, 255, 255, (u8)(alpha * 255));
    C2D_DrawImageAtRotated(img, x, y, z, (S.flags & 3) ? ang : 0, &t, sc, sc);
    return true;
}

// ---------------------------------------------------------------- iconos
static C2D_SpriteSheet gIcons;
void iconsLoad() {
    gIcons = C2D_SpriteSheetLoad("romfs:/gfx/icons.t3x");
    if (gIcons) { C2D_Image im = C2D_SpriteSheetGetImage(gIcons, 0); C3D_TexSetFilter(im.tex, GPU_NEAREST, GPU_NEAREST); }
}
// sc = 1 → celda de 32 px (cada píxel del arte, 2 px de pantalla)
void icon(int ic, float x, float y, float sc, u32 tint, float z) {
    if (!gIcons || ic < 0 || ic >= IC_COUNT) return;
    C2D_Image img = C2D_SpriteSheetGetImage(gIcons, 0);
    Tex3DS_SubTexture st;
    int cx = (ic % ICON_COLS) * ICON_CELL, cy = (ic / ICON_COLS) * ICON_CELL;
    st.width = ICON_CELL; st.height = ICON_CELL;
    st.left = cx / 256.0f; st.right = (cx + ICON_CELL) / 256.0f;
    st.top = 1.0f - cy / (float)ICON_TEX_H; st.bottom = 1.0f - (cy + ICON_CELL) / (float)ICON_TEX_H;
    img.subtex = &st;
    C2D_ImageTint t;
    C2D_PlainImageTint(&t, tint, 1.0f);
    stereoWorldImage(img, floorf(x), floorf(y), z, tint == 0xFFFFFFFF ? nullptr : &t, sc);
}

// ---------------------------------------------------------------- guardado
Save gSave;
#define SAVE_MAGIC 0x50533344u
static const char* SAVE_PATH = "sdmc:/3ds/pokesurvivor3ds.sav";
static void saveMigrate(const SaveLegacy& old) {
#define COPY_SCALAR(f) gSave.f = old.f
#define COPY_ARRAY(f) memcpy(gSave.f, old.f, sizeof old.f)
    COPY_SCALAR(magic); COPY_SCALAR(coins); COPY_SCALAR(t1); COPY_SCALAR(t10);
    COPY_SCALAR(best); COPY_SCALAR(bestLevel); COPY_SCALAR(runs); COPY_SCALAR(kills);
    COPY_ARRAY(perm); COPY_ARRAY(owned); COPY_ARRAY(bannedMove); COPY_ARRAY(pity);
    COPY_SCALAR(lastChar); COPY_ARRAY(startMove); COPY_SCALAR(vol);
    COPY_SCALAR(lang); COPY_SCALAR(langSet); COPY_ARRAY(shiny); COPY_ARRAY(shinyOn);
    COPY_SCALAR(dayKey); COPY_SCALAR(weekKey); COPY_ARRAY(md); COPY_ARRAY(mw);
    COPY_ARRAY(ach); COPY_ARRAY(legends); COPY_ARRAY(stat); COPY_ARRAY(items);
    COPY_ARRAY(pupg); COPY_SCALAR(pupgMig); COPY_SCALAR(seed);
    COPY_ARRAY(pstart2); COPY_ARRAY(startMove2); COPY_ARRAY(pnat); COPY_ARRAY(pabil);
    COPY_ARRAY(ptm); COPY_ARRAY(bag); COPY_ARRAY(tms); COPY_ARRAY(nick); COPY_ARRAY(fav);
    COPY_SCALAR(wins); COPY_ARRAY(pban); COPY_SCALAR(bigUI); COPY_SCALAR(quizPending);
    COPY_SCALAR(candy); COPY_ARRAY(skin); COPY_ARRAY(skinOn); COPY_ARRAY(favoritePad);
    COPY_ARRAY(favoriteMon); COPY_ARRAY(musicPad); COPY_SCALAR(musicChoice);
    COPY_ARRAY(ptmHi);
#undef COPY_SCALAR
#undef COPY_ARRAY
}
void saveLoad() {
    AccountStorage::recover<Save>(SAVE_PATH, SAVE_MAGIC);
    memset(&gSave, 0, sizeof gSave);
    FILE* f = fopen(SAVE_PATH, "rb");
    bool ok = false, migrated = false;
    if (f) {   // una partida guardada más corta (versión anterior) sigue valiendo: los campos nuevos quedan a 0
        fseek(f, 0, SEEK_END); long size = ftell(f); rewind(f);
        if (size >= (long)sizeof(Save)) {
            size_t n = fread(&gSave, 1, sizeof gSave, f);
            ok = n == sizeof gSave && gSave.magic == SAVE_MAGIC;
        } else {
            // The migration buffer is roughly 45 KiB. Keeping it on the stack
            // exhausts the Old 3DS homebrew stack before the first save read.
            static SaveLegacy old;
            memset(&old, 0, sizeof old);
            size_t n = fread(&old, 1, sizeof old, f);
            ok = n >= offsetof(SaveLegacy, vol) + sizeof(float) && old.magic == SAVE_MAGIC;
            if (ok) { saveMigrate(old); migrated = true; }
        }
        fclose(f);
    }
    if (!ok) {
        memset(&gSave, 0, sizeof gSave);
        gSave.magic = SAVE_MAGIC;
        gSave.vol = 0.7f;
        gSave.t1 = 5;                          // regalo de bienvenida
        gSave.quizPending = 1;                 // sin compañero hasta acabar el test de personalidad
    }
    if (!gSave.pupgMig) {   // las mejoras antiguas eran de toda la cuenta: pasan al compañero actual (como en la web)
        int d = (gSave.lastChar >= 0 && gSave.lastChar < DEX_N && gSave.owned[gSave.lastChar]) ? gSave.lastChar : STARTERS_IDX[0];
        for (int i = 0; i < NPERM_OLD; i++) gSave.pupg[d][i] = gSave.perm[i];
        gSave.pupgMig = 1;
    }
    for (int d = 0; d < DEX_N; d++)
        for (int i = 0; i < NPERM; i++) if (permLvOf(d, i) > PERM[i].max) permSetLv(d, i, PERM[i].max);
    if (gSave.lang >= LANG_N) { gSave.lang = LANG_EN; gSave.langSet = 0; }
    if (!gSave.seed) { gSave.seed = (u32)osGetTime() * 2654435761u + 0x9E3779B9u; if (!gSave.seed) gSave.seed = 1; saveWrite(); }
    else if (migrated) saveWrite();
}
int permLvOf(int di, int id) { return id < NPERM_OLD ? gSave.pupg[di][id] : gSave.pstart2[di]; }
void permSetLv(int di, int id, int v) { if (id < NPERM_OLD) gSave.pupg[di][id] = (u8)v; else gSave.pstart2[di] = (u8)v; }
int permLv(int id) { int d = gSave.lastChar; return permLvOf((d >= 0 && d < DEX_N) ? d : 0, id); }
void saveWrite() {
    mkdir("sdmc:/3ds", 0777);
    FILE* f = fopen(SAVE_PATH, "wb");
    if (f) { fwrite(&gSave, sizeof gSave, 1, f); fclose(f); }
}
bool saveImport(const Save& candidate) {
    mkdir("sdmc:/3ds", 0777);
    char backup[128];
    snprintf(backup, sizeof backup, "sdmc:/3ds/pokesurvivor3ds.pre-cloud-%llu.bak", (unsigned long long)osGetTime());
    const char* pending = "sdmc:/3ds/pokesurvivor3ds.cloud-import.tmp";
    return AccountStorage::publish(gSave, candidate, SAVE_PATH, backup, pending);
}
int permCost(int id, int lvl) { return (int)(floorf(PERM[id].base * powf(PERM[id].grow, (float)lvl) / 10.0f + 0.5f) * 10); }

// ---------------------------------------------------------------- gacha
const char* GACHA_GEN_NAMES[10] = {"Kanto", "Johto", "Hoenn", "Sinnoh", "Teselia", "Kalos", "Alola", "Galar", "Paldea", "Noche Espectral"};
// banner 10 (Halloween): los Pokémon Fantasma de todas las regiones
static bool inBanner(int i, int gen) { return gen == 10 ? (DEX[i].t1 == 13 || DEX[i].t2 == 13) : DEX[i].gen == gen; }
const float GACHA_RATES[5] = {45, 30, 17, 6.5f, 1.5f};
#define RATES GACHA_RATES
static const int REFUND[6] = {0, 15, 30, 60, 120, 300};

static int rollRarity(int min) {
    float total = 0;
    for (int r = min; r <= 5; r++) total += RATES[r - 1];
    float x = frand() * total;
    for (int r = min; r <= 5; r++) { x -= RATES[r - 1]; if (x <= 0) return r; }
    return 5;
}
static int pickInBanner(int gen, int rarity, int* outRarity) {
    static short list[DEX_N];
    for (int d : {0, -1, 1, -2, 2, -3, 3, -4, 4}) {
        int r = rarity + d;
        if (r < 1 || r > 5) continue;
        int n = 0;
        for (int i = 0; i < DEX_N; i++)
            if (inBanner(i, gen) && DEX[i].rarity == r && sprHas(DEX_NUM[i])) list[n++] = i;
        if (n) { *outRarity = r; return list[rnd() % n]; }
    }
    *outRarity = rarity;
    return STARTERS_IDX[0];
}
int gachaPull(int gen, int n, PullResult* out, bool useT10) {
    if (n == 10 && useT10) { if (gSave.t10 >= 1) gSave.t10--; else return 0; }     // ticket violeta = 10 normales
    else if (n == 10) { if (gSave.t1 >= 10) gSave.t1 -= 10; else return 0; }
    else { if (gSave.t1 < n) return 0; gSave.t1 -= n; }
    int g = gen - 1;
    bool has4 = false;
    for (int i = 0; i < n; i++) {
        gSave.pity[gen]++;
        int want;
        if (gSave.pity[gen] >= 70) want = 5;
        else if (n == 10 && i == n - 1 && !has4) want = rollRarity(4);
        else want = rollRarity(1);
        int rar;
        int idx = pickInBanner(gen, want, &rar);
        if (rar == 5) gSave.pity[gen] = 0;
        if (rar >= 4) has4 = true;
        PullResult& r = out[i];
        r.dex = idx; r.rarity = rar; r.shiny = false;
        // 1% de shiny; si ya lo tienes se busca otro de la misma rareza al que le falte
        if (frand() * 100 < shinyRate(gen) && sprHasShiny(DEX_NUM[idx])) {
            r.shiny = true;
            if (gSave.shiny[idx]) {
                static short alt[DEX_N]; int na = 0;
                for (int k = 0; k < DEX_N; k++)
                    if (inBanner(k, gen) && DEX[k].rarity == rar && !gSave.shiny[k] && sprHasShiny(DEX_NUM[k])) alt[na++] = k;
                if (na) { idx = alt[rnd() % na]; r.dex = idx; }
            }
        }
        r.isNew = !gSave.owned[idx];
        r.refund = 0;
        if (r.isNew) gSave.owned[idx] = 1;
        if (r.shiny) {
            if (gSave.shiny[idx]) r.refund = REFUND[rar] * 3;
            gSave.shiny[idx] = 1;
            r.isNew = r.isNew || r.refund == 0;
        } else if (!r.isNew) r.refund = REFUND[rar];
        gSave.coins += r.refund;
    }
    (void)g;
    gSave.stat[SB_PULLS] += n;
    achCheck();
    saveWrite();
    return n;
}

// ---------------------------------------------------------------- Halloween (hora de la consola)
static time_t hwStart(int year) { struct tm t; memset(&t, 0, sizeof t); t.tm_year = year - 1900; t.tm_mon = 9; t.tm_mday = 30; t.tm_isdst = -1; return mktime(&t); }
static time_t hwEnd(int year) { struct tm t; memset(&t, 0, sizeof t); t.tm_year = year - 1900; t.tm_mon = 10; t.tm_mday = 3; t.tm_isdst = -1; return mktime(&t); }
const int SKIN_BASE[3] = {94, 25, 197};
int skinNum(int di) {
    int d = DEX_NUM[di];
    for (int k = 0; k < 3; k++) if (d == SKIN_BASE[k] && gSave.skin[k] && gSave.skinOn[k] && sprHas(3900 + k)) return 3900 + k;
    return d;
}
bool hwOn() {
    time_t now = time(nullptr); struct tm lt; localtime_r(&now, &lt);
    return (lt.tm_mon == 9 && lt.tm_mday >= 30) || (lt.tm_mon == 10 && lt.tm_mday <= 2);
}
bool hwCountdown(char* out, int n) {
    time_t now = time(nullptr); struct tm lt; localtime_r(&now, &lt);
    int y = lt.tm_year + 1900;
    long left; bool on = hwOn();
    if (on) left = (long)difftime(hwEnd(lt.tm_mon == 10 ? y : y), now);
    else { time_t st = hwStart(y); if (now > hwEnd(y)) st = hwStart(y + 1); left = (long)difftime(st, now); if (left > 14L * 86400) return false; }
    if (left < 0) return false;
    char d[32];
    if (left >= 86400) snprintf(d, sizeof d, "%ld d %ld h", left / 86400, left % 86400 / 3600);
    else snprintf(d, sizeof d, "%ld h %ld min", left / 3600, left % 3600 / 60);
    snprintf(out, n, on ? "%s %s" : "%s %s", T(on ? "¡Halloween! Termina en" : "Halloween empieza en"), d);
    return true;
}

