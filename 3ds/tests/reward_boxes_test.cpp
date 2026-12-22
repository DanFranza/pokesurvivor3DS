#include <cassert>
#include <cstring>
#include <cstdint>
#include "../source/reward_box_rules.h"
#include "../include/cosmetics.h"
#include "../source/progress_rules.h"
using u8=uint8_t;using u16=uint16_t;using u32=uint32_t;using u64=uint64_t;
const int DEX_N=19;int DEX_NUM[DEX_N]={361,363,613,1031,225,459,996,478,215,873,471,131,1032,144,378,646,896,998,1002};
struct Dex{int rarity;};Dex DEX[DEX_N]{};int REFUND[6]={0,15,30,60,120,300};
struct BoxResult{int from,rarity,kind,amount,mon,skin,cosmeticSkin;bool shiny,duplicate;};
struct Save{u64 cosmeticSkins[2]{};u32 seed=42,boxSeq=0;int coins=0,t1=0,t10=0;u16 boxes[5]{};u8 winterSkins=0,boxFrames=0,owned[DEX_N]{},shiny[DEX_N]{};}gSave;
bool writeOK=true,readOnly=false,assets=true;int writes=0;
bool saveReadOnly(){return readOnly;}bool saveLastWriteOK(){return writeOK;}void saveWrite(){writes++;}
int dexIndexOf(int d){for(int i=0;i<DEX_N;i++)if(DEX_NUM[i]==d)return i;return -1;}
bool sprHas(int){return assets;}bool sprHasShiny(int){return assets;}
#include "../source/reward_boxes.inc"
int main(){
 assert(RewardBoxes::balance(INT32_MAX,20000)==INT32_MAX&&RewardBoxes::balance(-20,5)==0);
 int counts[6]={};for(int n=0;n<420;n++)counts[RewardBoxes::drop(n)+1]++;
 int expected[6]={199,84,60,42,21,14};for(int i=0;i<6;i++)assert(counts[i]==expected[i]);
 for(int r=0;r<5;r++){
  int ups[5]={},skins=0;for(int roll=0;roll<100;roll++){ups[RewardBoxes::upgrade(r,roll)]++;skins+=RewardBoxes::skin(r,roll);}
  const int chances[5]={2,4,8,15,100};assert(ups[r]>=86&&skins==chances[r]);
  int kind[5]={};for(int n=0;n<100;n++){auto p=RewardBoxes::prize(r,n,0);assert(p.amount>0);kind[p.kind]++;}
  assert(kind[RewardBoxes::Coins]==40);
  assert(kind[RewardBoxes::Frame]==(r==3?10:0));
  assert(kind[RewardBoxes::Pokemon]==(r==3?10:20));
 }
 for(auto& d:DEX)d.rarity=3;
 BoxResult result;assert(!boxOpen(-1,result)&&!boxOpen(5,result)&&!boxOpen(0,result)&&!writes);
 for(int i=0;i<5;i++)gSave.boxes[i]=1000;
 readOnly=true;Save before=gSave;assert(!boxOpen(0,result)&&boxSeasonalDrop()==-1);assert(!memcmp(&before,&gSave,sizeof before));readOnly=false;
 // A failed save restores inventory, RNG, currencies, unlocks and Pokémon together.
 writeOK=false;for(int n=0;n<500;n++){gSave.seed=n;before=gSave;assert(!boxOpen(n%5,result));assert(!memcmp(&before,&gSave,sizeof before));}
 writeOK=true;
 int opened=0,skinAwards=0,mons=0;for(int n=0;n<2500;n++){gSave.seed=n;int r=n%5;auto count=boxCount(r);if(boxOpen(r,result)){assert(boxCount(r)==count-1&&result.rarity>=r&&result.rarity<5);opened++;skinAwards+=result.cosmeticSkin>0;mons+=result.mon>=0;}else assert(boxCount(r)==count);}
 assert(opened>2000&&skinAwards>200&&mons>100&&gSave.boxSeq>0&&gSave.winterSkins==63);
 // The complete model is deterministic and a missing asset cannot consume a box.
 assets=false;for(int n=0;n<100;n++){gSave.seed=n;before=gSave;if(!boxOpen(4,result))assert(!memcmp(&before,&gSave,sizeof before));}
 // Saturated counters cannot wrap around.
 for(auto& b:gSave.boxes)b=65535;for(int n=0;n<100;n++)assert(boxSeasonalDrop()==-1);for(auto b:gSave.boxes)assert(b==65535);
}
