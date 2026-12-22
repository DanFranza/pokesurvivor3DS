#pragma once
#include <cmath>
namespace ChaseObstacles {
enum Kind{Gift,Snowball,Icicle,Press,Crack,Voltorb};
struct Obstacle{bool on=false,returned=false;int kind=0;float x=0,y=0,vx=0,vy=0,time=0,life=0,warn=0,radius=0;};
inline bool armed(const Obstacle& o){return o.on&&o.time>=o.warn;}
inline bool touching(const Obstacle& o,float x,float y,float radius){return armed(o)&&hypotf(o.x-x,o.y-y)<=o.radius+radius;}
inline void step(Obstacle& o,float dt){if(!o.on||!std::isfinite(dt)||dt<=0)return;float before=o.time;o.time+=dt;float moving=o.time>o.warn?fminf(dt,o.time-o.warn):0;o.x+=o.vx*moving;o.y+=o.vy*moving;if(o.time>=o.life)o.on=false;}
inline int kindFor(int stage,unsigned roll){const int kinds[6][3]={{Gift,Voltorb,Gift},{Snowball,Crack,Icicle},{Icicle,Gift,Voltorb},{Press,Voltorb,Gift},{Icicle,Snowball,Crack},{Voltorb,Press,Gift}};return kinds[stage<0?0:stage>5?5:stage][roll%3];}
}
