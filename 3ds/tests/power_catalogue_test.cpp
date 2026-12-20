#include "../include/powers.h"
#include <cassert>
int main(){for(int i=0;i<32;i++){auto g=GMAX[i];assert(g.species>0&&g.sprite>=4600&&g.sprite<=4631&&g.type<18&&g.effect<9&&g.name&&*g.name);for(int j=0;j<i;j++)assert(GMAX[j].species!=g.species);}for(auto z:Z_ONLY)assert(z.species>0&&z.type<18&&z.name&&*z.name);for(auto n:Z_NAMES)assert(n&&*n);}
