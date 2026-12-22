#include <cassert>
#include <cstring>
#include <cmath>
#include <cstdint>
#include "../source/progress_rules.h"
using u8=uint8_t;using u16=uint16_t;using u32=uint32_t;
const int DEX_N=6;int DEX_NUM[6]={1,2,3,4,5,6};struct{int rarity;bool leg;}DEX[6]={{1,false},{2,false},{3,false},{4,false},{5,false},{5,true}};
struct EggSave{u16 mon,done,need;u8 shiny;};
struct{u32 seed=42,eggSeq=0,coins=0;u8 winterEggPacks=0;EggSave eggs[6]{};u8 eggPacks[10]{},owned[6]{},shiny[6]{};}gSave;
float GACHA_RATES[5]={45,30,17,6.5f,1.5f};int REFUND[6]={0,15,30,60,120,300};bool writeOK=true;
bool inBanner(int,int){return true;}bool sprHas(int){return true;}bool sprHasShiny(int){return true;}
bool saveReadOnly(){return false;}void saveWrite(){}bool saveLastWriteOK(){return writeOK;}
#include "../source/eggs.inc"
int main(){
 for(int i=0;i<9;i++)eggOnGacha(11);assert(!eggCount()&&gSave.winterEggPacks==9);eggOnGacha(11);assert(eggCount()==1&&gSave.winterEggPacks==0);gSave.eggs[0]={};
 for(int i=0;i<9;i++)eggOnGacha(1);assert(!eggCount());eggOnGacha(1);assert(eggCount()==1);
 for(int i=1;i<6;i++)assert(eggGive(1));assert(eggCount()==6);assert(!eggGive(1)&&gSave.coins==200);
 for(auto e:gSave.eggs)assert(e.mon>0&&e.mon<=5&&e.need>=500&&e.need<=8000);
 eggOnKill();for(int i=0;i<6;i++)assert(gSave.eggs[i].done==(i<3?1:0));assert(eggHatch(0)==-1&&eggHatch(3)==-1);
 gSave.eggs[0].done=gSave.eggs[0].need;auto first=gSave.eggs[0];writeOK=false;assert(eggHatch(0)==-1&&eggCount()==6&&!gSave.owned[first.mon-1]);
 writeOK=true;assert(eggHatch(0)==first.mon-1&&eggCount()==5&&gSave.owned[first.mon-1]);
 eggOnKill();assert(gSave.eggs[2].done==1&&gSave.eggs[3].done==0);
}
