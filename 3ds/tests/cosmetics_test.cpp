#include <cassert>
#include <cstring>
#include <ctime>
#include <cstdint>
#define DEX_N 1082
#define NTM 250
using u8=uint8_t;using u16=uint16_t;using u32=uint32_t;using u64=uint64_t;
#include "../source/save_schema.h"
#include "../include/cosmetics.h"
#include "../source/reward_box_rules.h"
Save gSave{};int DEX_NUM[DEX_N],SKIN_BASE[3]={94,25,197};bool ro=false,writeOK=true,winter=true;int writes=0;
bool saveReadOnly(){return ro;}bool saveLastWriteOK(){return writeOK;}void saveWrite(){writes++;}bool winterOn(){return winter;}
int dexIndexOf(int d){return d>=1&&d<=DEX_N?d-1:-1;}bool sprHas(int d){return d>0&&d<5000;}
int cosmeticSprite(int,int,int=-1);
bool progressionDone(const char*){return false;}
#include "../source/cosmetics.inc"
int main(){for(int i=0;i<DEX_N;i++)DEX_NUM[i]=i+1;gSave.seed=42;gSave.lastChar=0;
 gSave.skin[0]=gSave.skinOn[0]=1;gSave.winterSkins=gSave.winterSkinOn=1;gSave.chaseFlags=3;gSave.boxFrames=1;cosmeticsSync();
 assert(cosmeticOwned(0,COS_OLD_HALLOWEEN[0])&&cosmeticOwned(0,COS_OLD_WINTER[0]));assert(gSave.cosmeticSkin[93]==COS_OLD_HALLOWEEN[0]+1&&gSave.cosmeticSkin[392]==COS_OLD_WINTER[0]+1);
 for(int cat=-1;cat<=3;cat++){assert(!cosmeticOwned(cat,-1));assert(!cosmeticOwned(cat,128));assert(!cosmeticBuy(cat,-1,false));}
 assert(!cosmeticEquip(0,-1)&&!cosmeticEquip(0,128));
 static Save before;before=gSave;ro=true;assert(!cosmeticEquip(0,COS_OLD_HALLOWEEN[0]));assert(!memcmp(&before,&gSave,sizeof gSave));ro=false;
 writeOK=false;assert(!cosmeticEquip(0,COS_OLD_HALLOWEEN[0]));assert(!memcmp(&before,&gSave,sizeof gSave));writeOK=true;
 assert(cosmeticEquip(0,COS_OLD_HALLOWEEN[0])&&gSave.cosmeticSkin[93]==0);assert(cosmeticEquip(0,COS_OLD_HALLOWEEN[0]));assert(cosmeticSprite(93,94)!=94);
 int candidate=-1;for(int i=0;i<NSKIN;i++)if(!cosmeticOwned(0,i)&&cosmeticAvailable(0,i)){candidate=i;break;}assert(candidate>=0);gSave.coins=1000000;gSave.candy=1000;before=gSave;
 writeOK=false;assert(!cosmeticBuy(0,candidate,false)&&!memcmp(&before,&gSave,sizeof gSave));writeOK=true;assert(cosmeticBuy(0,candidate,false)&&cosmeticOwned(0,candidate));assert(!cosmeticBuy(0,candidate,false));
 int trail=cosKey(1,"xm-trineo"),frame=cosKey(2,"glacial");assert(trail>=0&&frame>=0);assert(cosmeticEquip(1,trail)&&gSave.cosmeticTrail[0]==trail+1);assert(cosmeticEquip(2,frame)&&gSave.cosmeticFrame==frame+1);
 assert(cosmeticSprite(-1,94)==94&&cosmeticSprite(DEX_N,94)==94);
}
