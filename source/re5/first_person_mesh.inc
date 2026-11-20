// Runtime rModel resources are relocated by the native loader. In particular,
// the primitive's input handle and envelope pointer differ from disk MOD.
namespace fps_mesh {
using namespace re5::viewmodel;
using Primitive=std::array<std::uint8_t,56>;
struct Subset {
 std::array<Primitive,7> primitives{};
 std::array<std::uint16_t,16384> indices{};
 unsigned count=0,index_count=0;
};
struct Buffer {std::uintptr_t resource=0,cpu=0,gpu=0;unsigned bytes=0;};
bool buffer(std::uintptr_t resource,std::uintptr_t table,Buffer& out){
 std::uintptr_t vtable=0;Buffer b;b.resource=resource;
 if(!memory.get(resource,0,vtable)||vtable!=main_base+table||!memory.get(resource,0x18,b.bytes)
  ||!b.bytes||b.bytes>64*1024*1024||!memory.get(resource,0x20,b.cpu)||!memory.range(b.cpu,b.bytes)
  ||!memory.get(resource,0x30,b.gpu)||!b.gpu)return false;
 out=b;return true;
}
struct Resource {
 std::uintptr_t model=0,rmodel=0,materials=0,table=0,bones=0,hierarchy=0,inverse_bind=0,primitive=0,envelopes=0;
 unsigned bone_count=0,primitive_count=0,material_count=0;Buffer vertex{},index{};
};
bool mapped_palette(std::uintptr_t unit,unsigned bones){
 unsigned handle=0,stride=0,allocated=0;std::uintptr_t manager=0,current=0,previous=0;
 if(!memory.get(unit,0x155c,handle)||handle==UINT32_MAX||!memory.get(main_base,0x26a9998,manager)||!memory.range(manager,0x2dc))return false;
 const unsigned page=handle&4095,start=(handle>>12)&4095,chunks=handle>>24;
 if(page>=64||chunks!=(bones+11)/12||!chunks||chunks>28||start>28-chunks)return false;
 const unsigned mask=((1u<<chunks)-1)<<start;
 if(!memory.get(manager,0x1c8+page*4,allocated)||(allocated&mask)!=mask
  ||!memory.get(manager,0x2c8,current)||!current||!memory.get(manager,0x2d0,previous)
  ||!memory.get(manager,0x2d8,stride)||stride<(start+chunks)*576||stride>UINT32_MAX/64)return false;
 const std::size_t offset=std::size_t(page)*stride+start*576;
 const unsigned extent=chunks<=6?((chunks*576+255)&~255u):bones*48;
 return current<=UINTPTR_MAX-offset&&memory.range(current+offset,extent)&&writable(nullptr,current+offset,bones*48)
  &&(!previous||chunks>6||(previous<=UINTPTR_MAX-offset&&memory.range(previous+offset,extent)));
}
// F76C90 refreshes each enabled technique before the native draw. Validate
// the exact source and frame-local destination for every matched uniform.
bool material_ready(std::uintptr_t material,unsigned serial){
 using A=std::uintptr_t;
 A effect=0,directory=0,bindings=0,gpu=0,parameters=0,order=0,manager=0,shader_table=0;
 unsigned parameter_count=0,shader_count=0;std::uint16_t gpu_count=0;A gpu_ids=0,gpu_buffers=0;
 if(!memory.range(material,0x150)||!memory.get(material,0x98,effect)||!memory.get(effect,0x18,directory)
  ||!memory.get(material,0xa0,bindings)||!memory.get(bindings,0x18,gpu)||!memory.get(material,0xd4,parameter_count)
  ||parameter_count>4096||!memory.get(main_base,0x26a9af8,manager)||!memory.get(manager,0x38,shader_table)
  ||!memory.get(manager,0x58,shader_count)||shader_count>4096)return false;
 if(parameter_count&&(!memory.get(material,0xb8,order)||!memory.range(order,parameter_count*4)
  ||!memory.get(material,0x50,parameters)))return false;
 if(gpu&&(!writable(nullptr,bindings+8,4)||!writable(nullptr,gpu+8,4)||!memory.get(gpu,0x14,gpu_count)
  ||gpu_count>4096||(gpu_count&&(!memory.get(gpu,0x18,gpu_ids)||!memory.range(gpu_ids,gpu_count*4)
  ||!memory.get(gpu,0x20+(serial%3)*8,gpu_buffers)||!memory.range(gpu_buffers,gpu_count*8)))))return false;
 unsigned last=0;
 for(unsigned j=0;j<parameter_count;++j){
  const unsigned index=load<unsigned>(reinterpret_cast<void*>(order+j*4));unsigned key=0;A src=0;
  if(index>=4096||!memory.get(parameters,index*24,key)||!memory.get(parameters,index*24+8,src))return false;
  key>>=20;if(parameter_count>2&&j&&key<=last)return false;last=key;
 }
 for(unsigned pass=0;pass<4;++pass){
  std::uint16_t slot=0;A technique=0,list=0;unsigned header=0;
  if(!memory.get(material,0x70+pass*8,slot))return false;
  if(slot&0x8000)continue;
  if(!memory.get(directory,8+slot*8,technique)||!memory.get(technique,4,header))return false;
  const unsigned count=header>>18;if(!count)continue;
  if(count>4096)return false;
  if(!memory.get(technique,8,list)||!memory.range(list,count*4))return false;
  for(unsigned j=0;j<count;++j){
   const unsigned id=load<unsigned>(reinterpret_cast<void*>(list+j*4))&4095;A shader=0;std::uint16_t words=0;
   if(id>=shader_count||!memory.get(shader_table,id*8,shader)||!memory.get(shader,0x28,words))return false;
   for(unsigned k=0;k<gpu_count;++k){
    if((load<unsigned>(reinterpret_cast<void*>(gpu_ids+k*4))&4095)!=id)continue;
    const A dst=load<A>(reinterpret_cast<void*>(gpu_buffers+k*8));
    A source=0;
    for(unsigned n=0;n<parameter_count;++n){
     const auto index=load<unsigned>(reinterpret_cast<void*>(order+n*4));
     const A parameter=parameters+index*24;
     if(load<unsigned>(reinterpret_cast<void*>(parameter))>>20==id){source=load<A>(reinterpret_cast<void*>(parameter+8))&~A(15);break;}
    }
    if(words&&(!memory.range(source,words*4)||!writable(nullptr,dst,words*4)))return false;
    break;
   }
  }
 }
 return true;
}
bool resource(std::uintptr_t unit,Resource& r){
 r={};r.model=unit;std::uintptr_t method=0,morph=0,vertex=0,index=0;unsigned native_bones=0,live_materials=0,serial=0;std::uintptr_t renderer=0;
 if(!memory.get(unit,0,r.table)||!memory.get(r.table,0x100,method)||method!=main_base+re5::profile::offset<0xDC1990>()
  ||!memory.get(r.table,0x108,method)||method!=main_base+re5::profile::offset<0xDC11B0>()
  ||!memory.get(r.table,0x118,method)||method!=main_base+re5::profile::offset<0xC1FF0>()
  ||!memory.get(r.table,0x120,method)||method!=main_base+re5::profile::offset<0xC2000>()
  ||!memory.get(unit,0x118,r.rmodel)||!memory.range(r.rmodel,0x2b0)||!memory.get(unit,0x128,r.materials)
  ||!memory.get(unit,0x130,live_materials)||!memory.get(r.rmodel,0xAC,r.material_count)||live_materials!=r.material_count||!r.material_count||r.material_count>4096||!memory.range(r.materials,r.material_count*8)
  ||!memory.get(r.rmodel,0x98,r.primitive_count)||!r.primitive_count||r.primitive_count>4096
  ||!memory.get(r.rmodel,0x90,r.primitive)||!memory.range(r.primitive,r.primitive_count*56)
  ||!memory.get(r.rmodel,0x288,morph)||morph||!memory.get(r.rmodel,0x2A0,morph)||morph
  ||!memory.get(r.rmodel,0xD8,vertex)||!buffer(vertex,0x1cc4940,r.vertex)
  ||!memory.get(r.rmodel,0xD0,index)||!buffer(index,0x1cc4420,r.index)||(r.index.cpu&1)
  ||!memory.get(unit,0x8C0,r.bone_count)||r.bone_count>255||!memory.get(r.rmodel,0x78,native_bones)||native_bones!=r.bone_count)return false;
 if(r.bone_count){
  if(!memory.get(r.rmodel,0x70,r.hierarchy)||!memory.range(r.hierarchy,r.bone_count*24)
   ||!memory.get(unit,0x8C8,r.bones)||!memory.range(r.bones,r.bone_count*0xc0)
   ||!memory.get(r.rmodel,0x88,r.inverse_bind)||!memory.range(r.inverse_bind,r.bone_count*64)
   ||!mapped_palette(unit,r.bone_count))return false;
 }
 if(!memory.get(r.rmodel,0xA0,r.envelopes)||!memory.get(main_base,0x26a96a0,renderer)||!memory.get(renderer,0x67934,serial))return false;
 for(unsigned i=0;i<live_materials;++i)
  if(!material_ready(load<std::uintptr_t>(reinterpret_cast<void*>(r.materials+i*8)),serial))return false;
 for(unsigned i=0;i<r.primitive_count;++i){
  const auto* desc=reinterpret_cast<const std::uint8_t*>(r.primitive+i*56);
  const unsigned material=(load<unsigned>(desc+4)>>12)&4095;
  if(material>=r.material_count)return false;
 }
 return true;
}
bool arm_tree(const Resource& r,std::array<bool,256>& result){
 bool left=false,right=false;
 const auto* records=reinterpret_cast<const std::uint8_t*>(r.hierarchy);
 for(unsigned j=0;j<r.bone_count;++j){
  unsigned k=j;
  for(unsigned depth=0;k!=255;++depth){
   if(k>=r.bone_count||depth>=r.bone_count)return false;
   const unsigned id=records[k*24];
   if(id==5||id==10){result[j]=true;left|=id==5;right|=id==10;}
   k=records[k*24+1];
  }
 }
 return left&&right;
}
struct Layout {unsigned hash,stride,count;Declaration declaration;const unsigned* descriptor;const char* name;const char* const* semantics;};
bool named(std::uintptr_t ptr,const char* name){
 const auto size=std::strlen(name)+1;
 return memory.range(ptr,size)&&!std::memcmp(reinterpret_cast<const void*>(ptr),name,size);
}
bool layout(std::uintptr_t manager,unsigned handle,Declaration& declaration,unsigned stride){
 // The manager remaps the low twelve bits of the disk identifier. Check
 // the selected MFX object and its complete packed input declaration.
 static constexpr unsigned bridge[]{0x1940,0x2002200,0x3002280,0x4000ac0};
 static constexpr unsigned four[]{0x1940,0x1800940,0x2001a40,0x2c00a40,0x3002240,0x4002200,0x5001080,0x6041080,0x5001080,0x5001080,0x5001080,0x5001080};
 static constexpr unsigned eight[]{0x1940,0x1800940,0x2001a40,0x2c00a40,0x3042280,0x4004200,0x6001080,0x7141080,0x8002240,0x6001080,0x6001080,0x6001080,0x6001080};
 static constexpr const char* bridge_names[]{"Position","Joint","Weight","Normal"};
 static constexpr const char* four_names[]{"Position","Weight","Normal","Occlusion","Tangent","Joint","TexCoord","Weight","UV_Primary","UV_Secondary","UV_Unique","UV_Extend"};
 static constexpr const char* eight_names[]{"Position","Weight","Normal","Occlusion","Weight","Joint","TexCoord","Weight","Tangent","UV_Primary","UV_Secondary","UV_Unique","UV_Extend"};
 static constexpr Layout supported[]{{0x0cb68,20,4,Declaration::Bridge4,bridge,"IASkinBridge4wt",bridge_names},{0x14d40,28,12,Declaration::Skin4,four,"IASkinTB4wt",four_names},{0xbb424,36,13,Declaration::Skin8,eight,"IASkinTB8wt",eight_names}};
 const unsigned slot=handle&4095;unsigned count=0,name=0;std::uintptr_t hashes=0,raw=0,object=0,binding=0;
 if(!memory.get(manager,0x58,count)||slot>=count||count>4096||!memory.get(manager,0x40,hashes)||!memory.get(hashes,slot*16,name)
  ||(name&0xfffff)!=handle>>12||!memory.get(manager,0x38,raw)||!memory.get(raw,slot*8,object)
  ||!memory.get(manager,0x60+slot*16,binding)||!binding)return false;
 for(const auto& type:supported)if(type.hash==handle>>12&&stride==type.stride){
  unsigned flags=0;std::uint16_t n=0,size=0;
  if(!memory.get(object,0x10,flags)||(flags&63)!=9||!memory.get(object,0x28,n)||n!=type.count
   ||!memory.get(object,0x2a,size)||size!=stride)return false;
  std::uintptr_t declared_name=0,attrs=0;unsigned compiled_count=0,compiled_stride=0;
  if(!memory.get(object,0,declared_name)||!named(declared_name,type.name)||!memory.get(binding,0x28,attrs)
   ||!memory.get(binding,0x30,compiled_count)||compiled_count!=n||!memory.get(binding,0x34,compiled_stride)||compiled_stride!=stride
   ||!memory.range(attrs,n*16)||!memory.range(object+0x38,n*16)
   ||std::memcmp(reinterpret_cast<const void*>(attrs),reinterpret_cast<const void*>(object+0x38),n*16))return false;
  const auto* records=reinterpret_cast<const std::uint8_t*>(attrs);
  for(unsigned k=0;k<n;++k){const auto* entry=records+k*16;
   if(!named(load<std::uintptr_t>(entry),type.semantics[k])||load<unsigned>(entry+8)!=type.descriptor[k]||load<unsigned>(entry+12))return false;
  }
  declaration=type.declaration;return true;
 }
 return false;
}
bool build(const Resource& r,std::uintptr_t manager,Subset& subset){
 subset.count=subset.index_count=0;
 constexpr unsigned chris[]{1,2,155,156},sheva[]{7,8,17,18,43,44,45};
 const bool male=r.bone_count==130&&r.primitive_count==162;
 if(!male&&(r.bone_count!=147||r.primitive_count!=179))return false;
 std::array<bool,256> tree{};
 if(!arm_tree(r,tree))return false;
 const auto* candidates=male?chris:sheva;
 const unsigned count=male?4:7;
 for(unsigned n=0;n<count;++n){
  const auto i=candidates[n];Primitive descriptor{};
  if(!memory.get(r.primitive,i*56,descriptor))return false;
  auto* d=descriptor.data();const unsigned stride=d[10],first=load<unsigned>(d+12),vertices=load<std::uint16_t>(d+2);
  const auto start=load<unsigned>(d+16),io=load<unsigned>(d+24),ic=load<unsigned>(d+28);
  const auto ep=load<std::uintptr_t>(d+48);const unsigned ec=d[37];
  Declaration dec;
  if(!(d[7]&1)||(d[11]&63)!=4||load<unsigned>(d+32)!=0||!layout(manager,load<unsigned>(d+20),dec,stride)
   ||!ec||ec>r.bone_count||ep<r.envelopes||(ep-r.envelopes)%144||!memory.range(ep,ec*144)
   ||start>r.vertex.bytes||first>(r.vertex.bytes-start)/stride||io>r.index.bytes/2||ic>r.index.bytes/2-io)return false;
  const auto vertex_offset=start+first*stride;std::array<std::uint8_t,256> arm{};
  for(unsigned j=0;j<ec;++j){unsigned bone=0;if(!memory.get(ep,j*144,bone)||bone>=r.bone_count)return false;arm[bone]=tree[bone];}
  SkinStrip strip{reinterpret_cast<const std::uint8_t*>(r.vertex.cpu+vertex_offset),r.vertex.bytes-vertex_offset,stride,first,vertices,dec,
   reinterpret_cast<const std::uint16_t*>(r.index.cpu)+io,ic,r.bone_count,arm.data()};
  unsigned written=0;
  if(!partition(strip,subset.indices.data()+subset.index_count,subset.indices.size()-subset.index_count,written))return false;
  if(!male&&i==43){if(written)return false;continue;}
  if(!written)return false;
  d[11]=(d[11]&0xc0)|3;
  std::memcpy(d+24,&subset.index_count,4);std::memcpy(d+28,&written,4);
  subset.primitives[subset.count++]=descriptor;subset.index_count+=written;
 }
 return true;
}
}
