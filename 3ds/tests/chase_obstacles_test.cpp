#include "../source/chase_obstacles.h"
#include <cassert>
int main(){using namespace ChaseObstacles;Obstacle o;o.on=true;o.warn=1;o.life=3;o.vy=100;o.radius=10;step(o,.5f);assert(o.y==0&&!armed(o));step(o,1);assert(o.y==50&&armed(o));assert(touching(o,0,50,7));step(o,2);assert(!o.on);for(int stage=0;stage<6;stage++)for(int n=0;n<3;n++)assert(kindFor(stage,n)>=Gift&&kindFor(stage,n)<=Voltorb);}
