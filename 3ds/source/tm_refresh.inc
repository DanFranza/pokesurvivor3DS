int shopTmRefreshes(){return gSave.tmRefreshDay==(u32)shopDate()?gSave.tmRefreshCount:0;}
bool shopRefreshTms(){
 if(saveReadOnly()||gSave.coins<50000||shopTmRefreshes()>=3)return false;
 u32 day=gSave.tmRefreshDay;u8 count=gSave.tmRefreshCount;int coins=gSave.coins;
 gSave.tmRefreshCount=shopTmRefreshes()+1;gSave.tmRefreshDay=shopDate();gSave.coins-=50000;saveWrite();
 if(!saveLastWriteOK()){gSave.tmRefreshDay=day;gSave.tmRefreshCount=count;gSave.coins=coins;return false;}return true;
}
