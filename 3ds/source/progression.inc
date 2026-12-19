// Offline per-Pokémon progression; task definitions match the served prestige table.
int prestigeTarget(int di) {
 int t=(int)gSave.prestigeTarget[di]-1;
 if(t>=0&&t<DEX_N&&t!=di)return t;
 int count=0;for(int i=0;i<DEX_N;i++)if(i!=di&&gSave.owned[i])count++;
 if(!count)return -1;
 u32 pick=(gSave.seed^(di*2654435761u)^(gSave.prestige[di]*2246822519u))%count;
 for(int i=0;i<DEX_N;i++)if(i!=di&&gSave.owned[i]&&pick--==0){gSave.prestigeTarget[di]=i+1;return i;}
 return -1;
}
bool prestigeMaxed(int di) {
 for(int i=0;i<NPERM;i++)if(permLvOf(di,i)<PERM[i].max)return false;return true;
}
bool prestigeReady(int di) {
 int n=gSave.prestige[di];if(n>=100||!prestigeMaxed(di))return false;
 for(int i=0;i<3;i++)if(gSave.prestigeHave[di][i]<PRESTIGE_REQ[n][i].count)return false;return true;
}
bool prestigeClaim(int di) {
 if(!prestigeReady(di)||saveReadOnly())return false;
 Save& s=gSave;
 u8 oldPerm[NPERM],oldExtra[4],oldStage=s.prestige[di];u16 oldHave[3],oldTarget=s.prestigeTarget[di];
 for(int i=0;i<NPERM;i++)oldPerm[i]=permLvOf(di,i);
 memcpy(oldExtra,s.extraUpg[di],sizeof oldExtra);memcpy(oldHave,s.prestigeHave[di],sizeof oldHave);
 s.prestige[di]++;for(int i=0;i<NPERM;i++)permSetLv(di,i,0);
 memset(s.extraUpg[di],0,sizeof s.extraUpg[di]);memset(s.prestigeHave[di],0,sizeof s.prestigeHave[di]);s.prestigeTarget[di]=0;
 saveWrite();if(saveLastWriteOK())return true;
 s.prestige[di]=oldStage;s.prestigeTarget[di]=oldTarget;
 for(int i=0;i<NPERM;i++)permSetLv(di,i,oldPerm[i]);
 memcpy(s.extraUpg[di],oldExtra,sizeof oldExtra);memcpy(s.prestigeHave[di],oldHave,sizeof oldHave);return false;
}
void progressRun(int di,const RunStats& run,const MissionRun& mission) {
 for(int owner=0;owner<DEX_N;owner++) {
  int stage=gSave.prestige[owner];if(stage>=100||!gSave.owned[owner])continue;
  int target=prestigeTarget(owner);
  for(int k=0;k<3;k++) {
   const PrestigeReq& req=PRESTIGE_REQ[stage][k];if((req.other?target:owner)!=di)continue;
   unsigned gain=0;
   switch(req.kind){
    case 0:gain=run.won;break;
    case 1:gain=mission.rifts;break;
    case 2:gain=run.died&&(int)run.time/60==req.value;break;
    case 3:gain=run.time>=req.value*60;break;
    case 4:gain=run.kills;break;
    case 5:gain=run.bosses>=req.value;break;
    case 6:gain=run.shinies;break;
   }
   gSave.prestigeHave[owner][k]=fminf(req.count,gSave.prestigeHave[owner][k]+gain);
  }
 }
}
