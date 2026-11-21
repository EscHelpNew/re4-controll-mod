// Runtime rModel resources are relocated by the native loader. In particular,
// the primitive's input handle and envelope pointer differ from disk MOD.
namespace fps_mesh {
using namespace re5::viewmodel;
using Primitive=std::array<std::uint8_t,56>;
struct Visibility {
 unsigned lod=0;std::array<unsigned,4> groups_read{};std::array<unsigned,128> group_masks{};
 bool operator==(const Visibility& other)const{return lod==other.lod&&groups_read==other.groups_read&&group_masks==other.group_masks;}
};
// Native DC13B4..13C8 rounds each product before addition and FCVTZS.
__attribute__((optimize("fp-contract=off")))
bool lod_mask(std::uintptr_t unit,const std::array<float,3>& eye,const std::array<float,4>& bounds,unsigned& mask,fps_probe::Mesh trace={}){
 std::uint64_t flags=0;if(!trace.get(unit,0x138,flags))return trace.reject();
 const unsigned hint=(flags>>41)&15;
 if(hint<8){mask=hint;return true;}
 // DC13DC..DC142C selects by truncated distance when the signed hint is negative.
 const float dx=bounds[0]-eye[0],dy=bounds[1]-eye[1],dz=bounds[2]-eye[2];
 const float distance=std::sqrt((dx*dx+dy*dy)+dz*dz);
 std::array<float,2> limits{};
 if(!std::isfinite(distance)||distance>=2147483648.f||!trace.get(unit,0x190,limits)
  ||!std::isfinite(limits[0])||!std::isfinite(limits[1]))return trace.reject();
 const float truncated=float(int(distance));mask=truncated>limits[0]?4u:truncated>limits[1]?2u:1u;return true;
}
bool still_visible(std::uintptr_t unit,const Visibility& expected,const std::array<float,3>& eye,const std::array<float,4>& bounds,fps_probe::Mesh trace={}){
 unsigned actual=0;if(!lod_mask(unit,eye,bounds,actual,trace)||actual!=expected.lod)return trace.reject();
 for(unsigned chunk=0;chunk<expected.groups_read.size();++chunk){
  unsigned pending=expected.groups_read[chunk];
  while(pending){const unsigned bit=__builtin_ctz(pending),word=chunk*32+bit;pending&=pending-1;
   unsigned groups=0;if(!trace.get(unit,0x144+word*4,groups)||groups!=expected.group_masks[word])return trace.reject();
  }
 }
 return true;
}
struct Subset {
 std::array<Primitive,7> primitives{};
 std::array<std::uint16_t,16384> indices{};
 unsigned count=0,index_count=0;Visibility visibility{};
 bool same_submission(const Subset& other)const{
  return count==other.count&&index_count==other.index_count&&visibility==other.visibility
   &&std::equal(primitives.begin(),primitives.begin()+count,other.primitives.begin())
   &&std::equal(indices.begin(),indices.begin()+index_count,other.indices.begin());
 }
};
struct Buffer {std::uintptr_t resource=0,cpu=0,gpu=0;unsigned bytes=0;};
bool buffer(std::uintptr_t resource,std::uintptr_t table,Buffer& out, fps_probe::Mesh trace={}){
 std::uintptr_t vtable=0;Buffer b;b.resource=resource;
 if(!trace.get(resource,0,vtable)||vtable!=main_base+table||!trace.get(resource,0x18,b.bytes)
  ||!b.bytes||b.bytes>64*1024*1024||!trace.get(resource,0x20,b.cpu)||!trace.range(b.cpu,b.bytes)
  ||!trace.get(resource,0x30,b.gpu)||!b.gpu)return trace.reject();
 out=b;return true;
}
struct Resource {
 std::uintptr_t model=0,rmodel=0,materials=0,table=0,bones=0,hierarchy=0,inverse_bind=0,primitive=0,envelopes=0;
 unsigned bone_count=0,primitive_count=0,material_count=0;Buffer vertex{},index{};
};
bool mapped_palette(std::uintptr_t unit,unsigned bones, fps_probe::Mesh trace={}){
 unsigned handle=0,stride=0,allocated=0;std::uintptr_t manager=0,current=0,previous=0;
 if(!trace.get(unit,0x155c,handle)||handle==UINT32_MAX||!trace.get(main_base,0x26a9998,manager)||!trace.range(manager,0x2dc))return trace.reject();
 const unsigned page=handle&4095,start=(handle>>12)&4095,chunks=handle>>24;
 if(page>=64||chunks!=(bones+11)/12||!chunks||chunks>28||start>28-chunks)return trace.reject();
 const unsigned mask=((1u<<chunks)-1)<<start;
 if(!trace.get(manager,0x1c8+page*4,allocated)||(allocated&mask)!=mask
  ||!trace.get(manager,0x2c8,current)||!current||!trace.get(manager,0x2d0,previous)
  ||!trace.get(manager,0x2d8,stride)||stride<(start+chunks)*576||stride>UINT32_MAX/64)return trace.reject();
 const std::size_t offset=std::size_t(page)*stride+start*576;
 const unsigned extent=chunks<=6?((chunks*576+255)&~255u):bones*48;
 return trace.check(current<=UINTPTR_MAX-offset&&trace.range(current+offset,extent)&&trace.write_range(current+offset,bones*48)
  &&(!previous||chunks>6||(previous<=UINTPTR_MAX-offset&&trace.range(previous+offset,extent))));
}
// F7E470 binds every authored record to the current command. Ordinary
// buffers copy the exact +8 pointer. The optional refresh uses its own
// masked pointer and can select a different member of a sorted group.
struct MaterialCommand {
 std::uintptr_t definitions=0;unsigned count=0;
 bool read(std::uintptr_t command,fps_probe::Mesh trace){
  return trace.check(trace.get(command,8,count)&&count&&count<=4096&&trace.get(command,0x10,definitions)
   &&trace.range(definitions,std::size_t(count)*8));
 }
 bool ordinary(std::uintptr_t material,std::uintptr_t records,unsigned total,fps_probe::Mesh trace)const{
  for(unsigned j=0;j<total;++j){
   const auto entry=records+j*24;
   const auto key=trace.raw<unsigned>(reinterpret_cast<const void*>(entry));
   const unsigned id=key>>20,kind=key&15;
   if(id>=count)return trace.reject();
   if(kind!=1&&id!=0x216)continue;
   // tEnvMap can substitute a native texture resource. Its authored kind
   // cannot be admitted as a CPU constant-buffer copy.
   if(id==0x385)return trace.reject();
   std::uintptr_t def=0;std::uint16_t words=0;
   if(!trace.get(definitions,id*8,def)||!trace.get(def,0x28,words))return trace.reject();
   if(id==0x216&&words<4){
    float alpha=0;
    if(!trace.get(material,0x140,alpha)||alpha!=1.f)return trace.reject();
   }
   if(words){
    const auto source=trace.raw<std::uintptr_t>(reinterpret_cast<const void*>(entry+8));
    if(!trace.range(source,unsigned(words)*4))return trace.reject();
   }
  }
  return true;
 }
};
// F75560 builds all 24-byte ordinary parameter records, then groups their
// indices by type. The constant-buffer group is +B8/+D4. Its indices refer
// to the full record count in the low nine bits of material+1C.
struct MaterialParameters {
 std::uintptr_t records=0,order=0;
 unsigned count=0;
 std::uintptr_t record(unsigned position,fps_probe::Mesh trace)const{
  const auto index=trace.raw<unsigned>(reinterpret_cast<const void*>(order+position*4));
  return records+index*24;
 }
 unsigned id(std::uintptr_t entry,fps_probe::Mesh trace)const{
  return trace.raw<unsigned>(reinterpret_cast<const void*>(entry))>>20;
 }
 bool read(std::uintptr_t material,const MaterialCommand& command,fps_probe::Mesh trace){
  unsigned packed=0;
  if(!trace.get(material,0x1c,packed)||!trace.get(material,0xd4,count)||count>(packed&511))return trace.reject();
  const unsigned total=packed&511;
  if(total&&(!trace.get(material,0x50,records)||!trace.range(records,total*24)))return trace.reject();
  if(!command.ordinary(material,records,total,trace))return trace.reject();
  if(!count)return true;
  if(!trace.get(material,0xb8,order)||!trace.range(order,count*4))return trace.reject();
  unsigned previous=0;
  for(unsigned j=0;j<count;++j){
   const auto index=trace.raw<unsigned>(reinterpret_cast<const void*>(order+j*4));
   if(index>=total)return trace.reject();
   const auto key=trace.raw<unsigned>(reinterpret_cast<const void*>(records+index*24));
   if((key&15)!=1||(count>2&&j&&(key>>20)<previous))return trace.reject();
   previous=key>>20;
  }
  return true;
 }
 std::uintptr_t source(unsigned target,fps_probe::Mesh trace)const{
  // Native uses first match for one/two entries and inclusive binary search
  // for larger groups. Equal shader IDs can address different source records.
  int lo=0,hi=int(count)-1;
  while(lo<=hi){
   const int position=count>2?(lo+hi)/2:lo;
   const auto entry=record(unsigned(position),trace);
   const auto key=id(entry,trace);
   if(key==target)return trace.raw<std::uintptr_t>(reinterpret_cast<const void*>(entry+8))&~std::uintptr_t(15);
   if(count>2&&key>target)hi=position-1;else lo=position+1;
  }
  return 0;
 }
};
// Every live material participates in native model preparation. The authored
// standard shader still draws when all four optional effect slots are disabled.
bool material_ready(std::uintptr_t material,unsigned serial,const MaterialCommand& command,fps_probe::Mesh trace={}){
 using A=std::uintptr_t;
 MaterialParameters parameters;
 if(!trace.range(material,0x150)||!parameters.read(material,command,trace))return trace.reject();
 struct Technique {A list=0;unsigned count=0;};
 std::array<Technique,4> active{};unsigned active_count=0;
 A effect=0,directory=0;unsigned directory_count=0;
 for(unsigned pass=0;pass<4;++pass){
  unsigned slot=0;if(!trace.get(material,0x70+pass*8,slot))return trace.reject();
  if(slot&0x8000)continue;
  if(!directory&&(!trace.get(material,0x98,effect)||!trace.get(effect,0x18,directory)
   ||!trace.get(directory,0,directory_count)))return trace.reject();
  const unsigned index=slot&0xffff;
  A technique=0;unsigned header=0;
  if(index>=directory_count||!trace.get(directory,8+index*8,technique)||!trace.get(technique,4,header))return trace.reject();
  const unsigned count=header>>18;if(!count)continue;
  A list=0;if(count>4096||!trace.get(technique,8,list)||!trace.range(list,count*4))return trace.reject();
  active[active_count++]={list,count};
 }
 if(!active_count)return true;
 A bindings=0,gpu=0,manager=0,shader_table=0,gpu_ids=0,gpu_buffers=0;
 unsigned shader_count=0;std::uint16_t gpu_count=0;
 if(!trace.get(material,0xa0,bindings)||!trace.get(bindings,0x18,gpu)
  ||!trace.get(main_base,0x26a9af8,manager)||!trace.get(manager,0x38,shader_table)
  ||!trace.get(manager,0x58,shader_count)||shader_count>4096)return trace.reject();
 if(gpu&&(!trace.write_range(bindings+8,4)||!trace.write_range(gpu+8,4)||!trace.get(gpu,0x14,gpu_count)
  ||gpu_count>4096||(gpu_count&&(!trace.get(gpu,0x18,gpu_ids)||!trace.range(gpu_ids,gpu_count*4)
  ||!trace.get(gpu,0x20+(serial%3)*8,gpu_buffers)||!trace.range(gpu_buffers,gpu_count*8)))))return trace.reject();
 for(unsigned n=0;n<active_count;++n){
  for(unsigned j=0;j<active[n].count;++j){
   const auto id=trace.raw<unsigned>(reinterpret_cast<const void*>(active[n].list+j*4))&4095;
   A shader=0;std::uint16_t words=0;
   if(id>=shader_count||!trace.get(shader_table,id*8,shader)||!trace.get(shader,0x28,words))return trace.reject();
   for(unsigned k=0;k<gpu_count;++k){
    if((trace.raw<unsigned>(reinterpret_cast<const void*>(gpu_ids+k*4))&4095)!=id)continue;
    const A dst=trace.raw<A>(reinterpret_cast<const void*>(gpu_buffers+k*8));
    if(words&&(!trace.range(parameters.source(id,trace),words*4)||!trace.write_range(dst,words*4)))return trace.reject();
    break; // F76E50 selects the first matching GPU buffer.
   }
  }
 }
 return true;
}
bool resource(std::uintptr_t unit,Resource& r,std::uintptr_t command,fps_probe::Mesh trace={}){
 r={};r.model=unit;std::uintptr_t method=0,morph=0,vertex=0,index=0;unsigned native_bones=0,live_materials=0,serial=0;std::uintptr_t renderer=0;
 if(!trace.get(unit,0,r.table)||!trace.get(r.table,0x100,method)||method!=main_base+re5::profile::offset<0xDC1990>()
  ||!trace.get(r.table,0x108,method)||method!=main_base+re5::profile::offset<0xDC11B0>()
  ||!trace.get(r.table,0x118,method)||method!=main_base+re5::profile::offset<0xC1FF0>()
  ||!trace.get(r.table,0x120,method)||method!=main_base+re5::profile::offset<0xC2000>()
  ||!trace.get(unit,0x118,r.rmodel)||!trace.range(r.rmodel,0x2b0)||!trace.get(unit,0x128,r.materials)
  ||!trace.get(unit,0x130,live_materials)||!trace.get(r.rmodel,0xAC,r.material_count)||live_materials!=r.material_count||!r.material_count||r.material_count>4096||!trace.range(r.materials,r.material_count*8)
  ||!trace.get(r.rmodel,0x98,r.primitive_count)||!r.primitive_count||r.primitive_count>4096
  ||!trace.get(r.rmodel,0x90,r.primitive)||!trace.range(r.primitive,r.primitive_count*56)
  ||!trace.get(r.rmodel,0x288,morph)||morph||!trace.get(r.rmodel,0x2A0,morph)||morph
  ||!trace.get(r.rmodel,0xD8,vertex)||!buffer(vertex,0x1cc4940,r.vertex,trace)
  ||!trace.get(r.rmodel,0xD0,index)||!buffer(index,0x1cc4420,r.index,trace)||(r.index.cpu&1)
  ||!trace.get(unit,0x8C0,r.bone_count)||r.bone_count>255||!trace.get(r.rmodel,0x78,native_bones)||native_bones!=r.bone_count)return trace.reject();
 if(r.bone_count){
  if(!trace.get(r.rmodel,0x70,r.hierarchy)||!trace.range(r.hierarchy,r.bone_count*24)
   ||!trace.get(unit,0x8C8,r.bones)||!trace.range(r.bones,r.bone_count*0xc0)
   ||!trace.get(r.rmodel,0x88,r.inverse_bind)||!trace.range(r.inverse_bind,r.bone_count*64)
   ||!mapped_palette(unit,r.bone_count,trace))return trace.reject();
 }
 if(!trace.get(r.rmodel,0xA0,r.envelopes)||!trace.get(main_base,0x26a96a0,renderer)||!trace.get(renderer,0x67934,serial))return trace.reject();
 MaterialCommand definitions;if(!definitions.read(command,trace))return trace.reject();
 for(unsigned i=0;i<live_materials;++i)
  if(!material_ready(trace.raw<std::uintptr_t>(reinterpret_cast<void*>(r.materials+i*8)),serial,definitions,trace))return trace.reject();
 for(unsigned i=0;i<r.primitive_count;++i){
  const auto* desc=reinterpret_cast<const std::uint8_t*>(r.primitive+i*56);
  const unsigned material=(trace.raw<unsigned>(desc+4)>>12)&4095;
  if(material>=r.material_count)return trace.reject();
 }
 return true;
}
bool arm_tree(const Resource& r,std::array<std::uint8_t,256>& regions,fps_probe::Mesh trace={}){
 std::array<std::uint8_t,256> map{};
 std::array<std::array<std::uint8_t,3>,255> joints{};
 if(!r.bone_count||r.bone_count>joints.size()||!trace.get(r.rmodel,0x160,map))return trace.reject();
 for(unsigned j=0;j<r.bone_count;++j){
  const auto id=trace.raw<std::array<std::uint8_t,3>>(reinterpret_cast<const void*>(r.hierarchy+j*24));
  if(id[0]==255||map[id[0]]!=j||(id[0]==0)!=(id[1]==255)||(id[1]!=255&&id[1]>=r.bone_count))return false;
  joints[j]=id;
 }
 auto has=[&](unsigned id){return map[id]<r.bone_count&&joints[map[id]][0]==id;};
 constexpr unsigned parents[]{255,0,1,2,3,2,5,6,7,8,2,10,11,12,13};
 for(unsigned id=0;id<15;++id){
  if(!has(id)||(id&&joints[map[id]][1]!=map[parents[id]]))return false;
 }
 auto mirrors=[&](unsigned a,unsigned b){return joints[map[a]][2]==map[b]&&joints[map[b]][2]==map[a];};
 for(unsigned id=5;id<=9;++id)if(!mirrors(id,id+5))return false;
 // 63/65 share each elbow's parent and bind pivot. Other branches of the
 // shoulder and upper arm include collar and torso surfaces on normal outfits.
 if(map[63]!=255||map[65]!=255){
  if(!has(63)||!has(65)||!mirrors(63,65))return false;
  std::uintptr_t local=0;if(!trace.get(r.rmodel,0x80,local))return trace.reject();
  for(unsigned side=0;side<2;++side){
   const auto aux=map[side?65:63],elbow=map[side?12:7];
   std::array<float,3> a{},b{};
   if(joints[aux][1]!=joints[elbow][1]||!trace.get(local,aux*64+48,a)||!trace.get(local,elbow*64+48,b))return false;
   for(unsigned k=0;k<3;++k)if(!std::isfinite(a[k])||a[k]!=b[k])return false;
  }
 }
 for(unsigned j=0;j<r.bone_count;++j){
  unsigned k=j;
  for(unsigned depth=0;k!=255;++depth){
   if(depth>=r.bone_count)return false;
   const auto id=joints[k][0];
   if(!regions[j]){
    if(id==8||id==13)regions[j]=id==8?LeftHand:RightHand;
    else if(id==7||id==12)regions[j]=id==7?LeftForearm:RightForearm;
    else if(k==j&&(id==63||id==65))regions[j]=id==63?LeftForearm:RightForearm;
   }
   k=joints[k][1];
  }
 }
 return true;
}
struct Layout {unsigned hash,stride,count;Declaration declaration;const unsigned* descriptor;const char* name;const char* const* semantics;};
bool named(std::uintptr_t ptr,const char* name, fps_probe::Mesh trace={}){
 const auto size=std::strlen(name)+1;
 return trace.check(trace.range(ptr,size)&&!std::memcmp(reinterpret_cast<const void*>(ptr),name,size));
}
bool layout(std::uintptr_t manager,unsigned handle,Declaration& declaration,unsigned stride, fps_probe::Mesh trace={}){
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
 if(!trace.get(manager,0x58,count)||slot>=count||count>4096||!trace.get(manager,0x40,hashes)||!trace.get(hashes,slot*16,name)
  ||(name&0xfffff)!=handle>>12||!trace.get(manager,0x38,raw)||!trace.get(raw,slot*8,object)
  ||!trace.get(manager,0x60+slot*16,binding)||!binding)return trace.reject();
 for(const auto& type:supported)if(type.hash==handle>>12&&stride==type.stride){
  unsigned flags=0;std::uint16_t n=0,size=0;
  if(!trace.get(object,0x10,flags)||(flags&63)!=9||!trace.get(object,0x28,n)||n!=type.count
   ||!trace.get(object,0x2a,size)||size!=stride)return trace.reject();
  std::uintptr_t declared_name=0,attrs=0;unsigned compiled_count=0,compiled_stride=0;
  if(!trace.get(object,0,declared_name)||!named(declared_name,type.name,trace)||!trace.get(binding,0x28,attrs)
   ||!trace.get(binding,0x30,compiled_count)||compiled_count!=n||!trace.get(binding,0x34,compiled_stride)||compiled_stride!=stride
   ||!trace.range(attrs,n*16)||!trace.range(object+0x38,n*16)
   ||std::memcmp(reinterpret_cast<const void*>(attrs),reinterpret_cast<const void*>(object+0x38),n*16))return trace.reject();
  const auto* records=reinterpret_cast<const std::uint8_t*>(attrs);
  for(unsigned k=0;k<n;++k){const auto* entry=records+k*16;
   if(!named(trace.raw<std::uintptr_t>(entry),type.semantics[k],trace)||trace.raw<unsigned>(entry+8)!=type.descriptor[k]||trace.raw<unsigned>(entry+12))return trace.reject();
  }
  declaration=type.declaration;return true;
 }
 return trace.reject();
}
bool build(const Resource& r,std::uintptr_t manager,const re5::Matrix& view,const std::array<float,4>& bounds,Subset& subset,fps_probe::Mesh trace={}){
 std::array<float,3> eye{};
 for(unsigned i=0;i<3;++i)eye[i]=-((view.m[3][0]*view.m[i][0]+view.m[3][1]*view.m[i][1])+view.m[3][2]*view.m[i][2]);
 subset.visibility={};auto& visible=subset.visibility;
 subset.count=subset.index_count=0;unsigned count=0,indices=0,input=0;std::uint8_t witnesses=0;
 auto reject=[&](unsigned line=__builtin_LINE()){
  if(trace.detail){const std::array<unsigned,4> values{r.bone_count,r.primitive_count,count|(visible.lod<<16),witnesses};
   trace.observe(fps_probe::Value,r.rmodel,sizeof(values),values.data(),line);}
  return trace.reject(line);
 };
 std::array<std::uint8_t,256> regions{};
 if(!arm_tree(r,regions,trace)||!lod_mask(r.model,eye,bounds,visible.lod,trace)||!visible.lod)return reject();
 std::uintptr_t end=0;
 if(!trace.get(r.rmodel,0xc0,end)||!r.envelopes||end<r.envelopes||(end-r.envelopes)%144
  ||(end-r.envelopes)/144>4096||!trace.range(r.envelopes,end-r.envelopes))return reject();
 auto cursor=r.envelopes;
 // resource() qualified the entire native descriptor table and vertex buffers.
 for(unsigned i=0;i<r.primitive_count;++i){
  auto descriptor=trace.raw<Primitive>(reinterpret_cast<const void*>(r.primitive+i*56));
  auto* d=descriptor.data();const unsigned ec=d[37];const auto ep=load<std::uintptr_t>(d+48);
  if(ep!=cursor||ec>(end-cursor)/144)return reject();
  cursor+=ec*144;
  // DC1504..1544 applies the descriptor enable, live group, chosen LOD and pass.
  if(!(load<std::uint16_t>(d)&1)||!(d[7]&visible.lod)||!(d[8]&1)||!ec)continue;
  const unsigned group=load<unsigned>(d+4)&4095,word=group>>5;
  const unsigned bit=1u<<(word&31);
  if(!(visible.groups_read[word>>5]&bit)){
   if(!trace.get(r.model,0x144+4*word,visible.group_masks[word]))return trace.reject();
   visible.groups_read[word>>5]|=bit;
  }
  if(!(visible.group_masks[word]&(1u<<(group&31))))continue;
  std::array<std::uint8_t,256> arm{};bool distal=false;
  for(unsigned j=0;j<ec;++j){
   const auto bone=trace.raw<unsigned>(reinterpret_cast<const void*>(ep+j*144));
   if(bone>=r.bone_count)return reject();
   arm[bone]=regions[bone];distal|=arm[bone]!=0;
  }
  if(!distal)continue;
  const unsigned handle=load<unsigned>(d+20),hash=handle>>12;
  if(hash!=0x0cb68&&hash!=0x14d40&&hash!=0xbb424)continue;
  const unsigned stride=d[10],first=load<unsigned>(d+12),vertices=load<std::uint16_t>(d+2);
  const auto start=load<unsigned>(d+16),io=load<unsigned>(d+24),ic=load<unsigned>(d+28);
  Declaration dec;
  if((d[11]&63)!=4||load<unsigned>(d+32)!=0||!layout(manager,handle,dec,stride,trace)
   ||start>r.vertex.bytes||first>(r.vertex.bytes-start)/stride||io>r.index.bytes/2||ic>r.index.bytes/2-io||ic>32768-input)return reject();
  input+=ic;
  const auto vertex_offset=start+first*stride;
  SkinStrip strip{reinterpret_cast<const std::uint8_t*>(r.vertex.cpu+vertex_offset),r.vertex.bytes-vertex_offset,stride,first,vertices,dec,
   reinterpret_cast<const std::uint16_t*>(r.index.cpu)+io,ic,r.bone_count,arm.data()};
  unsigned written=0;std::uint8_t evidence=0;
  if(!partition(strip,subset.indices.data()+indices,subset.indices.size()-indices,written,&evidence))return reject();
  if(!written)continue;
  if(count==subset.primitives.size())return reject();
  d[11]=(d[11]&0xc0)|3;std::memcpy(d+24,&indices,4);std::memcpy(d+28,&written,4);
  subset.primitives[count++]=descriptor;indices+=written;witnesses|=evidence;
 }
 if(cursor!=end||witnesses!=(LeftForearm|LeftHand|RightForearm|RightHand))return reject();
 subset.count=count;subset.index_count=indices;return true;
}
}
