#include <cassert>
#include <cstdint>
#include <initializer_list>
#include <cstring>
#include "../source/banner_rules.h"
#include "../source/reward_box_rules.h"
using u8=uint8_t;using u16=uint16_t;using u32=uint32_t;
const int DEX_N=6;int DEX_NUM[DEX_N]={1,2,3,4,5,6};int STARTERS_IDX[1]={0};
struct Dex{int t1,t2,gen,rarity;};Dex DEX[DEX_N]={{5,-1,1,1},{13,-1,2,2},{5,-1,2,4},{5,-1,3,5},{13,-1,4,5},{0,-1,5,1}};
struct PullResult{int dex,rarity;bool isNew;int refund;bool shiny;};
struct Save{int t1=100,t10=10,coins=0,lastChar=444,pity[10]{},seasonalPity[2]{},stat[8]{};u8 owned[DEX_N]{},shiny[DEX_N]{};}gSave;
const int SB_PULLS=0;bool hw=true,winter=true,ro=false;int packs=0;
bool hwOn(){return hw;}bool winterOn(){return winter;}bool saveReadOnly(){return ro;}
bool sprHas(int){return true;}bool sprHasShiny(int){return true;}
u32 rnd(){return 0;}float frand(){return 0;}float shinyRate(int g){return BannerRules::shiny(1,false,g);}
void eggOnGacha(int gen){assert(gen>=1&&gen<=11);packs++;}void saveWrite(){}void achCheck(){}
int gachaPull(int,int,PullResult*,bool=false);
#include "../source/gacha.inc"
int main(){
 assert(!inBanner(5,11)&&inBanner(0,11)&&!inBanner(0,10)&&inBanner(1,10));
 assert(shinyRate(11)==3&&shinyRate(10)==2&&shinyRate(1)==1);
 PullResult out[10];auto before=gSave;
 for(int bad:{-1,0,12,100})assert(gachaPull(bad,1,out)==0);
 assert(gachaPull(1,0,out)==0&&gachaPull(1,11,out)==0&&gachaPull(1,-2,out)==0&&gachaPull(1,1,nullptr)==0);
 assert(!memcmp(&before,&gSave,sizeof before));
 ro=true;assert(!gachaPull(11,1,out));ro=false;winter=false;assert(!gachaPull(11,1,out));winter=true;hw=false;assert(!gachaPull(10,1,out));hw=true;
 gSave.seasonalPity[0]=69;gSave.seasonalPity[1]=69;
 assert(gachaPull(10,1,out)==1&&out[0].rarity==5&&out[0].dex==4&&gSave.seasonalPity[0]==0&&gSave.lastChar==444&&gSave.seasonalPity[1]==69);
 assert(gachaPull(11,10,out,true)==10&&out[0].dex==3&&gSave.seasonalPity[1]==9&&gSave.t10==9&&packs==1&&gSave.lastChar==444);
 for(auto p:out)assert(DEX[p.dex].t1==5&&p.shiny);
 gSave.pity[1]=INT32_MAX;assert(gachaPull(1,1,out)==1&&gSave.pity[1]<=70&&gSave.lastChar==444);
 gSave.t1=gSave.t10=0;before=gSave;assert(!gachaPull(11,1,out)&&!gachaPull(11,10,out,true)&&!memcmp(&before,&gSave,sizeof before));
}
