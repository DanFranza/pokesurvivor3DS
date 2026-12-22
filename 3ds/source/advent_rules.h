#pragma once
#include <cstdint>
namespace AdventRules {
enum State{Locked,Today,CatchUp,Claimed,Missed};
inline int rarity(int day){static const int days[25]={0,1,1,2,1,3,4,1,2,3,1,2,3,4,2,5,1,3,2,4,3,5,2,4,5};return day>=1&&day<=24?days[day]-1:-1;}
inline State state(int day,int today,int first,uint32_t claimed,bool active){
    if(day<1||day>24)return Locked;if(claimed&(1u<<(day-1)))return Claimed;
    if(!active)return Locked;if(day==today&&today<=24)return Today;
    if(day<today)return today<=24&&day<first?CatchUp:Missed;
    return Locked;
}
}
