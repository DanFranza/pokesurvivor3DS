#pragma once
#include <cmath>
namespace BossRules {
inline float cloudRadius(float wallTime) { return (13.5f-4.5f*std::fmin(1.f,std::fmax(0.f,wallTime)/20))*32; }
inline int barrier(float wallTime) {
 if(wallTime<2)return 0;float k=std::fmod(wallTime-2,5.f);return k<3.4f?1:k>4.3f?-1:0;
}
inline float phaseDamage(int phase,float hp,float maxHp,float dmg,bool cores) {
 if((phase==2||phase==4)&&cores)return 0;
 float floor=phase==1?maxHp*2/3:phase==2?maxHp/3:phase==3?maxHp*.1f:0;
 if(phase==4)return 0;
 return std::fmin(dmg*(phase==5?1.5f:1),std::fmax(0.f,hp-floor));
}
inline bool safe(float x,float y,const float* sx,const float* sy,int n,float r) {
 for(int i=0;i<n;i++)if((x-sx[i])*(x-sx[i])+(y-sy[i])*(y-sy[i])<=r*r)return true;return false;
}
}

struct EternaState {
 bool active,won;float oldHalf,exitT,wallT,touchT,pullT,safeT,safePct;
 int ns,castN,poolNext;float sx[3],sy[3];
 struct Pool {float x,y,life,wait,tick;} pool[12];
};
