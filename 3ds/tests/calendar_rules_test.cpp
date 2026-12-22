#include "../source/calendar_rules.h"
#include <cassert>
#include <cstdlib>
int main(){using namespace CalendarRules;
 assert(days(1970,1,1)==0&&weekday(1970,1,1)==4);
 assert(lastSunday(2026,3)==29&&lastSunday(2026,10)==25);
 auto ts=[](int y,int m,int d,int h,int min=0){return time_t(days(y,m,d)*86400+h*3600+min*60);};
 assert(madridOffset(ts(2026,3,29,0,59))==3600&&madridOffset(ts(2026,3,29,1))==7200);
 assert(madridOffset(ts(2026,10,25,0,59))==7200&&madridOffset(ts(2026,10,25,1))==3600);
 assert(madridWeek(ts(2026,12,20,22,59))==202651&&madridWeek(ts(2026,12,20,23))==202652);
 assert(madridWeek(ts(2027,1,1,12))==202653&&madridWeek(ts(2027,1,4,0))==202701);
 assert(madridWeek(ts(2026,7,5,21,59))==202627&&madridWeek(ts(2026,7,5,22))==202628);
 // Newlib-independent ISO calculations are checked against libc over all days
 // in the supported 32-bit console timestamp interval.
 for(time_t t=946684800;t<2145916800;t+=86400){time_t adjusted=t+madridOffset(t);tm date;gmtime_r(&adjusted,&date);char key[12];strftime(key,sizeof key,"%G%V",&date);assert(madridWeek(t)==unsigned(atoi(key)));}
}
