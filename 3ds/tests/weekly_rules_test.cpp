#include "../source/weekly_rules.h"
#include <cassert>
int main(){using namespace WeeklyRules;auto a=select(202651,300),b=select(202651,300);assert(a.seed==b.seed&&a.species==b.species&&a.condition==b.condition&&a.noItems==b.noItems);for(unsigned w=202601;w<202653;w++){auto c=select(w,300);assert(c.species>=0&&c.species<300&&c.condition<10&&c.seed<1000000);assert(c.type>=-1&&c.type<18);}assert(weather(0)==2&&weather(1)==1&&weather(8)==0);}
