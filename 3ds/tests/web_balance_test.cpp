#include "../source/web_balance.h"
#include <cassert>
int main(){using namespace WebBalance;assert(xpFor(1)==15);assert(rate(0)==1&&rate(1080)==4&&rate(1800,2)==6);assert(fabsf(curve(crowd,0)-12.69f)<.001f&&fabsf(curve(crowd,1800)-3580)<.01f);assert(fabsf(mobHP(0,1,.9f)-9.5175f)<.01f);assert(mobHP(100,2,1)>mobHP(100,1,1));assert(fabsf(bossHP(120,0,1,.85f)-sqrtf(18.92f*38.56f)*25*.895f*.85f)<.01f);for(int t=0;t<=3600;t++){assert(std::isfinite(mobHP(t,2,2.2f))&&mobXP(t)>0);assert(rate(t)<=4&&rate(t)>=1);}}
