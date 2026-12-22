#include "game.h"
static C2D_SpriteSheet frameSheet;static int loadedFrame=-1;
void cosmeticFree(){if(frameSheet)C2D_SpriteSheetFree(frameSheet);frameSheet=nullptr;loadedFrame=-1;}
void cosmeticFrameDraw(int id,float x,float y,float size){
 if(id<0||id>=NFRAME)return;if(loadedFrame!=id){cosmeticFree();char path[64];snprintf(path,sizeof path,"romfs:/gfx/frame%d.t3x",id);frameSheet=C2D_SpriteSheetLoad(path);if(!frameSheet)return;loadedFrame=id;C2D_Image im=C2D_SpriteSheetGetImage(frameSheet,0);C3D_TexSetFilter(im.tex,GPU_NEAREST,GPU_NEAREST);}
 const auto& f=COS_FRAMES[id];int n=(osGetTime()/f.ms)%f.n;C2D_Image im=C2D_SpriteSheetGetImage(frameSheet,0);Tex3DS_SubTexture st;st.width=st.height=96;st.left=n*96.f/f.tw;st.right=(n+1)*96.f/f.tw;st.top=1;st.bottom=1-96.f/f.th;im.subtex=&st;C2D_DrawImageAt(im,x,y,.91f,nullptr,size/96,size/96);
}
void masteryFrameDraw(float x,float y,float size){
 int di=gSave.masteryFrame-1;if(di<0||di>=DEX_N||gSave.mastery[di]<50000)return;float edge=size/16;u32 gold=COL(255,209,74,255),shade=COL(107,70,20,255);int type=DEX[di].t1;
 C2D_DrawRectSolid(x,y,.9f,size,edge,gold);C2D_DrawRectSolid(x,y+size-edge,.9f,size,edge,gold);C2D_DrawRectSolid(x,y,.9f,edge,size,gold);C2D_DrawRectSolid(x+size-edge,y,.9f,edge,size,gold);
 C2D_DrawRectSolid(x+edge,y+edge,.9f,size-edge*2,edge/3,shade);
 u32 c=type<18?COL((TYPE_RGB[type]>>16)&255,(TYPE_RGB[type]>>8)&255,TYPE_RGB[type]&255,255):gold;
 for(int corner=0;corner<4;corner++){float xx=x+(corner&1?size-edge*1.5f:edge/2),yy=y+(corner&2?size-edge*1.5f:edge/2);C2D_DrawRectSolid(xx,yy,.92f,edge,edge,c);}
 float radius=size/8,cx=x+size/2,cy=y+size-edge;C2D_DrawEllipseSolid(cx-radius-2,cy-radius-2,.93f,radius*2+4,radius*2+4,gold);C2D_DrawEllipseSolid(cx-radius,cy-radius,.94f,radius*2,radius*2,COL(13,25,66,255));
 sprLoad(DEX_NUM[di]);sprDraw(DEX_NUM[di],0,osGetTime(),false,cx,cy+radius*.65f,nullptr,size/260);
}
