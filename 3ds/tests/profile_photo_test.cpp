#include "photo_platform.h"
#include "account_https.h"
#include <cassert>
#include <fstream>
#include <iterator>
bool net=true;int requests=0;unsigned char uploaded[4];std::string png;
bool accountHttpsRequest(const std::string& url,const std::string* body,const std::string* bearer,std::string& response,uint32_t& code,std::string&){assert(!body&&!bearer&&url.find("https://pokesurvivor.com/assets/tienda/fotos-perfil/")==0);requests++;response=png;code=200;return true;}
int main(int argc,char** argv){assert(argc==2);std::ifstream f(argv[1],std::ios::binary);png.assign(std::istreambuf_iterator<char>(f),{});
 assert(!profilePhotoLoad(0,0,false)&&!profilePhotoLoad(1026,0,false)&&!profilePhotoLoad(1,20,false)&&!requests);
 assert(profilePhotoLoad(1,0,false));profilePhotoPoll();assert(profilePhotoState()==4&&requests==1);assert(uploaded[0]==255&&uploaded[1]==3&&uploaded[2]==2&&uploaded[3]==1);
 assert(profilePhotoLoad(1,0,false)&&requests==1);profilePhotoExit();net=false;assert(profilePhotoLoad(1,0,false));profilePhotoPoll();assert(profilePhotoState()==4&&requests==1);profilePhotoExit();
 png="not a PNG";net=true;assert(profilePhotoLoad(2,0,false));profilePhotoPoll();assert(profilePhotoState()==3);profilePhotoExit();
}
