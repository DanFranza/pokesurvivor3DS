static const char* const TREAT_NAME[8]={"Caramelo Exp.","Baya Zidra","Baya Atania","Baya Meloc","Mochi Vida","Mochi Ataque","Mochi Velocidad","Mochi Defensa"};
static int treatRoll(){int r=rnd()%100;return r<80?r/20:4+(r-80)/5;}
static void treatTake(int kind){
 if(kind<0||kind>7)return;
 if(kind==0)P.xp+=P.xpNeed;
 else if(kind<=3)P.berries[kind-1]=true;
 else if(kind==4){float hp=P.maxHp*.05f;P.maxHp+=hp;healPlayer(hp);}
 else if(kind==5)P.atkMul*=1.05f;
 else if(kind==6)P.spdMul*=1.05f;
 else P.dmgReduce=1-.95f*(1-P.dmgReduce);
 fxText(P.x,P.y-28,T(TREAT_NAME[kind]),0xffd23f,.45f);sfxPlay(SFX_PICK);
}
static void berriesStep(float dt){
 P.slowImmunity=fmaxf(0,P.slowImmunity-dt);
 if(P.slowT>0&&P.berries[2]){P.berries[2]=false;P.slowImmunity=5;}
 if(P.slowImmunity>0)P.slowT=0;
 if(P.hp>0&&P.hp<P.maxHp*.25f){
  if(P.berries[0]){P.berries[0]=false;healPlayer(P.maxHp*.3f);}
  if(P.berries[1]){P.berries[1]=false;P.buffAtk=fmaxf(P.buffAtk,.3f);P.buffAtkT=fmaxf(P.buffAtkT,10);}
 }
}
