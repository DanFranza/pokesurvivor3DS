#pragma once
namespace CasinoRules {
constexpr int bets[3]={1000,5000,10000},weights[6]={7,5,4,2,2,6},pay3[6]={3,5,8,12,18,20},odds[4]={2,3,5,10},runners[4]={53,19,23,109};
constexpr float multipliers[7]={1.1f,1.5f,2,3,5,10,20};
inline int symbol(unsigned roll){int n=roll%26;for(int i=0;i<6;i++){n-=weights[i];if(n<0)return i;}return 0;}
inline int payout(int a,int b,int c){return a==b&&b==c?pay3[a]:a==b||b==c||a==c?1:0;}
inline int race(float unit){const float total=1.f/2+1.f/3+1.f/5+1.f/10;float n=unit*total;for(int i=0;i<4;i++){n-=1.f/odds[i];if(n<0)return i;}return 3;}
inline int cash(int bet,int safe){return safe>=1&&safe<=7?(int)(bet*multipliers[safe-1]):0;}
inline bool trapHit(float x){return x>=284&&x<=316;}
}
