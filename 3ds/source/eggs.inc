static u32 eggRandom() {
 u32 x=gSave.seed^(++gSave.eggSeq*0x9e3779b9u);x^=x>>16;x*=0x85ebca6bu;x^=x>>13;return x;
}
void eggOnKill() {for(int i=0;i<3;i++){EggSave& e=gSave.eggs[i];if(e.mon&&e.done<e.need)e.done++;}}
int eggCount(){int n=0;for(auto e:gSave.eggs)if(e.mon)n++;return n;}
bool eggGive(int gen) {
 int slot=eggCount();if(slot>=6){gSave.coins=ProgressRules::add(gSave.coins,200);return false;}
 float r=(eggRandom()%10000)/100.f;int rarity=1;for(;rarity<5;rarity++){r-=GACHA_RATES[rarity-1];if(r<0)break;}
 int di=-1;const int offsets[9]={0,-1,1,-2,2,-3,3,-4,4};
 for(int off:offsets){int want=rarity+off;if(want<1||want>5)continue;
  int count=0;for(int i=0;i<DEX_N;i++)if(inBanner(i,gen)&&DEX[i].rarity==want&&!DEX[i].leg&&sprHas(DEX_NUM[i]))count++;
  if(!count)continue;u32 pick=eggRandom()%count;
  for(int i=0;i<DEX_N;i++)if(inBanner(i,gen)&&DEX[i].rarity==want&&!DEX[i].leg&&sprHas(DEX_NUM[i])&&pick--==0){di=i;rarity=want;break;}
  break;
 }
 if(di<0)return false;static const u16 steps[5]={500,1000,2000,4000,8000};
 gSave.eggs[slot]={u16(di+1),0,steps[rarity-1],u8(sprHasShiny(DEX_NUM[di])&&(eggRandom()%32==0))};return true;
}
void eggOnGacha(int gen){if(gen<1||gen>11)return;u8& packs=gen==11?gSave.winterEggPacks:gSave.eggPacks[gen-1];if(++packs>=10){packs=0;eggGive(gen);}}
void eggOnRift(int gen){if(eggRandom()%100<5)eggGive(gen);}
int eggHatch(int slot) {
 if(slot<0||slot>=3||!gSave.eggs[slot].mon||gSave.eggs[slot].done<gSave.eggs[slot].need||saveReadOnly())return -1;
 EggSave before[6];memcpy(before,gSave.eggs,sizeof before);u32 coins=gSave.coins;
 EggSave e=gSave.eggs[slot];int di=e.mon-1;if(di<0||di>=DEX_N)return -1;
 u8 owned=gSave.owned[di],shiny=gSave.shiny[di];
 int rarity=DEX[di].rarity;bool duplicate=e.shiny?gSave.shiny[di]:gSave.owned[di];
 gSave.owned[di]=1;if(e.shiny)gSave.shiny[di]=1;
 if(duplicate)gSave.coins=ProgressRules::add(gSave.coins,REFUND[rarity]*(e.shiny?3:1));
 for(int i=slot;i<5;i++)gSave.eggs[i]=gSave.eggs[i+1];gSave.eggs[5]={};saveWrite();if(!saveLastWriteOK()){memcpy(gSave.eggs,before,sizeof before);gSave.coins=coins;gSave.owned[di]=owned;gSave.shiny[di]=shiny;return -1;}return di;
}
