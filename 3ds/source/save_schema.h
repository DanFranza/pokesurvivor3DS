#pragma once
#include <stdint.h>
#include <string.h>

struct MSlot { uint8_t def, tier, param, claimed; int prog; };   // una misión activa (def = índice en las plantillas)
#define NPERM_OLD 14                            // las mejoras guardadas antes de «Segundo movimiento inicial»
template<int N, int M, typename MoveId = uint8_t> struct SaveLayout {
    uint32_t magic;
    int coins, t1, t10, best, bestLevel, runs, kills;
    uint8_t perm[NPERM_OLD];
    uint8_t owned[N];
    uint8_t bannedMove[103];                         // ancienne taille fixe : préserve les sauvegardes existantes
    int pity[10];
    int lastChar;
    MoveId startMove[N];                            // movimiento inicial elegido por Pokémon (0 = el de siempre)
    float vol;
    uint8_t lang, langSet;                           // idioma elegido (LANG_*) y si ya se eligió
    uint8_t shiny[N];                                // shinies conseguidos
    uint8_t shinyOn[N];                              // 1 = usa su versión shiny
    int dayKey, weekKey;                        // misiones: día / semana de la última renovación
    MSlot md[3], mw[2];                         // misiones diarias y semanales
    uint8_t ach[256];                                // logros ya conseguidos
    uint8_t legends[N];                              // legendarios vencidos en una grieta
    int stat[8];                                // SB_*: estadísticas para los logros
    uint8_t items[16];                               // objetos equipables encontrados
    uint8_t pupg[N][NPERM_OLD];                      // mejoras de CADA Pokémon (perm[] es el formato antiguo)
    uint8_t pupgMig;                                 // 1 = perm[] ya pasado al compañero
    // --- añadido con la Tienda Kecleon (siempre al final: las partidas antiguas siguen valiendo) ---
    uint32_t seed;                                   // semilla de la cuenta: de ella salen la naturaleza y la habilidad de cada Pokémon
    uint8_t pstart2[N];                              // mejora «Segundo movimiento inicial» (0/1)
    MoveId startMove2[N];                           // el segundo movimiento inicial elegido (0 = al azar)
    uint8_t pnat[N];                                 // naturaleza cambiada con Menta (id + 1)
    uint8_t pabil[N];                                // habilidad elegida con Cápsula (casilla + 1)
    uint64_t ptm[N];                                 // MT enseñadas (bit i = MT i)
    uint16_t bag[3];                                 // Mochila: Menta, Cápsula Habilidad, Cápsula Habilidad Oculta
    uint16_t tms[M];                                 // MT sin usar
    char nick[16];                              // pseudo online
    char fav[6][40];                            // servidores favoritos
    uint32_t wins;                                   // victorias totales (clasificación online)
    uint16_t pban[N][3];                             // movimientos vetados por Pokémon (id+1; 0 = libre)
    uint8_t bigUI;                                   // 1 = legibilidad mejorada (2 elementos por página)
    uint8_t quizPending;                             // 1 = primera partida: falta el test de personalidad
    uint32_t candy;                                  // caramelos de Halloween
    uint8_t skin[3], skinOn[3];                      // disfraces de bruja (Gengar, Pikachu, Umbreon): comprado / puesto
    uint8_t favoritePad[2];                          // antiguo relleno final de la estructura
    uint8_t favoriteMon[N];                          // favoritos de la colección
    uint8_t musicPad[2];                             // antiguo relleno final
    uint8_t musicChoice;                             // 0 música original, 1–6 pistas añadidas
    uint64_t ptmHi[N];                               // MT 64–91 enseñadas; append-only pour préserver le format
};

using SavePublished = SaveLayout<1082, 92, uint8_t>;
using SaveLegacy = SaveLayout<966, 58, uint8_t>;
struct MonCareer {
    uint32_t runs, seconds, kills, bosses, rifts, eterna, arceus, bestSeconds;
};
// Add fields only at the end; the versioned file records the payload length.
struct EggSave {uint16_t mon,done,need;uint8_t shiny;};
struct Save : SaveLayout<DEX_N, 256, uint16_t> {
    uint64_t ptmExtra[DEX_N][2];                // taught TM bits 128..255
    uint32_t mastery[DEX_N];
    MonCareer career[DEX_N];
    uint8_t prestige[DEX_N];
    uint8_t unlockDifficulty, difficulty;
    uint8_t extraUpg[DEX_N][4];                // second item, third item, starting item, critical power
    uint16_t heldBag[24];
    uint8_t startItem[DEX_N];                  // item id + 1; zero = none
    uint32_t seasonalDate, weeklyAttempt;
    uint16_t look[DEX_N]; // cosmetic form index + 1
    uint16_t prestigeHave[DEX_N][3],prestigeTarget[DEX_N];
    EggSave eggs[6];uint8_t eggPacks[10];uint32_t eggSeq;
    uint8_t rocketFlags;uint32_t rocketFor;uint16_t pbanExtra[DEX_N][2];uint32_t weeklyReward,weeklyBestKey,weeklyBestSeconds;uint32_t chaseBestSeconds,chaseWins;uint8_t chaseFlags;
    alignas(8) uint16_t boxes[5];uint32_t boxSeq;uint8_t winterSkins,winterSkinOn,boxFrames,cosmeticOff,profileFrame; // append-only local reward inventory
    int seasonalPity[2];uint8_t winterEggPacks,adventFirst;uint32_t adventClaimed;
    alignas(8) uint64_t cosmeticSkins[2],cosmeticTrails,cosmeticFrames[2];uint16_t cosmeticSkin[DEX_N];uint8_t cosmeticTrail[DEX_N];uint8_t cosmeticFrame,cosmeticMigration;uint16_t cosmeticPhoto;uint8_t cosmeticExpr,cosmeticPhotoShiny;uint64_t cosmeticPhotos[1025];
    alignas(8) uint32_t tmRefreshDay;uint8_t tmRefreshCount;uint16_t masteryFrame,profileTitle;uint64_t masteryAuraOff[17];uint64_t seenSpecies[17],beatenSpecies[17],evolvedMoves[8];uint32_t groupRuns,powerUses,eternaSeen,arenaTypes,bestJudgeSeconds,foundHeldItems;
};

inline uint16_t& savedBan(Save& s,int di,int slot){return slot<3?s.pban[di][slot]:s.pbanExtra[di][slot-3];}

template<typename Old> inline void migrateSave(Save& dst, const Old& src) {
#define SC(f) dst.f = src.f
#define AR(f) memcpy(dst.f, src.f, sizeof src.f)
    SC(magic); SC(coins); SC(t1); SC(t10); SC(best); SC(bestLevel); SC(runs); SC(kills);
    AR(perm); AR(owned); AR(bannedMove); AR(pity); SC(lastChar);
    for (unsigned i = 0; i < sizeof src.startMove / sizeof src.startMove[0]; ++i) {
        dst.startMove[i] = src.startMove[i]; dst.startMove2[i] = src.startMove2[i];
    }
    SC(vol); SC(lang); SC(langSet); AR(shiny); AR(shinyOn); SC(dayKey); SC(weekKey);
    AR(md); AR(mw); AR(ach); AR(legends); AR(stat); AR(items); AR(pupg); SC(pupgMig); SC(seed);
    AR(pstart2); AR(pnat); AR(pabil); AR(ptm); AR(bag); AR(tms); AR(nick); AR(fav);
    SC(wins); AR(pban); SC(bigUI); SC(quizPending); SC(candy); AR(skin); AR(skinOn);
    AR(favoritePad); AR(favoriteMon); AR(musicPad); SC(musicChoice); AR(ptmHi);
#undef SC
#undef AR
}
