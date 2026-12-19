#pragma once
#include <cstdint>

// Run-only evolution state. Species IDs remain those of the published 3DS dex.
// A kept appearance advances its statistical line just like an evolved appearance.
namespace SpeciesProgress {
struct State {
    uint8_t stage, nstat, nHalf;
    int16_t stat[8], half[8];
    bool solo;
};
struct Plan {
    enum Kind { None, Solo, Automatic, Choice } kind;
    int16_t ids[8]; uint8_t n;
    bool half;
    float scale;
};
template<class Next, class Prev>
Plan next(const State& st, int species, int level, Next children, Prev parent) {
    Plan p{};
    if (st.stage >= 2 || level < (st.stage + 1) * 20) return p;
    if (st.solo) { p.kind=Plan::Solo; p.ids[0]=species; p.n=1; p.scale=st.stage ? 1.f : .82f; return p; }
    if (st.nHalf) {
        bool same=false; for (int i=0;i<st.nHalf;i++) if(st.half[i]==species)same=true;
        p.kind=same?Plan::Automatic:Plan::Choice; p.n=st.nHalf;
        for(int i=0;i<p.n;i++)p.ids[i]=st.half[i];
        p.scale=1; return p;
    }
    int16_t line[6]={int16_t(species)}; int n=1;
    for(int id=parent(species);id && n<6;id=parent(id)) {
        bool cycle=false;for(int i=0;i<n;i++)if(line[i]==id)cycle=true;
        if(cycle)break;
        for(int i=n;i>0;i--)line[i]=line[i-1]; line[0]=id; n++;
    }
    int k=st.stage+1;
    if(k<n) {
        p.kind=Plan::Automatic;p.n=1;p.ids[0]=line[k];p.scale=1;
        int16_t scratch[8];p.half=k==1&&n==2&&children(line[1],scratch,8)==0;
        return p;
    }
    for(int i=0;i<st.nstat;i++) {
        int16_t ns[8];int count=children(st.stat[i],ns,8);
        for(int j=0;j<count&&p.n<8;j++) {
            bool seen=false;for(int q=0;q<p.n;q++)if(p.ids[q]==ns[j])seen=true;
            if(!seen)p.ids[p.n++]=ns[j];
        }
    }
    if(!p.n)return p;
    p.kind=Plan::Choice;p.scale=1;p.half=k==1;
    for(int i=0;i<p.n;i++){int16_t scratch[8];if(children(p.ids[i],scratch,8))p.half=false;}
    return p;
}
inline void advance(State& s, const Plan& p, int chosen=0) {
    s.stage++;
    s.nstat=chosen?1:p.n;
    for(int i=0;i<s.nstat;i++)s.stat[i]=chosen?chosen:p.ids[i];
    s.nHalf=p.half?s.nstat:0;
    for(int i=0;i<s.nHalf;i++)s.half[i]=s.stat[i];
}
}
