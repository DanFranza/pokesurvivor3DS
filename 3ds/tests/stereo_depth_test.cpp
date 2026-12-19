#include "stereo.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>

namespace {
int checks=0;
void check(bool condition,const char* message) {
    ++checks;
    if (!condition) { std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1); }
}
void near(float a,float b,const char* message,float epsilon=0.0002f) {
    check(std::isfinite(a)&&std::isfinite(b)&&std::fabs(a-b)<epsilon,message);
}
bool sameMatrix(const C3D_Mtx& a,const C3D_Mtx& b) {
    for(int r=0;r<3;r++)for(int c=0;c<3;c++)if(std::fabs(a.m[r][c]-b.m[r][c])>0.0001f)return false;
    return true;
}
Tex3DS_SubTexture uv={31,37,0.125f,0.75f,0.375f,0.25f};
C2D_Image image={reinterpret_cast<void*>(0x1234),&uv};
C2D_ImageTint tint={};
std::vector<MockC2D::Draw> actor(float eye,float zoom=1,float viewHeight=240,
                               float x=110,float y=90,float feet=123,float scale=1) {
    MockC2D::reset();C2D_ViewScale(zoom,zoom);stereoBegin(eye,zoom,viewHeight);
    stereoActorImage(image,x,y,feet,0.5f,&tint,scale);
    auto result=MockC2D::draws;stereoEnd();return result;
}
void monoCompatibility() {
    MockC2D::reset();C2D_ViewScale(0.75f,0.75f);
    C2D_DrawImageAt(image,110,90,0.5f,&tint,1.3f,1.3f);
    const auto reference=MockC2D::draws[0];MockC2D::draws.clear();
    const int mutations=MockC2D::matrixMutations;
    stereoBegin(0,0.75f,320);
    stereoActorImage(image,110,90,123,0.5f,&tint,1.3f);
    check(MockC2D::draws.size()==1,"mono actor remains one original image");
    const auto& d=MockC2D::draws[0];
    check(d.image.tex==reference.image.tex&&d.tint==reference.tint,"mono keeps texture and tint");
    check(std::memcmp(&d.uv,&reference.uv,sizeof uv)==0,"mono keeps original UV and dimensions");
    check(sameMatrix(d.view,reference.view),"mono keeps the camera transform exactly");
    for(int k=0;k<4;k++){near(d.vertices[k].x,reference.vertices[k].x,"mono horizontal pixel identity");near(d.vertices[k].y,reference.vertices[k].y,"mono vertical pixel identity");}
    near(d.z,reference.z,"draw ordering unchanged");
    check(MockC2D::matrixMutations==mutations,"mono depth setup does no GPU matrix changes");
    stereoEnd();
}
void binocularGeometry() {
    auto left=actor(-3),right=actor(3),half=actor(-1.5f),tiny=actor(-0.003f);
    check(left.size()==right.size()&&left.size()>1,"both eyes use identical tessellation");
    for(size_t i=0;i<left.size();i++) {
        check(std::memcmp(&left[i].uv,&right[i].uv,sizeof uv)==0,"both eyes use the same source frame and rows");
        for(int k=0;k<4;k++) {
            float flatX=k%2==0?110:141;
            near((left[i].vertices[k].x+right[i].vertices[k].x)*0.5f,flatX,"stereo is centered on unchanged camera");
            near(left[i].vertices[k].y,right[i].vertices[k].y,"no binocular vertical disparity");
            near(half[i].vertices[k].x-flatX,(left[i].vertices[k].x-flatX)*0.5f,"slider scales disparity continuously");
            check(std::fabs(tiny[i].vertices[k].x-flatX)<0.01f,"slider near zero converges to mono without a jump");
            check(std::fabs(left[i].vertices[k].x-flatX)<=StereoDepth::Limit+0.001f,"each visible vertex stays within depth comfort limit");
        }
        near(left[i].z,right[i].z,"depth buffer ordering equal in both eyes");
    }
}
void rowsAndUvs() {
    auto calls=actor(-3,1,240,110,90,123,1.3f);
    int rows=0;float expectedY=90,expectedUv=uv.top;
    for(const auto& d:calls) {
        check(d.uv.width==uv.width&&d.uv.height>0,"strips preserve width and have positive height");
        near(d.uv.top,expectedUv,"UV strips join without omissions or repeats");
        near(d.y,expectedY,"strip positions join vertically");
        near(d.uv.left,uv.left,"left texture extent kept");near(d.uv.right,uv.right,"right texture extent kept");
        check(d.tint==&tint,"tint shared unchanged by sliced sprite");
        rows+=d.uv.height;expectedUv=d.uv.bottom;expectedY+=d.uv.height*1.3f;
    }
    check(rows==uv.height,"every source row drawn exactly once even for nondivisible height");
    near(expectedUv,uv.bottom,"UVs end exactly at original bottom");
    near(expectedY,90+uv.height*1.3f,"display height unchanged");
}
void zoomAndWorldPlanes() {
    auto groundAt=[](float eye,float zoom,float physicalY) {
        MockC2D::reset();C2D_ViewScale(zoom,zoom);stereoBegin(eye,zoom,240/zoom);
        auto p=MockC2D::transform(100/zoom,physicalY/zoom);stereoEnd();return p;
    };
    auto top=groundAt(-3,1,0),bottom=groundAt(-3,1,240);
    check(bottom.x>top.x,"foreground ground is nearer than far ground");
    for(float zoom:{0.5f,0.75f,1.0f})for(float y:{0.0f,80.0f,240.0f}) {
        auto a=groundAt(-3,zoom,y),b=groundAt(-3,1,y);
        near(a.x,b.x,"ground depth in physical pixels does not change with camera zoom");near(a.y,y,"ground parallax never changes y");
        MockC2D::reset();C2D_ViewScale(zoom,zoom);stereoBegin(-3,zoom,240/zoom);
        auto base=MockC2D::transform(100/zoom,y/zoom);
        { StereoLayer elevated(y/zoom,24/zoom);auto p=MockC2D::transform(100/zoom,y/zoom);check(p.x>base.x,"raised object separates from the ground beneath it"); }
        stereoEnd();
    }
    for(float zoom:{0.5f,0.75f}) {
        auto a=actor(-3,zoom,240/zoom,110/zoom,90/zoom,123/zoom,1/zoom);
        auto b=actor(-3);
        check(a.size()==b.size(),"zoom leaves adaptive band topology stable");
        for(size_t i=0;i<a.size();i++)for(int k=0;k<4;k++){near(a[i].vertices[k].x,b[i].vertices[k].x,"actor disparity invariant at equal physical size");near(a[i].vertices[k].y,b[i].vertices[k].y,"actor physical height preserved");}
    }
}
void scopeAndHud() {
    MockC2D::reset();C2D_ViewScale(0.75f,0.75f);const C3D_Mtx base=MockC2D::view;
    stereoBegin(-3,0.75f,320);const C3D_Mtx ground=MockC2D::view;
    { StereoLayer object(170,12,true,8);const C3D_Mtx raised=MockC2D::view;
      { StereoLayer screen;check(sameMatrix(MockC2D::view,base),"screen overlay is exactly on the glass plane");
        stereoWorldImage(image,50,50,0.7f,nullptr,1);check(MockC2D::draws.size()==1,"screen icon does not inherit volume tessellation"); }
      check(sameMatrix(MockC2D::view,raised),"nested screen scope restores raised parent");
      stereoWorldImage(image,110,90,0.5f,nullptr,1);
      check(MockC2D::draws.size()==9,"nested scope restores eight-band volume context");
      check(sameMatrix(MockC2D::view,raised),"sprite renderer restores caller layer"); }
    check(sameMatrix(MockC2D::view,ground),"object scope restores coherent ground shear");
    stereoEnd();check(sameMatrix(MockC2D::view,MockC2D::identity()),"world end resets HUD transform");
    MockC2D::draws.clear();stereoActorImage(image,10,20,40,0.5f,nullptr,1);
    check(MockC2D::draws.size()==1,"HUD and menu drawing after world end remains mono");
    near(MockC2D::draws[0].vertices[0].x,10,"HUD x stays at screen coordinate");
}
void raisedGroundPlanes() {
    // Long beams cross many rows: both ends must follow the same inclined
    // ground surface, with a constant physical elevation above it.
    for(float zoom:{0.7f,1.0f})for(float eye:{-3.0f,3.0f}) {
        MockC2D::reset();C2D_ViewScale(zoom,zoom);stereoBegin(eye,zoom,240/zoom);
        const C3D_Mtx ground=MockC2D::view;
        auto a=MockC2D::transform(45/zoom,20/zoom);
        auto b=MockC2D::transform(295/zoom,220/zoom);
        { StereoLayer beam(StereoLayer::Ground,15/zoom);
          const C3D_Mtx raised=MockC2D::view;
          auto ra=MockC2D::transform(45/zoom,20/zoom);
          auto rb=MockC2D::transform(295/zoom,220/zoom);
          near(ra.x-a.x,rb.x-b.x,"long raised beam keeps equal height above ground at both endpoints");
          near((ra.x-a.x)*(eye<0?1:-1),1.275f,"beam height has identical physical disparity across eyes and zoom");
          near(ra.y,a.y,"raised beam starts without vertical disparity");
          near(rb.y,b.y,"raised beam ends without vertical disparity");
          check(std::fabs((rb.x-ra.x)-250)>1,"long beam preserves the ground depth gradient instead of a flat plane");
          { StereoLayer screen;near(MockC2D::transform(45/zoom,20/zoom).x,45,"screen scope removes beam parallax"); }
          check(sameMatrix(MockC2D::view,raised),"nested screen scope restores raised ground plane");
          { StereoLayer ignored(StereoLayer::Ground,-1);check(sameMatrix(MockC2D::view,raised),"negative raised-ground height leaves inherited view unchanged"); }
          check(sameMatrix(MockC2D::view,raised),"negative raised-ground destructor is a no-op");
          { StereoLayer ignored(120,-1,true,2);check(sameMatrix(MockC2D::view,raised),"negative object height leaves inherited view unchanged"); }
          check(sameMatrix(MockC2D::view,raised),"negative object destructor is a no-op");
        }
        check(sameMatrix(MockC2D::view,ground),"raised beam scope restores ordinary ground matrix");
        { StereoLayer zero(StereoLayer::Ground,0);check(sameMatrix(MockC2D::view,ground),"zero elevation is the original ground surface"); }
        { StereoLayer tall(StereoLayer::Ground,1000);
          for(float physicalY:{0.0f,120.0f,240.0f}) {
              auto t=MockC2D::transform(100/zoom,physicalY/zoom);
              check(std::fabs(t.x-100)<=StereoDepth::Limit+0.001f,"raised plane clamps both endpoints within depth comfort limit");
          }
        }
        { StereoLayer volume(140,12,true,8);const C3D_Mtx volumeMatrix=MockC2D::view;
          { StereoLayer negative(StereoLayer::Ground,-1);stereoWorldImage(image,100,100,0.5f,nullptr,1); }
          check(MockC2D::draws.size()==8,"negative plane preserves inherited object volume context");
          MockC2D::draws.clear();
          { StereoLayer beam(StereoLayer::Ground,10);stereoWorldImage(image,100,100,0.5f,nullptr,1);
            check(MockC2D::draws.size()==1,"raised ground temporarily clears object slicing context"); }
          check(sameMatrix(MockC2D::view,volumeMatrix),"raised ground nested in object restores object transform");
          MockC2D::draws.clear();stereoWorldImage(image,100,100,0.5f,nullptr,1);
          check(MockC2D::draws.size()==8,"raised ground restores inherited volume context on exit");
        }
        check(sameMatrix(MockC2D::view,ground),"nested volume and beam restore the root ground");
        stereoEnd();
    }
}
void budgetAndClamping() {
    auto run=[](){
      MockC2D::reset();stereoBegin(-3,1,240);
      for(int i=0;i<500;i++)stereoActorImage(image,100,80,113,0.5f,nullptr,1);
      auto result=MockC2D::draws;stereoEnd();return result;
    };
    auto first=run(),second=run();
    check(first.size()<=500+StereoDepth::ExtraQuadsPerEye,"crowded frame caps all extra image quads per eye");
    check(first.size()>500,"budget enables volume where capacity permits");
    check(first.size()==second.size(),"budget resets per eye to maintain matching images");
    check(first.back().uv.height==uv.height,"capacity exhaustion keeps whole fallback sprites visible");
    // Oversized bosses and elevated effects cannot escape the disparity limit.
    for(float feet:{0.0f,120.0f,240.0f})for(float lift:{0.0f,50.0f,500.0f}) {
        MockC2D::reset();stereoBegin(-3,1,240);
        { StereoLayer giant(feet,lift,true,8);stereoActorImage(image,100,feet-400,feet,0.5f,nullptr,8); }
        for(const auto& d:MockC2D::draws)for(int k=0;k<4;k++) {
            float flatX=k%2==0?100:100+uv.width*8;
            check(std::fabs(d.vertices[k].x-flatX)<=StereoDepth::Limit+0.001f,"large sprites remain within disparity clamp");
        }
        stereoEnd();
    }
    for(int effect=0;effect<500;effect++) {
        float x=StereoDepth::boltJitter(effect,12345,0),y=StereoDepth::boltJitter(effect,12345,1);
        check(x>=-8&&x<=8&&y>=-8&&y<=8,"lightning geometry stays within jitter bounds");
        near(x,StereoDepth::boltJitter(effect,12345,0),"lightning is identical in each eye without RNG consumption");
    }
}
}
int main() {
    monoCompatibility();binocularGeometry();rowsAndUvs();zoomAndWorldPlanes();scopeAndHud();raisedGroundPlanes();budgetAndClamping();
    std::printf("stereo depth: %d checks passed\n",checks);return 0;
}
