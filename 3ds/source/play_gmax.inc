static int gmaxFor(int species){for(int i=0;i<32;i++)if(GMAX[i].species==species&&sprHas(GMAX[i].sprite))return i;return -1;}
static const ZOnly* zOnlyFor(int species){for(const auto& z:Z_ONLY)if(z.species==species)return &z;return nullptr;}
static void gmaxPulse(){
 if(P.gmax<0)return;GmaxDef g=GMAX[P.gmax];
 if(DEX_NUM[P.di]==892&&P.form>=0&&strstr(FORMS[P.form].key,"rapid")){g.type=2;g.effect=5;}
 const float radius=170;int cat;float damage=powerAttack(&cat)*2.2f;
 fxRing(P.x,P.y,8,radius,TYPE_RGB[g.type],.5f,6);
 for(Enemy& e:gE)if(e.on&&distf(P.x,P.y,e.x,e.y)<radius+e.r){
  hitEnemy(e,damage,g.type,cat,g.effect==1?2:0,g.effect==6?2:0,g.effect==2?.55f:0,40,e.x-P.x,e.y-P.y,-1);
  if(e.on&&g.effect==2)e.slowT=fmaxf(e.slowT,2.5f);
  if(e.on&&g.effect==3)e.stun=fmaxf(e.stun,e.boss?.4f:1.2f);
  if(e.on&&g.effect==7&&!e.boss){e.x+=(P.x-e.x)*.35f;e.y+=(P.y-e.y)*.35f;}
 }
 if(g.effect==0&&!gJ)healPlayer(P.maxHp*.05f);
 if(g.effect==5)P.invuln=fmaxf(P.invuln,.9f);
 if(g.effect==8)for(int i=0;i<3;i++)dropPick(1,P.x+frange(-60,60),P.y+frange(-40,40),4);
 if(g.effect==4){int hits=0;for(Enemy& e:gE)if(e.on){float d=distf(P.x,P.y,e.x,e.y);if(d>radius+e.r&&d<=radius*2.2f){fxBeam(P.x,P.y-8,e.x,e.y-8,8,TYPE_RGB[g.type],.2f);hitEnemy(e,damage*.7f,g.type,cat,0,0,0,0,0,0,-1);if(++hits==5)break;}}}
 banner(T(g.name),1.5f);
}
