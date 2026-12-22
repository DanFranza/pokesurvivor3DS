static int adventToday(){time_t now=time(nullptr);now+=CalendarRules::madridOffset(now);tm date;gmtime_r(&now,&date);return date.tm_year==126&&date.tm_mon==11?date.tm_mday:0;}
void adventObserve(){
    static bool attempted=false;if(attempted||saveReadOnly()||gSave.adventFirst)return;
    int today=adventToday();if(today<1||today>24)return;attempted=true;
    gSave.adventFirst=today;saveWrite();if(!saveLastWriteOK())gSave.adventFirst=0;
}
int adventState(int day){int today=adventToday();return AdventRules::state(day,today,gSave.adventFirst?gSave.adventFirst:today,gSave.adventClaimed,today>0);}
bool adventClaim(int day){
    if(saveReadOnly())return false;int state=adventState(day);if(state!=AdventRules::Today&&state!=AdventRules::CatchUp)return false;
    int r=AdventRules::rarity(day);if(r<0||gSave.boxes[r]==65535)return false;
    u8 first=gSave.adventFirst;uint32_t claimed=gSave.adventClaimed;
    if(!gSave.adventFirst)gSave.adventFirst=adventToday();gSave.adventClaimed|=1u<<(day-1);gSave.boxes[r]++;saveWrite();
    if(!saveLastWriteOK()){gSave.adventFirst=first;gSave.adventClaimed=claimed;gSave.boxes[r]--;return false;}return true;
}
