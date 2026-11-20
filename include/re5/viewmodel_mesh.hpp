#ifndef RE5_VIEWMODEL_MESH_HPP
#define RE5_VIEWMODEL_MESH_HPP
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstddef>
#include <limits>

namespace re5::viewmodel {
enum class Declaration {Bridge4,Skin4,Skin8};
struct SkinStrip {
 const std::uint8_t* vertices;
 std::size_t bytes;
 unsigned stride,first,count;
 Declaration declaration;
 const std::uint16_t* indices;
 std::size_t index_count;
 unsigned bones;
 const std::uint8_t* arm_in_envelope;
};

template<class T> inline T load(const void* p){T result;std::memcpy(&result,p,sizeof(result));return result;}
inline bool vertex_role(const SkinStrip& s,const std::uint8_t* vertex,bool& arm){
 const bool bridge=s.declaration==Declaration::Bridge4,eight=s.declaration==Declaration::Skin8;
 const auto* joints=vertex+(bridge?8:16);
 for(unsigned i=0;i<(eight?8u:4u);++i)if(joints[i]>=s.bones)return false;
 double sum=0,step=0;unsigned slot=0;arm=true;
 auto add=[&](double value,double quantum){
  if(value<0||value>1||!std::isfinite(value))return false;
  if(value!=0&&!s.arm_in_envelope[joints[slot]])arm=false;
  ++slot;sum+=value;step+=quantum;return true;
 };
 if(!bridge&&!add(load<std::int16_t>(vertex+6)/32767.,1./32767))return false;
 if(bridge||eight)for(unsigned k=0;k<4;++k)add(vertex[12+k]/255.,1./255);
 if(!bridge){
  const unsigned offset=eight?28:24;
  for(unsigned k=0;k<2;++k){
   const auto h=load<std::uint16_t>(vertex+offset+k*2);
   const auto exponent=(h>>10)&31;
   if(exponent==31)return false;
   const double quantum=std::ldexp(1.,exponent?int(exponent)-25:-24);
   const double weight=(h&0x8000?-1.:1.)*quantum*((h&1023)+(exponent?1024:0));
   if(!add(weight,quantum))return false;
  }
  // The shader retains its original vertex weights. The inferred last-slot
  // residual is used solely to decide if this vertex can belong to an arm.
  const double cap=std::min(.001,step),residual=1.-sum;
  if(residual < -cap)return false;
  if(residual>cap&&!s.arm_in_envelope[joints[slot]])arm=false;
 }else if(sum==0)arm=false;
 return true;
}
inline bool partition(const SkinStrip& s,std::uint16_t* out,std::size_t capacity,std::uint32_t& used){
 used=0;
 const unsigned expected=s.declaration==Declaration::Bridge4?20:s.declaration==Declaration::Skin4?28:s.declaration==Declaration::Skin8?36:0;
 if(!expected||s.stride!=expected||!s.vertices||!s.indices||!s.arm_in_envelope||!out||!s.bones||s.bones>255
  ||!s.count||s.count>65535||s.first>65535-s.count||s.bytes/s.stride<s.count)return false;
 std::uint16_t previous[2]{};bool selected[2]{};
 std::size_t length=0,written=0;
 for(std::size_t i=0;i<s.index_count;++i){
  const auto index=load<std::uint16_t>(s.indices+i);
  if(index==65535){length=0;continue;}
  if(index<s.first||index-s.first>=s.count)return false;
  bool owned=false;
  if(!vertex_role(s,s.vertices+(index-s.first)*s.stride,owned))return false;
  if(length>=2&&selected[0]&&selected[1]&&owned&&previous[0]!=previous[1]&&previous[0]!=index&&previous[1]!=index){
   if(capacity-written<3||written>std::numeric_limits<std::uint32_t>::max()-3)return false;
   out[written++]=previous[length&1];out[written++]=previous[1-(length&1)];out[written++]=index;
  }
  previous[0]=previous[1];previous[1]=index;selected[0]=selected[1];selected[1]=owned;++length;
 }
 used=std::uint32_t(written);return true;
}
}
#endif
