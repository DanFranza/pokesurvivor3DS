#include "game.h"
static C2D_SpriteSheet frameSheet;static int loadedFrame=-1;
void cosmeticFree(){if(frameSheet)C2D_SpriteSheetFree(frameSheet);frameSheet=nullptr;loadedFrame=-1;}
void cosmeticFrameDraw(int id,float x,float y,float size){
 if(id<0||id>=NFRAME)return;if(loadedFrame!=id){cosmeticFree();char path[64];snprintf(path,sizeof path,"romfs:/gfx/frame%d.t3x",id);frameSheet=C2D_SpriteSheetLoad(path);if(!frameSheet)return;loadedFrame=id;C2D_Image im=C2D_SpriteSheetGetImage(frameSheet,0);C3D_TexSetFilter(im.tex,GPU_NEAREST,GPU_NEAREST);}
 const auto& f=COS_FRAMES[id];int n=(osGetTime()/f.ms)%f.n;C2D_Image im=C2D_SpriteSheetGetImage(frameSheet,0);Tex3DS_SubTexture st;st.width=st.height=96;st.left=n*96.f/f.tw;st.right=(n+1)*96.f/f.tw;st.top=1;st.bottom=1-96.f/f.th;im.subtex=&st;C2D_DrawImageAt(im,x,y,.91f,nullptr,size/96,size/96);
}
