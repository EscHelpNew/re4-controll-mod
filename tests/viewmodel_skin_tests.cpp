#if !__has_include("re4/viewmodel_skin.hpp")
#include <cstdio>
int main(){std::fputs("FAIL: owned native weapon skinning is missing\n",stderr);return 1;}
#else
#include "re4/viewmodel_skin.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#define CHECK(why,c) do{if(!(c)){std::fprintf(stderr,"line %d: %s\n",__LINE__,why);std::exit(1);}}while(0)
using namespace re4;
bool near(float a,float b){return std::fabs(a-b)<.00001f;}
void point(ViewVec3 p,float x,float y,float z){CHECK("wrong native owned skin point",near(p.x,x)&&near(p.y,y)&&near(p.z,z));}
template<class T,std::size_t N>CharacterBytes bytes(const std::array<T,N>& a){return {reinterpret_cast<const std::uint8_t*>(a.data()),sizeof(a)};}
struct SkinFixture {
 std::array<ViewMatrix3x4,2> palette{{{{{1,0,0,10},{0,1,0,0},{0,0,1,0}}},{{{0,-1,0,0},{1,0,0,20},{0,0,1,0}}}}};
 std::array<CharacterWeight8,2> weights{{{{0,1,0},2,{25,250,0},0},{{1,0,0},1,{0,0,0},0}}};
 std::array<ViewVec3,2> positions{{{1,2,3},{-1,0,2}}},normals{{{1,0,0},{0,1,0}}};
 std::array<std::uint16_t,2> vi{{0,1}},ni{{0,1}};
 ViewmodelSkinInput source(){return {bytes(positions),bytes(normals),bytes(vi),bytes(ni),bytes(weights),palette.data(),2,2,2,2};}
};
void ordinary_palette(){SkinFixture f;const auto native=f;ViewVec3 p[2],n[2];
 CHECK("qualified skin rejected",viewmodel_skin(f.source(),p,2,n,2));
 point(p[0],1.25f,16.25f,3);point(p[1],0,19,2);point(n[0],.25f,.75f,0);point(n[1],-1,0,0);
 CHECK("owned skin modified live pose/geometry",!std::memcmp(&f,&native,sizeof(f)));
 f.palette[0]={{{2,.5f,0,40},{0,3,0,-20},{0,0,4,10}}};f.weights[0].links=1;f.weights[0].bone[0]=0;f.normals[0]={1,1,0};
 CHECK("native sheared palette rejected",viewmodel_skin(f.source(),p,2,n,2));point(p[0],43,-14,22);point(n[0],2.5f,3,0);
 // Normals use the native linear part, without translation or CPU normalization.
}
void failures(){
 for(unsigned bad=0;bad<14;++bad){SkinFixture f;auto in=f.source();std::array<ViewVec3,2> p{{{42,43,44},{45,46,47}}},n=p;const auto beforep=p,beforen=n;
  if(bad==0)in.palette_count=0;
  if(bad==1)in.position_count=3;
  if(bad==2)in.normal_count=3;
  if(bad==3)in.weight_count=0;
  if(bad==4)f.weights[0].links=0;
  if(bad==5)f.weights[0].links=4;
  if(bad==6)f.weights[0].bone[0]=2;
  if(bad==7)f.weights[0].percent[0]=101;
  if(bad==8)f.vi[0]=2;
  if(bad==9)f.ni[0]=2;
  if(bad==10)f.positions[1].x=std::numeric_limits<float>::quiet_NaN();
  if(bad==11)f.palette[1].m[0][3]=std::numeric_limits<float>::infinity();
  if(bad==12)in.position_weights.size=1;
  if(bad==13){f.positions[1].x=1e38f;f.palette[1].m[0][0]=1e38f;}
  CHECK("invalid pose/selector/overflow accepted",!viewmodel_skin(in,p.data(),2,n.data(),2));
  CHECK("invalid batch partially wrote geometry",!std::memcmp(p.data(),beforep.data(),sizeof(p))&&!std::memcmp(n.data(),beforen.data(),sizeof(n)));
 }
 SkinFixture f;ViewVec3 p[2]{{1,2,3},{4,5,6}},n[2];const auto before=f;
 CHECK("output aliases source geometry",!viewmodel_skin(f.source(),f.positions.data(),2,n,2));CHECK("alias changed native geometry",!std::memcmp(&f,&before,sizeof(f)));
 CHECK("position and normal outputs overlap",!viewmodel_skin(f.source(),p,2,p,2));
 CHECK("insufficient output capacity accepted",!viewmodel_skin(f.source(),p,1,n,2));
}
int main(){ordinary_palette();failures();std::puts("owned native weapon skin: all cases passed");}
#endif
