#include "menu_photos.inc"
static void drawRewardTop(u64 now){
    topBg();tileBg();text(gState==ST_BOX_RESULT?"¡Recompensa!":"Vestidor",200,8,.8f,GOLD,true);
    if(gState==ST_BOX_RESULT)boxIcon(gLastBox.rarity,70,95,2.f);
    int sprite=-1;
    if(gState==ST_BOX_RESULT){
        if(gLastBox.cosmeticSkin>0){for(auto v:COS_VARIANTS)if(v.skin==gLastBox.cosmeticSkin-1){sprite=v.sprite;break;}}
        else if(gLastBox.skin>=0)sprite=4635+gLastBox.skin;
        else if(gLastBox.mon>=0)sprite=DEX_NUM[gLastBox.mon];
    }else if(gState==ST_COSMETIC_DETAIL&&gWardCat==0){for(auto v:COS_VARIANTS)if(v.skin==gCosID){sprite=v.sprite;break;}}
    else{int di=partner();sprite=skinNum(di);}
    if(sprite>=0){sprLoad(sprite);sprDraw(sprite,0,now,true,200,175,nullptr,2.f,gState==ST_BOX_RESULT&&gLastBox.mon>=0&&gLastBox.skin<0&&!gLastBox.cosmeticSkin&&gLastBox.shiny);}
    else{sprLoad(225);sprDraw(225,0,now,true,200,175,nullptr,2.f);}
    if(gState==ST_COSMETIC_DETAIL&&gWardCat==2)cosmeticFrameDraw(gCosID,152,100,96);
    else if(gState==ST_WARDROBE&&gWardCat>=2&&gSave.masteryFrame)masteryFrameDraw(152,100,96);
    else if(gState==ST_WARDROBE&&gWardCat>=2&&gSave.cosmeticFrame)cosmeticFrameDraw(gSave.cosmeticFrame-1,152,100,96);
    if(gWardCat>=2)profilePhotoDraw(168,108,64);
    if(gSave.profileFrame==1&&(gSave.chaseFlags&1))panel(6,5,388,230,GOLD,COL(0,0,0,0));
    if(gSave.profileFrame==2&&(gSave.boxFrames&1))panel(6,5,388,230,COL(145,220,255,255),COL(0,0,0,0));
}
static void drawBoxResult(){
    bgFill();text(RewardBoxes::boxNames[gLastBox.rarity],160,8,.6f,GOLD,true);
    if(gLastBox.rarity>gLastBox.from)text("¡Rareza mejorada!",160,35,.48f,GOLD,true);
    const char* label=gLastBox.kind==RewardBoxes::Coins?"Monedas":gLastBox.kind==RewardBoxes::Tickets?"Tickets del gacha":gLastBox.kind==RewardBoxes::Packs?"Tickets ×10":gLastBox.kind==RewardBoxes::Frame?"Marco glacial":"Pokémon";
    if(gLastBox.mon>=0)snprintf(gTmp,sizeof gTmp,"%s%s",pname(gLastBox.mon),gLastBox.shiny?" ★":"");
    else if(gLastBox.kind==RewardBoxes::Frame)snprintf(gTmp,sizeof gTmp,"%s",T(label));
    else snprintf(gTmp,sizeof gTmp,"%s ×%d",T(label),gLastBox.amount);
    textWrap(gTmp,12,65,296,.58f,WHITE);
    if(gLastBox.duplicate)text("Duplicado: monedas de compensación",160,103,.38f,GOLD,true);
    if(gLastBox.cosmeticSkin>0){text("Aspecto de Navidad",160,128,.48f,GOLD,true);textWrap(T(COS_SKINS[gLastBox.cosmeticSkin-1].name),12,153,296,.5f,WHITE);}
    if(button(10,203,300,30,"Volver",EDGE,.55f)){sprFreeAll();gState=ST_BAG;}
}
static const char* cosLabel(int cat,int id){return cat==0?COS_SKINS[id].name:cat==1?COS_TRAILS[id].name:COS_FRAMES[id].name;}
static void drawTitles(){
 int ids[NPROGREWARD+DEX_N+1],n=1;ids[0]=0;
 for(int i=0;i<NPROGREWARD;i++)if(*PROGRESS_REWARDS[i].title)ids[n++]=i+1;
 for(int di=0;di<DEX_N;di++)if(gSave.mastery[di]>=25000)ids[n++]=NPROGREWARD+di+1;
 int per=gSave.bigUI?2:3,pages=(n+per-1)/per;if(gWardPage>=pages)gWardPage=0;
 for(int k=0;k<per;k++){int at=gWardPage*per+k;if(at>=n)break;int id=ids[at];bool have=id==0||id>NPROGREWARD||progressionDone(PROGRESS_REWARDS[id-1].id);float y=34+k*(gSave.bigUI?76:51),h=gSave.bigUI?70:47;
  const char* label="Sin título";if(id&&id<=NPROGREWARD)label=T(PROGRESS_REWARDS[id-1].title);else if(id>NPROGREWARD){snprintf(gTmp,sizeof gTmp,T("Maestro de %s"),pname(id-NPROGREWARD-1));label=gTmp;}
  panel(6,y,308,h,have?GOLD:EDGE,PANEL);textWrap(T(label),12,y+3,204,gSave.bigUI?.49f:.4f,WHITE);
  if(id&&id<=NPROGREWARD&&!have){auto& r=PROGRESS_REWARDS[id-1];snprintf(gTmp,sizeof gTmp,"%u / %u",progressionValue(r.stat),progressionGoal(id-1));text(gTmp,12,y+h-18,.33f,GOLD);}
  if(have&&button(222,y+5,86,h-10,gSave.profileTitle==id?"Quitar":"Poner",EDGE,.4f)){if(!progressionEquipTitle(id))msg("No se pudo guardar");}
 }
 if(arrowBtn(6,195,48,35,false,gWardPage>0))gWardPage--;if(arrowBtn(58,195,48,35,true,gWardPage+1<pages))gWardPage++;
 snprintf(gTmp,sizeof gTmp,"%d/%d",gWardPage+1,pages);text(gTmp,138,201,.45f,WHITE,true);if(button(194,195,120,35,"Volver",EDGE,.5f))gState=ST_BAG;
}
static void drawWardrobe(){
 bgFill();const char* tabs[]={"Skins","Estelas","Marcos","Fotos","Títulos"};
 for(int i=0;i<5;i++)if(button(2+i*64,2,62,24,tabs[i],gWardCat==i?GOLD_BTN:EDGE,.42f)){gWardCat=i;gWardPage=0;sprFreeAll();cosmeticFree();}
 if(gWardCat==3){drawPhotoCatalogue();return;}
 if(gWardCat==4){drawTitles();return;}
 int n=gWardCat==0?NSKIN:gWardCat==1?NTRAIL:NFRAME,per=gSave.bigUI?2:3,pages=(n+per-1)/per;if(gWardPage>=pages)gWardPage=0;
 for(int k=0;k<per;k++){int id=gWardPage*per+k;if(id>=n)break;float y=34+k*(gSave.bigUI?76:51),h=gSave.bigUI?70:47;
  panel(6,y,308,h,cosmeticOwned(gWardCat,id)?GOLD:EDGE,PANEL);textWrap(T(cosLabel(gWardCat,id)),12,y+2,208,gSave.bigUI?.49f:.4f,WHITE);
  text(cosmeticOwned(gWardCat,id)?"Disponible":cosmeticAvailable(gWardCat,id)?"En venta":"Sin desbloquear",12,y+(gSave.bigUI?43:27),gSave.bigUI?.42f:.34f,GOLD);
  if(button(230,y+5,78,h-10,"Detalles",EDGE,gSave.bigUI?.43f:.36f)){gCosID=id;sprFreeAll();cosmeticFree();gState=ST_COSMETIC_DETAIL;}
 }
 if(arrowBtn(6,195,48,35,false,gWardPage>0)){gWardPage--;sprFreeAll();}if(arrowBtn(58,195,48,35,true,gWardPage+1<pages)){gWardPage++;sprFreeAll();}
 snprintf(gTmp,sizeof gTmp,"%d/%d",gWardPage+1,pages);text(gTmp,138,201,.45f,WHITE,true);if(button(194,195,120,35,"Volver",EDGE,.5f)){sprFreeAll();cosmeticFree();gState=ST_BAG;}
}
static void drawCosmeticDetail(){
 bgFill();textWrap(T(cosLabel(gWardCat,gCosID)),10,5,300,.65f,GOLD);
 bool owned=cosmeticOwned(gWardCat,gCosID),available=cosmeticAvailable(gWardCat,gCosID);
 const char* how=gWardCat==0?COS_SKINS[gCosID].how:gWardCat==1?(COS_TRAILS[gCosID].flags&1?"Evento o recompensa":"Rotación semanal de Kecleon"):COS_FRAMES[gCosID].how;
 if(!strcmp(how,"tienda"))how="Tienda Kecleon";else if(!strcmp(how,"evento"))how="Evento o recompensa";else if(!strcmp(how,"logro"))how="Logros";else if(!strcmp(how,"prestigio"))how="Prestigio";
 textWrap(T(how),12,54,296,.46f,WHITE);
 if(gWardCat==2&&COS_FRAMES[gCosID].achievement&&*COS_FRAMES[gCosID].achievement)for(int i=0;i<NPROGREWARD;i++)if(!strcmp(PROGRESS_REWARDS[i].id,COS_FRAMES[gCosID].achievement)){snprintf(gTmp,sizeof gTmp,"%u / %u",progressionValue(PROGRESS_REWARDS[i].stat),progressionGoal(i));text(gTmp,160,87,.4f,GOLD,true);break;}
 int price=cosmeticPrice(gWardCat,gCosID,false);
 int candy=gWardCat==0?COS_SKINS[gCosID].xm:gWardCat==1?COS_TRAILS[gCosID].candy:COS_FRAMES[gCosID].candy;
 if(owned){if(button(10,113,300,38,"Poner / Quitar",GOLD_BTN,.55f)){if(cosmeticEquip(gWardCat,gCosID))msg("Guardado");else msg("No se pudo guardar");}}
 else if(available){snprintf(gTmp,sizeof gTmp,"%s · %d",T("Comprar"),price);if(price>0&&button(10,107,300,34,gTmp,GOLD_BTN,.5f)){if(cosmeticBuy(gWardCat,gCosID))msg("Guardado");else msg("Compra no disponible");}
  if(candy&&winterOn()){snprintf(gTmp,sizeof gTmp,"%s · %d",T("Caramelos"),candy);if(button(10,147,300,34,gTmp,EDGE,.5f)){if(cosmeticBuy(gWardCat,gCosID,true))msg("Guardado");else msg("Compra no disponible");}}}
 else text("No está a la venta esta semana",160,130,.4f,WHITE,true);
 if(gMsgT>0)text(gMsg,160,184,.35f,GOLD,true);if(button(10,205,300,30,"Volver",EDGE,.5f)){sprFreeAll();cosmeticFree();gState=ST_WARDROBE;}
}
static void drawQuantityBuy(){
    bgFill();int id=gBuyId,price,owned;const char* name;
    if(id>=2000){int k=id-2000;price=500;owned=gSave.heldBag[ItemRules::index(k)];name=itemName(k);}
    else if(id>=1000){int k=id-1000;price=BAG_PRICE[k];owned=gSave.bag[k];name=BAG_NAME[k];}
    else{price=TM_PRICE[id];owned=gSave.tms[id];name=MOVES[TM_MOVE[id]].name;}
    textWrap(T(name),10,8,300,.65f,WHITE);int cap=999-owned;if(cap>99)cap=99;
    if(gBuyQty>cap&&cap>0)gBuyQty=cap;
    if(button(6,76,58,40,"−10",EDGE,.5f))gBuyQty=gBuyQty>10?gBuyQty-10:1;
    if(button(68,76,44,40,"−",EDGE,.6f)&&gBuyQty>1)gBuyQty--;
    snprintf(gTmp,sizeof gTmp,"×%d",gBuyQty);text(gTmp,160,79,.75f,GOLD,true);
    if(button(208,76,44,40,"+",EDGE,.6f)&&gBuyQty<cap)gBuyQty++;
    if(button(256,76,58,40,"+10",EDGE,.5f))gBuyQty=cap>0?(gBuyQty+10<cap?gBuyQty+10:cap):1;
    snprintf(gTmp,sizeof gTmp,"%s: %u",T("Precio total"),(unsigned)(price*gBuyQty));text(gTmp,160,130,.55f,GOLD,true);
    snprintf(gTmp,sizeof gTmp,"%s: %d / 999",T("En la mochila"),owned);text(gTmp,160,159,.45f,WHITE,true);
    bool can=cap>=gBuyQty&&uint64_t(price)*gBuyQty<=gSave.coins;
    if(button(6,198,150,36,"Comprar",can?GOLD_BTN:EDGE,.55f)){
        bool ok=id>=2000?shopBuyHeld(id-2000,gBuyQty):id>=1000?shopBuyItem(id-1000,gBuyQty):shopBuyTm(id,gBuyQty);
        if(ok){gState=ST_KECLEON;sfxPlay(SFX_LEVEL);}else{msg("Compra no disponible");sfxPlay(SFX_HURT);}
    }
    if(button(164,198,150,36,"Cancelar",EDGE,.55f))gState=ST_KECLEON;
    if(gMsgT>0)text(gMsg,160,181,.35f,WHITE,true);
}
static void drawMaxBuy(){
    bgFill();int di=upgDex();uint64_t cost=permMaxCost(di);
    text("Mejora máxima",160,8,.7f,GOLD,true);text(pname(di),160,45,.55f,WHITE,true);
    textWrap(T("Compra todos los niveles restantes de este Pokémon."),12,82,296,.55f,WHITE);
    snprintf(gTmp,sizeof gTmp,"%s: %llu",T("Precio total"),(unsigned long long)cost);text(gTmp,160,151,.55f,GOLD,true);
    if(button(6,198,150,36,"Comprar",cost&&cost<=gSave.coins?GOLD_BTN:EDGE,.55f)){
        if(permBuyMax(di)){sfxPlay(SFX_LEVEL);gState=ST_SHOP;}else{msg("Compra no disponible");sfxPlay(SFX_HURT);}
    }
    if(button(164,198,150,36,"Cancelar",EDGE,.55f))gState=ST_SHOP;
    if(gMsgT>0)text(gMsg,160,181,.35f,WHITE,true);
}
static void drawAdvent(){
    bgFill();text("Calendario de adviento",160,2,.56f,GOLD,true);text("Variante local 3DS",160,22,.34f,WHITE,true);
    int per=gSave.bigUI?2:3,pages=(24+per-1)/per;gAdventPage=gAdventPage<pages?gAdventPage:0;
    for(int k=0;k<per;k++){
        int day=gAdventPage*per+k+1;if(day>24)break;int r=AdventRules::rarity(day),state=adventState(day);
        float y=40+k*(gSave.bigUI?72:49),h=gSave.bigUI?66:46;panel(6,y,308,h,state==AdventRules::Today?GOLD:EDGE,PANEL);boxIcon(r,12,y+3,gSave.bigUI?1.2f:.85f);
        snprintf(gTmp,sizeof gTmp,"%d · %s",day,T(RewardBoxes::boxNames[r]));textWrap(gTmp,66,y+1,158,gSave.bigUI?.45f:.36f,WHITE);
        const char* status=state==AdventRules::Claimed?"Recogido":state==AdventRules::Today?"¡Hoy!":state==AdventRules::CatchUp?"Pendiente":state==AdventRules::Missed?"Ya pasó":"Aún no";
        text(status,66,y+(gSave.bigUI?42:28),gSave.bigUI?.44f:.34f,GOLD);
        if(state==AdventRules::Today||state==AdventRules::CatchUp){if(button(228,y+6,80,h-12,"Recoger",GOLD_BTN,gSave.bigUI?.45f:.36f)){if(adventClaim(day)){sfxPlay(SFX_LEVEL);msg("Caja guardada en la mochila");}else msg("No se pudo guardar");}}
    }
    if(arrowBtn(6,196,48,36,false,gAdventPage>0))gAdventPage--;
    if(arrowBtn(58,196,48,36,true,gAdventPage+1<pages))gAdventPage++;
    snprintf(gTmp,sizeof gTmp,"%d/%d",gAdventPage+1,pages);text(gTmp,138,202,.45f,WHITE,true);
    if(button(190,196,124,36,"Volver",EDGE,.5f))gState=ST_BAG;
    if(gMsgT>0)text(gMsg,160,184,.32f,GOLD,true);
}
