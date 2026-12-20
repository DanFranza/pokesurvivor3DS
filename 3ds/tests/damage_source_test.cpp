#include "../source/damage_source.h"
#include <cassert>
int main(){DamageSource s;assert(s.type==-1&&s.species==-1);{DamageSourceScope a(s,2,1,7);assert(s.type==2&&s.category==1&&s.species==7);{DamageSourceScope b(s,8,0,9);assert(s.type==8&&s.category==0);}assert(s.type==2&&s.species==7);}assert(s.type==-1&&s.species==-1);}
