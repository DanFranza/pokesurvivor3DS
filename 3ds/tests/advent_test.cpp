#include <cassert>
#include <cstring>
#include <ctime>
#include <cstdint>
#include "../source/calendar_rules.h"
#include "../source/advent_rules.h"
using u8=uint8_t;using u16=uint16_t;
struct Save{u8 adventFirst=0;uint32_t adventClaimed=0;u16 boxes[5]{};}gSave;
bool ro=false,writeOK=true;int writes=0;time_t now;
time_t fakeTime(time_t*){return now;}bool saveReadOnly(){return ro;}bool saveLastWriteOK(){return writeOK;}void saveWrite(){writes++;}
#define time fakeTime
#include "../source/advent.inc"
#undef time
int main(){using namespace AdventRules;
 for(int day=1;day<=24;day++)assert(rarity(day)>=0&&rarity(day)<5);assert(rarity(0)==-1&&rarity(25)==-1&&rarity(24)==4);
 now=CalendarRules::days(2026,12,5)*86400+12*3600;ro=true;adventObserve();assert(!gSave.adventFirst&&!writes&&!adventClaim(5));ro=false;
 adventObserve();assert(gSave.adventFirst==5&&writes==1);
 assert(adventState(1)==CatchUp&&adventState(5)==Today&&adventState(6)==Locked);
 assert(adventClaim(4)&&adventState(4)==Claimed&&gSave.boxes[0]==1);auto before=gSave;assert(!adventClaim(4)&&!adventClaim(0)&&!adventClaim(25)&&!memcmp(&before,&gSave,sizeof before));
 now+=86400;assert(adventState(5)==Missed&&adventState(6)==Today&&adventState(1)==CatchUp);
 writeOK=false;before=gSave;assert(!adventClaim(6)&&!memcmp(&before,&gSave,sizeof before));writeOK=true;
 assert(adventClaim(6)&&gSave.boxes[3]==1);
 gSave.boxes[rarity(1)]=65535;before=gSave;assert(!adventClaim(1)&&!memcmp(&before,&gSave,sizeof before));
 now=CalendarRules::days(2026,12,25)*86400+12*3600;assert(adventState(24)==Missed&&!adventClaim(24));
 now=CalendarRules::days(2027,12,5)*86400;assert(adventState(5)==Locked&&!adventClaim(5));
}
