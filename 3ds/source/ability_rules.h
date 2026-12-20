#pragma once
#include <cmath>
namespace AbilityRules {
inline float critical(const AbilE& a){for(int i=0;i<a.nt;i++)if(a.t[i].op==AO_CRITMUL)return a.t[i].k;return 1.5f;}
inline float incoming(const AbilE& a,int type,int category,float healthFraction,float effectiveness){float k=1;for(int i=0;i<a.nt;i++){const AbTerm& t=a.t[i];switch(t.op){
case AO_IN_ALL:k*=t.k;break;
case AO_IN_CAT:if(category==t.a)k*=t.k;break;
case AO_IN_TYPE:if(type>=0&&type==t.a)k*=t.k;break;
case AO_IN_FULL:if(healthFraction>=.95f)k*=t.k;break;
case AO_IN_SE:if(type>=0&&effectiveness>1)k*=t.k;break;
case AO_IN_WONDER:if(type>=0)k*=effectiveness>1?1.5f:.35f;break;
default:break;}}return k;}
inline float dodge(const AbilE& a,int weather){float n=0;for(int i=0;i<a.nt;i++)if(a.t[i].op==AO_DODGE||(a.t[i].op==AO_DODGE_WX&&a.t[i].a==weather))n=fmaxf(n,a.t[i].k);return n;}
inline bool absorbs(const AbilE& a,int type){if(type<0)return false;for(int i=0;i<a.nt;i++)if(a.t[i].op==AO_ABSORB&&a.t[i].a==type)return true;return false;}
inline bool sturdy(const AbilE& a){for(int i=0;i<a.nt;i++)if(a.t[i].op==AO_STURDY)return true;return false;}
}
