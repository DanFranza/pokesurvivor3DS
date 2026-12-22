#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include "../source/world_event_rules.h"
using u32=uint32_t;struct{int type=-1;}gWeekly;bool playWeeklyActive(){return false;}
const int DEX_N=4,MAXE=8,TS=32,PR_NONE=0,TOP_W=400,WIN_TIME=1800;
struct Player{float x=0,y=0,hp=100,maxHp=100,altarT[4]{},xp=0;int munchCarry=0;};
struct Ctx{Player p;bool dead=false;};Ctx gC[2];int gNP=2,ci=0;
#define P (gC[ci].p)
struct Sc{int old;Sc(int i):old(ci){ci=i;}~Sc(){ci=old;}};
struct Enemy{bool on=false,gold=false,boss=false,moving=false,shiny=false;int beh=0,id=0,dir=0;float xp=10,x=0,y=0,tx=-1,t2=0,t=0,stun=0,slow=0,slowT=0;};Enemy gE[MAXE];
struct Pick{bool on=false;int kind=0;float x=0,y=0;};Pick gP[4];
struct Dex{bool leg=false;int rarity=1,t1=0,t2=255;};Dex DEX[DEX_N];int DEX_NUM[DEX_N]={215,415,446,225};
struct Def{float xp=10;int beh=0;};
WorldEventRules::Ledger gAltarLedger;short gHordePool[DEX_N];int gHordeCount=0;
int gWorldKind=0,gWorldLast=0,gWorldType=0,gWorldBerry=0,gWorldBerries=0,gWorldReplace=0,gGiftsGot=0,gCandy=0,gTierNow=0,gJ=0;
float gWorldClock=0,gWorldDuration=0,gWorldX=0,gWorldY=0,gGiftThiefT=999,gTime=300,gVW=400,gVH=240,gMs=0;
bool gWinterRun=false,gPortal=false;float gPortalX=0,gPortalY=0;struct{bool on=false;float x=0,y=0;}gLost;
struct WorldObject{bool used;int tx,ty;float x,y,charge,timer;int kind,effect;};WorldObject gWorldObjects[24]{};
struct{float x,y;bool used;int kind;}gWorldBushes[10]{};
struct{float x,y;int state,carrier;}gGifts[6]{};
int offered[2]{},candies[2]{},randomValue=1;
u32 rnd(){return randomValue;}int wseed(){return 1;}u32 hash2(int,int,int){return 0;}bool liquidTile(int,int){return true;}int propAt(int,int,void*){return PR_NONE;}
float distf(float a,float b,float c,float d){return hypotf(a-c,b-d);}bool hasItem(int){return false;}void healPlayer(float n){P.hp=fminf(P.maxHp,P.hp+n);}float frange(float a,float b){return(a+b)/2;}
const char* T(const char*s){return s;}void banner(const char*,int){}void fxRing(float,float,int,int,int,float,int){}void fxText(float,float,const char*,int,float){}
int dexIndexOf(int n){for(int i=0;i<DEX_N;i++)if(DEX_NUM[i]==n)return i;return -1;}Def defFor(int,int){return {};}
int spawnEnemy(const Def&,float,float,bool,bool,float){return -1;}int itemRoll(){return 0;}void itemOffer(int){offered[ci]++;}void treatTake(int){candies[ci]++;}
bool anyBoss(){return false;}void lostSpawn(){gLost.on=true;}void pushOut(float&,float&,int){}int nearPlayer(float,float){return 0;}bool sprHas(int){return true;}
void circle(float,float,int,u32,float){}u32 rgbA(u32 c,int){return c;}void ringDraw(float,float,int,int,u32,float){}
void C2D_DrawRectSolid(float,float,float,float,float,u32){}void sprDraw(int,int,float,bool,float,float,void*,float){}void text(const char*,float,float,float,u32,bool){}
u32 COL(int,int,int,int){return 0;}
#include "../source/play_world_events.inc"
int main(){
 gE[0].on=true;gE[0].xp=10;worldEventStep(.1f);assert(gWorldKind==2&&gE[0].gold&&gE[0].xp==20);worldEventStep(31);assert(!gWorldKind&&!gE[0].gold&&gE[0].xp==10);
 gWorldKind=3;gWorldDuration=120;gWorldX=100;gWorldY=0;gWorldBerry=1;for(auto& b:gWorldBushes)b.used=true;gWorldBushes[0]={0,0,false,1};worldEventStep(.1f);assert(gC[0].p.munchCarry==1&&gWorldBerries==0);gC[0].p.x=100;worldEventStep(.1f);assert(!gC[0].p.munchCarry&&gWorldBerries==1);gWorldBerries=2;gC[1].p.x=100;gC[1].p.munchCarry=1;worldEventStep(.1f);assert(!gWorldKind&&offered[0]==1&&offered[1]==1&&candies[0]==1&&candies[1]==1);
 gWorldKind=5;gWorldDuration=75;gGiftThiefT=999;gGiftsGot=2;for(auto& g:gGifts)g.state=3;gGifts[0]={100,0,0,0};worldEventStep(.1f);assert(!gWorldKind&&gGiftsGot==3&&offered[0]==2&&offered[1]==2);
 gWorldKind=5;Enemy thief;thief.on=true;thief.tx=1;thief.t2=2;gGifts[1].state=1;giftThiefStep(thief,3);assert(!thief.on&&gGifts[1].state==3);
}
