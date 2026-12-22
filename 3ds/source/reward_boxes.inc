static u32 boxRandom(){u32 x=gSave.seed^(++gSave.boxSeq*0x9e3779b9u);x^=x>>16;x*=0x85ebca6bu;x^=x>>13;return x;}
int boxCount(int rarity){return rarity>=0&&rarity<5?gSave.boxes[rarity]:0;}
// Awarded in a run; the usual end-of-run save persists these, like eggs.
int boxSeasonalDrop(){
    if(saveReadOnly())return -1;
    int r=RewardBoxes::drop(boxRandom());
    if(r>=0&&gSave.boxes[r]<65535)gSave.boxes[r]++;else if(r>=0)return -1;
    return r;
}
bool boxOpen(int rarity,BoxResult& result){
    result={};result.mon=-1;result.skin=-1;
    if(rarity<0||rarity>=5||!gSave.boxes[rarity]||saveReadOnly())return false;
    const u32 seq=gSave.boxSeq;const int coins=gSave.coins,t1=gSave.t1,t10=gSave.t10;
    const u8 skins=gSave.winterSkins,frames=gSave.boxFrames;u64 outfits[2];memcpy(outfits,gSave.cosmeticSkins,sizeof outfits);
    int r=RewardBoxes::upgrade(rarity,boxRandom());
    u32 roll=boxRandom(),pick=boxRandom();
    auto prize=RewardBoxes::prize(r,roll,pick);
    int di=-1;u8 owned=0,shiny=0;
    if(prize.kind==RewardBoxes::Pokemon){
        // The native regional catalogue retains its established IDs.
        int dex=prize.dex==500037?1031:prize.dex==500038?1032:prize.dex;
        di=dexIndexOf(dex);
        if(di<0||!sprHas(DEX_NUM[di])){gSave.boxSeq=seq;return false;}
        if(prize.shiny&&!sprHasShiny(DEX_NUM[di])){gSave.boxSeq=seq;return false;}
        owned=gSave.owned[di];shiny=gSave.shiny[di];
        result.duplicate=prize.shiny?shiny:owned;
        gSave.owned[di]=1;if(prize.shiny)gSave.shiny[di]=1;
        if(result.duplicate)gSave.coins=RewardBoxes::balance(gSave.coins,REFUND[DEX[di].rarity]*(prize.shiny?3:1));
    }else if(prize.kind==RewardBoxes::Coins)gSave.coins=RewardBoxes::balance(gSave.coins,prize.amount);
    else if(prize.kind==RewardBoxes::Tickets)gSave.t1=RewardBoxes::balance(gSave.t1,prize.amount);
    else if(prize.kind==RewardBoxes::Packs)gSave.t10=RewardBoxes::balance(gSave.t10,prize.amount);
    else gSave.boxFrames|=1;
    if(RewardBoxes::skin(r,boxRandom())){int id=COS_BOX_SKINS[boxRandom()%(sizeof COS_BOX_SKINS/sizeof COS_BOX_SKINS[0])];result.cosmeticSkin=id+1;gSave.cosmeticSkins[id/64]|=1ull<<(id%64);for(int k=0;k<6;k++)if(COS_OLD_WINTER[k]==id){result.skin=k;gSave.winterSkins|=1u<<k;}}
    gSave.boxes[rarity]--;saveWrite();
    if(!saveLastWriteOK()){
        gSave.boxSeq=seq;gSave.boxes[rarity]++;gSave.coins=coins;gSave.t1=t1;gSave.t10=t10;
        gSave.winterSkins=skins;gSave.boxFrames=frames;memcpy(gSave.cosmeticSkins,outfits,sizeof outfits);
        if(di>=0){gSave.owned[di]=owned;gSave.shiny[di]=shiny;}
        result={};result.mon=-1;result.skin=-1;return false;
    }
    result.from=rarity;result.rarity=r;result.kind=prize.kind;result.amount=prize.amount;result.mon=di;result.shiny=prize.shiny;
    return true;
}
