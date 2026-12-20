#include "../include/gamedata.h"
#include "../source/ability_rules.h"
#include <cassert>
#include <cstring>
int find(const char* name){for(int i=0;i<NABIL;i++)if(!strcmp(ABIL[i].n[1],name))return i;assert(false);return 0;}
int main(){using namespace AbilityRules;assert(critical(ABIL[find("Sniper")])==2);auto fat=ABIL[find("Thick Fat")];assert(incoming(fat,1,1,1,1)==.6f);assert(incoming(fat,-1,1,1,1)==1);auto guard=ABIL[find("Wonder Guard")];assert(incoming(guard,1,1,1,2)==1.5f&&incoming(guard,1,1,1,1)==.35f&&incoming(guard,-1,1,1,1)==1);auto absorb=ABIL[find("Water Absorb")];assert(absorbs(absorb,2)&&!absorbs(absorb,-1)&&!absorbs(absorb,1));assert(sturdy(ABIL[find("Sturdy")]));assert(dodge(ABIL[find("Sand Veil")],3)==.15f&&dodge(ABIL[find("Sand Veil")],2)==0);}
