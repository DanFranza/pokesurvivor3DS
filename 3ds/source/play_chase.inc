#include "chase_obstacles.h"
static ChaseObstacles::Obstacle gChaseObstacles[24];
static float gChaseTimers[4],gChaseWave,gChaseSlideX,gChaseSlideY,gChaseWaveMax=320,gChaseWaveSpeed=260,gChaseWavePct=.08f;static int gChasePhase;
static ChaseObstacles::Obstacle* chaseObstacleAdd(int kind,float x,float y,float warn,float life,float radius,float vx=0,float vy=0){
 for(auto& o:gChaseObstacles)if(!o.on){o={};o.on=true;o.kind=kind;o.x=x;o.y=y;o.warn=warn;o.life=life;o.radius=radius;o.vx=vx;o.vy=vy;return &o;}return nullptr;
}
static void chasePattern(int pattern,int count){
 using namespace ChaseObstacles;
 if(pattern==Hide){gChaseHide=4.5f;banner(T("¡Se ha escondido entre los cristales!"),3);return;}
 if(pattern==Avalanche){int gap=rnd()%6;for(int i=0;i<6;i++)if(i!=gap&&i!=gap+1)chaseObstacleAdd(Snowball,-180+i*72,P.y-150,1.1f,5,18,0,230);banner(T("¡ALUD!"),2);return;}
 if(pattern==Cane||pattern==IceWall){float gap=frange(-120,120);for(int i=0;i<7;i++){float x=-210+i*70;if(fabsf(x-gap)<65)continue;chaseObstacleAdd(Wall,x,P.y-130,.9f,7,26);}return;}
 for(int i=0;i<count;i++){
  float x=P.x+frange(-90,90),y=P.y+frange(-70,35);
  if(pattern==ThrowGift)chaseObstacleAdd(Gift,i?x:P.x+P.vx*.6f,i?y:P.y+P.vy*.6f,.95f+.16f*i,1.5f+.16f*i,24);
  else if(pattern==ThrowVolt||pattern==Machine)chaseObstacleAdd(Voltorb,x,P.y-frange(70,170),.75f,7,12);
  else if(pattern==ThrowBall)chaseObstacleAdd(Snowball,gE[gChaseSlot].x+40*i,gE[gChaseSlot].y+30,.8f,6,15,0,200+20*gChase.loop+fminf(60,gTime/8));
  else if(pattern==ThrowCrack)chaseObstacleAdd(Crack,x,y,1.35f+.25f*i,5,30);
  else if(pattern==ThrowIce)chaseObstacleAdd(Ice,x,P.y-frange(30,170),1,6,36);
  else if(pattern==ThrowIcicle)chaseObstacleAdd(Icicle,i?x:P.x+P.vx*.8f,i?y:P.y+P.vy*.8f,1.05f+.12f*i,1.6f+.12f*i,15);
  else if(pattern==ThrowPress)chaseObstacleAdd(Press,x,P.y-frange(40,150),1.25f,2,35);
 }
}
static void chaseObstaclesStep(float dt){for(auto& o:gChaseObstacles)if(o.on){ChaseObstacles::step(o,dt);if(!o.on)continue;
 using namespace ChaseObstacles;
 if(o.kind==Raid){o.drop-=dt;if(o.drop<=0&&o.time<o.life*.92f){o.drop=.42f;auto* gift=chaseObstacleAdd(Gift,clampf(o.x+frange(-30,30),-190,190),clampf(o.y+frange(-60,120),-240,110),.6f,1.2f,42);if(gift)gift->pct=.08f;}continue;}
 if(o.kind==Claw){auto& boss=gE[gChaseSlot];o.x=boss.x;o.y=boss.y-8;if(armed(o)&&!o.hit){o.hit=true;if(ChaseBoss::sector(P.x-o.x,P.y-o.y,o.angle))hurtPlayer(P.maxHp*.11f,0,boss.di,true);}continue;}
 if(o.kind==YawnCloud){float d=hypotf(P.x-o.x,P.y-o.y);if(d>1){o.x+=(P.x-o.x)/d*34*dt;o.y+=(P.y-o.y)/d*34*dt;}o.inside=d<o.radius?o.inside+dt:fmaxf(0,o.inside-dt);if(o.inside>1.1f){P.restT=fmaxf(P.restT,3.2f);o.on=false;}continue;}
 if(o.kind==SlamTarget){if(armed(o)&&!o.hit){o.hit=true;if(touching(o,P.x,P.y,7))hurtPlayer(P.maxHp*.16f,0,-1,true);}continue;}
 if(o.kind==Iceball){if(o.x< -220+o.radius){o.x=-220+o.radius;o.vx=fabsf(o.vx);}if(o.x>220-o.radius){o.x=220-o.radius;o.vx=-fabsf(o.vx);}if(o.y< -280+o.radius){o.y=-280+o.radius;o.vy=fabsf(o.vy);}if(o.y>140-o.radius){o.y=140-o.radius;o.vy=-fabsf(o.vy);}o.cd=fmaxf(0,o.cd-dt);if(o.cd<=0&&touching(o,P.x,P.y,7)){hurtPlayer(P.maxHp*.1f,0,-1,true);o.cd=.8f;}continue;}
 if(o.returned&&gChaseSlot>=0){auto& boss=gE[gChaseSlot];float d=hypotf(boss.x-o.x,boss.y-o.y);if(d<o.radius+boss.r&&gChasePhasePause<=0&&gChaseHide<=0){gChase.hit(gChase.maxSack*.045f);boss.hp=gChase.sack;o.on=false;continue;}if(d>1){o.vx=(boss.x-o.x)/d*330;o.vy=(boss.y-o.y)/d*330;}continue;}
 if(ChaseObstacles::touching(o,P.x,P.y,7)){if(o.kind==ChaseObstacles::Voltorb){o.returned=true;o.life=o.time+3;fxRing(o.x,o.y,5,30,0xffd23f,.25f,3);}
 else if(o.kind==ChaseObstacles::Wall){float d=hypotf(P.x-o.x,P.y-o.y);if(d>.01f){P.x=o.x+(P.x-o.x)*(o.radius+8)/d;P.y=o.y+(P.y-o.y)*(o.radius+8)/d;}}
 else{hurtPlayer(P.maxHp*(o.pct>0?o.pct:o.kind==ChaseObstacles::Press?.3f:o.kind==ChaseObstacles::Snowball?.13f:.16f),0,-1,true);if(o.kind==ChaseObstacles::Crack||o.kind==ChaseObstacles::Ice)P.slowT=fmaxf(P.slowT,1.5f);if(o.kind!=ChaseObstacles::Crack&&o.kind!=ChaseObstacles::Ice)o.on=false;}}}}
#include "play_chase_boss.inc"
static void chaseReward(){if(!gChase.loop&&gSave.chaseBestSeconds==0)gSave.chaseFlags|=3;unsigned time=(unsigned)gTime;if(!gSave.chaseBestSeconds||time<gSave.chaseBestSeconds)gSave.chaseBestSeconds=time;gSave.chaseWins++;int box=boxSeasonalDrop();if(box>=0)banner(T(RewardBoxes::boxNames[box]),4);saveWrite();}
static void chaseStage(){
 sprLoad(4634);gChaseBoss.reset();gChaseJump=0;
 for(auto& obstacle:gChaseObstacles)obstacle={};
 for(int i=0;i<4;i++)gChaseTimers[i]=ChaseObstacles::patterns[gChase.stage][i].seconds;gChaseHide=gChasePhasePause=gChaseWave=gChaseSlideX=gChaseSlideY=0;gChasePhase=1;
 memset(gE,0,sizeof gE);memset(gS,0,sizeof gS);memset(gES,0,sizeof gES);memset(gH,0,sizeof gH);memset(gF,0,sizeof gF);memset(gP,0,sizeof gP);
 static const int tiles[6]={3,8,1,7,8,19};gTierNow=gChase.stage;gSet=tiles[gChase.stage];tilesLoad(gSet);pcInvalidate();gArena=false;P.x=0;P.y=0;P.vx=P.vy=0;P.hp=P.maxHp;P.invuln=3;gChaseReset=0;gChaseMob=2;
 int di=dexIndexOf(143);Def d={};d.di=di;d.hp=gChase.maxSack;d.spd=0;d.dmg=10;gChaseSlot=spawnEnemy(d,0,-80,true,false,gTime);if(gChaseSlot>=0){auto& e=gE[gChaseSlot];e.hp=e.maxHp=gChase.maxSack;e.shiny=false;e.r=24;}
 banner(T(SeasonalChase::stages[gChase.stage].name),4);musicPlay(MUS_BATTLE);
}
void playChaseEndless(){if(gChaseActive&&gChase.endless()){gPS=PS_RUN;chaseStage();}}
static void chaseStep(float dt){
 if(gChaseSlot<0||!gE[gChaseSlot].on){gPS=PS_OVER;return;}Enemy& boss=gE[gChaseSlot];
 auto result=gChase.step(dt,P.hp<=0||gChaseReset>0,gChaseHide<=0&&distf(P.x,P.y,boss.x,boss.y)>480);
 if(result==SeasonalChase::GameOver){gPS=PS_OVER;return;}if(result==SeasonalChase::LifeLost){chaseStage();return;}
 if(gChase.pending){boss.hp=0;if(gChase.stage==5){chaseReward();gPS=PS_CHASE_WIN;return;}if(distf(P.x,P.y,boss.x,boss.y)<50&&gChase.enterPortal()){gBonds++;chaseStage();if(gChase.stage==5){gCur->powerOffer=true;gPS=PS_LEVELUP;}}return;}
 if(gChase.phase>gChasePhase){gChasePhase=gChase.phase;gChaseBoss.setPhase(gChase.phase-1);for(auto& obstacle:gChaseObstacles)obstacle={};for(int i=0;i<2+gChase.phase;i++){int di=dexIndexOf(225);if(di>=0){Def d=defFor(di,gTierNow);spawnEnemy(d,frange(-170,170),-230+i*20,false,false,gTime);}}gChaseJump=0;gChasePhasePause=1.6f;chaseWaveStart(320,260,.08f);dropPick(2,P.x+40,P.y,1);banner(T(gChasePhase==2?"¡Snorlax Papá Noel se ha enfadado!":"¡Última fase! ¡Está furioso!"),3);}
 if(gChasePhasePause>0)gChasePhasePause=fmaxf(0,gChasePhasePause-dt);
 if(gChaseWave>0){float before=gChaseWave;gChaseWave+=gChaseWaveSpeed*dt;if(before<gChaseWaveMax&&gChaseWave>=distf(P.x,P.y,boss.x,boss.y)-8&&before<=distf(P.x,P.y,boss.x,boss.y)+8)hurtPlayer(P.maxHp*gChaseWavePct,0,-1,true);if(gChaseWave>=gChaseWaveMax)gChaseWave=0;}
 if(gChaseHide>0){gChaseHide-=dt;if(gChaseHide<=0){boss.x=P.x;boss.y=P.y-180;}}
 if(!SeasonalChase::stages[gChase.stage].arena){boss.y-=fminf(72,P.spd*P.spdMul*.78f)*dt;boss.x=sinf(gChase.elapsed*.45f)*90;}boss.dir=0;boss.moving=true;
 if(gChase.stage==5){P.y=clampf(P.y,-280,140);chaseBossStep(dt,boss);}
 if(gChase.stage==1){float blend=1-expf(-4.5f*dt);gChaseSlideX+=(P.vx-gChaseSlideX)*blend;gChaseSlideY+=(P.vy-gChaseSlideY)*blend;P.x+=(gChaseSlideX-P.vx)*dt;P.y+=(gChaseSlideY-P.vy)*dt;}
 if(gChase.stage==3)P.x+=((int)floorf(P.y/160)&1?1:-1)*36*dt;
 if(gChase.stage==4){float gust=fmodf(gChase.elapsed,12);if(gust>7)P.x+=(gust<9?12:65)*sinf(gChase.elapsed*.3f)*dt;}
 P.x=clampf(P.x,-220,220);
 chaseObstaclesStep(dt);
 if(gChase.stage<5)for(int i=0;i<4;i++){auto pattern=ChaseObstacles::patterns[gChase.stage][i];if(pattern.seconds<=0)continue;gChaseTimers[i]-=dt;if(gChaseTimers[i]<=0&&gChasePhasePause<=0){gChaseTimers[i]=pattern.seconds/(1+.2f*(gChase.phase-1)+.12f*gChase.loop);chasePattern(pattern.pattern,pattern.count+(pattern.pattern==ChaseObstacles::ThrowIcicle?(gChase.loop<2?gChase.loop:2):0));}}

 gChaseMob-=dt;if(gChaseMob<=0){gChaseMob=2.5f;int alive=0;for(const Enemy& e:gE)if(e.on)alive++;if(alive<18){auto stage=SeasonalChase::stages[gChase.stage];int di=dexIndexOf(stage.mobs[rnd()%stage.count]);if(di>=0){Def d=defFor(di,gTierNow);spawnEnemy(d,P.x+frange(-150,150),P.y-180,false,false,gTime);}}}
 if(gChase.elapsed>SeasonalChase::stages[gChase.stage].seconds&&!SeasonalChase::stages[gChase.stage].arena)boss.y-=30*dt;
}
static void chaseDraw(float cx,float cy){if(!gChaseActive||gChaseSlot<0)return;const Enemy& boss=gE[gChaseSlot];float x=boss.x-cx,y=boss.y-cy;
 if(gChaseWave>0)ringDraw(x,y,gChaseWave,4,rgbA(0xffd23f,230),.89f);
 if(gChase.pending&&gChase.stage<5){ringDraw(x,y,28,5,rgbA(0xb78bff,230),.89f);}
 if(gChase.stage==5&&gChaseBoss.attack==ChaseBoss::Roll&&gChaseBoss.rollT<.7f)quadLine(x,y,x+cosf(gChaseBoss.angle)*180,y+sinf(gChaseBoss.angle)*180,8,COL(255,135,70,130),.88f);
 if(gChase.stage==5&&gChaseBoss.sleep>0)text("Zzz",x+25,y-48,.6f,COL(215,175,255,255));
 for(const auto& o:gChaseObstacles)if(o.on){float ox=o.x-cx,oy=o.y-cy;bool ready=ChaseObstacles::armed(o);u32 color=o.returned?0xffd23f:o.kind==ChaseObstacles::Gift?0xff5068:o.kind==ChaseObstacles::Press?0x8e98ac:0xd9f4ff;
 if(o.kind==ChaseObstacles::Claw){float a=o.angle;quadLine(ox,oy,ox+136*cosf(a-.9f),oy+136*sinf(a-.9f),2,COL(255,160,70,170),.88f);quadLine(ox,oy,ox+136*cosf(a+.9f),oy+136*sinf(a+.9f),2,COL(255,160,70,170),.88f);for(int k=0;k<8;k++){float aa=a-.9f+k*1.8f/8,bb=a-.9f+(k+1)*1.8f/8;quadLine(ox+136*cosf(aa),oy+136*sinf(aa),ox+136*cosf(bb),oy+136*sinf(bb),ready?5:2,COL(255,170,70,190),.89f);}continue;}
 if(o.kind==ChaseObstacles::Raid){sprDraw(225,o.vx>0?2:1,gMs,true,ox,oy-38,nullptr,1.3f);continue;}
 if(o.kind==ChaseObstacles::YawnCloud){circle(ox,oy,36,COL(185,130,230,100),.89f);circle(ox-18,oy+8,26,COL(210,160,245,130),.89f);text("Z",ox,oy-13,.5f,COL(245,225,255,255),true);continue;}
 if(!ready){ringDraw(ox,oy,o.radius,2,rgbA(color,140),.88f);if(o.kind==ChaseObstacles::SlamTarget)circle(ox,oy,o.radius*fminf(1,o.time/o.warn),COL(255,90,60,55),.87f);continue;}
 if(o.kind==ChaseObstacles::SlamTarget){ringDraw(ox,oy,o.radius,4,COL(255,90,60,220),.89f);continue;}
 if(o.kind==ChaseObstacles::Gift){C2D_DrawRectSolid(ox-10,oy-10,.89f,20,20,rgbA(color,255));C2D_DrawRectSolid(ox-2,oy-10,.9f,4,20,COL(255,220,70,255));}
 else if(o.kind==ChaseObstacles::Voltorb){circle(ox,oy,12,COL(240,60,65,255),.89f);circle(ox,oy+4,8,COL(245,245,245,255),.9f);}
 else if(o.kind==ChaseObstacles::Press){C2D_DrawRectSolid(ox-o.radius,oy-o.radius,.89f,o.radius*2,o.radius*2,rgbA(color,220));}
 else if(o.kind==ChaseObstacles::Wall){C2D_DrawRectSolid(ox-26,oy-15,.89f,52,30,COL(180,225,250,230));}
 else if(o.kind==ChaseObstacles::Ice){circle(ox,oy,o.radius,COL(125,215,250,150),.89f);}
 else if(o.kind==ChaseObstacles::Crack){quadLine(ox-25,oy-5,ox,oy+7,3,rgbA(color,255),.89f);quadLine(ox,oy+7,ox+23,oy-7,3,rgbA(color,255),.89f);}
 else{circle(ox,oy,o.kind==ChaseObstacles::Icicle?7:13,rgbA(color,255),.89f);if(o.kind==ChaseObstacles::Iceball)ringDraw(ox,oy,15,2,COL(140,210,255,255),.9f);}
 }
 char label[80];snprintf(label,sizeof label,"%s %d/6 · %d",T("Persecución navideña"),gChase.stage+1,gChase.lives);text(label,200,34,.43f,COL(255,230,150,255),true);
}
