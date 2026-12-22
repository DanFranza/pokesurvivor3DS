static int progressBase(int di){if(di<0||di>=DEX_N)return 0;int num=DEX_NUM[di];if(num<=1025)return num;for(auto& p:PROGRESS_SPECIES)if(p[0]==num)return p[1];return 0;}
static unsigned progressBits(const uint64_t* bits,int n){unsigned count=0;for(int i=0;i<n;i++)count+=__builtin_popcountll(bits[i]);return count;}
unsigned progressionValue(const char* key){
 if(!key)return 0;unsigned n=0;
 if(!strcmp(key,"owned")||!strcmp(key,"shiny")||!strcmp(key,"legends")){for(int i=0;i<DEX_N;i++)n+=!strcmp(key,"owned")?!!gSave.owned[i]:!strcmp(key,"shiny")?!!gSave.shiny[i]:!!gSave.legends[i];return n;}
 if(!strcmp(key,"bestMinutes"))return gSave.best/60;if(!strcmp(key,"bestLevel"))return gSave.bestLevel;
 if(!strcmp(key,"totalKills"))return gSave.kills;if(!strcmp(key,"runs"))return gSave.runs;
 if(!strcmp(key,"bossesTotal"))return gSave.stat[SB_BOSS];if(!strcmp(key,"riftWins"))return gSave.stat[SB_RIFT];
 if(!strcmp(key,"evolutions"))return gSave.stat[SB_EVO];if(!strcmp(key,"missionsDone"))return gSave.stat[SB_MIS];if(!strcmp(key,"pulls"))return gSave.stat[SB_PULLS];
 if(!strcmp(key,"judged"))return gSave.stat[SB_JUDGE];if(!strcmp(key,"judgeTime"))return gSave.bestJudgeSeconds;
 if(!strcmp(key,"groupRuns"))return gSave.groupRuns;if(!strcmp(key,"powers"))return gSave.powerUses;
 if(!strcmp(key,"eternaSeen"))return gSave.eternaSeen;
 if(!strcmp(key,"eternaWins")){for(int i=0;i<DEX_N;i++)n+=gSave.career[i].eterna;return n;}
 if(!strcmp(key,"seen"))return progressBits(gSave.seenSpecies,17);if(!strcmp(key,"beaten"))return progressBits(gSave.beatenSpecies,17);
 if(!strcmp(key,"evoMoves"))return progressBits(gSave.evolvedMoves,8);if(!strcmp(key,"arenas"))return __builtin_popcount(gSave.arenaTypes&0x3ffffu);
 if(!strcmp(key,"itemsFound")){u32 found=gSave.foundHeldItems;for(int i=0;i<11;i++)if(gSave.items[i])found|=1u<<i;for(int i=0;i<24;i++)if(gSave.heldBag[i])found|=1u<<i;return __builtin_popcount(found&0xffffffu);}
 return 0;
}
unsigned progressionGoal(int id){if(id<0||id>=NPROGREWARD)return 0;const char* key=PROGRESS_REWARDS[id].id;if(!strcmp(key,"ownAll"))return DEX_N;if(!strcmp(key,"legAll")){unsigned n=0;for(int i=0;i<DEX_N;i++)n+=DEX[i].leg&&sprHas(DEX_NUM[i]);return n;}return PROGRESS_REWARDS[id].goal;}
bool progressionDone(const char* key){if(!key)return false;for(int i=0;i<NPROGREWARD;i++)if(!strcmp(PROGRESS_REWARDS[i].id,key)){unsigned goal=progressionGoal(i);return goal&&progressionValue(PROGRESS_REWARDS[i].stat)>=goal;}return false;}
int masteryPhotoExpression(int species){
 if(species<1||species>1025)return -1;static const int first[]={4,2,3,1,16};for(int e:first)if(COS_PHOTOS[species][0]&(1u<<e))return e;
 for(int e=1;e<20;e++)if(COS_PHOTOS[species][0]&(1u<<e))return e;return COS_PHOTOS[species][1]&1?0:-1;
}
bool masteryPhotoOwned(int di,int species,int expression,bool shiny){if(masteryPhotoExpression(species)!=expression)return false;for(int i=0;i<DEX_N;i++)if(gSave.mastery[i]>=10000&&progressBase(i)==species&&(!shiny||expression==0||gSave.shiny[i]))return true;return false;}
const char* progressionTitle(){static char name[128];int id=gSave.profileTitle;if(!id)return "";if(id<=NPROGREWARD){auto& r=PROGRESS_REWARDS[id-1];return *r.title&&progressionDone(r.id)?T(r.title):"";}int di=id-NPROGREWARD-1;if(di<0||di>=DEX_N||gSave.mastery[di]<25000)return "";snprintf(name,sizeof name,T("Maestro de %s"),pname(di));return name;}
bool progressionEquipMastery(int di,int reward){
 if(saveReadOnly()||di<0||di>=DEX_N||reward<0||reward>3)return false;static const u32 thresholds[]={10000,25000,50000,100000};if(gSave.mastery[di]<thresholds[reward])return false;
 u16 frame=gSave.masteryFrame,title=gSave.profileTitle,photo=gSave.cosmeticPhoto;u8 expr=gSave.cosmeticExpr,shiny=gSave.cosmeticPhotoShiny,cosFrame=gSave.cosmeticFrame;u64 aura=gSave.masteryAuraOff[di/64];
 if(reward==0){int species=progressBase(di);if(species<1||species>1025)return false;int e=masteryPhotoExpression(species);if(e<0)return false;gSave.cosmeticPhoto=species;gSave.cosmeticExpr=e;gSave.cosmeticPhotoShiny=e==0;}
 if(reward==1)gSave.profileTitle=title==NPROGREWARD+di+1?0:NPROGREWARD+di+1;
 if(reward==2){gSave.masteryFrame=frame==di+1?0:di+1;gSave.cosmeticFrame=0;}
 if(reward==3)gSave.masteryAuraOff[di/64]^=1ull<<(di%64);
 saveWrite();if(!saveLastWriteOK()){gSave.masteryFrame=frame;gSave.profileTitle=title;gSave.cosmeticPhoto=photo;gSave.cosmeticExpr=expr;gSave.cosmeticPhotoShiny=shiny;gSave.cosmeticFrame=cosFrame;gSave.masteryAuraOff[di/64]=aura;return false;}return true;
}
bool progressionEquipTitle(int id){
 if(saveReadOnly()||id<0||id>NPROGREWARD+DEX_N)return false;
 if(id>0&&id<=NPROGREWARD){auto& r=PROGRESS_REWARDS[id-1];if(!*r.title||!progressionDone(r.id))return false;}
 if(id>NPROGREWARD&&gSave.mastery[id-NPROGREWARD-1]<25000)return false;
 u16 old=gSave.profileTitle;gSave.profileTitle=old==id?0:id;saveWrite();if(!saveLastWriteOK()){gSave.profileTitle=old;return false;}return true;
}
