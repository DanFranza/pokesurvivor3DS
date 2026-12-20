#pragma once
namespace PowerRules {
inline float tera(int chosen,int move,int first,int second){return chosen==18?1.3f:chosen!=move?1.f:(chosen==first||chosen==second?1.8f:1.5f);}
inline bool validType(int type,bool astral){return type>=0&&type<(astral?19:18);}
}
