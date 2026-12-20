#include "../source/form_power_rules.h"
#include <cassert>
int main(){using namespace FormPowerRules;assert(eligible(658,"ash",658));assert(eligible(646,"black",644));assert(!eligible(646,"black",643));assert(eligible(646,"white",643));assert(eligible(800,"dawn",792));assert(!eligible(800,"ultra",792));assert(eligible(898,"shadow",897));assert(!eligible(898,"ice",897));}
