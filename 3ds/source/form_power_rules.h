#pragma once
#include <cstring>
namespace FormPowerRules {
inline bool eligible(int formSpecies,const char* key,int species){if(formSpecies==species)return true;
 if(formSpecies==646)return (!strcmp(key,"black")&&species==644)||(!strcmp(key,"white")&&species==643);
 if(formSpecies==800)return (!strcmp(key,"dawn")&&species==792)||(!strcmp(key,"dusk")&&species==791);
 if(formSpecies==898)return (!strcmp(key,"ice")&&species==896)||(!strcmp(key,"shadow")&&species==897);
 return false;
}
}
