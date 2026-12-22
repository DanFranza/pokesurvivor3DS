static void worldEventEnd(){if(gWorldKind==5)for(Enemy& e:gE)if(e.on&&e.beh==98)e.on=false;if(gWorldKind==2)for(Enemy& e:gE)if(e.on&&e.gold){e.gold=false;e.xp*=.5f;}gWorldKind=0;gWorldClock=frange(240,300);}
static void worldObjects(float dt){
 for(int pi=0;pi<gNP;pi++)if(!gC[pi].dead){Sc sc(pi);int cx=(int)floorf(P.x/384),cy=(int)floorf(P.y/384);
  for(int oy=-1;oy<=1;oy++)for(int ox=-1;ox<=1;ox++){
   int tx=cx+ox,ty=cy+oy;WorldObject* obj=nullptr;
   for(auto& o:gWorldObjects)if(o.used&&o.tx==tx&&o.ty==ty)obj=&o;
   if(!obj){for(auto& o:gWorldObjects)if(!o.used){obj=&o;break;}if(!obj){obj=&gWorldObjects[gWorldReplace++%24];}u32 h=hash2(tx,ty,wseed()+773);*obj={true,tx,ty,tx*384.f+64+(h&255),ty*384.f+64+((h>>8)&255),1,0,(int)((h>>16)%2),(int)((h>>18)%4)};
    if(!obj->kind&&gAltarLedger.consumed(tx,ty))obj->charge=0;
    if(liquidTile((int)floorf(obj->x/TS),(int)floorf(obj->y/TS))||propAt((int)floorf(obj->x/TS),(int)floorf(obj->y/TS),nullptr)!=PR_NONE){obj->charge=0;obj->kind=2;}
   }
  }
 }
 for(auto& o:gWorldObjects)if(o.used&&o.kind!=2){
  bool nearby=false;int recipient=-1;
  for(int pi=0;pi<gNP;pi++)if(!gC[pi].dead){Sc sc(pi);float d=distf(P.x,P.y,o.x,o.y);nearby|=d<200;
   if(o.kind==1&&d<24&&P.hp<P.maxHp&&(recipient<0||P.hp/P.maxHp<gC[recipient].p.hp/gC[recipient].p.maxHp))recipient=pi;
   else if(!o.kind&&d<24&&o.charge>0){if(gAltarLedger.consume(o.tx,o.ty)){P.altarT[o.effect]=hasItem(15)?50:25;fxRing(o.x,o.y,8,90,0xffd23f,.6f,4);banner(T("¡Poder del altar!"),2);}o.charge=0;}
  }
  if(o.kind==1){float hp=recipient<0?0:gC[recipient].p.maxHp;auto step=WorldEventRules::spring(o.charge,dt,recipient>=0,recipient>=0,nearby,hp);o.charge=step.charge;if(recipient>=0){Sc sc(recipient);healPlayer(step.healing);}}
 }

}
static bool giftThiefStep(Enemy& e,float dt){
 if(gWorldKind!=5){e.on=false;return true;}if(e.stun>0)return true;float dx=0,dy=0;
 if(e.tx>=0){int k=(int)e.tx;e.t2-=dt;if(e.t2<=0){gGifts[k].state=3;e.on=false;return true;}int who=nearPlayer(e.x,e.y);if(who>=0){dx=e.x-gC[who].p.x;dy=e.y-gC[who].p.y;}gGifts[k].x=e.x;gGifts[k].y=e.y;}
 else{int k=-1;float best=1e20f;for(int i=0;i<6;i++)if(gGifts[i].state==0){float d=distf(e.x,e.y,gGifts[i].x,gGifts[i].y);if(d<best){best=d;k=i;}}if(k<0)return true;dx=gGifts[k].x-e.x;dy=gGifts[k].y-e.y;if(best<26){e.tx=k;e.t2=2.5f;gGifts[k].state=1;gGifts[k].carrier=e.id;}}
 float n=hypotf(dx,dy);if(n>1){float a=atan2f(dy,dx)+(e.tx>=0?.6f*sinf(e.t*2.2f):0);float speed=95*(e.slowT>0?1-e.slow:1);e.x+=cosf(a)*speed*dt;e.y+=sinf(a)*speed*dt;e.moving=true;e.dir=fabsf(dx)>fabsf(dy)?(dx>0?1:3):(dy>0?0:2);pushOut(e.x,e.y,9);}return true;
}
static void giftEventStep(float dt){
 gGiftThiefT-=dt;if(gGiftThiefT<=0){gGiftThiefT=999;int di=dexIndexOf(215);if(di>=0)for(int j=0;j<4;j++){float a=j*1.570796f;Def d=defFor(di,gTierNow);d.beh=98;spawnEnemy(d,gWorldX+cosf(a)*900,gWorldY+sinf(a)*760,false,false,gTime);}}
 for(int pi=0;pi<gNP;pi++)if(!gC[pi].dead){Sc sc(pi);for(auto& gift:gGifts)if(gift.state<=1&&distf(P.x,P.y,gift.x,gift.y)<29){if(gift.state==1)for(Enemy& e:gE)if(e.on&&e.id==gift.carrier)e.on=false;gift.state=2;gGiftsGot++;gCandy++;P.xp+=defFor(dexIndexOf(215),gTierNow).xp*8;fxRing(gift.x,gift.y,5,45,0xffd23f,.4f,3);}}
 bool complete=true;for(const auto& gift:gGifts)if(gift.state<2)complete=false;
 if(complete||gWorldDuration<=0){int got=gGiftsGot;worldEventEnd();if(got>=3){for(int pi=0;pi<gNP;pi++){Sc sc(pi);itemOffer(itemRoll());if(got==6)treatTake(0);}banner(T("¡Delibird te da las gracias!"),3);}else banner(T("¡Sneasel se ha llevado los regalos!"),3);}
}
static void worldEventStep(float dt){
 worldObjects(dt);
 if(gWorldKind){
  gWorldDuration-=dt;
  if(gWorldKind==5){giftEventStep(dt);return;}
  if(gWorldKind==3){
   for(int pi=0;pi<gNP;pi++)if(!gC[pi].dead){Sc sc(pi);
    for(int b=0;b<10;b++)if(!gWorldBushes[b].used&&distf(P.x,P.y,gWorldBushes[b].x,gWorldBushes[b].y)<19){gWorldBushes[b].used=true;
     if(b>=8){int di=dexIndexOf(415);if(di>=0)for(int j=0;j<4;j++){Def d=defFor(di,gTierNow);spawnEnemy(d,P.x+frange(-45,45),P.y+frange(-40,40),false,false,gTime);}}
     else if(gWorldBushes[b].kind==gWorldBerry){P.munchCarry++;fxText(P.x,P.y-25,"+1",0xffd23f,.5f);}
    }
    if(P.munchCarry&&distf(P.x,P.y,gWorldX,gWorldY)<30){gWorldBerries+=P.munchCarry;P.munchCarry=0;}
    if(gWorldBerries>=3){worldEventEnd();for(int j=0;j<gNP;j++){Sc mate(j);treatTake(0);itemOffer(itemRoll());}banner(T("¡Munchlax está contento!"),3);return;}
   }
  }
  if(gWorldDuration<=0)worldEventEnd();return;
 }
 if(gLost.on||anyBoss()||gPortal||(gTime>1080&&gTime<1200)||gTime>WIN_TIME-120)return;
 gWorldClock-=dt;if(gWorldClock>0)return;
 int next;do{int r=rnd()%(gWinterRun?6:4);next=r<4?r+1:5;}while(next==gWorldLast);gWorldLast=next;
 if(next==4){lostSpawn();gWorldClock=frange(240,300);return;}
 gWorldKind=next;gWorldDuration=next==3?120:next==5?75:30;
 if(next==1){gWorldType=playWeeklyActive()&&gWeekly.type>=0?gWeekly.type:rnd()%18;gHordeCount=0;for(int di=0;di<DEX_N;di++)if(!DEX[di].leg&&DEX[di].rarity<5&&(DEX[di].t1==gWorldType||DEX[di].t2==gWorldType)&&sprHas(DEX_NUM[di]))gHordePool[gHordeCount++]=di;banner(T("¡Horda de un tipo!"),3);}
 if(next==2){for(Enemy& e:gE)if(e.on&&!e.boss&&!e.gold){e.gold=true;e.xp*=2;}banner(T("¡Hora dorada!"),3);}
 if(next==3){gWorldX=P.x+100;gWorldY=P.y+50;pushOut(gWorldX,gWorldY,10);gWorldBerry=rnd()%3;gWorldBerries=0;
  for(int i=0;i<10;i++){float a=i*6.283185f/10;gWorldBushes[i]={gWorldX+cosf(a)*(110+i%3*35),gWorldY+sinf(a)*(100+i%3*30),false,i<4?gWorldBerry:(gWorldBerry+1+(int)(rnd()%2))%3};}for(int pi=0;pi<gNP;pi++)gC[pi].p.munchCarry=0;
  banner(T("Munchlax: trae tres bayas iguales"),4);
 }
 if(next==5){gWorldX=P.x+100;gWorldY=P.y+50;pushOut(gWorldX,gWorldY,10);gGiftsGot=0;gGiftThiefT=1.6f;for(int i=0;i<6;i++){float a=i*6.283185f/6;gGifts[i]={gWorldX+cosf(a)*180,gWorldY+sinf(a)*150,0,0};pushOut(gGifts[i].x,gGifts[i].y,10);}banner(T("¡Recupera los regalos de Delibird!"),4);}

}
static void worldEventDraw(float cx,float cy){
 for(const auto& o:gWorldObjects)if(o.used&&o.kind!=2&&fabsf(o.x-cx-gVW*.5f)<gVW*.5f+40&&fabsf(o.y-cy-gVH*.5f)<gVH*.5f+40){
  float x=o.x-cx,y=o.y-cy;u32 rgb=o.kind?0x55bbff:0xffd23f;circle(x,y,22,rgbA(rgb,o.charge>0?100:25),.25f);ringDraw(x,y,22,2,rgbA(rgb,190),.26f);
  if(!o.kind){C2D_DrawRectSolid(x-6,y-18,.4f,12,20,rgbA(rgb,o.charge>0?255:80));}
 }
 if(gWorldKind==3){
  for(int i=0;i<10;i++)if(!gWorldBushes[i].used){float x=gWorldBushes[i].x-cx,y=gWorldBushes[i].y-cy;circle(x,y,12,rgbA(0x398b45,255),.4f);circle(x-3,y-3,3,rgbA(gWorldBushes[i].kind==0?0xff6565:gWorldBushes[i].kind==1?0x55baff:0xffdc55,255),.41f);}
  sprDraw(446,0,gMs,false,gWorldX-cx,gWorldY-cy,nullptr,1.3f);char b[32];snprintf(b,sizeof b,"%d/3",gWorldBerries);text(b,gWorldX-cx,gWorldY-cy-44,.5f,rgbA(gWorldBerry==0?0xff6565:gWorldBerry==1?0x55baff:0xffdc55,255),true);
 }
}
static void giftEventDraw(float cx,float cy){if(gWorldKind!=5)return;sprDraw(225,0,gMs,false,gWorldX-cx,gWorldY-cy,nullptr,1.3f);for(const auto& gift:gGifts)if(gift.state<2){float x=gift.x-cx,y=gift.y-cy;C2D_DrawRectSolid(x-7,y-14,.5f,14,14,COL(255,80,100,255));C2D_DrawRectSolid(x-1,y-14,.51f,3,14,COL(255,220,70,255));}char b[24];snprintf(b,sizeof b,"%d/6",gGiftsGot);text(b,gWorldX-cx,gWorldY-cy-44,.5f,COL(255,220,70,255),true);}
static void radarDraw(){
 if(!hasItem(25)||gJ)return;float x=TOP_W-64,y=38;C2D_DrawRectSolid(x,y,.88f,60,60,COL(8,18,40,210));
 auto dot=[&](float wx,float wy,u32 col){float px=(wx-P.x)/12+30,py=(wy-P.y)/12+30;if(px>2&&px<58&&py>2&&py<58)C2D_DrawRectSolid(x+px-1,y+py-1,.9f,3,3,col);};
 for(const Enemy& e:gE)if(e.on&&(e.boss||e.shiny))dot(e.x,e.y,e.shiny?COL(80,255,255,255):COL(255,60,60,255));
 for(const Pick& p:gP)if(p.on&&p.kind>=3)dot(p.x,p.y,COL(255,215,70,255));
 for(const auto& o:gWorldObjects)if(o.used&&o.charge>0)dot(o.x,o.y,o.kind?COL(80,160,255,255):COL(255,180,60,255));
 if(gWorldKind==3||gWorldKind==5)dot(gWorldX,gWorldY,COL(255,160,80,255));
 if(gWorldKind==5)for(const auto& gift:gGifts)if(gift.state<2)dot(gift.x,gift.y,COL(255,100,150,255));
 if(gPortal)dot(gPortalX,gPortalY,COL(200,100,255,255));if(gLost.on)dot(gLost.x,gLost.y,COL(80,255,140,255));dot(P.x,P.y,COL(255,255,255,255));
}
