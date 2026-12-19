#pragma once
#include <array>
#include <vector>
#include <cmath>
#include <cstdint>

struct C3D_Mtx { float m[3][3]; };
struct Tex3DS_SubTexture {
    unsigned short width, height;
    float left, top, right, bottom;
};
struct C2D_Image { void* tex; const Tex3DS_SubTexture* subtex; };
struct C2D_Tint { std::uint32_t color; float blend; };
struct C2D_ImageTint { C2D_Tint corners[4]; };
namespace MockC2D {
struct Point { float x, y; };
struct Draw {
    C2D_Image image;
    Tex3DS_SubTexture uv;
    float x,y,z,sx,sy;
    const C2D_ImageTint* tint;
    std::array<Point,4> vertices;
    C3D_Mtx view;
};
inline C3D_Mtx view = {{{1,0,0},{0,1,0},{0,0,1}}};
inline std::vector<Draw> draws;
inline int matrixMutations = 0;
inline C3D_Mtx identity() { return {{{1,0,0},{0,1,0},{0,0,1}}}; }
inline void multiply(const C3D_Mtx& rhs) {
    C3D_Mtx result = {};
    for (int r=0;r<3;r++) for (int c=0;c<3;c++)
        for (int k=0;k<3;k++) result.m[r][c] += view.m[r][k]*rhs.m[k][c];
    view=result; matrixMutations++;
}
inline Point transform(float x,float y) {
    return {view.m[0][0]*x + view.m[0][1]*y + view.m[0][2],
            view.m[1][0]*x + view.m[1][1]*y + view.m[1][2]};
}
inline void reset() { view=identity(); draws.clear(); matrixMutations=0; }
}
inline void C2D_ViewReset() { MockC2D::view=MockC2D::identity(); MockC2D::matrixMutations++; }
inline void C2D_ViewSave(C3D_Mtx* p) { *p=MockC2D::view; }
inline void C2D_ViewRestore(const C3D_Mtx* p) { MockC2D::view=*p; MockC2D::matrixMutations++; }
inline void C2D_ViewTranslate(float x,float y) {
    C3D_Mtx rhs=MockC2D::identity(); rhs.m[0][2]=x;rhs.m[1][2]=y;MockC2D::multiply(rhs);
}
inline void C2D_ViewShear(float x,float y) {
    C3D_Mtx rhs=MockC2D::identity(); rhs.m[0][1]=x;rhs.m[1][0]=y;MockC2D::multiply(rhs);
}
inline void C2D_ViewScale(float x,float y) {
    C3D_Mtx rhs=MockC2D::identity(); rhs.m[0][0]=x;rhs.m[1][1]=y;MockC2D::multiply(rhs);
}
inline bool C2D_DrawImageAt(C2D_Image image,float x,float y,float z,
        const C2D_ImageTint* tint=nullptr,float sx=1,float sy=1) {
    const float w=image.subtex->width*sx,h=image.subtex->height*sy;
    MockC2D::Draw call={image,*image.subtex,x,y,z,sx,sy,tint,
        {MockC2D::transform(x,y),MockC2D::transform(x+w,y),
         MockC2D::transform(x,y+h),MockC2D::transform(x+w,y+h)},MockC2D::view};
    MockC2D::draws.push_back(call);return true;
}
