#include <cassert>
#include "../source/coop_command.h"
int main(){for(int kind=0;kind<4;kind++)for(int move=0;move<512;move++){auto cmd=coopCardCommand(kind,move);assert(coopCardArg(cmd)==move);assert(((cmd>>8)&3)==kind);assert((cmd&0xe000)==0x8000);if(move<256)assert(cmd==(0x8000|(kind<<8)|move));}return 0;}
