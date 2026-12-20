#include <cmath>
#include "../include/gamedata.h"
#include "../source/ability_extra_rules.h"
#include <cassert>
int main(){using namespace AbilityExtra;MoveDef m={};m.cat=0;m.type=1;m.v[K_DMG]=10;
auto out=[&](int ext,const char* id,float hp=1,float elapsed=90,bool slow=false,bool held=false,float effective=1,bool ghost=false){return outgoing(ext,m,id,hp,elapsed,slow,held,false,-1,false,effective,ghost);};
assert(out(AX_TECHNICIAN,"ember")==1.35f);m.v[K_DMG]=20;assert(out(AX_TECHNICIAN,"ember")==1);assert(out(AX_IRON_FIST,"fire-punch")==1.25f&&out(AX_IRON_FIST,"ember")==1);assert(out(AX_STRONG_JAW,"ice-fang")==1.3f);assert(out(AX_TINTED_LENS,"ember",1,90,false,false,.6f)>.99f/.6f);assert(out(AX_SLOW_START,"ember",1,59)==.6f&&out(AX_SLOW_START,"ember",1,60)==1);assert(speed(AX_SPEED_BOOST,1000,false,false,-1)==1.3f);assert(speed(AX_QUICK_FEET,30,true,false,-1)==2.5f);assert(speed(AX_UNBURDEN,30,false,true,-1)==1);assert(speed(AX_UNBURDEN,30,false,false,-1)==1.15f);
for(const auto& a:ABIL)assert(a.nt<=3&&a.ext<=AX_STEADY);
}
