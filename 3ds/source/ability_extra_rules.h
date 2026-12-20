#pragma once
#include <cstring>
namespace AbilityExtra {
inline bool named(const char* id,const char* words){const char* start=words;for(const char* p=words;;p++)if(*p=='|'||!*p){char part[32];unsigned n=p-start;if(n<sizeof part){memcpy(part,start,n);part[n]=0;if(strstr(id,part))return true;}if(!*p)return false;start=p+1;}}
inline float outgoing(int ext,const MoveDef& m,const char* id,float hp,float elapsed,bool slowed,bool held,bool angry,int mood,bool sharesType,float effectiveness,bool ghost){
 switch(ext){
 case AX_TECHNICIAN:return m.v[K_DMG]<=12?1.35f:1;
 case AX_SHEER_FORCE:return m.v[K_BURN]||m.v[K_POISON]||m.v[K_SLOW]||m.v[K_KNOCK]?1.25f:1;
 case AX_IRON_FIST:return named(id,"punch")?1.25f:1;
 case AX_STRONG_JAW:return named(id,"bite|fang|crunch|jaw")?1.3f:1;
 case AX_MEGA_LAUNCHER:return named(id,"pulse|aura-sphere")?1.3f:1;
 case AX_SHARPNESS:return named(id,"cut|slash|blade|razor|scissor|sword")?1.3f:1;
 case AX_PUNK_ROCK:return named(id,"voice|buzz|boom|noise|sing|echo|uproar|snarl")?1.3f:1;
 case AX_TINTED_LENS:return effectiveness>0&&effectiveness<1?1/effectiveness:1;
 case AX_SCRAPPY:return ghost&&(m.type==0||m.type==6)?1/fmaxf(.3f,effectiveness):1;
 case AX_SLOW_START:return elapsed<60?.6f:1;
 case AX_ZEN_MODE:return hp<.5f&&m.cat==1?1.3f:1;
 case AX_STANCE_CHANGE:return ((int)(elapsed/8)%2)==0?1.2f:1;
 case AX_RIVALRY:return sharesType?1.15f:1;
 case AX_DEFIANT:return slowed&&m.cat==0?1.2f:1;
 case AX_COMPETITIVE:return slowed&&m.cat==1?1.2f:1;
 case AX_KLUTZ:return held?1:1.12f;
 case AX_ANGER_POINT:return angry?1.25f:1;
 case AX_MOODY:return mood==(m.cat==1?1:0)?1.1f:1;
 case AX_SKILL_LINK:return m.v[K_COUNT]>2||m.v[K_BOUNCE]>0?1.25f:1;
 default:return 1;}
}
inline float speed(int ext,float elapsed,bool slow,bool held,int mood){switch(ext){case AX_SPEED_BOOST:return 1+fminf(.3f,floorf(elapsed/10)*.015f);case AX_SLOW_START:return elapsed<60?.8f:1;case AX_UNBURDEN:return held?1:1.15f;case AX_CONTRARY:return slow?2.4f:1;case AX_QUICK_FEET:return slow?2.5f:1;case AX_MOODY:return mood==2?1.1f:1;default:return 1;}}
}
