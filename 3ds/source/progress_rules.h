#pragma once
#include <cmath>
#include <cstdint>
namespace ProgressRules {
inline uint32_t add(uint32_t a,uint32_t b){return UINT32_MAX-a<b?UINT32_MAX:a+b;}
inline uint32_t mastery(int kills,float secs) {
 if(kills<0)kills=0;if(!std::isfinite(secs)||secs<0)secs=0;secs=std::fmin(2400.f,secs);
 return uint32_t(std::floor(double(kills)/6+double(secs)/60*25));
}
inline int tier(uint32_t p){return(p>=10000)+(p>=25000)+(p>=50000)+(p>=100000);}
}
