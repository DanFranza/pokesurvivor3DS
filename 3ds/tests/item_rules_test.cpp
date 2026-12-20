#include "../source/item_rules.h"
#include <cassert>
#include <initializer_list>
int main(){using namespace ItemRules;int n=0;for(int i=0;i<count;i++){assert(index(item(i))==i);if(purchasable(item(i)))n++;}assert(n==22);for(int i:{-1,6,11,12,22,26,99})assert(!purchasable(i));assert(index(-1)==-1&&index(11)==-1&&index(12)==-1);}
