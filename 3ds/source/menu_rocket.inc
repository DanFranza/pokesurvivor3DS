// Casino rules follow the official offline implementation. No network request
// or account balance is involved: this menu uses the native SD save balance.
#include "casino_rules.h"
static struct RocketMenu {
 int page,bet,lastGame,used[4],reels[3],safe,shots,findRound,pathN,pathAt;unsigned opened,bombs;
 int reward;float time,resultT,netT,netX,netY,runnerX,runnerY,angle,turn,pause,speed;
 struct Point{float t,x;}path[16];
 struct Crowd{int dex;float x,y,vx,vy,turn;}crowd[10];int crowdN;
 char result[96];
}gRocket;
static void rocketBegin(){gRocket={};gRocket.bet=0;gRocket.page=0;}
static void rocketResult(const char* label,int reward=0){gRocket.page=5;gRocket.reward=reward;snprintf(gRocket.result,sizeof gRocket.result,"%s",T(label));if(reward>0){gSave.coins+=reward;saveWrite();}sfxPlay(reward>0?SFX_LEVEL:SFX_HURT);}
static bool rocketBet(int game,int cost){if(gRocket.used[game]>=(game==3?1:3)||gSave.coins<cost||saveReadOnly())return false;gSave.coins-=cost;saveWrite();if(!saveLastWriteOK()){gSave.coins+=cost;return false;}gRocket.lastGame=game;gRocket.used[game]++;return true;}
static void rocketFind(){gRocket.page=7;gRocket.time=0;gRocket.crowdN=6+gRocket.findRound*2;
 static const int lookalikes[10]={172,26,311,312,417,587,702,777,877,921};
 int ids[10];ids[0]=25;for(int i=1;i<gRocket.crowdN;i++)ids[i]=gRocket.findRound&&i==1?778:lookalikes[i-1];
 for(int i=gRocket.crowdN-1;i>0;i--){int j=rnd()%(i+1),t=ids[i];ids[i]=ids[j];ids[j]=t;}
 float speed=30+20*gRocket.findRound;for(int i=0;i<gRocket.crowdN;i++){float a=frange(0,6.2832f);gRocket.crowd[i]={ids[i],65.f+(i%5)*80,100.f+(i/5)*65,cosf(a)*speed,sinf(a)*speed,frange(.4f,1.6f)};}
}
static void rocketNet(){gRocket.page=8;gRocket.time=0;gRocket.shots=3;gRocket.netT=-1;gRocket.runnerX=240;gRocket.runnerY=160;gRocket.speed=170;gRocket.angle=frange(0,6.2832f);gRocket.turn=frange(.55f,1.1f);gRocket.pause=0;}
static void rocketTrap(){gRocket.page=6;gRocket.time=0;gRocket.pathN=1;gRocket.path[0]={0,-24};float x=-24,t=0;
 auto move=[&](float to,float speed){t+=fabsf(to-x)/speed;x=to;gRocket.path[gRocket.pathN++]={t,x};};
 auto wait=[&](float duration){t+=duration;gRocket.path[gRocket.pathN++]={t,x};};
 move(frange(110,150),80);wait(frange(.4f,.9f));int n=1+rnd()%2;for(int i=0;i<n;i++){move(frange(205,230),104);wait(frange(.3f,.9f));move(x-frange(25,75),88);wait(frange(.2f,.6f));}
 move(frange(215,230),104);wait(frange(.35f,1.35f));move(510,175);
}
static float rocketTrapX(){int i=1;while(i<gRocket.pathN&&gRocket.path[i].t<gRocket.time)i++;if(i>=gRocket.pathN)return 510;auto a=gRocket.path[i-1],b=gRocket.path[i];float f=clampf((gRocket.time-a.t)/fmaxf(.001f,b.t-a.t),0,1);return a.x+(b.x-a.x)*f;}
static void rocketStep(float dt){gRocket.time+=dt;
 if(gRocket.page==6&&gRocket.time>gRocket.path[gRocket.pathN-1].t)rocketResult("¡El Team Rocket sale volando otra vez!");
 if(gRocket.page==7){float limits[3]={5,4,3.5f};if(gRocket.time>limits[gRocket.findRound]){rocketResult("¡El Team Rocket sale volando otra vez!");return;}for(int i=0;i<gRocket.crowdN;i++){auto& c=gRocket.crowd[i];c.x+=c.vx*dt;c.y+=c.vy*dt*.7f;if(c.x<34||c.x>446){c.x=clampf(c.x,34,446);c.vx=-c.vx;}if(c.y<82||c.y>208){c.y=clampf(c.y,82,208);c.vy=-c.vy;}c.turn-=dt;if(c.turn<=0){float a=frange(0,6.2832f),v=30+20*gRocket.findRound;c.vx=cosf(a)*v;c.vy=sinf(a)*v;c.turn=frange(.4f,1.6f);}}}
 if(gRocket.page==8){if(gRocket.time>10){rocketResult("¡El Team Rocket sale volando otra vez!");return;}
 if(gRocket.pause>0){gRocket.pause-=dt;if(gRocket.pause<=0){gRocket.angle=frange(0,6.2832f);gRocket.turn=frange(.55f,1.1f);}}
 else{gRocket.runnerX+=cosf(gRocket.angle)*gRocket.speed*dt;gRocket.runnerY+=sinf(gRocket.angle)*gRocket.speed*dt*.7f;if(gRocket.runnerX<40||gRocket.runnerX>440){gRocket.runnerX=clampf(gRocket.runnerX,40,440);gRocket.angle=3.141593f-gRocket.angle;}if(gRocket.runnerY<100||gRocket.runnerY>208){gRocket.runnerY=clampf(gRocket.runnerY,100,208);gRocket.angle=-gRocket.angle;}gRocket.turn-=dt;if(gRocket.turn<=0)gRocket.pause=.12f;}
 if(gRocket.netT>=0){gRocket.netT-=dt;if(gRocket.netT<=0){gRocket.netT=-1;if(hypotf(gRocket.runnerX-gRocket.netX,gRocket.runnerY-14-gRocket.netY)<=22){gSave.rocketFlags|=2;saveWrite();rocketResult("¡Mewtwo Obsidiana desbloqueado!");}else{gRocket.speed*=1.2f;if(!gRocket.shots)rocketResult("¡El Team Rocket sale volando otra vez!");}}}
 }
}
static void drawRocketTop(u64 now){topBg();tileBg();text(T("Casino Rocket"),200,12,.85f,GOLD,true);sprDraw(52,0,now,false,110,170,nullptr,2.2f);sprDraw(202,0,now,false,290,170,nullptr,2.2f);textWrap(T(gRocket.page>=6?"Tres planes para atrapar a Pikachu":"El reloj de la partida está en pausa"),35,65,330,.55f,WHITE);snprintf(gTmp,sizeof gTmp,"%d",gSave.coins);icon(IC_COIN,166,205,.5f);text(gTmp,190,203,.6f,GOLD);}
static void drawRocket(){bgFill();headerBar("Casino Rocket",IC_COIN);int bet=CasinoRules::bets[gRocket.bet];
 if(gRocket.page==0){for(int i=0;i<3;i++){snprintf(gTmp,sizeof gTmp,"%d",CasinoRules::bets[i]);if(button(8+i*104,30,96,32,gTmp,gRocket.bet==i?GOLD_BTN:EDGE,.45f))gRocket.bet=i;}
 const char* names[4]={"Tragaperras","Voltorb escondido","Carrera Rocket","¡Atrapa a Pikachu!"};for(int i=0;i<4;i++){snprintf(gTmp,sizeof gTmp,"%s (%d)",T(names[i]),(i==3?1:3)-gRocket.used[i]);if(button(8+(i%2)*154,70+(i/2)*58,148,52,gTmp,EDGE,.38f)){gRocket.page=i+1;if(i==3)gRocket.page=4;}}
 if(button(8,198,304,34,"Salir del casino",COL(170,70,70,255),.55f)){playSetState(PS_RUN);gState=ST_PLAY;}return;}
 if(gRocket.page==1){text(T("Tres iguales: premio mayor"),160,40,.5f,GOLD,true);for(int i=0;i<3;i++){panel(25+i*94,80,82,58,EDGE,PANEL);snprintf(gTmp,sizeof gTmp,"%d",gRocket.reels[i]+1);text(gTmp,66+i*94,92,.8f,WHITE,true);}if(button(10,151,300,42,"Girar",GOLD_BTN,.7f)&&rocketBet(0,bet)){for(int i=0;i<3;i++)gRocket.reels[i]=CasinoRules::symbol(rnd());int* a=gRocket.reels;int reward=CasinoRules::payout(a[0],a[1],a[2])*bet;if(a[0]==5&&a[1]==5&&a[2]==5){gSave.rocketFlags|=1;saveWrite();}rocketResult(reward?"¡Premio!":"Sin premio",reward);}}
 if(gRocket.page==2){if(!gRocket.bombs){textWrap(T("Hay dos Voltorb. Cobra antes de que explote."),12,45,296,.55f,WHITE);if(button(10,110,300,48,"Jugar",GOLD_BTN,.65f)&&rocketBet(1,bet)){int a=rnd()%9,b;do b=rnd()%9;while(b==a);gRocket.bombs=(1u<<a)|(1u<<b);gRocket.opened=0;gRocket.safe=0;}}
 else{for(int i=0;i<9;i++){bool open=gRocket.opened&(1u<<i);if(button(20+(i%3)*94,34+(i/3)*43,86,38,open?"✓":"?",open?COL(60,140,80,255):EDGE,.6f)&&!open){gRocket.opened|=1u<<i;if(gRocket.bombs&(1u<<i)){gRocket.bombs=0;rocketResult("¡Voltorb!");return;}gRocket.safe++;if(gRocket.safe==7){int reward=CasinoRules::cash(bet,7);gRocket.bombs=0;rocketResult("¡Premio!",reward);return;}}}snprintf(gTmp,sizeof gTmp,"%s %d",T("Cobrar"),CasinoRules::cash(bet,gRocket.safe));if(button(10,166,300,29,gTmp,GOLD_BTN,.5f)&&gRocket.safe){int reward=CasinoRules::cash(bet,gRocket.safe);gRocket.bombs=0;rocketResult("¡Premio!",reward);return;}}}
 if(gRocket.page==3){for(int i=0;i<4;i++){int di=dexIndexOf(CasinoRules::runners[i]);snprintf(gTmp,sizeof gTmp,"%s ×%d",di>=0?pname(di):"?",CasinoRules::odds[i]);if(button(10+(i%2)*154,46+(i/2)*65,146,56,gTmp,EDGE,.45f)&&rocketBet(2,bet)){int win=CasinoRules::race(frand());rocketResult(win==i?"¡Tu corredor gana!":"Otro corredor gana",win==i?bet*CasinoRules::odds[i]:0);return;}}}
 if(gRocket.page==4){textWrap(T("Tres planes seguidos. Un fallo termina el intento. Premio: Mewtwo Obsidiana."),12,48,296,.55f,WHITE);if(button(10,145,300,45,"10000: atrapar a Pikachu",GOLD_BTN,.5f)&&rocketBet(3,10000))rocketTrap();}
 if(gRocket.page==5){textWrap(gRocket.result,12,45,296,.65f,WHITE);if(gRocket.lastGame==0){for(int i=0;i<3;i++){snprintf(gTmp,sizeof gTmp,gRocket.reels[i]==5?"R":"%d",gRocket.reels[i]+1);text(gTmp,65+i*95,90,.75f,gRocket.reels[i]==5?COL(255,70,90,255):GOLD,true);}}if(gRocket.reward){snprintf(gTmp,sizeof gTmp,"+%d",gRocket.reward);text(gTmp,160,116,.8f,GOLD,true);}if(button(10,165,300,42,"Otros juegos",GOLD_BTN,.6f)){gRocket.page=0;gRocket.bombs=0;}}
 if(gRocket.page==6){text(T("Abre la trampa al pisar las hojas"),160,30,.4f,GOLD,true);C2D_DrawRectSolid(189,130,.2f,23,30,COL(80,160,80,255));sprDraw(25,0,osGetTime(),true,rocketTrapX()*2/3,140,nullptr,1);if(button(10,174,300,50,"Abrir trampa",GOLD_BTN,.7f)){if(CasinoRules::trapHit(rocketTrapX())){gRocket.findRound=0;rocketFind();}else rocketResult("¡El Team Rocket sale volando otra vez!");}}
 if(gRocket.page==7){text(T("Toca al Pikachu verdadero"),160,28,.5f,GOLD,true);for(int i=0;i<gRocket.crowdN;i++){auto c=gRocket.crowd[i];sprDraw(c.dex,0,osGetTime(),true,c.x*2/3,35+c.y*2/3,nullptr,.9f);}if(gTap){float x=gTp.px*1.5f,y=(gTp.py-35)*1.5f;int found=-1;float best=28;for(int i=0;i<gRocket.crowdN;i++){auto c=gRocket.crowd[i];float d=hypotf(c.x-x,c.y-14-y);if(d<best){best=d;found=i;}}if(found>=0){if(gRocket.crowd[found].dex!=25)rocketResult("¡El Team Rocket sale volando otra vez!");else if(++gRocket.findRound==3)rocketNet();else rocketFind();}}}
 if(gRocket.page==8){text(T("Toca para lanzar la red"),160,28,.5f,GOLD,true);sprDraw(25,0,osGetTime(),true,gRocket.runnerX*2/3,35+gRocket.runnerY*2/3,nullptr,1);snprintf(gTmp,sizeof gTmp,"%d",gRocket.shots);text(gTmp,12,196,.65f,GOLD);if(gRocket.netT>=0){C2D_DrawRectSolid(gRocket.netX*2/3-14,35+gRocket.netY*2/3-14,.5f,28,28,COL(230,230,255,90));}if(gTap&&gTp.py>55&&gTp.py<190&&gRocket.netT<0&&gRocket.shots){gRocket.shots--;gRocket.netX=gTp.px*1.5f;gRocket.netY=(gTp.py-35)*1.5f;gRocket.netT=.4f;}}
 if(gRocket.page<6&&gRocket.page!=5&&!(gRocket.page==2&&gRocket.bombs)&&button(10,202,300,32,"Otros juegos",EDGE,.5f))gRocket.page=0;
}
