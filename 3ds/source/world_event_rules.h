#pragma once
#include <cmath>
namespace WorldEventRules {
// Fixed storage is deliberately bounded for Old 3DS. Exhaustion disables new
// altars rather than forgetting a consumed altar and allowing it to respawn.
struct Ledger {
 struct Cell { int x,y; bool used; }; Cell cells[128]{}; unsigned count=0;
 bool consumed(int x,int y) const { for(unsigned i=0;i<count;i++)if(cells[i].x==x&&cells[i].y==y)return cells[i].used;return count==128; }
 bool consume(int x,int y){for(unsigned i=0;i<count;i++)if(cells[i].x==x&&cells[i].y==y){bool fresh=!cells[i].used;cells[i].used=true;return fresh;}if(count==128)return false;cells[count++]={x,y,true};return true;}
};
struct SpringStep { float charge,healing; };
inline SpringStep spring(float charge,float dt,bool occupied,bool injured,bool nearby,float maxHp){
 dt=fmaxf(0,dt);charge=fmaxf(0,fminf(1,charge));
 if(occupied&&injured){float used=fminf(charge,dt/6.f);return {charge-used,used*6.f*.14f*fmaxf(0,maxHp)};}
 return {nearby?fminf(1,charge+dt/20.f):charge,0};
}
}
