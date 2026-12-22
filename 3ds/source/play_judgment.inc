struct JudgmentExtra {
 float histT,hx[2][12],hy[2][12],gravity,plates,emit,wind,dashX,dashY,dashWait,dashT,breakAt;
 int nh,hi,last,dashes,plateType;bool warned;
};
static JudgmentExtra gJA;
static void judgeAdvancedStep(float dt) {
 gJA.histT-=dt;if(gJA.histT<=0){gJA.histT=.25f;for(int i=0;i<gNP;i++){gJA.hx[i][gJA.hi]=gC[i].p.x;gJA.hy[i][gJA.hi]=gC[i].p.y;}gJA.hi=(gJA.hi+1)%12;if(gJA.nh<12)gJA.nh++;}
 gJA.wind=fmaxf(0,gJA.wind-dt);
 if(gJA.gravity>0) {
  gJA.gravity-=dt;for(int i=0;i<gNP;i++)if(!gC[i].dead)gC[i].p.slowT=fmaxf(gC[i].p.slowT,.2f);
 }
 if(gJA.plates>0) {
  gJA.plates-=dt;gJA.emit-=dt;
  if(gJA.emit<=0){gJA.emit=.18f;int t=1+(gJA.plateType++%17);float hp=0;for(int i=0;i<gNP;i++)hp=fmaxf(hp,gC[i].p.maxHp);
   float a=gJT*2.7f;for(int k=0;k<3;k++)eshot(gJX,gJY-12,a+k*2.0944f,170,hp*.09f,TYPE_RGB[t],9);
  }
 }
 if(gJA.dashes>0) {
  gJA.dashWait-=dt;
  if(gJA.dashWait<=0) {
   if(gJA.dashT>0){float step=fminf(dt,gJA.dashT);gJA.dashT-=step;gJX+=gJA.dashX*1700*step;gJY+=gJA.dashY*1700*step;
    if(gJA.dashT<=0){gJA.dashes--;gJA.dashWait=.5f;}
   }else{
    int pi=nearPlayer(gJX,gJY);if(pi<0)pi=0;float a=atan2f(gC[pi].p.y-gJY,gC[pi].p.x-gJX);
    gJA.dashX=cosf(a);gJA.dashY=sinf(a);gJA.dashT=.7f;gJA.dashWait=.8f;
    gHazTru=true;hazLine(gJX,gJY,a,1200,54,.8f,gC[pi].p.maxHp*.35f,0xffd860);gHazTru=false;
   }
  }
 }
 for(int lane=0;lane<3;lane++) {
  float x[12],y[12];int n=JudgmentRules::spokes(lane,gJT,gArenaX,gArenaY,x,y);
  if(gJT<(lane==2?540:lane?420:300)+2.4f)continue;
  for(int pi=0;pi<gNP;pi++)if(!gC[pi].dead) {Sc sc(pi);
   for(int k=0;k<n;k++)if(distf(P.x,P.y,x[k],y[k])<36) {
    hurtPlayer(P.maxHp*.35f,1,-1,true);float dx=P.x-gArenaX,dy=P.y-gArenaY,d=sqrtf(dx*dx+dy*dy);
    if(d>1){float r=(lane==2?736:lane?384:608)+(d>(lane==2?736:lane?384:608)?56:-56);P.x=gArenaX+dx/d*r;P.y=gArenaY+dy/d*r;}P.invuln=fmaxf(P.invuln,1.f);break;
   }
  }
 }
 if(gJA.breakAt<=0)gJA.breakAt=300;
 if(gJT>=gJA.breakAt-3&&!gJA.warned){gJA.warned=true;banner(T("¡Arceus va a romper un objeto!"),3);}
 if(gJT>=gJA.breakAt){gJA.breakAt+=60;gJA.warned=false;
  for(int pi=0;pi<gNP;pi++){Sc sc(pi);for(int slot=0;slot<4;slot++)if(heldSlot(slot)>=0){itemApply(heldSlot(slot),false);heldSlot(slot)=-1;break;}}
 }
}
static void judgeAdvancedCast(const Ctx& target) {
 int count=JudgmentRules::attacks(gJT),id;
 do{id=rnd()%count;}while(id==gJA.last&&count>1);gJA.last=id;
 if(distf(target.p.x,target.p.y,gJX,gJY)<210&&frand()<.6f)id=2;
 float hp=0;for(int i=0;i<gNP;i++)if(!gC[i].dead)hp=fmaxf(hp,gC[i].p.maxHp);
 float a=atan2f(target.p.y-gJY,target.p.x-gJX);u32 gold=0xffd860;gHazTru=true;gJA.wind=.85f;
 switch(id) {
 case 0:for(int pi=0;pi<gNP;pi++)if(!gC[pi].dead)for(int i=0;i<4+(int)fminf(6,gJT/10);i++)hazCircle(gC[pi].p.x+(i?frange(-150,150):0),gC[pi].p.y+(i?frange(-120,120):0),44,1.25f+i*.09f,hp*.3f,gold);break;
 case 1:{int n=gJT>30?8:4;for(int i=0;i<n;i++)hazLine(gJX,gJY,a+i*6.283185f/n,1700,34,1.1f,hp*.35f,gold);gJA.wind=1.1f;break;}
 case 2:hazCircle(gJX,gJY,170,.85f,hp*.4f,gold);break;
 case 3:gJA.dashes=gJT>=480?3:gJT>=300?2:1;gJA.dashT=0;gJA.dashWait=0;gJA.wind=4;break;
 case 4:for(int pi=0;pi<gNP;pi++)if(!gC[pi].dead){for(int i=2;i<gJA.nh;i+=2){int idx=(gJA.hi+12-i)%12;hazCircle(gJA.hx[pi][idx],gJA.hy[pi][idx],48,1.6f,hp*.28f,0xff6ad5);}hazCircle(gC[pi].p.x,gC[pi].p.y,48,1.6f,hp*.28f,0xff6ad5);}gJA.wind=1.6f;break;
 case 5:gJA.gravity=4;gJA.wind=4.1f;banner(T("GRAVEDAD"),1.8f);for(int pi=0;pi<gNP;pi++)if(!gC[pi].dead)for(int i=0;i<3;i++)hazCircle(gC[pi].p.x+frange(-80,80),gC[pi].p.y+frange(-60,60),44,.6f+i*.7f,hp*.3f,gold);break;
 case 6:for(int i=0;i<16;i++)hazLine(gJX,gJY,a-PI_F/4+i*PI_F/32,1800,90,1.125f+i*.07f,hp*.4f,0xff5a00);gJA.wind=2.3f;break;
 case 7:gJA.plates=4.2f;gJA.emit=0;gJA.wind=4.2f;break;
 }
 gHazTru=false;
}
static void judgeAdvancedDraw(float cx,float cy) {
 if(gJ!=2)return;
 for(int lane=0;lane<3;lane++) {
  float x[12],y[12];int n=JudgmentRules::spokes(lane,gJT,gArenaX,gArenaY,x,y);int alpha=gJT<(lane==2?540:lane?420:300)+2.4f?100:230;
  for(int i=0;i<n;i++){circle(x[i]-cx,y[i]-cy,40,rgbA(0xffd25e,alpha),.35f);ringDraw(x[i]-cx,y[i]-cy,30,3,rgbA(0xfff3b0,alpha),.36f);}
 }
}
