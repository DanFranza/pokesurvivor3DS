// A purchase is a single SD transaction, including quantities and currency.
// This also rejects full inventories before taking any money.
template<typename Count> static bool shopPurchase(Count& count,u32 price,int quantity){
    if(saveReadOnly()||gSave.coins<0||quantity<1||quantity>99||count>999||quantity>999-count)return false;
    uint64_t cost=uint64_t(price)*quantity;if(cost>gSave.coins)return false;
    auto old=count;int coins=gSave.coins;count+=quantity;gSave.coins-=u32(cost);saveWrite();
    if(!saveLastWriteOK()){count=old;gSave.coins=coins;return false;}return true;
}
 bool shopBuyItem(int id,int quantity){if(id<0||id>2)return false;return shopPurchase(gSave.bag[id],BAG_PRICE[id],quantity);}
 bool shopBuyTm(int tm,int quantity){if(tm<0||tm>=NTM)return false;return shopPurchase(gSave.tms[tm],TM_PRICE[tm],quantity);}
 bool shopBuyHeld(int id,int quantity){if(!ItemRules::purchasable(id))return false;return shopPurchase(gSave.heldBag[ItemRules::index(id)],500,quantity);}
uint64_t permMaxCost(int di){
    if(di<0||di>=DEX_N)return UINT64_MAX;
    uint64_t sum=0;for(int i=0;i<NPERM;i++)for(int lv=permLvOf(di,i);lv<PERM[i].max;lv++)sum+=permCost(i,lv);
    return sum;
}
bool permBuyMax(int di){
    if(di<0||di>=DEX_N||!gSave.owned[di]||gSave.coins<0||saveReadOnly())return false;
    uint64_t cost=permMaxCost(di);if(!cost||cost>gSave.coins)return false;
    u8 before[NPERM];for(int i=0;i<NPERM;i++){before[i]=permLvOf(di,i);permSetLv(di,i,PERM[i].max);}
    int coins=gSave.coins;gSave.coins-=u32(cost);saveWrite();
    if(!saveLastWriteOK()){gSave.coins=coins;for(int i=0;i<NPERM;i++)permSetLv(di,i,before[i]);return false;}return true;
}

bool shopBuyWinterSkin(){
    if(saveReadOnly()||!winterOn()||gSave.candy<200||(gSave.winterSkins&64))return false;
    u8 skins=gSave.winterSkins,on=gSave.winterSkinOn;gSave.candy-=200;gSave.winterSkins|=64;gSave.winterSkinOn|=64;saveWrite();
    if(!saveLastWriteOK()){gSave.candy+=200;gSave.winterSkins=skins;gSave.winterSkinOn=on;return false;}return true;
}
