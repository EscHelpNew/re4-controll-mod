#pragma once
#include "character_archive.hpp"
#include "character_retarget.hpp"
#include <array>
#include <limits>

namespace re4 {
struct ViewmodelUv {float x=0,y=0;};
static_assert(sizeof(ViewVec3)==12&&sizeof(ViewmodelUv)==8);
// Borrowed immutable, normalized streams. The adapter must pin the source
// resource and prove runtime pointer/owner/layout identity before constructing
// these spans. Bone records are the full dense actor bind, not a sparse hand BIN.
struct ViewmodelMeshInput {
 CharacterBytes bones{},weights{},position_weights{},normal_weights{},positions{},normals{},uv{},colors{},materials{};
 unsigned bone_count=0,weight_count=0,vertex_count=0,normal_count=0,material_count=0;std::uint32_t flags=0;
};
struct ViewmodelMeshBuffers {
 ViewVec3* positions=nullptr;ViewVec3* normals=nullptr;ViewmodelUv* uv=nullptr;std::uint32_t* colors=nullptr;
 std::uint16_t* position_weights=nullptr;std::uint16_t* normal_weights=nullptr;std::uint16_t* source_vertices=nullptr;
 std::uint8_t* materials=nullptr;std::size_t vertex_capacity=0,material_capacity=0;
};
struct ViewmodelMeshResult {unsigned vertex_count=0,material_count=0;std::size_t material_bytes=0;bool colored=false;};
namespace viewmodel_mesh_detail {
constexpr unsigned maximum_vertices=65535,maximum_materials=255;constexpr std::size_t maximum_material_bytes=4*1024*1024;
struct Plan {std::array<bool,character_bone_limit> arm{};std::array<unsigned,maximum_materials> counts{};ViewmodelMeshResult result{};};
inline bool has(CharacterBytes span,std::size_t bytes){return span.data&&bytes<=span.size&&reinterpret_cast<std::uintptr_t>(span.data)<=std::numeric_limits<std::uintptr_t>::max()-bytes;}
inline bool attributes(const ViewmodelMeshInput& in,Plan& plan,bool arms){
 if(in.bone_count<(arms?26u:1u)||in.bone_count>character_bone_limit||!in.weight_count||in.weight_count>maximum_vertices
  ||!in.vertex_count||in.vertex_count>maximum_vertices||in.normal_count!=in.vertex_count
  ||!in.material_count||in.material_count>maximum_materials||in.materials.size>maximum_material_bytes
  ||!has(in.bones,std::size_t(in.bone_count)*16)||!has(in.weights,std::size_t(in.weight_count)*8)
  ||!has(in.positions,std::size_t(in.vertex_count)*12)||!has(in.normals,std::size_t(in.vertex_count)*12)
  ||!has(in.uv,std::size_t(in.vertex_count)*8)||!has(in.position_weights,std::size_t(in.vertex_count)*2)
  ||!has(in.normal_weights,std::size_t(in.vertex_count)*2))return false;
 plan.result.colored=(in.flags&0x80000000u)!=0;
 if(plan.result.colored&&!has(in.colors,std::size_t(in.vertex_count)*4))return false;
 for(unsigned i=0;i<in.bone_count;++i){
  std::uint8_t id=0,parent=0;ViewVec3 point;
  if(!character_read(in.bones,i*16,id)||!character_read(in.bones,i*16+1,parent)||!character_read(in.bones,i*16+4,point)
   ||id!=i||!view_finite(point)||(!i&&parent!=255)||(arms&&i<26&&parent!=character_core_parents[i])||(i&&parent>=i))return false;
  plan.arm[i]=i==7||i==13||(i&&plan.arm[parent]);
 }
 for(unsigned i=0;i<in.weight_count;++i){
  CharacterWeight8 w;if(!character_read(in.weights,i*8,w)||w.links<1||w.links>3)return false;
  unsigned used=0;for(unsigned k=0;k<w.links;++k){
   if(w.bone[k]>=in.bone_count)return false;
   const unsigned fraction=k+1==w.links?100-used:w.percent[k];if(fraction>100-used)return false;used+=fraction;
  }
 }
 for(unsigned i=0;i<in.vertex_count;++i){
  ViewVec3 p,n;ViewmodelUv uv;std::uint16_t v=0,normal=0;
  if(!character_read(in.positions,i*12,p)||!character_read(in.normals,i*12,n)||!character_read(in.uv,i*8,uv)
   ||!view_finite(p)||!view_finite(n)||!std::isfinite(uv.x)||!std::isfinite(uv.y)
   ||!character_read(in.position_weights,i*2,v)||!character_read(in.normal_weights,i*2,normal)
   ||v>=in.weight_count||normal>=in.weight_count)return false;
 }
 return true;
}
inline bool arm_vertex(const ViewmodelMeshInput& in,const Plan& plan,unsigned vertex){
 std::uint16_t index=0;CharacterWeight8 w;
 if(!character_read(in.position_weights,vertex*2,index)||!character_read(in.weights,unsigned(index)*8,w))return false;
 unsigned used=0;for(unsigned k=0;k<w.links;++k){
  const unsigned fraction=k+1==w.links?100-used:w.percent[k];used+=fraction;
  if(fraction&&!plan.arm[w.bone[k]])return false;
 }
 return true;
}
template<class Visitor>inline bool walk(const ViewmodelMeshInput& in,Visitor visit){
 std::size_t material=0;unsigned cursor=0;
 for(unsigned m=0;m<in.material_count;++m){
  CharacterBytes header;std::uint32_t bytes=0,legacy=0,records=0;
  if(!character_subspan(in.materials,material,32,header)||!character_read(header,24,bytes)||!character_read(header,28,legacy)
   ||bytes<4||!character_subspan(in.materials,material+32,bytes,header)||!character_read(header,0,records)||records>(bytes-4)/4)return false;
  unsigned triangles=0;
  for(unsigned r=0;r<records;++r){
   std::uint16_t type=0,count=0;
   if(!character_read(header,4+std::size_t(r)*4,type)||!character_read(header,6+std::size_t(r)*4,count)
    ||cursor>in.vertex_count||count>in.vertex_count-cursor)return false;
   if(type==5){
    if(count%3)return false;
    for(unsigned j=0;j<count;j+=3){++triangles;if(!visit(m,material,cursor+j,cursor+j+1,cursor+j+2))return false;}
   }else if(type==6){
    if(count&&count<3)return false;
    for(unsigned j=2;j<count;++j){++triangles;const auto a=cursor+j-(j&1?1:2),b=cursor+j-(j&1?2:1);if(!visit(m,material,a,b,cursor+j))return false;}
   }else if(type==8){
    if(count%4)return false;
    for(unsigned j=0;j<count;j+=4){triangles+=2;
     if(!visit(m,material,cursor+j,cursor+j+1,cursor+j+2)||!visit(m,material,cursor+j,cursor+j+2,cursor+j+3))return false;
    }
   }else return false; // Fan7 has no qualified native model/roundtrip contract yet.
   cursor+=count;
  }
  if(triangles!=legacy)return false;
  material+=32+bytes;
 }
 return cursor==in.vertex_count;
}
inline bool analyze(const ViewmodelMeshInput& in,Plan& plan,bool arms=true){
 if(!attributes(in,plan,arms))return false;
 const bool valid=walk(in,[&](unsigned material,std::size_t,unsigned a,unsigned b,unsigned c){
  if(!arms||(arm_vertex(in,plan,a)&&arm_vertex(in,plan,b)&&arm_vertex(in,plan,c))){
   if(plan.result.vertex_count>maximum_vertices-3)return false;
   plan.counts[material]+=3;plan.result.vertex_count+=3;
  }
  return true;
 });
 if(!valid||!plan.result.vertex_count)return false;
 for(unsigned i=0;i<in.material_count;++i)if(plan.counts[i])++plan.result.material_count;
 plan.result.material_bytes=std::size_t(plan.result.material_count)*64;return true;
}
struct Region {const void* data;std::size_t bytes;};
inline bool valid_region(Region r){return r.data&&r.bytes&&reinterpret_cast<std::uintptr_t>(r.data)<=std::numeric_limits<std::uintptr_t>::max()-r.bytes;}
inline bool overlap(Region a,Region b){
 if(!a.bytes||!b.bytes)return false;
 const auto x=reinterpret_cast<std::uintptr_t>(a.data),y=reinterpret_cast<std::uintptr_t>(b.data);
 return x<y+b.bytes&&y<x+a.bytes;
}
inline bool buffers(const ViewmodelMeshInput& in,const ViewmodelMeshBuffers& out,const Plan& plan){
 const auto count=std::size_t(plan.result.vertex_count);
 if(out.vertex_capacity<count||out.material_capacity<plan.result.material_bytes)return false;
 const Region destinations[]={{out.positions,count*12},{out.normals,count*12},{out.uv,count*8},{out.colors,plan.result.colored?count*4:0},
  {out.position_weights,count*2},{out.normal_weights,count*2},{out.source_vertices,count*2},{out.materials,plan.result.material_bytes}};
 const CharacterBytes spans[]={in.bones,in.weights,in.position_weights,in.normal_weights,in.positions,in.normals,in.uv,in.colors,in.materials};
 for(unsigned i=0;i<8;++i){
  const auto a=destinations[i];if(a.bytes&&!valid_region(a))return false;
  for(unsigned j=0;j<i;++j)if(overlap(a,destinations[j]))return false;
  for(auto source:spans){if(!source.data||!source.size)continue;const Region b{source.data,source.size};if(!valid_region(b)||overlap(a,b))return false;}
 }
 return true;
}
template<class T>inline void store(void* destination,std::size_t offset,const T& value){std::memcpy(static_cast<std::uint8_t*>(destination)+offset,&value,sizeof(value));}
}
inline bool viewmodel_arm_mesh_requirements(const ViewmodelMeshInput& input,ViewmodelMeshResult& out){
 viewmodel_mesh_detail::Plan plan;if(!viewmodel_mesh_detail::analyze(input,plan))return false;out=plan.result;return true;
}
// Input spans must remain immutable for this call. Validate the complete source
// and all destination ranges first; malformed/capacity/alias failure writes none.
namespace viewmodel_mesh_detail {
inline bool build(const ViewmodelMeshInput& input,const ViewmodelMeshBuffers& buffers,ViewmodelMeshResult& out,bool arms){
 using namespace viewmodel_mesh_detail;Plan plan;
 if(!analyze(input,plan,arms)||!viewmodel_mesh_detail::buffers(input,buffers,plan))return false;
 unsigned vertex=0,material_index=0,previous=maximum_materials;
 const bool built=walk(input,[&](unsigned material,std::size_t offset,unsigned a,unsigned b,unsigned c){
  if(arms&&(!arm_vertex(input,plan,a)||!arm_vertex(input,plan,b)||!arm_vertex(input,plan,c)))return true;
  if(previous!=material){
   auto* target=buffers.materials+material_index++*64;std::memset(target,0,64);std::memcpy(target,input.materials.data+offset,24);
   store(target,24,std::uint32_t(32));store(target,28,std::uint32_t(plan.counts[material]/3));store(target,32,std::uint32_t(1));
   store(target,36,std::uint16_t(5));store(target,38,std::uint16_t(plan.counts[material]));previous=material;
  }
  for(unsigned source:{a,b,c}){
   character_read(input.positions,source*12,buffers.positions[vertex]);character_read(input.normals,source*12,buffers.normals[vertex]);
   character_read(input.uv,source*8,buffers.uv[vertex]);if(plan.result.colored)character_read(input.colors,source*4,buffers.colors[vertex]);
   character_read(input.position_weights,source*2,buffers.position_weights[vertex]);character_read(input.normal_weights,source*2,buffers.normal_weights[vertex]);
   buffers.source_vertices[vertex]=std::uint16_t(source);++vertex;
  }
  return true;
 });
 if(!built)return false;
 out=plan.result;return true;
}
}
inline bool viewmodel_arm_mesh_build(const ViewmodelMeshInput& input,const ViewmodelMeshBuffers& buffers,ViewmodelMeshResult& out){
 return viewmodel_mesh_detail::build(input,buffers,out,true);
}
// Full standard weighted geometry is used for the current weapon; no arm
// ancestry or26-bone body assumption applies. Rigid normalization stays with
// the adapter's separately qualified source-part path.
inline bool viewmodel_mesh_requirements(const ViewmodelMeshInput& input,ViewmodelMeshResult& out){
 viewmodel_mesh_detail::Plan plan;if(!viewmodel_mesh_detail::analyze(input,plan,false))return false;out=plan.result;return true;
}
inline bool viewmodel_mesh_build(const ViewmodelMeshInput& input,const ViewmodelMeshBuffers& buffers,ViewmodelMeshResult& out){
 return viewmodel_mesh_detail::build(input,buffers,out,false);
}
}
