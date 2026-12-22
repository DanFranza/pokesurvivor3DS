#include "../source/judgment_rules.h"
#include <cassert>
int main(){using namespace JudgmentRules;float x[12],y[12];
 assert(spokes(0,299,0,0,x,y)==0);assert(spokes(0,300,0,0,x,y)==11);
 for(int i=0;i<11;i++)assert(fabsf(hypotf(x[i],y[i])-608)<.01f);
 assert(spokes(1,420,0,0,x,y)==6);for(int i=0;i<6;i++)assert(fabsf(hypotf(x[i],y[i])-384)<.01f);
 assert(spokes(2,539,0,0,x,y)==0);assert(spokes(2,540,0,0,x,y)==8);for(int i=0;i<8;i++)assert(fabsf(hypotf(x[i],y[i])-736)<.01f);
 assert(attacks(0)==3&&attacks(30)==4&&attacks(150)==8);
}
