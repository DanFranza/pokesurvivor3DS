#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <string>
#include "../include/cosmetics.h"
using u32=uint32_t;using Thread=void*;
#define R_SUCCEEDED(v) ((v)>=0)
#define U64_MAX UINT64_MAX
#define GPU_RGBA8 0
#define GPU_NEAREST 0
struct C3D_Tex{void* data;};struct Tex3DS_SubTexture{unsigned short width,height;float left,right,top,bottom;};struct C2D_Image{C3D_Tex* tex;const Tex3DS_SubTexture* subtex;};
extern bool net;extern int requests;extern unsigned char uploaded[4];
inline bool onlineNetInit(){return net;}inline int sslcInit(int){return 0;}inline void sslcExit(){}
inline Thread threadCreate(void(*f)(void*),void* a,size_t,int,int,bool){f(a);return (void*)1;}inline void threadJoin(Thread,uint64_t){}inline void threadFree(Thread){}
inline bool C3D_TexInit(C3D_Tex* t,int w,int h,int){t->data=malloc(w*h*4);return t->data;}
inline void C3D_TexDelete(C3D_Tex* t){free(t->data);t->data=nullptr;}
inline void C3D_TexSetFilter(C3D_Tex*,int,int){}inline void C3D_TexFlush(C3D_Tex* t){memcpy(uploaded,t->data,4);}
inline void C2D_DrawImageAt(C2D_Image,float,float,float,void*,float,float){}
bool profilePhotoLoad(int,int,bool);void profilePhotoPoll();int profilePhotoState();void profilePhotoExit();
