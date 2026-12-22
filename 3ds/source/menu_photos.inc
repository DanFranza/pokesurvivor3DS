static int gPhotoExpr,gPhotoDex;static bool gPhotoShiny;
static void drawPhotoCatalogue(){
 if(profilePhotoState()==3)text("Photo indisponible : vérifier le Wi-Fi",160,183,.3f,WHITE,true);
 if(!gPhotoDex)gPhotoDex=DEX_NUM[partner()];int dex=gPhotoDex,di=dexIndexOf(dex);if(dex<1||dex>1025){text("Foto no disponible",160,85,.5f,WHITE,true);if(button(10,195,300,35,"Volver",EDGE,.5f))gState=ST_BAG;return;}
 if(arrowBtn(6,33,30,28,false,dex>1)){gPhotoDex--;gWardPage=0;}if(arrowBtn(284,33,30,28,true,dex<1025)){gPhotoDex++;gWardPage=0;}
 const char* name=di>=0?pname(di):"Pokémon";
 if(button(42,33,236,28,name,EDGE,.45f)){SwkbdState kb;swkbdInit(&kb,SWKBD_TYPE_NUMPAD,2,4);swkbdSetHintText(&kb,"Pokédex 1-1025");char value[5]={};if(swkbdInputText(&kb,value,sizeof value)==SWKBD_BUTTON_CONFIRM){int n=atoi(value);if(n>=1&&n<=1025){gPhotoDex=n;gWardPage=0;}}}

 int ids[20],n=0;for(int e=0;e<20;e++)if(COS_PHOTOS[dex][gPhotoShiny]&(1u<<e))ids[n++]=e;
 int per=gSave.bigUI?2:3,pages=(n+per-1)/per;if(gWardPage>=pages)gWardPage=0;
 for(int k=0;k<per;k++){int i=gWardPage*per+k;if(i>=n)break;int e=ids[i];float y=66+k*(gSave.bigUI?57:38);panel(6,y,308,gSave.bigUI?53:35,EDGE,PANEL);if(button(12,y+3,180,gSave.bigUI?46:29,COS_EXPR_NAME[e],EDGE,gSave.bigUI?.43f:.36f))profilePhotoLoad(dex,e,gPhotoShiny);bool have=masteryPhotoOwned(di,dex,e,gPhotoShiny)||(di>=0&&gSave.owned[di]&&e==0&&(!gPhotoShiny||gSave.shiny[di]))||(gSave.cosmeticPhotos[dex-1]&(1ull<<(e+20*gPhotoShiny)));int price=(e>=16?4000:2500)*(gPhotoShiny?2:1);
  snprintf(gTmp,sizeof gTmp,have?"%s":"%s %d",T(have?"Elegir":"Comprar"),price);
  if(button(200,y+4,108,gSave.bigUI?42:28,gTmp,EDGE,.42f)){
   if(saveReadOnly()||(!have&&gSave.coins<price)){msg("Compra no disponible");continue;}
   auto old=gSave.cosmeticPhotos[dex-1];int coins=gSave.coins;u16 oldDex=gSave.cosmeticPhoto;u8 oldExpr=gSave.cosmeticExpr,oldShiny=gSave.cosmeticPhotoShiny;
   if(!have){gSave.coins-=price;gSave.cosmeticPhotos[dex-1]|=1ull<<(e+20*gPhotoShiny);}gSave.cosmeticPhoto=dex;gSave.cosmeticExpr=e;gSave.cosmeticPhotoShiny=gPhotoShiny;saveWrite();
   if(!saveLastWriteOK()){gSave.cosmeticPhotos[dex-1]=old;gSave.coins=coins;gSave.cosmeticPhoto=oldDex;gSave.cosmeticExpr=oldExpr;gSave.cosmeticPhotoShiny=oldShiny;msg("No se pudo guardar");}
   else{profilePhotoLoad(dex,e,gPhotoShiny);msg("Guardado");}
  }
 }
 if(arrowBtn(6,195,48,35,false,gWardPage>0))gWardPage--;if(arrowBtn(58,195,48,35,true,gWardPage+1<pages))gWardPage++;
 if(button(112,195,72,35,"Shiny",gPhotoShiny?GOLD_BTN:EDGE,.42f)){gPhotoShiny=!gPhotoShiny;gWardPage=0;}
 if(button(190,195,124,35,"Volver",EDGE,.5f))gState=ST_BAG;if(gMsgT>0)text(gMsg,160,182,.32f,GOLD,true);
}
