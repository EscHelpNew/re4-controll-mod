#pragma once
#include "character_archive.hpp"
#include "character_retarget.hpp"
#include <limits>

namespace re4 {
struct ViewmodelSkinInput {
 CharacterBytes positions{},normals{},position_weights{},normal_weights{},weights{};
 // Already-qualified root-local boneWorld*inverseBind palette; never the
 // transient native combination workspace. The adapter owns its pose snapshot.
 const ViewMatrix3x4* palette=nullptr;
 unsigned palette_count=0,position_count=0,normal_count=0,weight_count=0;
};
namespace viewmodel_skin_detail {
struct Region {const void* data;std::size_t bytes;};
inline bool valid(Region r){return !r.bytes||(r.data&&reinterpret_cast<std::uintptr_t>(r.data)<=std::numeric_limits<std::uintptr_t>::max()-r.bytes);}
inline bool overlap(Region a,Region b){
 if(!a.bytes||!b.bytes)return false;
 const auto x=reinterpret_cast<std::uintptr_t>(a.data),y=reinterpret_cast<std::uintptr_t>(b.data);
 return x<y+b.bytes&&y<x+a.bytes;
}
inline bool span(CharacterBytes s,std::size_t bytes){return bytes<=s.size&&valid({s.data,bytes});}
inline bool qualify(const ViewmodelSkinInput& in){
 if(!in.palette||!in.palette_count||in.palette_count>character_bone_limit||!in.position_count||in.position_count>65535
  ||in.normal_count>65535||!in.weight_count||in.weight_count>65535
  ||!valid({in.palette,std::size_t(in.palette_count)*sizeof(ViewMatrix3x4)})
  ||!span(in.positions,std::size_t(in.position_count)*12)||!span(in.normals,std::size_t(in.normal_count)*12)
  ||!span(in.position_weights,std::size_t(in.position_count)*2)||!span(in.normal_weights,std::size_t(in.normal_count)*2)
  ||!span(in.weights,std::size_t(in.weight_count)*8))return false;
 for(unsigned i=0;i<in.palette_count;++i)for(const auto& row:in.palette[i].m)for(float v:row)if(!std::isfinite(v))return false;
 for(unsigned i=0;i<in.weight_count;++i){
  CharacterWeight8 w;if(!character_read(in.weights,i*8,w)||w.links<1||w.links>3)return false;
  unsigned used=0;for(unsigned k=0;k<w.links;++k){
   if(w.bone[k]>=in.palette_count)return false;
   const unsigned fraction=k+1==w.links?100-used:w.percent[k];if(fraction>100-used)return false;used+=fraction;
  }
 }
 for(unsigned array=0;array<2;++array){
  const unsigned count=array?in.normal_count:in.position_count;
  const auto points=array?in.normals:in.positions,selectors=array?in.normal_weights:in.position_weights;
  for(unsigned i=0;i<count;++i){ViewVec3 point;std::uint16_t selector=0;
   if(!character_read(points,i*12,point)||!view_finite(point)||!character_read(selectors,i*2,selector)||selector>=in.weight_count)return false;
  }
 }
 return true;
}
inline bool point(const ViewmodelSkinInput& in,unsigned index,bool normal,ViewVec3& out){
 const auto points=normal?in.normals:in.positions,selectors=normal?in.normal_weights:in.position_weights;
 ViewVec3 p;std::uint16_t selector=0;CharacterWeight8 w;
 if(!character_read(points,index*12,p)||!character_read(selectors,index*2,selector)||!character_read(in.weights,unsigned(selector)*8,w))return false;
 double result[3]{};unsigned used=0;
 for(unsigned link=0;link<w.links;++link){
  const unsigned percent=link+1==w.links?100-used:w.percent[link];used+=percent;
  const auto& matrix=in.palette[w.bone[link]];
  for(unsigned row=0;row<3;++row){
   const double v=double(matrix.m[row][0])*p.x+double(matrix.m[row][1])*p.y+double(matrix.m[row][2])*p.z+(normal?0.:matrix.m[row][3]);
   result[row]+=v*(double(percent)/100.);
  }
 }
 return view_store_point(result[0],result[1],result[2],out);
}
}
// Pure owned CPU deformation. Native Weight8 uses a remainder for the final
// influence; normals omit translation and normalization, as the native path.
// Immutable inputs and nonoverlapping output storage are required. Validate
// every resulting point before publishing any byte, including float overflow.
inline bool viewmodel_skin(const ViewmodelSkinInput& input,ViewVec3* positions,std::size_t position_capacity,
 ViewVec3* normals,std::size_t normal_capacity){
 using namespace viewmodel_skin_detail;
 if(!qualify(input)||position_capacity<input.position_count||normal_capacity<input.normal_count)return false;
 const Region destinations[]={{positions,std::size_t(input.position_count)*12},{normals,std::size_t(input.normal_count)*12}};
 const Region sources[]={{input.positions.data,std::size_t(input.position_count)*12},{input.normals.data,std::size_t(input.normal_count)*12},
  {input.position_weights.data,std::size_t(input.position_count)*2},{input.normal_weights.data,std::size_t(input.normal_count)*2},
  {input.weights.data,std::size_t(input.weight_count)*8},{input.palette,std::size_t(input.palette_count)*sizeof(ViewMatrix3x4)}};
 for(const auto& destination:destinations){if(!valid(destination))return false;for(const auto& source:sources)if(overlap(destination,source))return false;}
 if(overlap(destinations[0],destinations[1]))return false;
 for(unsigned array=0;array<2;++array){const unsigned count=array?input.normal_count:input.position_count;
  for(unsigned i=0;i<count;++i){ViewVec3 value;if(!point(input,i,array!=0,value))return false;}
 }
 for(unsigned array=0;array<2;++array){const unsigned count=array?input.normal_count:input.position_count;auto* output=array?normals:positions;
  for(unsigned i=0;i<count;++i){ViewVec3 value;if(!point(input,i,array!=0,value))return false;output[i]=value;}
 }
 return true;
}
}
