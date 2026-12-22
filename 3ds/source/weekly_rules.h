#pragma once
#include <cstdint>
#include <cstdio>
namespace WeeklyRules {
struct Random{uint32_t state;double next(){state+=0x6d2b79f5u;uint32_t t=state;t=(t^(t>>15))*(t|1);t^=t+(t^(t>>7))*(t|61);return double((t^(t>>14)))/4294967296.0;}};
inline uint32_t hash(const char* s){uint32_t n=0x811c9dc5;while(*s){n^=(unsigned char)*s++;n*=0x1000193;}return n;}
struct Config{uint32_t week=0,seed=0;int species=-1,condition=0,type=-1;bool noItems=false;};
// Conditions: rain,sun,fog,snow,sand,fast,glass,noheal,night,mono.
inline Config select(uint32_t week,int candidates){char s[64];snprintf(s,sizeof s,"pokekatens-desafio-w%04u-%02u",week/100,week%100);Random rng{hash(s)};Config c;c.week=week;c.species=candidates?int(rng.next()*candidates):-1;
 if(week<202647){const int old[]={0,1,10,5,6};c.condition=old[int(rng.next()*5)];c.noItems=c.condition==10;c.seed=uint32_t(rng.next()*1000000);return c;}
 double pick=rng.next()*9.5;c.condition=pick<9?int(pick):9;c.seed=uint32_t(rng.next()*1000000);c.noItems=rng.next()<1.0/3;c.type=c.condition==9?int(rng.next()*18):-1;if(c.type==3)c.type=4;else if(c.type==4)c.type=3;return c;}

inline int weather(int c){const int w[5]={2,1,5,4,3};return c<5?w[c]:0;}
}
