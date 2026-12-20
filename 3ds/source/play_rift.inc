static bool riftCovered(float x,float y,float px,float py){
 float d=distf(x,y,px,py);for(float t=20;t<d-12;t+=8){float xx=x+(px-x)*t/d,yy=y+(py-y)*t/d;if(propAt((int)floorf(xx/TS),(int)floorf(yy/TS),nullptr)!=PR_NONE)return true;}return false;
}
static void riftBossAI(Enemy& e,float dt,float dx,float dy,float dist,float ux,float uy){
 const DexE& mon=DEX[e.di];u32 col=TYPE_RGB[mon.t1];
 if(!e.binit){e.binit=true;e.ephase=1;e.bcd=2;e.batk=255;}
 int phase=e.hp<=e.maxHp/3+1?3:e.hp<=e.maxHp*2/3+1?2:1;
 if(phase>e.ephase&&e.bst!=3&&e.bst!=4){e.ephase=phase;e.bst=3;e.bt=1.5f;e.x=gArenaX;e.y=gArenaY-70;banner(T("¡El legendario libera su poder!"),3);}
 if(e.bst==3){e.bt-=dt;if(e.bt<=0){e.bst=0;e.bcd=1;fxRing(e.x,e.y,8,180,col,.7f,5);}return;}
 if(e.bst==4){e.bt-=dt;if(e.bt<=0){
  for(int i=0;i<gNP;i++)if(!gC[i].dead&&!gC[i].adead){Sc sc(i);if(!riftCovered(e.x,e.y,P.x,P.y))hurtPlayer(e.dmg*2.5f,1,e.di);}
  fxRing(e.x,e.y,8,600,col,.8f,8);e.bst=5;e.bt=4;
 }return;}
 if(e.bst==5){e.bt-=dt;if(e.bt<=0){e.bst=0;e.bcd=1;}return;}
 if(e.ephase==3&&!e.coreSlot){e.coreSlot=1;e.bst=4;e.bt=4.6f;e.x=gArenaX;e.y=gArenaY;banner(T("¡Escóndete detrás de una columna!"),4.6f);return;}
 if(e.bst==2){e.bt-=dt;moveEnemy(e,e.bdx,e.bdy,700,dt);if(e.bt<=0)e.bst=0;return;}
 if(e.bst==1){e.bt-=dt;if(e.bt>0)return;e.bst=0;
  if(e.batk==0){e.bst=2;e.bt=.5f;}
  if(e.batk==3||e.batk==12){e.x=e.bax;e.y=e.bay;pushOut(e.x,e.y,e.r);}
 }
 e.moving=false;
 if(dist>240){moveEnemy(e,ux,uy,e.spd,dt);e.moving=true;}else if(dist<120){moveEnemy(e,-ux,-uy,e.spd*.7f,dt);e.moving=true;}
 e.bcd-=dt;if(e.bcd>0)return;
 RiftMove kit[11];int n=0;
 for(int i=0;i<5;i++)kit[n++]=RIFT_KIT[mon.t1][i];
 if(mon.t2<18)for(int i=0;i<5;i++)kit[n++]=RIFT_KIT[mon.t2][i];
 for(auto sig:RIFT_SIGNATURE)if(sig.species==DEX_NUM[e.di]){kit[n++]=sig.move;break;}
 int pick=(e.coreSlot+e.ephase+e.id+(int)e.t2++)%n;if(pick<0)pick=0;RiftMove move=kit[pick];
 if(n>1&&move.pattern==e.batk)move=kit[(pick+1)%n];
 gDamageSource.type=pick<5?mon.t1:pick<10&&mon.t2<18?mon.t2:mon.t1;gDamageSource.category=move.pattern==0||move.pattern==3||move.pattern==9?0:1;for(int mid=0;mid<NMOVES;mid++)if(!strcmp(MOVES[mid].name,move.name)){gDamageSource.type=MOVES[mid].type;gDamageSource.category=MOVES[mid].cat;break;}
 int k=move.pattern;e.batk=k;e.bst=1;e.bt=.9f;e.bcd=e.ephase==3?1.8f:e.ephase==2?2.5f:3.2f;
 float a=atan2f(dy,dx),d=e.shotDmg*(1+.2f*(e.ephase-1));e.bdx=ux;e.bdy=uy;e.bax=P.x;e.bay=P.y;
 banner(T(move.name),1.5f);
 switch(k){
 case 0:hazLine(e.x,e.y,a,400,e.r*2+10,.9f,d*1.3f,col);break;
 case 1:case 4:case 10:{int count=k==10?20:16;int gap=(int)(rnd()%count);for(int i=0;i<count;i++)if(i!=gap&&i!=(gap+1)%count)eshot(e.x,e.y-8,a+i*6.283185f/count,105+(i%3)*15,d,col,7);break;}
 case 2:for(int i=0;i<7;i++)hazLine(e.x,e.y,a-.8f+i*.26f,650,30,1+i*.12f,d*1.3f,col);break;
 case 3:case 12:hazCircle(P.x,P.y,k==3?85:55,.9f,d*1.3f,col);break;
 case 5:{int door=(int)(rnd()%7);for(int i=0;i<7;i++)if(i!=door&&i!=door+1){float off=(i-3)*64;eshot(e.x-uy*off,e.y+ux*off,a,100,d,col,15);}break;}
 case 6:for(int i=0;i<6;i++)hazCircle(P.x+(i?frange(-140,140):0),P.y+(i?frange(-120,120):0),48,1+i*.16f,d,col);break;
 case 7:case 13:for(int i=0;i<gNP;i++)if(!gC[i].dead){gC[i].p.slowT=fmaxf(gC[i].p.slowT,2);hazCircle(gC[i].p.x,gC[i].p.y,70,1.4f,d,col);}break;
 case 8:for(int i=0;i<7;i++)eshot(e.x,e.y,a+(i-3)*.2f,150,d,col,11);break;
 case 9:for(int i=0;i<4;i++)hazLine(P.x+frange(-100,100),P.y+frange(-80,80),a+i*.8f,180,24,.8f+i*.2f,d,col);break;
 case 11:for(int i=0;i<6;i++){float angle=i*1.0472f;hazCircle(P.x+cosf(angle)*85,P.y+sinf(angle)*85,46,1.1f,d,col);}break;
 case 14:for(int i=0;i<3;i++){float angle=i*2.0944f;float x=P.x+cosf(angle)*120,y=P.y+sinf(angle)*120;hazLine(x,y,angle+3.14159f,240,30,1,d,col);}break;
 }
}
