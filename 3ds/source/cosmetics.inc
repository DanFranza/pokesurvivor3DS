#include "calendar_rules.h"
#include "weekly_rules.h"
static bool cosBit(const u64* bits,int id){return (bits[id/64]>>(id%64))&1;}
static void cosSet(u64* bits,int id){bits[id/64]|=1ull<<(id%64);}
int cosmeticWeek(){time_t now=time(nullptr);now+=CalendarRules::madridOffset(now);tm date;gmtime_r(&now,&date);int64_t n=CalendarRules::days(date.tm_year+1900,date.tm_mon+1,date.tm_mday)-CalendarRules::days(2026,11,13);return n<0?0:int(n/7);}
static int cosKey(int cat,const char* key){int n=cat==0?NSKIN:cat==1?NTRAIL:NFRAME;for(int i=0;i<n;i++)if(!strcmp(key,cat==0?COS_SKINS[i].key:cat==1?COS_TRAILS[i].key:COS_FRAMES[i].key))return i;return -1;}
void cosmeticsSync(){
 for(int i=0;i<7;i++)if(gSave.winterSkins&(1u<<i))cosSet(gSave.cosmeticSkins,COS_OLD_WINTER[i]);
 for(int i=0;i<3;i++)if(gSave.skin[i])cosSet(gSave.cosmeticSkins,COS_OLD_HALLOWEEN[i]);
 if(!gSave.cosmeticMigration){
  for(int d=0;d<DEX_N;d++){
   for(int i=0;i<3;i++)if(gSave.skinOn[i]&&DEX_NUM[d]==SKIN_BASE[i])gSave.cosmeticSkin[d]=COS_OLD_HALLOWEEN[i]+1;
   for(int i=0;i<7;i++)if((gSave.winterSkinOn&gSave.winterSkins&(1u<<i))&&DEX_NUM[d]==RewardBoxes::species[i])gSave.cosmeticSkin[d]=COS_OLD_WINTER[i]+1;
  }gSave.cosmeticMigration=1;
 }
 int frame=cosKey(2,"glacial");if((gSave.boxFrames&1)&&frame>=0)cosSet(gSave.cosmeticFrames,frame);
 frame=cosKey(2,"trineo");if((gSave.chaseFlags&1)&&frame>=0)cosSet(gSave.cosmeticFrames,frame);
 int trail=cosKey(1,"xm-trineo");if((gSave.chaseFlags&2)&&trail>=0)gSave.cosmeticTrails|=1ull<<trail;
 trail=cosKey(1,"rocket");if((gSave.rocketFlags&1)&&trail>=0)gSave.cosmeticTrails|=1ull<<trail;
}
bool cosmeticOwned(int cat,int id){
 if(id<0)return false;if(cat==0)return id<NSKIN&&cosBit(gSave.cosmeticSkins,id);
 if(cat==1)return id<NTRAIL&&(gSave.cosmeticTrails&(1ull<<id));
 if(cat!=2||id>=NFRAME)return false;const auto& f=COS_FRAMES[id];
 if(!strcmp(f.how,"logro")&&progressionDone(f.achievement))return true;
 if(!strcmp(f.how,"prestigio")){for(int d=0;d<DEX_N;d++)if(gSave.prestige[d]>=f.prestige)return true;}
 return cosBit(gSave.cosmeticFrames,id);
}
bool cosmeticAvailable(int cat,int id){
 if(id<0)return false;int week=cosmeticWeek();if(cat==0){if(id>=NSKIN)return false;const auto& s=COS_SKINS[id];if(s.xm&&winterOn())return true;for(int i=0;i<3;i++)if(COS_ROTATION[week%1024][i]==id)return true;return false;}
 if(cat==1&&id>=NTRAIL)return false;if(cat==2&&id>=NFRAME)return false;if(cat!=1&&cat!=2)return false;
 if(cat==1&&COS_TRAILS[id].flags&1)return false;
 if(cat==2&&strcmp(COS_FRAMES[id].how,"tienda")&&!(COS_FRAMES[id].candy&&winterOn()))return false;
 int candy=cat==1?COS_TRAILS[id].candy:COS_FRAMES[id].candy;if(candy&&winterOn())return true;
 if(cat==1&&(COS_TRAILS[id].flags&2))return false;
 char seed[64];snprintf(seed,sizeof seed,"%s:%u:%d",cat==1?"estelas":"marcos",gSave.seed,week);WeeklyRules::Random rng{WeeklyRules::hash(seed)};
 int pool[128],n=0;for(int i=0;i<(cat==1?NTRAIL:NFRAME);i++)if(cat==1?!COS_TRAILS[i].flags:!strcmp(COS_FRAMES[i].how,"tienda"))pool[n++]=i;
 for(int i=0;i<3&&i<n;i++){int pick=i+int(rng.next()*(n-i));int t=pool[i];pool[i]=pool[pick];pool[pick]=t;if(pool[i]==id)return true;}return false;
}
int cosmeticPrice(int cat,int id,bool candy){
 if(id<0||id>=(cat==0?NSKIN:cat==1?NTRAIL:cat==2?NFRAME:0))return 0;
 if(candy)return cat==0?COS_SKINS[id].xm:cat==1?COS_TRAILS[id].candy:COS_FRAMES[id].candy;
 if(cat!=0)return cat==1?COS_TRAILS[id].price:COS_FRAMES[id].price;
 int price=0;for(int i=0;i<NSKIN;i++)if(COS_PACK[i]==COS_PACK[id]&&!cosmeticOwned(0,i))price+=COS_SKINS[i].price;return price;
}
bool cosmeticBuy(int cat,int id,bool candy){
 if(saveReadOnly()||cosmeticOwned(cat,id)||!cosmeticAvailable(cat,id))return false;
 int price=cosmeticPrice(cat,id,candy);
 if(price<=0||(candy?!winterOn()||gSave.candy<unsigned(price):gSave.coins<price))return false;
 u64 skins[2],frames[2],trails=gSave.cosmeticTrails;memcpy(skins,gSave.cosmeticSkins,sizeof skins);memcpy(frames,gSave.cosmeticFrames,sizeof frames);int coins=gSave.coins;u32 beforeCandy=gSave.candy;
 if(candy)gSave.candy-=price;else gSave.coins-=price;
 if(cat==0){for(int i=0;i<NSKIN;i++)if(i==id||(!candy&&COS_PACK[i]==COS_PACK[id]))cosSet(gSave.cosmeticSkins,i);}else if(cat==1)gSave.cosmeticTrails|=1ull<<id;else cosSet(gSave.cosmeticFrames,id);
 saveWrite();if(!saveLastWriteOK()){memcpy(gSave.cosmeticSkins,skins,sizeof skins);memcpy(gSave.cosmeticFrames,frames,sizeof frames);gSave.cosmeticTrails=trails;gSave.coins=coins;gSave.candy=beforeCandy;return false;}return true;
}
bool cosmeticEquip(int cat,int id){
 if(saveReadOnly()||!cosmeticOwned(cat,id))return false;
 u16 skins[DEX_N];memcpy(skins,gSave.cosmeticSkin,sizeof skins);u8 oldHalloween[3];memcpy(oldHalloween,gSave.skinOn,3);u8 oldWinter=gSave.winterSkinOn;u16 masteryFrame=gSave.masteryFrame;u8 oldFrame=gSave.cosmeticFrame;int di=gSave.lastChar;if(di<0||di>=DEX_N)di=0;u8 trail=gSave.cosmeticTrail[di];bool fitted=false;
 if(cat==0){for(auto v:COS_VARIANTS)if(v.skin==id){int d=dexIndexOf(v.match);if(d>=0){gSave.cosmeticSkin[d]=gSave.cosmeticSkin[d]==id+1?0:id+1;fitted=true;}}if(!fitted)return false;
  for(int k=0;k<3;k++)if(id==COS_OLD_HALLOWEEN[k]){int d=dexIndexOf(SKIN_BASE[k]);if(d>=0)gSave.skinOn[k]=gSave.cosmeticSkin[d]==id+1;}
  for(int k=0;k<7;k++)if(id==COS_OLD_WINTER[k]){int d=dexIndexOf(RewardBoxes::species[k]);if(d>=0){if(gSave.cosmeticSkin[d]==id+1)gSave.winterSkinOn|=1u<<k;else gSave.winterSkinOn&=~(1u<<k);}}
 }
 else if(cat==1)gSave.cosmeticTrail[di]=trail==id+1?0:id+1;
 else {gSave.cosmeticFrame=oldFrame==id+1?0:id+1;gSave.masteryFrame=0;}
 saveWrite();if(!saveLastWriteOK()){memcpy(gSave.cosmeticSkin,skins,sizeof skins);gSave.cosmeticFrame=oldFrame;gSave.masteryFrame=masteryFrame;gSave.cosmeticTrail[di]=trail;memcpy(gSave.skinOn,oldHalloween,3);gSave.winterSkinOn=oldWinter;return false;}return true;
}
int cosmeticSprite(int di,int base,int startDi){
 if(di<0||di>=DEX_N)return base;int id=(startDi>=0&&startDi<DEX_N?gSave.cosmeticSkin[startDi]:0);if(!id)id=gSave.cosmeticSkin[di];if(!id||!cosmeticOwned(0,id-1))return base;
 for(auto v:COS_VARIANTS)if(v.skin==id-1&&v.match==base&&sprHas(v.sprite))return v.sprite;
 return base;
}
