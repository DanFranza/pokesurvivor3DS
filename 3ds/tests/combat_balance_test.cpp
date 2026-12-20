#include "../source/combat_balance.h"
#include <cassert>
int main(){using namespace CombatBalance;assert(ramp(0,.25f,4)==1);assert(ramp(4,.25f,4)==2);assert(ramp(400,.25f,4)==2);assert(ramp(2,0,4)==1);assert(defeatist(.49f)==.75f&&defeatist(.5f)==1.15f);assert(pinch(1,1,.2f)&&!pinch(2,1,.2f)&&!pinch(1,1,.5f));float n=0;for(int i=0;i<1000;i++)n=moxie(n,.005f);assert(n==.15f);}
