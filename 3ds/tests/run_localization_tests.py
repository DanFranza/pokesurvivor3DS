#!/usr/bin/env python3
"""Exercise the actual lookup, achievement and mission implementations without GPU calls."""
from pathlib import Path
import subprocess,tempfile,os
r=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory()as d:
 p=Path(d);core=(r/'source/core.cpp').read_text();start=core.index('const char* T(');end=core.index('\nbool charmHas',start)
 for name in ['achv','missions']:(p/f'{name}.cpp').write_text((r/f'source/{name}.cpp').read_text().replace('#include "game.h"','#include "adapter.h"'))
 (p/'adapter.h').write_text('''#pragma once
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cmath>
using u8=uint8_t;using u16=uint16_t;using u32=uint32_t;using u64=uint64_t;
#include "gamedata.h"
#define NTM 250
#include "save_schema.h"
extern Save gSave;
enum{LANG_ES,LANG_EN,LANG_FR,LANG_IT,LANG_PT,LANG_N};enum{SB_BOSS,SB_EVO,SB_RIFT,SB_PULLS,SB_MIS,SB_JUDGE,SB_JBEST};
const char*T(const char*);bool sprHas(int);const char*pname(int);const char*typeName(int);void saveWrite();int achCheck();
struct MissionRun {int kills=0,bosses=0,chests=0,evolves=0,rifts=0,coins=0,level=0;float time=0;int killsType[18]={};int charType1=0,charType2=0;};
''')
 # MissionRun is copied from the production declaration to avoid a parallel definition.
 game=(r/'source/game.h').read_text();a=game.index('struct MissionRun');b=game.index('};',a)+2;adapter=(p/'adapter.h').read_text();i=adapter.index('struct MissionRun');adapter=adapter[:i]+game[a:b]+'\n';(p/'adapter.h').write_text(adapter)
 (p/'main.cpp').write_text('''#include "adapter.h"
#include "lang.h"
#include <cassert>
Save gSave{};bool sprHas(int){return true;}const char*pname(int){return gSave.lang==LANG_FR?"Artikodin":"Articuno";}const char*typeName(int){return gSave.lang==LANG_FR?"Feu":"Fire";}void saveWrite(){}
'''+core[start:end]+'''
int achCount();void achInfo(int,char*,char*,int,int,int*,long*,long*,bool*);int missionGoal(const MSlot&,bool);void missionText(const MSlot&,bool,char*,int);
int main(){for(int i=1;i<LANG_N_STR;i++)assert(strcmp(LANG_STR[i-1].es,LANG_STR[i].es)<0);
 for(int l=1;l<LANG_N;l++){gSave.lang=l;char name[128],desc[256];int tier;long v,goal;bool done;for(int a=0;a<achCount();a++){memset(name,0,sizeof name);memset(desc,0,sizeof desc);achInfo(a,name,desc,sizeof name,sizeof desc,&tier,&v,&goal,&done);assert(*name&&*desc&&!strstr(desc,"%d")&&!strstr(desc,"%s"));if(l==LANG_FR){assert(!strstr(desc,"Consigue")&&!strstr(desc,"Derrota")&&!strstr(name,"Vence a"));}}
 for(int weekly=0;weekly<2;weekly++)for(int def=0;def<(weekly?6:9);def++){MSlot m{};m.def=def;m.param=1;char out[256];missionText(m,weekly,out,sizeof out);assert(*out&&!strchr(out,'%'));if(l==LANG_FR)assert(!strstr(out,"Derrota")&&!strstr(out,"Aguanta")&&!strstr(out,"Recoge"));}}
 gSave.lang=LANG_FR;assert(!strcmp(T("Vence a %s"),"Vaincs %s"));gSave.lang=255;assert(!strcmp(T("Volver"),"Volver"));
}
''')
 flags=['-std=c++17','-Wno-macro-redefined','-fsanitize=address,undefined','-fno-omit-frame-pointer','-I'+str(p),'-I'+str(r/'include'),'-I'+str(r/'source')]
 subprocess.run([os.environ.get('CXX','clang++'),*flags,str(p/'main.cpp'),str(p/'achv.cpp'),str(p/'missions.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
print('Actual lookup, every achievement and every mission: EN/FR/IT/PT passed')
