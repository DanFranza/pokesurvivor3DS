#pragma once
#include <cstdint>
#include <ctime>
namespace CalendarRules {
inline bool leap(int y){return y%4==0&&(y%100!=0||y%400==0);}
// Gregorian dates to whole days since 1970-01-01.
inline int64_t days(int y,int m,int d){y-=m<=2;int era=(y>=0?y:y-399)/400;unsigned yo=y-era*400;unsigned doy=(153*(m+(m>2?-3:9))+2)/5+d-1;unsigned doe=yo*365+yo/4-yo/100+doy;return int64_t(era)*146097+doe-719468;}
inline int weekday(int y,int m,int d){int n=int((days(y,m,d)+4)%7);return n<0?n+7:n;}
inline int lastSunday(int y,int m){return 31-weekday(y,m,31);}
inline int madridOffset(time_t now){
    struct tm utc;gmtime_r(&now,&utc);int y=utc.tm_year+1900;
    int64_t start=days(y,3,lastSunday(y,3))*86400+3600,end=days(y,10,lastSunday(y,10))*86400+3600;
    return int64_t(now)>=start&&int64_t(now)<end?7200:3600;
}
inline int weeks(int y){int jan=weekday(y,1,1);return jan==4||(jan==3&&leap(y))?53:52;}
inline uint32_t madridWeek(time_t now){
    // Same rollover zone as the official challenge; no dependence on libc %G/%V.
    time_t local=now+madridOffset(now);struct tm date;gmtime_r(&local,&date);
    int y=date.tm_year+1900,day=date.tm_wday?date.tm_wday:7,w=(date.tm_yday+1-day+10)/7;
    if(w<1){y--;w=weeks(y);}else if(w>weeks(y)){y++;w=1;}
    return uint32_t(y*100+w);
}
}
