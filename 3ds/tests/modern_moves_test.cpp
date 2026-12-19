#include <cassert>
#include <cmath>
#include <algorithm>
#include <cstring>
using u32=unsigned;
#include "../include/gamedata.h"
constexpr int MAXE=4,MAXF=4,FD_MODERN=14,SFX_HIT=1,SFX_SHOOT=2;
struct Player{float x=0,y=0,aim=0,hp=50,maxHp=100,invuln=0,slowT=0,buffDef=0,buffDefT=0,buffAtk=0,buffAtkT=0;float gainAmt[6]={},gainT[6]={};};
struct Enemy{bool on=false;int id=0;float x=0,y=0,r=8,slow=0,slowT=0,shredT=0;};
struct MoveInst{int id;float v[NK_];};
struct Field{bool on;int mid,i,type;float v[NK_],x,y,dmg,r,ca,sa,a,life,next,t;};
Player P;Enemy gE[MAXE];MoveInst gMoves[4];Field fields[MAXF];int gTarget=-1,hits=0;float lastDamage=0,wall=10000;

float atkBase(const MoveDef&){return 1;} float distf(float a,float b,float c,float d){return std::hypot(a-c,b-d);}
void fxArc(float,float,float,float,float,u32,float){} void fxRing(float,float,float,float,u32,float,int){}
void fxBurst(float,float,u32,int,float){} void sfxPlay(int){} void breakProps(float,float,float,float){}
void pushOut(float& x,float&,float){if(x < -wall)x=-wall;}
void hitMove(Enemy&,float dmg,int,int,const float*,float,float,int){hits++;lastDamage=dmg;}
void blastAt(Field& f,float,float k){hits++;lastDamage=f.dmg*k;}
void healPlayer(float h){P.hp=std::min(P.maxHp,P.hp+h);}
Field* newField(int,const MoveInst& m,float x,float y){for(auto&f:fields)if(!f.on){f={};f.on=true;f.mid=m.id;f.type=MOVES[m.id].type;f.x=x;f.y=y;memcpy(f.v,m.v,sizeof f.v);return &f;}return nullptr;}
#include "../source/play_moves.inc"
int moveOf(int kind){for(int i=0;i<NMOVES;i++)if(MOVES[i].kind==kind)return i;assert(false);return -1;}
void setup(int kind){P=Player();memset(fields,0,sizeof fields);memset(gE,0,sizeof gE);hits=0;lastDamage=0;gTarget=0;gE[0].on=true;gE[0].id=7;gE[0].x=40;gE[0].r=8;gMoves[0].id=moveOf(kind);memcpy(gMoves[0].v,MOVES[gMoves[0].id].v,sizeof gMoves[0].v);gMoves[0].v[K_DMG]=MOVES[gMoves[0].id].cat==2?0:10;gMoves[0].v[K_RADIUS]=70;}
int main(){
 setup(MK_HAMMER);assert(modernCast(0));assert(hits==0);gE[0].x=200;fields[0].t=fields[0].life;modernFieldStep(fields[0],.1f);assert(!fields[0].on&&hits==1&&fields[0].x==40);
 setup(MK_DIVE);assert(modernCast(0));assert(P.invuln>=fields[0].life);P.x=25;fields[0].t=fields[0].life;modernFieldStep(fields[0],.1f);assert(hits==1&&fields[0].x==25);
 setup(MK_COUNTER);assert(modernCast(0));fields[0].a=100;fields[0].t=fields[0].life;modernFieldStep(fields[0],.1f);assert(lastDamage==40);
 setup(MK_MARK);assert(modernCast(0));gE[0].x=60;modernFieldStep(fields[0],.1f);assert(fields[0].x==60&&hits==0);
 setup(MK_GEYSER);assert(modernCast(0));fields[0].t=.5f;modernFieldStep(fields[0],1);assert(hits==1);fields[0].t=fields[0].life;modernFieldStep(fields[0],1);assert(!fields[0].on);
 setup(MK_HITRUN);wall=12;assert(modernCast(0));assert(hits==1&&P.x>=-12);
 return 0;
}
