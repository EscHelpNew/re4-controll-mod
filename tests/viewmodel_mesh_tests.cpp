#if !__has_include("re4/viewmodel_mesh.hpp")
#include <cstdio>
int main(){std::fputs("FAIL: native arm-subset builder is missing\n",stderr);return 1;}
#else
#include "re4/viewmodel_mesh.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#define CHECK(why,c) do{if(!(c)){std::fprintf(stderr,"line %d: %s\n",__LINE__,why);std::exit(1);}}while(0)
using namespace re4;
template<class T>void put(void* p,std::size_t at,const T& v){std::memcpy(static_cast<std::uint8_t*>(p)+at,&v,sizeof(v));}
template<class T>T get(const void* p,std::size_t at){T v;std::memcpy(&v,static_cast<const std::uint8_t*>(p)+at,sizeof(v));return v;}
template<class T,std::size_t N>CharacterBytes bytes(const std::array<T,N>& a){return {reinterpret_cast<const std::uint8_t*>(a.data()),sizeof(a)};}
struct MeshFixture {
 std::array<std::uint8_t,26*16> bones{};
 std::array<CharacterWeight8,5> weights{{{{8,0,0},1,{100,0,0},0},{{14,0,0},1,{100,0,0},0},{{2,0,0},1,{100,0,0},0},{{8,2,0},2,{99,1,0},0},{{8,2,0},2,{100,0,0},0}}};
 std::array<ViewVec3,14> positions{},normals{};std::array<ViewmodelUv,14> uv{};
 std::array<std::uint32_t,14> colors{};std::array<std::uint16_t,14> vi{},ni{};
 std::array<std::uint8_t,4*64> materials{};
 MeshFixture(){
  for(unsigned i=0;i<26;++i){bones[i*16]=std::uint8_t(i);bones[i*16+1]=character_core_parents[i];put(bones.data(),i*16+4,ViewVec3{float(i),float(i)+.5f,0});}
  for(unsigned i=0;i<14;++i){positions[i]={float(i),float(i)+.25f,float(i)+.5f};normals[i]={0,1,0};uv[i]={i*.125f,i*.25f};colors[i]=0xFF000000u|i;vi[i]=std::uint16_t(i<11?0:2);ni[i]=std::uint16_t(i%2);}
  const std::uint16_t kind[]{5,6,8,5},count[]{3,4,4,3};const std::uint32_t triangles[]{1,2,2,1};
  for(unsigned i=0;i<4;++i){auto* m=materials.data()+i*64;std::memset(m,0xA0+i,24);put(m,24,std::uint32_t(32));put(m,28,triangles[i]);put(m,32,std::uint32_t(i==0?2:1));
   put(m,36,kind[i]);put(m,38,count[i]);if(i==0){put(m,40,std::uint16_t(5));put(m,42,std::uint16_t(0));}}
 }
 ViewmodelMeshInput source(){return {bytes(bones),bytes(weights),bytes(vi),bytes(ni),bytes(positions),bytes(normals),bytes(uv),bytes(colors),bytes(materials),26,5,14,14,4,0xA0000300u};}
};
struct MeshOutput {
 std::array<ViewVec3,64> positions{},normals{};std::array<ViewmodelUv,64> uv{};std::array<std::uint32_t,64> colors{};
 std::array<std::uint16_t,64> vi{},ni{},source_vertices{};std::array<std::uint8_t,512> materials{};
 MeshOutput(){std::memset(static_cast<void*>(this),0x5A,sizeof(*this));}
 ViewmodelMeshBuffers buffers(){return {positions.data(),normals.data(),uv.data(),colors.data(),vi.data(),ni.data(),source_vertices.data(),materials.data(),64,512};}
};
ViewmodelMeshResult sentinel(){return {41,42,43,true};}
void unchanged(const ViewmodelMeshResult& r){CHECK("rejected mesh changed output summary",r.vertex_count==41&&r.material_count==42&&r.material_bytes==43&&r.colored);}
void original_payload_and_winding(){
 MeshFixture f;const auto before=f;auto input=f.source();MeshOutput out;auto result=sentinel();
 CHECK("valid native arm mesh rejected",viewmodel_arm_mesh_build(input,out.buffers(),result));
 CHECK("wrong arm-subset size",result.vertex_count==15&&result.material_count==3&&result.material_bytes==192&&result.colored);
 const std::uint16_t want[]{0,1,2,3,4,5,5,4,6,7,8,9,7,9,10};
 for(unsigned i=0;i<15;++i){const auto v=want[i];CHECK("strip/quad winding or source remap changed",out.source_vertices[i]==v);
  CHECK("position corner association changed",!std::memcmp(&out.positions[i],&f.positions[v],sizeof(ViewVec3)));
  CHECK("normal corner association changed",!std::memcmp(&out.normals[i],&f.normals[v],sizeof(ViewVec3)));
  CHECK("UV/color association changed",!std::memcmp(&out.uv[i],&f.uv[v],sizeof(ViewmodelUv))&&out.colors[i]==f.colors[v]);
  CHECK("skin selector association changed",out.vi[i]==f.vi[v]&&out.ni[i]==f.ni[v]);
 }
 for(unsigned i=0;i<3;++i){const auto* m=out.materials.data()+64*i;CHECK("material state header changed",!std::memcmp(m,f.materials.data()+64*i,24));
  CHECK("expanded native stream header wrong",get<std::uint32_t>(m,24)==32&&get<std::uint32_t>(m,28)==(i?2u:1u)&&get<std::uint32_t>(m,32)==1&&get<std::uint16_t>(m,36)==5&&get<std::uint16_t>(m,38)==(i?6:3));
 }
 CHECK("native geometry or metadata was modified",!std::memcmp(&before,&f,sizeof(f)));
 ViewmodelMeshResult plan;CHECK("sizing pass differs from built mesh",viewmodel_arm_mesh_requirements(input,plan)&&plan.vertex_count==15&&plan.material_bytes==192);
}
void anatomy(){
 MeshFixture f;MeshOutput out;ViewmodelMeshResult result;
 f.vi[4]=3;CHECK("mixed chest/arm source rejected globally",viewmodel_arm_mesh_build(f.source(),out.buffers(),result));
 CHECK("positive chest influence leaked into first-person arms",result.vertex_count==9&&result.material_count==2);
 f.vi[4]=4;CHECK("zero-weight chest source invalid",viewmodel_arm_mesh_build(f.source(),out.buffers(),result));CHECK("zero-weight chest wrongly clips arm",result.vertex_count==15);
 for(auto& selector:f.vi)selector=2;
 auto before=out;result=sentinel();CHECK("torso-only part rendered as arms",!viewmodel_arm_mesh_build(f.source(),out.buffers(),result));unchanged(result);CHECK("empty part modified buffers",!std::memcmp(&out,&before,sizeof(out)));
}
void no_color_and_capacity(){
 MeshFixture f;auto in=f.source();in.flags&=~0x80000000u;in.colors={};MeshOutput out;auto b=out.buffers();b.colors=nullptr;ViewmodelMeshResult result;
 CHECK("native constant-color material rejected",viewmodel_arm_mesh_build(in,b,result)&&!result.colored);
 for(unsigned which=0;which<4;++which){MeshOutput target;const auto before=target;auto buffers=target.buffers();if(which==0)buffers.vertex_capacity=14;if(which==1)buffers.material_capacity=191;if(which==2)buffers.positions=nullptr;if(which==3)buffers.colors=nullptr;
  result=sentinel();CHECK("insufficient output accepted",!viewmodel_arm_mesh_build(f.source(),buffers,result));unchanged(result);CHECK("insufficient output partially written",!std::memcmp(&target,&before,sizeof(target)));
 }
}
void malformed(){
 for(unsigned bad=0;bad<20;++bad){MeshFixture f;auto in=f.source();MeshOutput out;const auto before=out;auto r=sentinel();
  if(bad==0)in.positions.size-=1;
  if(bad==1)in.normal_count=13;
  if(bad==2)in.weight_count=0;
  if(bad==3)in.bone_count=25;
  if(bad==4)f.bones[16+1]=1;
  if(bad==5)f.weights[0].links=4;
  if(bad==6)f.weights[0].bone[0]=255;
  if(bad==7)f.weights[3].percent[0]=101;
  if(bad==8)f.vi[0]=5;
  if(bad==9)f.ni[0]=5;
  if(bad==10)f.positions[0].x=std::numeric_limits<float>::quiet_NaN();
  if(bad==11)f.uv[0].x=std::numeric_limits<float>::infinity();
  if(bad==12)put(f.materials.data(),24,std::uint32_t(1000000));
  if(bad==13)put(f.materials.data(),32,std::uint32_t(1000000));
  if(bad==14)put(f.materials.data(),36,std::uint16_t(7));
  if(bad==15)put(f.materials.data(),38,std::uint16_t(2));
  if(bad==16)put(f.materials.data(),64+38,std::uint16_t(1));
  if(bad==17)put(f.materials.data(),2*64+38,std::uint16_t(3));
  if(bad==18)put(f.materials.data(),28,std::uint32_t(99));
  if(bad==19)in.material_count=3;
  CHECK("malformed native mesh accepted",!viewmodel_arm_mesh_build(in,out.buffers(),r));unchanged(r);CHECK("malformed mesh partially wrote outputs",!std::memcmp(&out,&before,sizeof(out)));
 }
}
void full_weapon_geometry(){
 MeshFixture f;auto in=f.source();in.bone_count=4;
 f.bones[2*16+1]=0;f.bones[3*16+1]=0;
 for(auto& w:f.weights)for(unsigned i=0;i<w.links;++i)w.bone[i]=std::uint8_t(i?2:1);
 MeshOutput out;ViewmodelMeshResult result;
 CHECK("full four-bone gun geometry rejected",viewmodel_mesh_build(in,out.buffers(),result));
 CHECK("full gun was incorrectly arm filtered",result.vertex_count==18&&result.material_count==4&&result.material_bytes==256);
 const std::uint16_t want[]{0,1,2,3,4,5,5,4,6,7,8,9,7,9,10,11,12,13};
 for(unsigned i=0;i<18;++i)CHECK("full gun primitive attributes reordered incorrectly",out.source_vertices[i]==want[i]);
 ViewmodelMeshResult plan;CHECK("full sizing differs",viewmodel_mesh_requirements(in,plan)&&plan.vertex_count==18);
 auto r=sentinel();const auto before=out;
 CHECK("arm extraction incorrectly accepts a four-bone gun as body",!viewmodel_arm_mesh_build(in,out.buffers(),r));unchanged(r);
 CHECK("arm rejection modified gun buffer",!std::memcmp(&out,&before,sizeof(out)));
 f.bones[1]=0;r=sentinel();
 CHECK("full weapon accepted a self-parented root",!viewmodel_mesh_build(in,out.buffers(),r));unchanged(r);f.bones[1]=255;
 in.bone_count=1;for(auto& w:f.weights)for(unsigned i=0;i<w.links;++i)w.bone[i]=0;
 CHECK("weighted one-bone geometry rejected",viewmodel_mesh_build(in,out.buffers(),result)&&result.vertex_count==18);
}
void overlaps(){
 MeshFixture f;auto in=f.source();MeshOutput out;const auto before=out;auto buffers=out.buffers();buffers.uv=reinterpret_cast<ViewmodelUv*>(out.positions.data());auto r=sentinel();
 CHECK("overlapping owned arrays accepted",!viewmodel_arm_mesh_build(in,buffers,r));unchanged(r);CHECK("overlap partially wrote output",!std::memcmp(&out,&before,sizeof(out)));
 buffers=out.buffers();buffers.positions=f.positions.data();const auto native=f;
 CHECK("output overwrites source vertices",!viewmodel_arm_mesh_build(in,buffers,r));CHECK("native bytes changed on alias failure",!std::memcmp(&f,&native,sizeof(f)));
}
int main(){original_payload_and_winding();anatomy();no_color_and_capacity();malformed();full_weapon_geometry();overlaps();std::puts("native arm-subset mesh: all cases passed");}
#endif
