#include "game.h"
#include "account_https.h"
#include <atomic>
#include <string>
#include <sys/stat.h>
static void* photoAlloc(size_t n){return n<=524288?malloc(n):nullptr;}
static void* photoRealloc(void* p,size_t n){return n<=524288?realloc(p,n):nullptr;}
#define STBI_MALLOC(n) photoAlloc(n)
#define STBI_REALLOC(p,n) photoRealloc(p,n)
#define STBI_FREE(p) free(p)
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_MAX_DIMENSIONS 128
#include "../third_party/stb/stb_image.h"
static std::atomic<int> photoState{0};static Thread photoThread;static int photoDex,photoExpression;static bool photoShiny;
static unsigned char* pixels;static int pw,ph;static C3D_Tex photoTexture;static bool photoTextureReady;static char photoPath[128];
static void photoWorker(void*){
 std::string data;FILE* f=fopen(photoPath,"rb");if(f){char chunk[4096];size_t n;while((n=fread(chunk,1,sizeof chunk,f))&&data.size()+n<=262144)data.append(chunk,n);fclose(f);}
 if(data.empty()){
  bool ssl=R_SUCCEEDED(sslcInit(0));u32 code=0;std::string failure;
  std::string url="https://pokesurvivor.com/assets/tienda/fotos-perfil/"+std::to_string(photoDex)+"/"+(photoShiny?"s/":"")+COS_EXPR[photoExpression]+".png";
  bool ok=ssl&&accountHttpsRequest(url,nullptr,nullptr,data,code,failure)&&code==200&&data.size()<=262144;if(ssl)sslcExit();if(!ok){photoState=3;return;}
 }
 int channels;pixels=stbi_load_from_memory((const unsigned char*)data.data(),data.size(),&pw,&ph,&channels,4);
 if(!pixels||pw<1||ph<1||pw>128||ph>128){stbi_image_free(pixels);pixels=nullptr;photoState=3;return;}
 mkdir("sdmc:/3ds/pokesurvivor-photos",0777);std::string tmp=std::string(photoPath)+".tmp";f=fopen(tmp.c_str(),"wb");if(f){bool ok=fwrite(data.data(),1,data.size(),f)==data.size();ok=fclose(f)==0&&ok;if(ok)rename(tmp.c_str(),photoPath);else remove(tmp.c_str());}photoState.store(2,std::memory_order_release);
}
void profilePhotoPoll(){
 int state=photoState.load(std::memory_order_acquire);if(photoThread&&state!=1){threadJoin(photoThread,U64_MAX);threadFree(photoThread);photoThread=nullptr;}
 if(state!=2||!pixels)return;
 if(photoTextureReady)C3D_TexDelete(&photoTexture);photoTextureReady=C3D_TexInit(&photoTexture,128,128,GPU_RGBA8);
 if(photoTextureReady){memset(photoTexture.data,0,128*128*4);for(int y=0;y<ph;y++)for(int x=0;x<pw;x++){unsigned morton=0;for(int b=0;b<3;b++){morton|=((x>>b)&1)<<(2*b);morton|=((y>>b)&1)<<(2*b+1);}unsigned offset=(((y>>3)*16+(x>>3))*64+morton)*4;auto* dst=(unsigned char*)photoTexture.data+offset;auto* src=pixels+(y*pw+x)*4;dst[0]=src[3];dst[1]=src[2];dst[2]=src[1];dst[3]=src[0];}C3D_TexSetFilter(&photoTexture,GPU_NEAREST,GPU_NEAREST);C3D_TexFlush(&photoTexture);}
 stbi_image_free(pixels);pixels=nullptr;photoState=photoTextureReady?4:3;
}
bool profilePhotoLoad(int dex,int expression,bool shiny){
 profilePhotoPoll();if(photoState==1)return false;if(dex<1||dex>1025||expression<0||expression>=20||!(COS_PHOTOS[dex][shiny]&(1u<<expression)))return false;
 if(photoState==4&&photoTextureReady&&photoDex==dex&&photoExpression==expression&&photoShiny==shiny)return true;
 FILE* cached=fopen((std::string("sdmc:/3ds/pokesurvivor-photos/")+std::to_string(dex)+"-"+std::to_string(expression)+"-"+std::to_string(int(shiny))+".png").c_str(),"rb");if(cached)fclose(cached);if(!cached&&!onlineNetInit())return false;photoDex=dex;photoExpression=expression;photoShiny=shiny;snprintf(photoPath,sizeof photoPath,"sdmc:/3ds/pokesurvivor-photos/%d-%d-%d.png",dex,expression,shiny);photoState=1;
 photoThread=threadCreate(photoWorker,nullptr,64*1024,0x30,-2,false);if(!photoThread){photoState=3;return false;}return true;
}
void profilePhotoDraw(float x,float y,float size){profilePhotoPoll();if(photoState!=4||!photoTextureReady)return;Tex3DS_SubTexture st;st.width=pw;st.height=ph;st.left=0;st.right=pw/128.f;st.top=1;st.bottom=1-ph/128.f;C2D_Image image={&photoTexture,&st};C2D_DrawImageAt(image,x,y,.89f,nullptr,size/pw,size/ph);}
int profilePhotoState(){return photoState;}
void profilePhotoExit(){if(photoThread){threadJoin(photoThread,U64_MAX);threadFree(photoThread);photoThread=nullptr;}stbi_image_free(pixels);pixels=nullptr;if(photoTextureReady)C3D_TexDelete(&photoTexture);photoTextureReady=false;photoState=0;}

bool profilePhotoCurrent(int dex,int expression,bool shiny){return photoState!=0&&photoDex==dex&&photoExpression==expression&&photoShiny==shiny;}
