#include "../include/gamedata.h"
#include <cassert>
#include <cstring>
int main(){bool y=false,kyogre=false;for(int i=0;i<NMEGAS;i++){assert(MEGA_ABILITY[i]>=-1&&MEGA_ABILITY[i]<NABIL);assert(MEGA_WEATHER[i]<5);if(MEGAS[i].base==6&&MEGAS[i].slot==1){assert(MEGA_WEATHER[i]==1);assert(!strcmp(ABIL[MEGA_ABILITY[i]].n[1],"Drought"));y=true;}if(MEGAS[i].base==382){assert(MEGA_WEATHER[i]==2);kyogre=true;}}assert(y&&kyogre);}
