#pragma once
#include <cmath>
namespace CombatBalance {
inline float ramp(unsigned n,float step,float cap){return 1+fminf((float)n,fmaxf(0,cap))*fmaxf(0,step);}
inline float defeatist(float fraction){return fraction<.5f?.75f:1.15f;}
inline float moxie(float previous,float step){return fminf(.15f,previous+fmaxf(0,step));}
inline bool pinch(int attackType,int ownType,float fraction){return attackType==ownType&&fraction<1.f/3;}
}
