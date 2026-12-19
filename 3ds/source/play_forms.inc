static int formFind(int species,const char* key) {
 for(int i=0;i<NFORMS;i++)if(FORMS[i].species==species&&!strcmp(FORMS[i].key,key)&&sprHas(FORMS[i].sprite))return i;return -1;
}
static void formWear(int index) {
 if(index==P.form)return;
 const DexE& base=DEX[P.di];
 const FormDef* old=P.form>=0&&FORMS[P.form].kind!=0?&FORMS[P.form]:nullptr;
 const FormDef* f=index>=0&&FORMS[index].kind!=0?&FORMS[index]:nullptr;
 if(f||old) {
  float frac=P.hp/fmaxf(1,P.maxHp),hp=P.baseHp*(f?f->hp:base.hp)/(old?old->hp:base.hp);
  P.maxHp=fmaxf(1,P.maxHp+hp-P.baseHp);P.baseHp=hp;P.hp=gCur->dead?0:fmaxf(1,roundf(P.maxHp*frac));
  gCur->ms.pa*=(f?f->pa:base.pa)/(old?old->pa:base.pa);gCur->ms.sa*=(f?f->sa:base.sa)/(old?old->sa:base.sa);
  gCur->ms.df*=(f?f->df:base.df)/(old?old->df:base.df);gCur->ms.sd*=(f?f->sd:base.sd)/(old?old->sd:base.sd);
  gCur->ms.spd*=(f?f->spd:base.spd)/(old?old->spd:base.spd);gCur->ms.atk=fmaxf(gCur->ms.pa,gCur->ms.sa);P.spd=gCur->ms.spd*.9f;
 }
 P.form=index;gCur->formDex=base;if(index>=0){gCur->formDex.t1=FORMS[index].t1;gCur->formDex.t2=FORMS[index].t2;}
 fxRing(P.x,P.y-8,6,90,0xffffff,.5f,5);
}
static bool formEligible() {
 if(P.formPicked||gRifts<3)return false;
 for(int i=0;i<NFORMS;i++)if(FORMS[i].kind==1&&FORMS[i].species==DEX_NUM[P.di]&&sprHas(FORMS[i].sprite))return true;
 return false;
}
static bool formChoice(CardSet& cs) {
 if(P.formPicked||gRifts<3)return false;
 int count=0;for(int i=0;i<NFORMS;i++)if(FORMS[i].kind==1&&FORMS[i].species==DEX_NUM[P.di]&&sprHas(FORMS[i].sprite))count++;
 if(!count){P.formPicked=true;return false;}
 cs.n=1;gCur->formOffer=true;Card& keep=cs.c[0];memset(&keep,0,sizeof keep);keep.kind=3;keep.arg=127;
 snprintf(keep.title,sizeof keep.title,"%s",T("Mantener su aspecto"));keep.col=0xffd23f;
 for(int i=0;i<NFORMS&&cs.n<24;i++)if(FORMS[i].kind==1&&FORMS[i].species==DEX_NUM[P.di]&&sprHas(FORMS[i].sprite)) {
  Card& c=cs.c[cs.n++];memset(&c,0,sizeof c);c.kind=3;c.arg=128+i;
  snprintf(c.title,sizeof c.title,"%s",T(FORMS[i].name));snprintf(c.desc,sizeof c.desc,"%s",T("Cambian sus tipos y sus estadísticas."));c.col=TYPE_RGB[FORMS[i].t1];
 }
 return true;
}
static void formStep(float dt) {
 if(P.mega>=0||P.powerOn||gCur->dead)return;
 P.formTimer-=dt;if(P.formTimer>0)return;P.formTimer=.6f;
 int species=DEX_NUM[P.di],id=species==1073?555:species;float hp=P.hp/fmaxf(1,P.maxHp);const char* key=nullptr;
 switch(id) {
  case 351:key=gWx==1?"sunny":gWx==2?"rainy":gWx==4?"snowy":"";break;
  case 421:key=gWx==1?"sunshine":"";break;
  case 555:key=hp<.5f&&gCur->abil>=0&&(!strcmp(ABIL[gCur->abil].n[1],"Zen Mode")||!strcmp(ABIL[gCur->abil].n[1],"Inner Focus"))?(species==1073?"galar-zen":"zen"):"";break;
  case 681:key=nearestEnemy(P.x,P.y,240)>=0?"blade":"";break;
  case 746:key=P.level>=20&&hp>.25f?"school":"";break;
  case 774:key=hp<=.5f?"red":"";break;
  case 778:key=P.formBroken?"busted":"";break;
  case 875:if(gWx==4)P.formBroken=false;key=P.formBroken?"noice":"";break;
  case 877:key=((int)gTime/10)%2?"hangry":"";break;
  case 964:key=gRifts>=1?"hero":"";break;
  case 1024:key="terastal";break;
 }
 if(key) {
  int next=*key?formFind(species,key):-1;
  if(next<0&&P.lookForm>=0&&FORMS[P.lookForm].species==species)next=P.lookForm;
  formWear(next);
 }
}
