#include "../source/power_rules.h"
#include <cassert>
int main(){using namespace PowerRules;assert(tera(1,1,1,9)==1.8f);assert(tera(2,2,1,9)==1.5f);assert(tera(2,1,1,9)==1);assert(tera(18,1,1,9)==1.3f);assert(validType(18,true)&&!validType(18,false)&&!validType(-1,true));}
