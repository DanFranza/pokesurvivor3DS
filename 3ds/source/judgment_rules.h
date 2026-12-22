#pragma once
#include <cmath>
namespace JudgmentRules {
inline int spokes(int lane,float time,float cx,float cy,float* x,float* y) {
 const float at=lane==2?540:lane?420:300;if(time<at)return 0;
 const int groups[3][5]={{3,2,3,1,2},{2,1,2,1,0},{2,2,2,2,0}};const float weight[5]={1,1.3f,.85f,1.15f,.95f};
 int ng=lane?4:5,n=0;float r=(lane==2?23:lane?12:19)*32.f,inner=0,ws=0;
 for(int i=0;i<ng;i++){inner+=(groups[lane][i]-1)*120;ws+=weight[i];}
 float pos=0,rot=(lane?-200.f:230.f)/r*(time-at),free=r*6.283185f-inner;
 for(int i=0;i<ng;i++) {
  for(int j=0;j<groups[lane][i];j++){float a=pos/r+rot;x[n]=cx+cosf(a)*r;y[n++]=cy+sinf(a)*r;if(j<groups[lane][i]-1)pos+=120;}
  pos+=free*weight[i]/ws;
 }
 return n;
}
inline int attacks(float seconds){return 3+(seconds>=30)+(seconds>=60)+(seconds>=90)+(seconds>=120)+(seconds>=150);}
}
