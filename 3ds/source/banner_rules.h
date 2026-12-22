#pragma once
namespace BannerRules {
inline bool contains(int first,int second,int generation,int banner){return banner==10?(first==13||second==13):banner==11?(first==5||second==5):generation==banner;}
inline float shiny(float base,bool charm,int banner){return base*(banner==11?3:banner==10||charm?2:1);}
template<typename Save> inline int& pity(Save& save,int banner){return banner>=10?save.seasonalPity[banner-10]:save.pity[banner];}
}
