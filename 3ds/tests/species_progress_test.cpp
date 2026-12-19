#include "../source/species_progress.h"
#include "../include/species_evos.h"
#include <cassert>
using namespace SpeciesProgress;
int children(int id,int16_t* out,int cap){int n=0;for(auto e:SPECIES_EVOS)if(e.from==id&&n<cap)out[n++]=e.to;return n;}
int parent(int id){for(auto e:SPECIES_EVOS)if(e.to==id)return e.from;return 0;}
State start(int id){State s{};int root=id;for(int i=0;i<5&&parent(root);i++)root=parent(root);s.nstat=1;s.stat[0]=root;int16_t q[8];s.solo=root==id&&!children(id,q,8);return s;}
int main(){
 auto s=start(4);assert(next(s,4,19,children,parent).kind==Plan::None);
 auto p=next(s,4,20,children,parent);assert(p.kind==Plan::Choice&&p.n==1&&p.ids[0]==5&&!p.half);
 advance(s,p);p=next(s,4,40,children,parent);assert(p.kind==Plan::Choice&&p.ids[0]==6); // kept Charmander: still gains Charizard's stats
 s=start(6);p=next(s,6,20,children,parent);assert(p.kind==Plan::Automatic&&p.ids[0]==5);advance(s,p);p=next(s,6,40,children,parent);assert(p.kind==Plan::Automatic&&p.ids[0]==6);
 s=start(58);p=next(s,58,20,children,parent);assert(p.half);advance(s,p,59);p=next(s,59,40,children,parent);assert(p.kind==Plan::Automatic&&p.ids[0]==59&&!p.half);
 s=start(133);p=next(s,133,20,children,parent);assert(p.n==8&&p.half);advance(s,p);p=next(s,133,40,children,parent);assert(p.kind==Plan::Choice&&p.n==8&&!p.half);
 s=start(150);p=next(s,150,20,children,parent);assert(p.kind==Plan::Solo&&p.scale==.82f);advance(s,p);p=next(s,150,40,children,parent);assert(p.scale==1);advance(s,p);assert(next(s,150,100,children,parent).kind==Plan::None);
 int16_t q[8];int n=children(52,q,8);assert(n==1&&q[0]==53); // Kanto Meowth cannot become Perrserker
 n=children(1036,q,8);assert(n==1&&q[0]==863);n=children(1063,q,8);assert(n==1&&q[0]==980);
 n=children(25,q,8);assert(n==2);assert(parent(1027)==1026);
}
