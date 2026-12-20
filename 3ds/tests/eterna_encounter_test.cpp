#include <cassert>
#include <cmath>
#include <cstring>
#include <cstdint>
#include "../source/boss_rules.h"
using u32=uint32_t;
const int MAXE=84,SFX_OVER=0,MUS_BATTLE=0;
struct Player{float x,y,hp=100,maxHp=100,invuln;};
struct Ctx{Player p;bool dead,adead;int target;};
struct Enemy{bool on,eterna,ecore,moving;int di,ephase,coreSlot;float x,y,hp,maxHp,ecase,ecast,r,xp,kx,ky;};
struct Def{int di=0;float hp=0;};
Ctx gC[2],*gCur=&gC[0];int gNP=2;
#define P (gCur->p)
struct Sc{Ctx* old;Sc(int i):old(gCur){gCur=&gC[i];}~Sc(){gCur=old;}};
Enemy gE[MAXE],sE[MAXE];int gP[8],sP[8],gF[8],sF[8],gS[8],gES[8],gH[8];
EternaState gEt{};float ARENA_H=320,gArenaX,gArenaY,gArenaT,gArenaEnd,gSavedX[2],gSavedY[2],gEternaFightT;
bool gArena,gArenaDead,gPortal,gHazTru;int gWx,gPS;const int PS_OVER=2;struct{bool on;}gLost;
int hits[2],warns;bool pads=false;bool hasItem(int id){return id==18&&pads;}
float distf(float a,float b,float c,float d){return hypotf(a-c,b-d);}float frange(float a,float b){return(a+b)/2;}
float segDist2(float ax,float ay,float bx,float by,float x,float y){float dx=bx-ax,dy=by-ay,t=fmaxf(0,fminf(1,((x-ax)*dx+(y-ay)*dy)/(dx*dx+dy*dy)));return powf(x-ax-t*dx,2)+powf(y-ay-t*dy,2);}
int spawnEnemy(const Def& d,float x,float y,bool,bool,int){for(int i=0;i<MAXE;i++)if(!gE[i].on){gE[i]={};gE[i].on=true;gE[i].di=d.di;gE[i].x=x;gE[i].y=y;gE[i].hp=gE[i].maxHp=d.hp;return i;}return-1;}
void hurtPlayer(float dmg,int,int,bool){hits[gCur-gC]++;P.hp-=dmg;}
void pcInvalidate(){}void musicPlay(int){}void sfxPlay(int){}const char* T(const char*s){return s;}void banner(const char*,float){}
void pushOut(float&,float&,int){}void fxRing(float,float,float,float,u32,float,int){}
void hazLine(float,float,float,float,float,float,float,u32){warns++;}void hazCircle(float,float,float,float,float,u32){warns++;}
void eshot(float,float,float,float,float,u32,int){}u32 rgbA(u32 c,int){return c;}
void circle(float,float,float,u32,float){}void ringDraw(float,float,float,float,u32,float){}void quadLine(float,float,float,float,float,u32,float){}
#include "../source/play_eterna.inc"
int main(){
 gC[0].p.x=20;gC[0].p.y=30;gC[1].dead=true;
 gE[0].on=gE[0].eterna=true;gE[0].hp=gE[0].maxHp=300;gE[0].ephase=1;
 gE[1].on=true;gE[1].hp=50;
 eternaBegin(0);assert(gArena&&gEt.active&&!gC[1].dead&&fabsf(gC[1].p.hp-30)<.001f);
 auto& e=gE[0];e.hp=200;eternaAI(e,.01f,0,1);assert(e.ephase==2);
 int cores=0;for(auto& c:gE)if(c.on&&c.ecore)cores++;assert(cores==4);
 assert(BossRules::phaseDamage(2,e.hp,e.maxHp,999,true)==0);
 for(auto& c:gE)if(c.ecore)c.on=false;e.hp=100;eternaAI(e,.01f,0,1);assert(e.ephase==3);
 e.hp=30;eternaAI(e,.01f,0,1);assert(e.ephase==4);
 eternaAI(e,8.1f,0,1);assert(e.ephase==6&&gEt.ns==2&&gEt.safeT>0);
 gC[0].p.x=gEt.sx[0];gC[0].p.y=gEt.sy[0];gC[1].p.x=gArenaX;gC[1].p.y=gArenaY;
 gEt.wallT=-1;eternaZones(2);assert(hits[0]==0&&hits[1]==1);
 e.ephase=3;e.hp=30;eternaAI(e,.01f,0,1);for(auto& c:gE)if(c.ecore)c.on=false;
 eternaAI(e,.01f,0,1);assert(e.ephase==5&&e.ecast==6);eternaAI(e,5,0,1);assert(e.ephase==5);eternaAI(e,2,0,1);assert(e.ephase==6);
 gEt.castN=1;eternaCast(e,0);int pools=0;for(auto p:gEt.pool)if(p.life>0)pools++;assert(pools==4);
 eternaExit();assert(!gArena&&!gEt.active&&gE[1].on&&!gE[0].on);assert(gC[0].p.x==20&&gC[0].p.y==30);
}
