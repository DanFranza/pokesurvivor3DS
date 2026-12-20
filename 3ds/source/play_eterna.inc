// Dedicated encounter: fixed-size effects independent of the shared warning pool.
static void eternaSafe(float delay,float pct,int spots) {
    gEt.safeT=delay;gEt.safePct=pct;gEt.ns=spots;
    for(int i=0;i<spots;i++) {
        float a=i*6.283185f/spots+frange(-.3f,.3f),r=BossRules::cloudRadius(gEt.wallT)*.55f;
        gEt.sx[i]=gArenaX+cosf(a)*r;gEt.sy[i]=gArenaY+sinf(a)*r;
    }
}
static void eternaPool(float x,float y,float wait) {
    int slot=-1;for(int i=0;i<12;i++)if(gEt.pool[i].life<=0){slot=i;break;}
    if(slot<0)slot=gEt.poolNext++%12;
    gEt.pool[slot]={x,y,7+wait,wait,0};
}
static void eternaBegin(int slot) {
    memcpy(sE,gE,sizeof gE);sE[slot].on=false;memcpy(sP,gP,sizeof gP);memcpy(sF,gF,sizeof gF);
    Enemy boss=gE[slot];memset(gE,0,sizeof gE);gE[slot]=boss;
    memset(gS,0,sizeof gS);memset(gES,0,sizeof gES);memset(gH,0,sizeof gH);memset(gP,0,sizeof gP);memset(gF,0,sizeof gF);
    memset(&gEt,0,sizeof gEt);gEt.active=true;gEt.wallT=-1;gEt.oldHalf=ARENA_H;
    gArena=true;gArenaDead=false;gArenaT=gArenaEnd=0;ARENA_H=480;
    gArenaX=P.x;gArenaY=P.y;gWx=0;gPortal=false;gLost.on=false;
    for(int i=0;i<gNP;i++) {
        gSavedX[i]=gC[i].p.x;gSavedY[i]=gC[i].p.y;
        if(gC[i].dead){gC[i].dead=false;gC[i].p.hp=gC[i].p.maxHp*.3f;}gC[i].adead=false;
        gC[i].p.x=gArenaX+(i?30:-30);gC[i].p.y=gArenaY+200;gC[i].p.invuln=3.2f;gC[i].target=-1;
    }
    gE[slot].x=gArenaX;gE[slot].y=gArenaY;pcInvalidate();
}
static void eternaExit() {
    memcpy(gE,sE,sizeof gE);memcpy(gP,sP,sizeof gP);memcpy(gF,sF,sizeof gF);
    memset(gS,0,sizeof gS);memset(gES,0,sizeof gES);memset(gH,0,sizeof gH);
    for(int i=0;i<gNP;i++){if(gC[i].adead)gC[i].p.hp=gC[i].p.maxHp*.3f;gC[i].adead=false;gC[i].p.x=gSavedX[i];gC[i].p.y=gSavedY[i];gC[i].p.invuln=2;gC[i].target=-1;}
    ARENA_H=gEt.oldHalf;gArena=false;gEt.active=false;pcInvalidate();musicPlay(MUS_BATTLE);
}
static void eternaZones(float dt) {
    if(!gEt.active)return;
    if(gArenaDead){gPS=PS_OVER;sfxPlay(SFX_OVER);return;}
    if(gEt.won){gEt.exitT-=dt;if(gEt.exitT<=0)eternaExit();return;}
    Enemy* boss=nullptr;for(Enemy& e:gE)if(e.on&&e.eterna)boss=&e;
    if(!boss)return;
    if(gEt.wallT>=0)gEt.wallT+=dt;
    bool enrage=gEternaFightT>=300;
    int barrier=boss->ephase==2?BossRules::barrier(gEt.wallT):0;
    float ax[4],ay[4];bool alive[4]={};
    for(Enemy& e:gE)if(e.on&&e.ecore&&e.coreSlot<4){ax[e.coreSlot]=e.x;ay[e.coreSlot]=e.y;alive[e.coreSlot]=true;}
    gEt.touchT-=dt;
    bool pulse=gEt.touchT<=0;if(pulse)gEt.touchT=.5f;
    if(gEt.pullT>0)gEt.pullT=fmaxf(0,gEt.pullT-dt);
    if(gEt.safeT>0) {
        gEt.safeT-=dt;
        if(gEt.safeT<=0) {
            for(int i=0;i<gNP;i++)if(!gC[i].dead&&!gC[i].adead) {
                Sc sc(i);if(!BossRules::safe(P.x,P.y,gEt.sx,gEt.sy,gEt.ns,58))hurtPlayer(P.maxHp*gEt.safePct*(enrage?1.3f:1)*(hasItem(18)?.7f:1),1,-1,true);
            }
            fxRing(gArenaX,gArenaY,4,480,0xff5279,.5f,6);gEt.ns=0;
        }
    }
    for(int i=0;i<gNP;i++)if(!gC[i].dead&&!gC[i].adead) {
        Sc sc(i);
        if(gEt.pullT>0) {
            float dx=gArenaX-P.x,dy=gArenaY-P.y,d=sqrtf(dx*dx+dy*dy);
            if(d>45){float k=(1-expf(-.55f*dt));P.x+=dx*k;P.y+=dy*k;pushOut(P.x,P.y,7);}
        }
        if(!pulse)continue;
        if(gEt.wallT>=0&&distf(P.x,P.y,gArenaX,gArenaY)>BossRules::cloudRadius(gEt.wallT))hurtPlayer(P.maxHp*.08f*(enrage?1.3f:1),1,-1,true);
        if(barrier==1)for(int k=0;k<4;k++)if(alive[k]&&alive[(k+1)%4]&&segDist2(ax[k],ay[k],ax[(k+1)%4],ay[(k+1)%4],P.x,P.y)<14*14)hurtPlayer(P.maxHp*.08f,1,-1,true);
    }
    for(auto& pool:gEt.pool)if(pool.life>0) {
        pool.life-=dt;if(pool.wait>0){pool.wait-=dt;continue;}
        pool.tick-=dt;if(pool.tick>0)continue;pool.tick=.5f;
        for(int i=0;i<gNP;i++)if(!gC[i].dead&&!gC[i].adead){Sc sc(i);if(distf(P.x,P.y,pool.x,pool.y)<56)hurtPlayer(P.maxHp*.045f*(enrage?1.3f:1),1,-1,true);}
    }
}
static void eternaCast(Enemy& e,float ang) {
    int cast=(gEt.castN++)%(e.ephase==1?4:e.ephase==2?5:8);
    float hp=0;int players=0;for(int i=0;i<gNP;i++)if(!gC[i].dead&&!gC[i].adead){hp+=gC[i].p.maxHp;players++;}
    hp/=players?players:1;float damage=hp*(gEternaFightT>=300?1.3f:1);
    gHazTru=true;
    if(cast==0)for(int i=0;i<18;i++)hazLine(e.x,e.y,ang-1.3f+i*2.6f/18,1500,44,1.05f+i*.065f,damage*.28f,0xff5279);
    else if(cast==1){for(int pi=0;pi<gNP;pi++)if(!gC[pi].dead&&!gC[pi].adead)for(int i=0;i<7;i++) {
        float x=gC[pi].p.x+(i?frange(-150,150):0),y=gC[pi].p.y+(i?frange(-130,130):0),delay=1.1f+i*.08f;
        hazCircle(x,y,54,delay,damage*.2f,0xb04fe0);if(i==0||i==4)eternaPool(x,y,delay);
    }
    } else if(cast==2)for(int i=0;i<24;i++)eshot(e.x,e.y-24,i*6.283185f/24,125,damage*.11f,0xff5279,9);
    else if(cast==3)hazCircle(e.x,e.y,240,.9f,damage*.3f,0xe04aff);
    else if(cast==4)hazLine(e.x,e.y,ang,1500,74,1.4f,damage*.36f,0xff5279);
    else if(cast==5)for(int i=0;i<30;i++)eshot(e.x,e.y-24,i*6.283185f/15+gEternaFightT,145+i%2*35,damage*.11f,0xff5279,9);
    else if(cast==6)eternaSafe(2,.38f,3);
    else {gEt.pullT=3.1f;hazCircle(e.x,e.y,110,3.1f,damage*.3f,0xe04aff);}
    gHazTru=false;
}
static void eternaAI(Enemy& e,float dt,float dx,float dy) {
    gEternaFightT+=dt;e.moving=false;e.x=gArenaX;e.y=gArenaY;e.kx=e.ky=0;
    if(e.ephase==1&&e.hp<=e.maxHp*2/3+1) {
        e.ephase=2;gEt.wallT=0;
        banner(T("¡Escudo Dinamax! Destruye los cuatro núcleos"),4);
        for(int k=0;k<4;k++) {
            Def d{};d.di=e.di;d.hp=e.maxHp*.055f;
            int q=spawnEnemy(d,e.x,e.y,false,false,0);
            if(q>=0){gE[q].hp=gE[q].maxHp=d.hp;gE[q].ecore=true;gE[q].coreSlot=k;gE[q].r=16;gE[q].xp=0;}
        }
    }
    bool cores=false;for(Enemy& core:gE)if(core.on&&core.ecore)cores=true;
    if(e.ephase==2&&!cores&&e.hp<=e.maxHp/3+1){e.ephase=3;banner(T("¡Eternatus Eternamax entra en furia!"),4);}
    if(e.ephase==3&&e.hp<=e.maxHp*.1f+1) {
        e.ephase=4;e.ecast=8;banner(T("¡Rayo Eternamax! Rompe el Núcleo Eterno"),4);
        Def d{};d.di=e.di;d.hp=e.maxHp*.025f;int q=spawnEnemy(d,e.x,e.y-70,false,false,0);
        if(q>=0){gE[q].hp=gE[q].maxHp=d.hp;gE[q].ecore=true;gE[q].coreSlot=4;gE[q].r=18;gE[q].xp=0;}
        return;
    }
    if(e.ephase==4) {
        if(!cores){e.ephase=5;e.ecast=6;gEt.ns=0;banner(T("¡Núcleo roto! Eternatus está aturdido"),3);return;}
        e.ecast-=dt;
        if(e.ecast<=0){for(Enemy& core:gE)if(core.on&&core.ecore)core.on=false;eternaSafe(1.8f,.62f,2);e.ephase=6;e.ecast=3;}
        return;
    }
    if(e.ephase==5){e.ecast-=dt;if(e.ecast<=0)e.ephase=6;return;}
    e.ecast-=dt;if(e.ecast<=0){eternaCast(e,atan2f(dy,dx));e.ecast=(e.ephase>=3?3.5f:4.2f)*(gEternaFightT>=300?.7f:1);}
}
static void eternaDraw(float cx,float cy) {
    if(!gEt.active)return;
    for(auto& pool:gEt.pool)if(pool.life>0) {
        float x=pool.x-cx,y=pool.y-cy;circle(x,y,50,rgbA(0xb04fe0,pool.wait>0?60:120),.32f);ringDraw(x,y,50,2,rgbA(0xe17cff,200),.33f);
    }
    if(gEt.wallT>=0) {
        float radius=BossRules::cloudRadius(gEt.wallT);
        ringDraw(gArenaX-cx,gArenaY-cy,radius,12,rgbA(0xff2a4a,160),.34f);
        int state=BossRules::barrier(gEt.wallT);
        if(state)for(Enemy& a:gE)if(a.on&&a.ecore&&a.coreSlot<4)for(Enemy& b:gE)if(b.on&&b.ecore&&b.coreSlot==(a.coreSlot+1)%4)
            quadLine(a.x-cx,a.y-cy,b.x-cx,b.y-cy,state==1?8:2,rgbA(state==1?0xff2a4a:0xffe890,200),.36f);
    }
    if(gEt.safeT>0)for(int i=0;i<gEt.ns;i++) {
        circle(gEt.sx[i]-cx,gEt.sy[i]-cy,58,rgbA(0x55ffb0,100),.36f);ringDraw(gEt.sx[i]-cx,gEt.sy[i]-cy,58,4,rgbA(0x99ffce,255),.37f);
    }
}
