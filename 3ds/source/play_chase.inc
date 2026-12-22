#include "chase_obstacles.h"
static ChaseObstacles::Obstacle gChaseObstacles[24];
static void chaseObstacleSpawn(){for(auto& o:gChaseObstacles)if(!o.on){int k=ChaseObstacles::kindFor(gChase.stage,rnd());o={};o.on=true;o.kind=k;o.x=P.x+frange(-90,90);o.y=P.y-140;o.warn=.8f;o.life=5;o.radius=k==ChaseObstacles::Press?26:k==ChaseObstacles::Crack?32:12;if(k==ChaseObstacles::Crack||k==ChaseObstacles::Press){o.y=P.y+frange(-65,45);o.life=3;}else{o.vy=k==ChaseObstacles::Icicle?180:90;o.vx=frange(-20,20);}return;}}
static void chaseObstaclesStep(float dt){for(auto& o:gChaseObstacles)if(o.on){ChaseObstacles::step(o,dt);if(!o.on)continue;
 if(o.returned&&gChaseSlot>=0){auto& boss=gE[gChaseSlot];float d=hypotf(boss.x-o.x,boss.y-o.y);if(d<o.radius+boss.r){damageEnemyRaw(boss,gChase.maxSack*.045f);o.on=false;continue;}if(d>1){o.vx=(boss.x-o.x)/d*330;o.vy=(boss.y-o.y)/d*330;}continue;}
 if(ChaseObstacles::touching(o,P.x,P.y,7)){if(o.kind==ChaseObstacles::Voltorb){o.returned=true;o.life=o.time+3;fxRing(o.x,o.y,5,30,0xffd23f,.25f,3);}else{hurtPlayer(P.maxHp*(o.kind==ChaseObstacles::Press?.3f:.16f),1,-1);if(o.kind==ChaseObstacles::Crack)P.slowT=fmaxf(P.slowT,1.5f);if(o.kind!=ChaseObstacles::Crack)o.on=false;}}}}
static void chaseReward(){if(!gChase.loop&&gSave.chaseBestSeconds==0)gSave.chaseFlags|=3;unsigned time=(unsigned)gTime;if(!gSave.chaseBestSeconds||time<gSave.chaseBestSeconds)gSave.chaseBestSeconds=time;gSave.chaseWins++;int box=boxSeasonalDrop();if(box>=0)banner(T(RewardBoxes::boxNames[box]),4);saveWrite();}
static void chaseStage(){
 sprLoad(4634);
 for(auto& obstacle:gChaseObstacles)obstacle={};
 memset(gE,0,sizeof gE);memset(gS,0,sizeof gS);memset(gES,0,sizeof gES);memset(gH,0,sizeof gH);memset(gF,0,sizeof gF);memset(gP,0,sizeof gP);
 static const int tiles[6]={3,8,1,7,8,19};gTierNow=gChase.stage;gSet=tiles[gChase.stage];tilesLoad(gSet);pcInvalidate();gArena=false;P.x=0;P.y=0;P.vx=P.vy=0;P.hp=P.maxHp;P.invuln=3;gChaseReset=0;gChaseThrow=2;gChaseMob=2;
 int di=dexIndexOf(143);Def d={};d.di=di;d.hp=gChase.maxSack;d.spd=0;d.dmg=10;gChaseSlot=spawnEnemy(d,0,-80,true,false,gTime);if(gChaseSlot>=0){auto& e=gE[gChaseSlot];e.hp=e.maxHp=gChase.maxSack;e.shiny=false;e.r=24;}
 banner(T(SeasonalChase::stages[gChase.stage].name),4);musicPlay(MUS_BATTLE);
}
void playChaseEndless(){if(gChaseActive&&gChase.endless()){gPS=PS_RUN;chaseStage();}}
static void chaseStep(float dt){
 if(gChaseSlot<0||!gE[gChaseSlot].on){gPS=PS_OVER;return;}Enemy& boss=gE[gChaseSlot];
 auto result=gChase.step(dt,P.hp<=0||gChaseReset>0,distf(P.x,P.y,boss.x,boss.y)>480);
 if(result==SeasonalChase::GameOver){gPS=PS_OVER;return;}if(result==SeasonalChase::LifeLost){chaseStage();return;}
 if(gChase.pending){boss.hp=0;if(gChase.stage==5){chaseReward();gPS=PS_CHASE_WIN;return;}if(distf(P.x,P.y,boss.x,boss.y)<50&&gChase.enterPortal()){gBonds++;chaseStage();if(gChase.stage==5){gCur->powerOffer=true;gPS=PS_LEVELUP;}}return;}
 if(!SeasonalChase::stages[gChase.stage].arena){boss.y-=fminf(72,P.spd*P.spdMul*.78f)*dt;boss.x=sinf(gChase.elapsed*.45f)*90;}boss.dir=0;boss.moving=true;
 if(gChase.stage==1){P.x+=P.vx*dt*.2f;}if(gChase.stage==3)P.x+=sinf(gTime)*18*dt;if(gChase.stage==4)P.x+=sinf(gTime*.7f)*24*dt;
 chaseObstaclesStep(dt);
 gChaseThrow-=dt;if(gChaseThrow<=0){gChaseThrow=fmaxf(.6f,2.4f-gChase.stage*.18f);chaseObstacleSpawn();if(gChase.stage==5)chaseObstacleSpawn();}

 gChaseMob-=dt;if(gChaseMob<=0){gChaseMob=2.5f;int alive=0;for(const Enemy& e:gE)if(e.on)alive++;if(alive<18){auto stage=SeasonalChase::stages[gChase.stage];int di=dexIndexOf(stage.mobs[rnd()%stage.count]);if(di>=0){Def d=defFor(di,gTierNow);spawnEnemy(d,P.x+frange(-150,150),P.y-180,false,false,gTime);}}}
 if(gChase.elapsed>SeasonalChase::stages[gChase.stage].seconds&&!SeasonalChase::stages[gChase.stage].arena)boss.y-=30*dt;
}
static void chaseDraw(float cx,float cy){if(!gChaseActive||gChaseSlot<0)return;const Enemy& boss=gE[gChaseSlot];float x=boss.x-cx,y=boss.y-cy;
 if(gChase.pending&&gChase.stage<5){ringDraw(x,y,28,5,rgbA(0xb78bff,230),.89f);}
 for(const auto& o:gChaseObstacles)if(o.on){float ox=o.x-cx,oy=o.y-cy;bool ready=ChaseObstacles::armed(o);u32 color=o.returned?0xffd23f:o.kind==ChaseObstacles::Gift?0xff5068:o.kind==ChaseObstacles::Press?0x8e98ac:0xd9f4ff;if(!ready){ringDraw(ox,oy,o.radius,2,rgbA(color,140),.88f);continue;}
 if(o.kind==ChaseObstacles::Gift){C2D_DrawRectSolid(ox-10,oy-10,.89f,20,20,rgbA(color,255));C2D_DrawRectSolid(ox-2,oy-10,.9f,4,20,COL(255,220,70,255));}
 else if(o.kind==ChaseObstacles::Voltorb){circle(ox,oy,12,COL(240,60,65,255),.89f);circle(ox,oy+4,8,COL(245,245,245,255),.9f);}
 else if(o.kind==ChaseObstacles::Press){C2D_DrawRectSolid(ox-o.radius,oy-o.radius,.89f,o.radius*2,o.radius*2,rgbA(color,220));}
 else if(o.kind==ChaseObstacles::Crack){quadLine(ox-25,oy-5,ox,oy+7,3,rgbA(color,255),.89f);quadLine(ox,oy+7,ox+23,oy-7,3,rgbA(color,255),.89f);}
 else circle(ox,oy,o.kind==ChaseObstacles::Icicle?7:13,rgbA(color,255),.89f);
 }
 char label[80];snprintf(label,sizeof label,"%s %d/6 · %d",T("Persecución navideña"),gChase.stage+1,gChase.lives);text(label,200,34,.43f,COL(255,230,150,255),true);
}
