#include "../source/boss_rules.h"
#include <cassert>
int main(){using namespace BossRules;
 assert(barrier(0)==0&&barrier(2)==1&&barrier(5.5f)==0&&barrier(6.5f)==-1&&barrier(7)==1);
 assert(cloudRadius(0)==432&&cloudRadius(20)==288&&cloudRadius(100)==288);
 assert(phaseDamage(1,100,100,500,false)>33&&phaseDamage(1,100,100,500,false)<34);
 assert(phaseDamage(2,66,100,500,true)==0);assert(phaseDamage(4,10,100,500,false)==0);
 assert(phaseDamage(5,10,100,2,false)==3);assert(phaseDamage(6,10,100,500,false)==10);
 float x[2]={-100,100},y[2]={0,0};assert(safe(100,0,x,y,2,58));assert(!safe(0,0,x,y,2,58));assert(safe(158,0,x,y,2,58));
}
