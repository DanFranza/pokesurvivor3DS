static int gMailPage,gMailTextPage;
static void drawConnected(){
 bgFill();headerBar("Services connectés",IC_FRIENDS);bool busy=accountState()==ACCOUNT_BUSY;
 if(!accountLoggedIn()&&!busy){textWrap("Connecte-toi au compte du jeu web pour consulter tes cadeaux et utiliser un code.",12,40,296,.55f,WHITE);}
 else{
  if(button(6,29,150,30,"Boîte de réception",EDGE,.4f)&&!busy){gMailPage=gMailTextPage=0;accountInbox();}
  if(button(164,29,150,30,"Code cadeau",EDGE,.45f)&&!busy){SwkbdState kb;swkbdInit(&kb,SWKBD_TYPE_NORMAL,2,64);swkbdSetHintText(&kb,"Code cadeau");char code[65]={};if(swkbdInputText(&kb,code,sizeof code)==SWKBD_BUTTON_CONFIRM)accountRedeemCode(code);memset(code,0,sizeof code);}
  int count=accountMailCount();if(gMailPage>=count)gMailPage=0;
  if(count){std::string full=accountMailText(gMailPage);for(char& c:full)if(c=='\n'||c=='\r')c=' ';size_t per=gSave.bigUI?140:200,pages=(full.size()+per-1)/per;if(gMailTextPage>=int(pages))gMailTextPage=0;size_t start=gMailTextPage*per,end=std::min(full.size(),start+per);while(start>0&&(static_cast<unsigned char>(full[start])&0xc0)==0x80)start--;while(end<full.size()&&end>start&&(static_cast<unsigned char>(full[end])&0xc0)==0x80)end--;textWrap(full.substr(start,end-start).c_str(),12,68,296,gSave.bigUI?.52f:.42f,WHITE);if(pages>1&&button(202,155,110,30,"Suite",EDGE,.45f))gMailTextPage=(gMailTextPage+1)%pages;if(accountMailGift(gMailPage)&&button(10,155,184,30,"Récupérer le cadeau",GOLD_BTN,.46f)&&!busy)accountClaimGift(gMailPage);}
  else textWrap(busy?"Connexion en cours...":accountMessage(),12,78,296,.44f,WHITE);
  if(arrowBtn(6,194,44,36,false,!busy&&gMailPage>0)){gMailPage--;gMailTextPage=0;}if(arrowBtn(54,194,44,36,true,!busy&&gMailPage+1<count)){gMailPage++;gMailTextPage=0;}
  snprintf(gTmp,sizeof gTmp,"%d/%d",count?gMailPage+1:0,count);text(gTmp,136,200,.42f,WHITE,true);
 }
 if(button(192,194,122,36,"Volver",EDGE,.48f)&&!busy)gState=ST_ACCOUNT;
}
