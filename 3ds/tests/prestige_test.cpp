#include <cassert>
#include <cmath>
#include <cstring>
#include <cstdint>
#include "../include/prestige.h"
using u8=uint8_t;using u16=uint16_t;using u32=uint32_t;
const int DEX_N=3,NPERM=2;
struct Save{u32 seed=42;u8 prestige[3]{},owned[3]{1,1,1},extraUpg[3][4]{};u16 prestigeHave[3][3]{},prestigeTarget[3]{};}gSave;
struct{int max;}PERM[2]={{2},{3}};u8 upgrades[3][2];
int permLvOf(int d,int i){return upgrades[d][i];}void permSetLv(int d,int i,int v){upgrades[d][i]=v;}
bool writeOK=true;bool saveReadOnly(){return false;}void saveWrite(){}bool saveLastWriteOK(){return writeOK;}
struct RunStats{int kills=0,bosses=0,shinies=0;float time=0;bool won=false,died=false;};struct MissionRun{int rifts=0;};
#include "../source/progression.inc"
int main(){
 int t=prestigeTarget(0);assert(t>0&&t<DEX_N&&prestigeTarget(0)==t);
 RunStats r;r.kills=1200;r.time=360;MissionRun m;m.rifts=3;progressRun(0,r,m);
 assert(gSave.prestigeHave[0][0]==3&&gSave.prestigeHave[0][1]==1000&&gSave.prestigeHave[0][2]==0);
 progressRun(t,r,{});assert(gSave.prestigeHave[0][2]==1&&!prestigeReady(0));
 upgrades[0][0]=2;upgrades[0][1]=3;assert(prestigeReady(0));
 writeOK=false;assert(!prestigeClaim(0));assert(gSave.prestige[0]==0&&prestigeReady(0)&&upgrades[0][1]==3);
 writeOK=true;assert(prestigeClaim(0));assert(gSave.prestige[0]==1&&!upgrades[0][0]&&!upgrades[0][1]&&!gSave.prestigeHave[0][0]);
 gSave.prestige[0]=100;assert(!prestigeReady(0)&&!prestigeClaim(0));
}
