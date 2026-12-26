#pragma once
#include <cmath>
namespace ChaseObstacles {
enum Kind{Gift,Snowball,Icicle,Press,Crack,Voltorb,Wall,Ice,Iceball,YawnCloud,Raid,Roller,Claw,SlamTarget};
struct Obstacle{bool on=false,returned=false;int kind=0;float x=0,y=0,vx=0,vy=0,time=0,life=0,warn=0,radius=0,pct=0,angle=0,inside=0,cd=0,drop=0;bool hit=false;};
inline bool armed(const Obstacle& o){return o.on&&o.time>=o.warn;}
inline bool touching(const Obstacle& o,float x,float y,float radius){return armed(o)&&hypotf(o.x-x,o.y-y)<=o.radius+radius;}
inline void step(Obstacle& o,float dt){if(!o.on||!std::isfinite(dt)||dt<=0)return;o.time+=dt;float moving=o.time>o.warn?fminf(dt,o.time-o.warn):0;o.x+=o.vx*moving;o.y+=o.vy*moving;if(o.time>=o.life)o.on=false;}
enum Pattern{ThrowGift,ThrowVolt,Cane,ThrowBall,ThrowCrack,ThrowIce,IceWall,ThrowIcicle,Hide,ThrowPress,Machine,Avalanche};
struct Throw{int pattern;float seconds;int count;};
static const Throw patterns[6][4]={
 {{ThrowGift,4,2},{ThrowVolt,6.5f,1},{Cane,12,1},{0,0,0}},
 {{ThrowBall,4.6f,1},{ThrowCrack,4.2f,2},{ThrowIce,7,1},{IceWall,11,1}},
 {{ThrowGift,3.6f,2},{ThrowIcicle,4.4f,1},{ThrowVolt,6.5f,1},{Hide,24,1}},
 {{ThrowGift,3.8f,2},{ThrowPress,3.3f,1},{Machine,6,1},{0,0,0}},
 {{ThrowIcicle,3.2f,2},{Avalanche,9,1},{IceWall,12,1},{0,0,0}},
 {{ThrowGift,3.8f,2},{ThrowVolt,6.5f,1},{ThrowPress,7,1},{ThrowIcicle,9,1}}};
inline int kindFor(int stage,unsigned roll){const int kinds[6][3]={{Gift,Voltorb,Gift},{Snowball,Crack,Icicle},{Icicle,Gift,Voltorb},{Press,Voltorb,Gift},{Icicle,Snowball,Crack},{Voltorb,Press,Gift}};return kinds[stage<0?0:stage>5?5:stage][roll%3];}
}
