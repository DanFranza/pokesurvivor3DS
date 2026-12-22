#include <cassert>
#include <cstring>
#include <cstdio>
#include <cstdint>
#define DEX_N 1082
#define NTM 250
using u8=uint8_t;using u16=uint16_t;using u32=uint32_t;using u64=uint64_t;
#include "../source/save_schema.h"
#include "../include/cosmetics.h"
#include "../include/progress_rewards.h"
#include "../include/progress_species.h"
#include "../source/reward_box_rules.h"
Save gSave{};int DEX_NUM[DEX_N];struct {bool leg;}DEX[DEX_N];
enum{SB_BOSS,SB_RIFT,SB_EVO,SB_MIS,SB_PULLS,SB_JUDGE};
bool ro=false,ok=true;bool saveReadOnly(){return ro;}bool saveLastWriteOK(){return ok;}void saveWrite(){}bool sprHas(int){return true;}const char* T(const char* x){return x;}const char* pname(int){return "Test";}
#include "../source/progression_rewards.inc"
int SKIN_BASE[3]={94,25,197};bool winterOn(){return false;}int dexIndexOf(int d){for(int i=0;i<DEX_N;i++)if(DEX_NUM[i]==d)return i;return -1;}int cosmeticSprite(int,int,int=-1);
#include "../source/cosmetics.inc"
int day=20261222;int shopDate(){return day;}
#include "../source/tm_refresh.inc"
int main(){
 for(int i=0;i<DEX_N;i++)DEX_NUM[i]=i+1;
 assert(!progressionDone("own10"));for(int i=0;i<10;i++)gSave.owned[i]=1;assert(progressionDone("own10"));
 int frame=-1;for(int i=0;i<NFRAME;i++)if(!strcmp(COS_FRAMES[i].achievement,"own10"))frame=i;assert(frame>=0&&cosmeticOwned(2,frame));gSave.masteryFrame=1;assert(cosmeticEquip(2,frame)&&gSave.cosmeticFrame==frame+1&&!gSave.masteryFrame);
 assert(!progressionDone("legAll"));DEX[1].leg=true;gSave.legends[1]=1;assert(progressionDone("legAll"));
 gSave.seenSpecies[16]=1ull<<57;assert(progressionValue("seen")==1);
 gSave.heldBag[23]=1;gSave.foundHeldItems=1u<<22;gSave.items[0]=1;assert(progressionValue("itemsFound")==3);
 assert(!progressionEquipMastery(0,1));gSave.mastery[0]=25000;assert(progressionEquipMastery(0,1)&&*progressionTitle());
 gSave.mastery[0]=50000;gSave.masteryFrame=0;gSave.cosmeticFrame=7;ok=false;assert(!progressionEquipMastery(0,2)&&gSave.cosmeticFrame==7&&!gSave.masteryFrame);ok=true;assert(progressionEquipMastery(0,2)&&gSave.masteryFrame==1&&!gSave.cosmeticFrame);
 gSave.mastery[0]=100000;assert(progressionEquipMastery(0,3)&&(gSave.masteryAuraOff[0]&1));assert(progressionEquipMastery(0,3)&&!(gSave.masteryAuraOff[0]&1));
 assert(!progressionEquipTitle(-1)&&!progressionEquipTitle(NPROGREWARD+DEX_N+1));
 gSave.coins=200000;ok=false;assert(!shopRefreshTms()&&gSave.coins==200000&&shopTmRefreshes()==0);ok=true;
 for(int i=1;i<=3;i++){assert(shopRefreshTms());assert(shopTmRefreshes()==i&&gSave.coins==200000-50000*i);}assert(!shopRefreshTms());
 day++;assert(shopTmRefreshes()==0&&shopRefreshTms()&&gSave.coins==0);assert(!shopRefreshTms());ro=true;gSave.coins=100000;assert(!shopRefreshTms());
}
