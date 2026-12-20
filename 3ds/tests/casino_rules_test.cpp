#include "../source/casino_rules.h"
#include <cassert>
int main(){using namespace CasinoRules;int counts[6]={};for(int i=0;i<26;i++)counts[symbol(i)]++;for(int i=0;i<6;i++){assert(counts[i]==weights[i]);assert(payout(i,i,i)==pay3[i]);}assert(payout(0,0,1)==1&&payout(0,1,2)==0);assert(cash(1000,1)==1100&&cash(1000,7)==20000&&cash(1000,0)==0);assert(trapHit(284)&&trapHit(316)&&!trapHit(317));int wins[4]={};for(int i=0;i<3400;i++)wins[race((i+.5f)/3400)]++;assert(wins[0]==1500&&wins[1]==1000&&wins[2]==600&&wins[3]==300);}
