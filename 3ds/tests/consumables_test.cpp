#include <cassert>
#include <cmath>
#include <cstdint>
using u32=uint32_t;int SFX_PICK=1;
struct{float xp=0,xpNeed=100,maxHp=100,hp=100,atkMul=1,spdMul=1,dmgReduce=0,slowT=0,slowImmunity=0,buffAtk=0,buffAtkT=0,x=0,y=0;bool berries[3]={};}P;
u32 rnd(){return 42;}const char* T(const char*s){return s;}void healPlayer(float n){P.hp=fminf(P.maxHp,P.hp+n);}void fxText(float,float,const char*,int,float){}void sfxPlay(int){}
#include "../source/play_consumables.inc"
int main(){treatTake(0);assert(P.xp==100);treatTake(1);treatTake(2);P.hp=20;berriesStep(.1f);assert(P.hp==50&&!P.berries[0]&&!P.berries[1]&&P.buffAtkT==10);treatTake(3);P.slowT=3;berriesStep(.1f);assert(P.slowT==0&&P.slowImmunity==5&&!P.berries[2]);treatTake(4);assert(fabsf(P.maxHp-105)<.001f);treatTake(5);treatTake(6);assert(P.atkMul>1&&P.spdMul>1);treatTake(7);assert(fabsf(P.dmgReduce-.05f)<.001f);}
