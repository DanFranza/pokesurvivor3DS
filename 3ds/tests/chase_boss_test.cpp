#include <cassert>
#include <cmath>
#include <cstdint>
#include "../source/chase_boss_rules.h"
#include "../source/chase_obstacles.h"
#include "../source/seasonal_chase_rules.h"
struct Player{float x=0,y=0,vx=0,vy=0,hp=100,maxHp=100,invuln=0;}P;
struct Enemy{float x=0,y=-80,r=24,hp=100;int di=0,dir=0;bool moving=false;};
ChaseBoss::State gChaseBoss;SeasonalChase::State gChase;float gChasePhasePause=0,gChaseJump=0,gTime=0,gChaseWave=0,gChaseWaveMax=0,gChaseWaveSpeed=0,gChaseWavePct=0;
ChaseObstacles::Obstacle hazardPool[24];unsigned randomState=1;constexpr int SFX_BOSS=1;
float clampf(float x,float lo,float hi){return fmaxf(lo,fminf(hi,x));}float distf(float a,float b,float c,float d){return hypotf(a-c,b-d);}unsigned rnd(){return randomState=randomState*1664525u+1013904223u;}float frange(float a,float b){return a+(b-a)*float(rnd()%10000)/10000;}
const char*T(const char*s){return s;}void banner(const char*,float){}void sprLoad(int){}void shake(float){}void sfxPlay(int){}void hurtPlayer(float dmg,int,int,bool){if(P.invuln<=0){P.hp-=dmg;P.invuln=.5f;}}
ChaseObstacles::Obstacle* chaseObstacleAdd(int kind,float x,float y,float warn,float life,float radius,float vx=0,float vy=0){for(auto&o:hazardPool)if(!o.on){o={};o.on=true;o.kind=kind;o.x=x;o.y=y;o.warn=warn;o.life=life;o.radius=radius;o.vx=vx;o.vy=vy;return &o;}return nullptr;}
#include "../source/play_chase_boss.inc"
void clear(){for(auto&o:hazardPool)o={};}
int active(){int n=0;for(auto&o:hazardPool)n+=o.on;return n;}
int main(){using namespace ChaseBoss;for(int p=0;p<3;p++)for(int last=-1;last<=Roll;last++)for(unsigned n=0;n<100;n++){Attack a=choose(p,Attack(last),n);assert(a!=last&&a>=Slam&&a<=Roll);if(p<2)assert(a!=Roll);if(p==0)assert(a==Slam||a==Gifts||a==Volley);}
 assert(sector(80,0,0)&&!sector(-80,0,0)&&!sector(200,0,0));State s;s.phase=2;assert(s.shouldRest(20,100));s.rest();assert(s.sleep==6.5f&&s.rests==1);assert(!s.damaged(5,100));assert(s.damaged(.01f,100)&&s.sleep==0&&s.recover==2.6f);assert(!s.shouldRest(20,100)&&s.shouldRest(14,100));assert(s.heal(33,100,10)==34);s.setPhase(1);assert(s.attack==Idle&&s.sleep==0);
 Enemy boss;gChase.begin();gChase.stage=5;gChase.resetStage();
 for(int phase=0;phase<3;phase++){gChaseBoss.phase=phase;clear();chaseBossRelease(boss,Volley);assert(active()==3+phase);clear();chaseBossRelease(boss,Gifts);assert(active()==6+2*phase);clear();chaseBossRelease(boss,Iceball);assert(active()==3+phase);for(auto&o:hazardPool)if(o.on){assert(o.kind==ChaseObstacles::Iceball&&o.life==6.5f&&o.pct==.1f);}clear();chaseBossRelease(boss,Yawn);assert(active()==3);clear();chaseBossRelease(boss,Raid);assert(active()==2+(phase>1));}
 clear();for(int i=0;i<20;i++)chaseBossRelease(boss,Gifts);assert(active()==24);
 gChaseBoss.reset();gChaseBoss.begin(Slam);gChaseBoss.fromY=-80;gChaseBoss.targetX=60;gChaseBoss.targetY=40;float lift=0;for(int i=0;i<45;i++){chaseBossStep(.05f,boss);lift=fmaxf(lift,gChaseJump);}assert(lift>160&&gChaseJump==0&&gChaseBoss.attack==Idle&&gChaseWaveMax==260);
 gChaseBoss.reset();gChaseBoss.phase=2;gChaseBoss.begin(Roll);gChaseBoss.angle=0;boss.x=0;boss.y=-80;for(int i=0;i<200&&gChaseBoss.attack!=Idle;i++)chaseBossStep(.05f,boss);assert(gChaseBoss.rolls==0&&gChaseBoss.attack==Idle&&gChaseBoss.recover>0);
 gChaseBoss.reset();gChaseBoss.phase=2;gChaseBoss.cd=0;gChaseBoss.clawCd=gChaseBoss.rollerCd=100;gChase.sack=gChase.maxSack*.2f;P={};boss.x=0;boss.y=-190;chaseBossStep(.1f,boss);assert(gChaseBoss.sleep==6.5f);for(int i=0;i<66;i++)chaseBossStep(.1f,boss);assert(gChase.sack>gChase.maxSack*.27f&&gChase.sack<=gChase.maxSack*.34f);
}
