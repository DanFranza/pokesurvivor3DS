#include <cassert>
#include <cstring>
#include <cstdint>
#include "../source/item_rules.h"
using u8=uint8_t;using u16=uint16_t;using u32=uint32_t;
const int NTM=3,DEX_N=2,NPERM=3;int BAG_PRICE[3]={1500,1500,5000},TM_PRICE[NTM]={100,300,800};
struct{int max;}PERM[NPERM]={{3},{1},{2}};
struct Save{int coins=100000;u32 candy=400;u8 winterSkins=0,winterSkinOn=0;u16 bag[3]{},tms[NTM]{},heldBag[24]{};u8 owned[DEX_N]{1,0},perm[DEX_N][NPERM]{};}gSave;
bool readOnly=false,writeOK=true,winter=true;bool winterOn(){return winter;}int writes=0;
bool saveReadOnly(){return readOnly;}bool saveLastWriteOK(){return writeOK;}void saveWrite(){writes++;}
int permCost(int id,int lv){return (id+1)*(lv+1)*100;}
int permLvOf(int di,int id){return gSave.perm[di][id];}void permSetLv(int di,int id,int v){gSave.perm[di][id]=v;}
#include "../source/shop_transactions.inc"
int main(){
 winter=false;assert(!shopBuyWinterSkin());winter=true;writeOK=false;assert(!shopBuyWinterSkin()&&gSave.candy==400&&!gSave.winterSkins);writeOK=true;assert(shopBuyWinterSkin()&&gSave.candy==200&&gSave.winterSkins==64&&gSave.winterSkinOn==64);assert(!shopBuyWinterSkin());gSave.winterSkins=gSave.winterSkinOn=0;gSave.candy=400;
 auto initial=gSave;writes=0;
 assert(!shopBuyItem(-1,1)&&!shopBuyItem(3,1)&&!shopBuyItem(0,0)&&!shopBuyItem(0,100)&&!shopBuyTm(-1,2)&&!shopBuyTm(3,2));
 assert(!memcmp(&initial,&gSave,sizeof gSave)&&!writes);
 assert(shopBuyItem(0,12)&&gSave.bag[0]==12&&gSave.coins==82000);
 assert(shopBuyTm(1,99)&&gSave.tms[1]==99&&gSave.coins==52300);
 gSave.bag[0]=998;auto before=gSave;assert(!shopBuyItem(0,2)&&!memcmp(&before,&gSave,sizeof before));
 assert(shopBuyItem(0,1)&&gSave.bag[0]==999);before=gSave;assert(!shopBuyItem(0,1)&&!memcmp(&before,&gSave,sizeof before));
 int held=ItemRules::item(0);assert(ItemRules::purchasable(held));assert(shopBuyHeld(held,4)&&gSave.heldBag[0]==4);
 writeOK=false;before=gSave;assert(!shopBuyItem(1,1)&&!shopBuyTm(2,3)&&!shopBuyHeld(held,2));assert(!memcmp(&before,&gSave,sizeof before));
 assert(permMaxCost(0)==1700);assert(!permBuyMax(0)&&!memcmp(&before,&gSave,sizeof before));
 writeOK=true;assert(permBuyMax(0)&&gSave.coins==before.coins-1700&&permMaxCost(0)==0);
 before=gSave;assert(!permBuyMax(0)&&!permBuyMax(1)&&!permBuyMax(-1)&&!permBuyMax(2)&&!memcmp(&before,&gSave,sizeof before));
 gSave=initial;gSave.coins=1699;before=gSave;assert(!permBuyMax(0)&&!memcmp(&before,&gSave,sizeof before));
 readOnly=true;assert(!shopBuyTm(0,1)&&!shopBuyHeld(held,1)&&!shopBuyItem(0,1)&&!permBuyMax(0));assert(!memcmp(&before,&gSave,sizeof before));
}
