#include "../source/progress_rules.h"
#include <cassert>
#include <limits>
int main(){using namespace ProgressRules;
 assert(mastery(6,0)==1&&mastery(3,60)==25);assert(mastery(0,2400)==1000&&mastery(0,9999)==1000);
 assert(mastery(-3,-100)==0&&mastery(0,std::numeric_limits<float>::quiet_NaN())==0);
 assert(add(UINT32_MAX-2,100)==UINT32_MAX);assert(tier(9999)==0&&tier(10000)==1&&tier(100000)==4);
}
