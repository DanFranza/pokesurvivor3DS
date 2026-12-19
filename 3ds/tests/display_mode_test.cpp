#include <initializer_list>
#include "../source/display_mode.h"
#include <cassert>
int main(){for(int model:{0,1,2,4,5}){auto d=displayMode(true,0,model);assert(d.wide&&!d.stereo&&d.pixels==800);d=displayMode(false,1,model);assert(d.wide&&d.pixels==800);d=displayMode(true,1,model);assert(d.stereo&&!d.wide&&d.pixels==400);}auto d=displayMode(false,0,3);assert(!d.stereo&&!d.wide&&d.pixels==400);}
