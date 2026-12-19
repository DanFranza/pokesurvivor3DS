#include "../include/rift_moves.h"
#include <cassert>
int main(){bool patterns[15]={};for(auto& row:RIFT_KIT)for(auto m:row){assert(m.name&&*m.name&&m.pattern<15);patterns[m.pattern]=true;}for(bool p:patterns)assert(p);bool mewtwo=false,lugia=false;for(auto s:RIFT_SIGNATURE){assert(s.species>0&&s.move.pattern<15);if(s.species==150){assert(s.move.pattern==11);mewtwo=true;}if(s.species==249){assert(s.move.pattern==2);lugia=true;}}assert(mewtwo&&lugia);}
