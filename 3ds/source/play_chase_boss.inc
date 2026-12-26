static void chaseWaveStart(float maximum,float speed,float percent){gChaseWave=.001f;gChaseWaveMax=maximum;gChaseWaveSpeed=speed;gChaseWavePct=percent;}
static void chaseBossHazard(int kind,float x,float y,float warn,float life,float radius,float percent,float vx=0,float vy=0){auto* o=chaseObstacleAdd(kind,x,y,warn,life,radius,vx,vy);if(o)o->pct=percent;}
static void chaseBossRelease(Enemy& boss,ChaseBoss::Attack attack){
 using namespace ChaseObstacles;int phase=gChaseBoss.phase;float angle=atan2f(P.y-boss.y,P.x-boss.x);
 if(attack==ChaseBoss::Volley){int count=3+phase;float start=frange(0,6.283185f);for(int i=0;i<count;i++){float a=start+i*6.283185f/count;chaseBossHazard(Voltorb,clampf(P.x+150*cosf(a),-180,180),clampf(P.y+120*sinf(a),-240,100),.7f+.08f*i,7,12,.1f);}banner(T("¡Ráfaga de Voltorb!"),1.5f);}
 if(attack==ChaseBoss::Gifts){for(int i=0;i<6+2*phase;i++){float x=i?P.x+frange(-230,230):P.x+P.vx*.9f,y=i?P.y+frange(-170,170):P.y+P.vy*.9f;chaseBossHazard(Gift,clampf(x,-180,180),clampf(y,-240,100),.8f+.12f*i,1.4f+.12f*i,36,.12f);}banner(T("¡Regalos para todos!"),1.5f);}
 if(attack==ChaseBoss::Iceball){int count=3+phase;for(int i=0;i<count;i++){float a=angle+.45f*(i-(count-1)*.5f);chaseBossHazard(Iceball,boss.x,boss.y,0,6.5f,15,.1f,cosf(a)*(160+20*phase),sinf(a)*(160+20*phase));}banner(T("¡Bola Hielo!"),1.5f);}
 if(attack==ChaseBoss::Yawn){for(int i=0;i<3;i++)chaseBossHazard(YawnCloud,boss.x+70*(i-1),boss.y+20,0,7+i,48,0);banner(T("¡Bostezo…!"),1.5f);}
 if(attack==ChaseBoss::Raid){for(int i=0;i<2+(phase>1);i++){bool left=rnd()&1;float duration=3-.3f*phase;auto* o=chaseObstacleAdd(Raid,left?-280:280,clampf(P.y+110*(i-.5f),-230,90),0,duration,12,(left?560:-560)/duration,0);if(o)o->drop=.35f;}sprLoad(225);banner(T("¡Delibird, al ataque!"),1.5f);}
}
static void chaseBossStep(float dt,Enemy& boss){
 using namespace ChaseObstacles;auto& ai=gChaseBoss;if(gChasePhasePause>0)return;
 ai.touchCd=fmaxf(0,ai.touchCd-dt);
 if(ai.sleep>0){ai.sleep=fmaxf(0,ai.sleep-dt);gChase.sack=ai.heal(gChase.sack,gChase.maxSack,dt);boss.hp=gChase.sack;boss.moving=false;if(ai.sleep<=0){ai.cd=1;banner(T("¡Jo, jo, jo! ¡Como nuevo!"),2);}return;}
 if(ai.recover>0){ai.recover=fmaxf(0,ai.recover-dt);boss.moving=false;return;}
 // The contact hit and rolling hit are separate attacks in the web AI.
 float dx=P.x-boss.x,dy=P.y-(boss.y-6);if(ai.touchCd<=0&&P.invuln<=0&&dx*dx/(31*31)+dy*dy/(22*22)<1){hurtPlayer(P.maxHp*.2f,0,boss.di,true);ai.touchCd=.9f;float d=fmaxf(1,hypotf(dx,dy));P.x+=46*dx/d;P.y+=46*dy/d;}
 if(ai.attack!=ChaseBoss::Idle){ai.t+=dt;
  if(ai.attack==ChaseBoss::Slam){float k=fminf(1,ai.t/1.05f);boss.x=ai.fromX+(ai.targetX-ai.fromX)*k;boss.y=ai.fromY+(ai.targetY-ai.fromY)*k;gChaseJump=k>=1?0:170*sinf(k*3.141593f);if(k>=1&&!ai.landed){ai.landed=true;gChaseJump=0;chaseWaveStart(260+30*ai.phase,240,.09f);shake(.6f);sfxPlay(SFX_BOSS);}if(ai.t>1.95f)ai.finish(1.6f);return;}
  if(ai.attack==ChaseBoss::Roll){ai.rollT+=dt;if(ai.rollT<.7f){boss.moving=false;return;}boss.x+=cosf(ai.angle)*560*dt;boss.y+=sinf(ai.angle)*560*dt;boss.moving=true;if(!ai.rollHit&&distf(P.x,P.y,boss.x,boss.y)<boss.r+13){ai.rollHit=true;hurtPlayer(P.maxHp*.15f,0,boss.di,true);}if(boss.x<-170||boss.x>170||boss.y<-220||boss.y>80||ai.rollT>2.7f){boss.x=clampf(boss.x,-170,170);boss.y=clampf(boss.y,-220,80);shake(.3f);if(--ai.rolls>0){ai.rollT=0;ai.rollHit=false;ai.angle=atan2f(P.y-boss.y,P.x-boss.x);}else{ai.finish(1.8f);ai.recover=1.2f;}}return;}
  if(ai.t>=.6f){chaseBossRelease(boss,ai.attack);ai.finish(2.1f-.25f*ai.phase);}return;
 }
 ai.clawCd-=dt;ai.rollerCd-=dt*(distf(P.x,P.y,boss.x,boss.y)<150?1.5f:1);
 if(ai.clawCd<=0&&distf(P.x,P.y,boss.x,boss.y-8)<150){static const float delays[]={4.6f,3.9f,3.2f},warn[]={.64f,.58f,.5f};ai.clawCd=delays[ai.phase]*frange(.85f,1.15f);auto* o=chaseObstacleAdd(Claw,boss.x,boss.y-8,warn[ai.phase],warn[ai.phase]+.26f,136);if(o){o->angle=atan2f(P.y-o->y,P.x-o->x);o->pct=.11f;}ai.recover=warn[ai.phase]+.3f;banner(T("¡Zarpazo!"),1);return;}
 if(ai.rollerCd<=0){static const float delays[]={7,6,5},speeds[]={315,330,345},warn[]={.85f,.8f,.7f};ai.rollerCd=delays[ai.phase]*frange(.8f,1.2f);float a=atan2f(P.y+P.vy*.2f-boss.y-10,P.x+P.vx*.2f-boss.x);int count=ai.phase?2:1;for(int i=0;i<count;i++){float angle=a+(i?frange(.22f,.4f):0);chaseBossHazard(Roller,boss.x,boss.y+10,warn[ai.phase],4,13,.09f,cosf(angle)*(speeds[ai.phase]-25*i),sinf(angle)*(speeds[ai.phase]-25*i));}}
 float tx=clampf(P.x+140*sinf(gTime*.6f),-150,150),ty=clampf(P.y-190,-190,0),mx=tx-boss.x,my=ty-boss.y,d=fmaxf(1,hypotf(mx,my)),step=fminf(d,(70+18*ai.phase)*dt);boss.x+=mx/d*step;boss.y+=my/d*step;boss.moving=d>6;boss.dir=fabsf(dx)>fabsf(dy)?(dx>0?2:1):(dy>0?0:3);
 ai.cd-=dt*(1+.18f*ai.phase)*(1+.12f*gChase.loop);if(ai.cd>0)return;
 if(ai.shouldRest(gChase.sack,gChase.maxSack)){ai.rest();banner(T("¡Snorlax se ha dormido! ¡Despiértale a golpes!"),3);return;}
 auto attack=ChaseBoss::choose(ai.phase,ai.last,rnd());ai.begin(attack);ai.fromX=boss.x;ai.fromY=boss.y;ai.targetX=clampf(P.x,-180,180);ai.targetY=clampf(P.y,-230,90);ai.angle=atan2f(P.y-boss.y,P.x-boss.x);
 if(attack==ChaseBoss::Slam){chaseBossHazard(SlamTarget,ai.targetX,ai.targetY,1.05f,1.2f,92,.16f);banner(T("¡Golpe Cuerpo!"),1.5f);}
 if(attack==ChaseBoss::Roll)banner(T("¡Desenrollar!"),1.5f);
}
