const char* GACHA_GEN_NAMES[11] = {"Kanto", "Johto", "Hoenn", "Sinnoh", "Teselia", "Kalos", "Alola", "Galar", "Paldea", "Noche Espectral","Navidad Helada"};
// banner 10 (Halloween): los Pokémon Fantasma de todas las regiones
static bool inBanner(int i, int gen) { return BannerRules::contains(DEX[i].t1,DEX[i].t2,DEX[i].gen,gen); }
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
    if(!out||saveReadOnly()||(n!=1&&n!=10)||gen<1||gen>11||(gen==10&&!hwOn())||(gen==11&&!winterOn()))return 0;
    if (n == 10 && useT10) { if (gSave.t10 >= 1) gSave.t10--; else return 0; }     // ticket violeta = 10 normales
    else if (n == 10) { if (gSave.t1 >= 10) gSave.t1 -= 10; else return 0; }
    else { if (gSave.t1 < n) return 0; gSave.t1 -= n; }
    int& pity=BannerRules::pity(gSave,gen);
    bool has4 = false;
    for (int i = 0; i < n; i++) {
        pity=pity<0?1:pity>=69?70:pity+1;
        int want;
        if (pity >= 70) want = 5;
        else if (n == 10 && i == n - 1 && !has4) want = rollRarity(4);
        else want = rollRarity(1);
        int rar;
        int idx = pickInBanner(gen, want, &rar);
        if (rar == 5) pity = 0;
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
        gSave.coins=RewardBoxes::balance(gSave.coins,r.refund);
    }
    if(n==10)eggOnGacha(gen);
    gSave.stat[SB_PULLS] += n;
    achCheck();
    saveWrite();
    return n;
}

