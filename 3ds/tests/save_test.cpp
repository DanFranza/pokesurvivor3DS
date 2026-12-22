#include <cassert>
#include <cstring>
#include <string>
#include <unistd.h>
#define DEX_N 1082
#define NTM 250
#include "../source/save_io.h"
static Save a,b;
int main() {
 char dir[]="/tmp/ps3-save-test-XXXXXX";assert(mkdtemp(dir));std::string path=std::string(dir)+"/save";
 a.tmRefreshDay=20261222;a.tmRefreshCount=3;a.masteryFrame=1082;a.profileTitle=1100;a.masteryAuraOff[16]=1ull<<57;a.seenSpecies[16]=1ull<<57;a.beatenSpecies[0]=1;a.evolvedMoves[7]=1ull<<57;a.groupRuns=5;a.powerUses=30;a.eternaSeen=7;a.arenaTypes=0x3ffff;a.bestJudgeSeconds=650;a.foundHeldItems=0xffffff;
 a.cosmeticSkins[1]=1ull<<61;a.cosmeticFrames[1]=1ull<<46;a.cosmeticSkin[1081]=126;a.cosmeticTrail[1081]=63;a.cosmeticPhotos[1024]=1ull<<39;a.cosmeticFrame=111;a.cosmeticPhoto=1025;a.cosmeticExpr=19;a.cosmeticPhotoShiny=1;a.adventFirst=14;a.adventClaimed=0x800001;a.seasonalPity[1]=69;a.winterEggPacks=9;a.boxes[4]=65535;a.boxSeq=482;a.winterSkins=63;a.winterSkinOn=16;a.boxFrames=1;a.profileFrame=2;a.cosmeticOff=1;a.chaseFlags=3;a.chaseBestSeconds=541;a.chaseWins=2;a.magic=SaveIO::MAGIC;a.coins=99123;a.startMove[0]=442;a.startMove2[1000]=399;a.tms[249]=17;a.ptmExtra[1081][1]=1ull<<57;a.mastery[1081]=54321;a.look[1081]=331;a.prestige[1081]=99;a.prestigeHave[1081][2]=15000;a.prestigeTarget[1081]=1081;
 assert(SaveIO::write(path.c_str(),a,false));assert(SaveIO::read(path.c_str(),b)==SaveIO::Loaded);assert(!memcmp(&a,&b,sizeof a));
 // The v0.4 payload ends immediately before the new progression fields.
 {SaveIO::Header prefix={{'P','S','3','S','A','V','E','2'},2,(uint32_t)offsetof(Save,tmRefreshDay),0,DEX_N,NTM,0};prefix.crc=SaveIO::crc32(&a,prefix.bytes);FILE* f=fopen(path.c_str(),"wb");assert(f);fwrite(&prefix,1,sizeof prefix,f);fwrite(&a,1,prefix.bytes,f);fclose(f);memset(&b,255,sizeof b);assert(SaveIO::read(path.c_str(),b)==SaveIO::Loaded&&b.cosmeticPhotos[1024]==a.cosmeticPhotos[1024]&&!b.tmRefreshDay&&!b.masteryFrame&&!b.foundHeldItems);assert(SaveIO::write(path.c_str(),a,false));}
 // An older version-2 payload ends before the new append-only event fields.
 {SaveIO::Header prefix={{'P','S','3','S','A','V','E','2'},2,(uint32_t)offsetof(Save,rocketFlags),SaveIO::crc32(&a,offsetof(Save,rocketFlags)),DEX_N,NTM,0};FILE* oldFile=fopen(path.c_str(),"wb");assert(oldFile);fwrite(&prefix,1,sizeof prefix,oldFile);fwrite(&a,1,prefix.bytes,oldFile);fclose(oldFile);memset(&b,255,sizeof b);assert(SaveIO::read(path.c_str(),b)==SaveIO::Loaded&&b.mastery[1081]==54321&&b.rocketFlags==0&&savedBan(b,1081,4)==0);assert(SaveIO::write(path.c_str(),a,false));}
 savedBan(a,1081,4)=442;a.rocketFlags=3;a.rocketFor=6;assert(SaveIO::write(path.c_str(),a,false));assert(SaveIO::read(path.c_str(),b)==SaveIO::Loaded&&savedBan(b,1081,4)==442&&b.rocketFlags==3&&b.rocketFor==6);
 a.coins=12345;assert(SaveIO::write(path.c_str(),a,true));assert(SaveIO::read((path+".bak").c_str(),b)==SaveIO::Loaded&&b.coins==99123);
 FILE*f=fopen(path.c_str(),"r+b");assert(f);fseek(f,sizeof(SaveIO::Header)+8,SEEK_SET);fputc(0xff,f);fclose(f);assert(SaveIO::read(path.c_str(),b)==SaveIO::Corrupt);
 assert(SaveIO::read((path+".bak").c_str(),b)==SaveIO::Loaded&&b.startMove[0]==442);
 static SavePublished old={};old.magic=SaveIO::MAGIC;old.coins=987;old.startMove[1081]=176;old.startMove2[7]=103;old.tms[91]=3;old.ptmHi[1081]=1ull<<27;old.owned[1081]=1;old.favoriteMon[1081]=1;
 f=fopen(path.c_str(),"wb");assert(f);assert(fwrite(&old,1,sizeof old,f)==sizeof old);fclose(f);
 assert(SaveIO::read(path.c_str(),b)==SaveIO::Migrated);assert(b.coins==987&&b.startMove[1081]==176&&b.startMove2[7]==103&&b.tms[91]==3&&b.ptmHi[1081]==(1ull<<27)&&b.favoriteMon[1081]==1&&b.mastery[1081]==0);
 static SaveLegacy legacy={};legacy.magic=SaveIO::MAGIC;legacy.startMove[965]=99;legacy.owned[965]=1;legacy.tms[57]=8;
 f=fopen(path.c_str(),"wb");assert(f);fwrite(&legacy,1,sizeof legacy,f);fclose(f);assert(SaveIO::read(path.c_str(),b)==SaveIO::Migrated&&b.startMove[965]==99&&b.owned[965]&&b.tms[57]==8&&!b.owned[1081]);
 f=fopen(path.c_str(),"wb");assert(f);fwrite(&legacy,1,sizeof legacy-13,f);fclose(f);assert(SaveIO::read(path.c_str(),b)==SaveIO::Corrupt);
 SaveIO::Header future={{'P','S','3','S','A','V','E','2'},999,1,0,1082,250,0};f=fopen(path.c_str(),"wb");assert(f);fwrite(&future,1,sizeof future,f);fclose(f);assert(SaveIO::read(path.c_str(),b)==SaveIO::Future);
 remove(path.c_str());remove((path+".bak").c_str());rmdir(dir);return 0;
}
