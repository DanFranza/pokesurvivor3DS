// Persistent binary layout. Keep append-only for existing SD saves.
#pragma once
#include <stdint.h>
#include "gamedata.h"

struct MSlot { uint8_t def, tier, param, claimed; int prog; };   // una misión activa (def = índice en las plantillas)
#define NPERM_OLD 14                            // las mejoras guardadas antes de «Segundo movimiento inicial»
template<int N, int M> struct SaveLayout {
    uint32_t magic;
    int coins, t1, t10, best, bestLevel, runs, kills;
    uint8_t perm[NPERM_OLD];
    uint8_t owned[N];
    uint8_t bannedMove[103];                         // ancienne taille fixe : préserve les sauvegardes existantes
    int pity[10];
    int lastChar;
    uint8_t startMove[N];                            // movimiento inicial elegido por Pokémon (0 = el de siempre)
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
    uint8_t startMove2[N];                           // el segundo movimiento inicial elegido (0 = al azar)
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
using Save = SaveLayout<DEX_N, NTM>;
using SaveLegacy = SaveLayout<966, 58>;
