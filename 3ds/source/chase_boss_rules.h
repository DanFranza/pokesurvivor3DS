#pragma once
#include <cmath>
namespace ChaseBoss {
enum Attack { Idle=-1,Slam,Volley,Gifts,Iceball,Yawn,Raid,Roll };
// Served official Santa Snorlax AI: phase 1 deliberately weights Slam and Gifts twice.
static const Attack pool[3][7]={{Slam,Volley,Gifts,Slam,Gifts,Idle,Idle},{Slam,Iceball,Yawn,Volley,Raid,Gifts,Idle},{Roll,Slam,Iceball,Yawn,Volley,Raid,Gifts}};
static const int counts[3]={5,6,7};
inline Attack choose(int phase,Attack last,unsigned roll){phase=phase<0?0:phase>2?2:phase;Attack options[7];int n=0;for(int i=0;i<counts[phase];i++)if(pool[phase][i]!=last)options[n++]=pool[phase][i];return options[roll%n];}
inline bool sector(float dx,float dy,float angle,float radius=136,float half=.9f){float d=hypotf(dx,dy);return d<=radius+5&&(d<30||fabsf(atan2f(sinf(atan2f(dy,dx)-angle),cosf(atan2f(dy,dx)-angle)))<half+5/fmaxf(1,d));}
struct State {
 Attack attack=Idle,last=Idle;int phase=0,rolls=0,rests=0;float cd=2.2f,t=0,sleep=0,sleepDamage=0,recover=0,fromX=0,fromY=0,targetX=0,targetY=0,angle=0,rollT=0,clawCd=2.5f,rollerCd=6,touchCd=0;bool landed=false,rollHit=false;
 void reset(){*this=State{};}
 void setPhase(int p){phase=p;attack=Idle;sleep=recover=0;cd=1.2f;landed=false;}
 void begin(Attack a){attack=last=a;t=0;landed=false;rolls=a==Roll?3:0;rollT=0;rollHit=false;}
 void finish(float delay){attack=Idle;cd=delay;}
 bool shouldRest(float hp,float maxHp)const{return phase==2&&(rests==0||(rests==1&&hp<maxHp*.15f));}
 void rest(){rests++;sleep=6.5f;sleepDamage=0;attack=Idle;}
 bool damaged(float amount,float maxHp){if(sleep<=0)return false;sleepDamage+=fmaxf(0,amount);if(sleepDamage<=maxHp*.05f)return false;sleep=0;recover=2.6f;return true;}
 float heal(float hp,float maxHp,float dt)const{return fminf(maxHp*(phase==2?.34f:1),hp+.011f*maxHp*dt);}
 float damageMultiplier()const{return sleep>0?1.6f:1;}
};
}
