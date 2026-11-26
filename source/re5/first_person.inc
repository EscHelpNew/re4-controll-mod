// The viewmodel probe follows one existing callback. Only its leased wrapper
// owns Detail; unmonitored calls forward to the original reader directly.
namespace fps_probe {
enum Operation : unsigned {None,Read,ReadFailed,Range,RangeFailed,Writable,WritableFailed,Value};
struct Detail {
 unsigned failure_file=0,failure_line=0,read_file=0,read_line=0,operation=None;
 std::uintptr_t address=0;std::size_t size=0;
 std::array<std::uint8_t,16> raw{};
 std::uintptr_t item=0,weapon=0;unsigned anchor_reason=0;
 std::array<char,64> model_name{};unsigned item_id=0,selector=0,calibration=0;float aim=0;
 int requested_players=-1; // No effective settings snapshot has been reached yet.
 bool has_result=false;re5::CameraPose result{};
};
template<unsigned File> struct Trace {
 Detail* detail=nullptr;
 Trace()=default;
 explicit Trace(Detail* p):detail(p){}
 template<unsigned Other>Trace(Trace<Other> other):detail(other.detail){}
 bool reject(unsigned line=__builtin_LINE())const{
  if(detail&&!detail->failure_file){detail->failure_file=File;detail->failure_line=line;}
  return false;
 }
 bool check(bool ok,unsigned line=__builtin_LINE())const{return ok||reject(line);}
 void observe(Operation op,std::uintptr_t address,std::size_t size,const void* value,unsigned line)const{
  if(!detail||detail->failure_file)return;
  detail->read_file=File;detail->read_line=line;detail->operation=op;detail->address=address;detail->size=size;
  detail->raw={};if(value)std::memcpy(detail->raw.data(),value,std::min(size,detail->raw.size()));
 }
 template<class T>bool get(std::uintptr_t base,std::size_t offset,T& out,unsigned line=__builtin_LINE())const{
  const bool ok=memory.get(base,offset,out);
  if(detail)observe(ok?Read:ReadFailed,base+offset,sizeof(T),ok?&out:nullptr,line);
  return ok;
 }
 bool range(std::uintptr_t address,std::size_t size,unsigned line=__builtin_LINE())const{
  const bool ok=memory.range(address,size);if(detail)observe(ok?Range:RangeFailed,address,size,nullptr,line);return ok;
 }
 bool write_range(std::uintptr_t address,std::size_t size,unsigned line=__builtin_LINE())const{
  const bool ok=writable(nullptr,address,size);if(detail)observe(ok?Writable:WritableFailed,address,size,nullptr,line);return ok;
 }
 template<class T>T raw(const void* address,unsigned line=__builtin_LINE())const{
  const auto value=re5::viewmodel::load<T>(address);
  if(detail)observe(Value,reinterpret_cast<std::uintptr_t>(address),sizeof(T),&value,line);
  return value;
 }
};
using Core=Trace<1>;using Mesh=Trace<2>;using Ready=Trace<3>;
unsigned requested_players(const re5::Settings& settings){
 return unsigned(settings.players[0].first_person)|(unsigned(settings.players[1].first_person)<<1);
}
}

#include "first_person_mesh.inc"
namespace fps {
using Address=std::uintptr_t;
using Matrix=re5::Matrix;
using Rect=re5::Viewport;
using Prepare=void(*)(Address,Address);
using Draw=void(*)(Address,Address,Address,Address,const float*,unsigned,unsigned);
struct Native {
 Prepare prepare=nullptr;
 unsigned (*state)(Address,Address)=nullptr;
 Draw draw=nullptr;
 void (*view)(Address,const Matrix*,const Matrix*,const Rect*,float)=nullptr;
 Address (*equipped)(void*,Address)=nullptr;
 void (*push)(Address,unsigned)=nullptr;void (*pop)(Address,unsigned)=nullptr;
 void (*euler)(void*,const float*)=nullptr;
} api;
struct Scene {
 Address stage=0;int index=-1;unsigned room=0;
 bool operator==(const Scene& other)const{return stage==other.stage&&index==other.index&&room==other.room;}
};
bool scene(Scene& s, fps_probe::Core trace={}){
 return trace.check(trace.get(main_base,re5::profile::offset<0x1CF7A40>(),s.stage)&&trace.get(s.stage,0x2c,s.index)&&s.index>=0&&s.index<64
  &&trace.get(s.stage,std::size_t(s.index)*0x5f40+0x2af00,s.room));
}
struct Pass {
 Address command=0,manager=0,camera=0,actor=0,renderer=0,item=0,weapon=0;
 unsigned view=0,serial=0,depth=0,action=0;Scene scene{};ControlFrame frame{};
};
bool admission(Pass& p, fps_probe::Core trace={}){
 Address owner=0,component=0,ordinary=0;
 if(!first_person_verified||!api.equipped||p.frame.scope||!ordinary_camera(p.actor,0,ordinary)||ordinary!=p.camera)return trace.reject();
 if(!trace.get(p.camera,0xda0,component)||!trace.get(component,0x130,owner)||owner!=p.actor
  ||!trace.get(p.actor,0x1b40,p.action)||!first_person_action(p.action))return trace.reject();
 std::uint8_t forbidden=1;float blend=1;std::uint16_t type=0;Address action=0;
 if(!trace.get(p.actor,8,type)||type!=0x201||!trace.get(p.actor,0x1b60,action)||!trace.get(action,0x30,owner)||owner!=p.actor
  ||!trace.get(p.actor,0x1a71,forbidden)||forbidden||!trace.get(p.actor,0x1b4c,forbidden)||forbidden
  ||!trace.get(p.actor,0x1ab0,forbidden)||forbidden||!trace.get(component,0x197,forbidden)||forbidden
  ||!trace.get(p.camera,0x2ec1,forbidden)||forbidden||!trace.get(p.camera,0x344,blend)||!std::isfinite(blend)||blend>0)return trace.reject();
 p.item=api.equipped(nullptr,p.actor);
 return trace.check(p.item&&trace.get(p.item,0x30,p.weapon)&&p.weapon!=p.actor&&trace.get(p.weapon,0x48,owner)&&owner==p.actor
  &&trace.get(p.weapon,0x1a10,owner)&&owner==p.actor);
}
bool identify(Address command,Address manager,unsigned view,Pass& p, fps_probe::Core trace={}){
 if(!game_active.load(std::memory_order_acquire)||!settings_loaded.load(std::memory_order_acquire)||view>=2||!api.equipped)return trace.reject();
 re5::Settings settings;const bool loaded=runtime_settings(settings);
 if(trace.detail)trace.detail->requested_players=loaded?int(fps_probe::requested_players(settings)):0;
 if(!loaded||(!settings.players[0].first_person&&!settings.players[1].first_person))return trace.reject();
 Address current=0;std::uint64_t tag=0;std::uint8_t enabled=0;
 p.command=command;p.view=view;p.manager=manager;
 if(!trace.get(main_base,re5::profile::offset<0x26A8550>(),current)||current!=manager
  ||!trace.get(manager,0x60+view*0x200,enabled)||!enabled||!trace.get(manager,0x48+view*0x200,p.camera)||!trace.get(p.camera,0x130,p.actor)
  ||!ordinary_camera(p.actor,0,current)||p.camera!=current||!fresh_frame(p.actor,p.frame)
  ||p.frame.player.local_player>1||!p.frame.settings.first_person||!settings.players[p.frame.player.local_player].first_person||p.frame.scope
  ||!trace.get(command,0x210,tag)||(tag>>48)!=1||((tag>>32)&255)!=view
  ||!trace.get(command,0x60df8,p.depth)||!p.depth||!scene(p.scene,trace)
  ||!trace.get(main_base,re5::profile::offset<0x26A96A0>(),p.renderer)||!trace.get(p.renderer,0x67934,p.serial)
)return trace.reject();
 return trace.check(admission(p,trace));
}
bool same(const Pass& a,const Pass& b){
 return a.actor==b.actor&&a.weapon==b.weapon&&a.item==b.item&&a.command==b.command&&a.camera==b.camera
  &&a.manager==b.manager&&a.view==b.view&&a.scene==b.scene&&a.renderer==b.renderer&&a.serial==b.serial
  &&a.action==b.action&&a.frame.presentation_epoch==b.frame.presentation_epoch&&a.frame.frame==b.frame.frame&&a.frame.generation==b.frame.generation&&a.frame.player.command==b.frame.player.command;
}
struct Gpu {
 Address model=0,primitive=0,index=0;unsigned count=0;
 Address world_begin=0,set_begin=0,set_end=0;unsigned light_bytes=0;
};
struct Pool {
 unsigned* cursor=nullptr;unsigned used=0,amount=0;Address begin=0;
 bool plan(Address renderer,unsigned counter,unsigned limit,Address base,unsigned count,unsigned unit,unsigned headroom, fps_probe::Core trace={}){
  const Address word=renderer+counter;unsigned capacity=0;
  if((word&3)||!trace.write_range(word,4)||!trace.get(renderer,limit,capacity)||capacity>INT32_MAX||!count||!base)return trace.reject();
  cursor=reinterpret_cast<unsigned*>(word);used=__atomic_load_n(cursor,__ATOMIC_ACQUIRE);amount=count;
  if(trace.detail)trace.observe(fps_probe::Value,word,sizeof(used),&used,__LINE__);
  if(used>=capacity||count>=capacity-used||headroom>=capacity-used-count)return trace.reject();
  const auto displacement=std::size_t(used)*unit;
  if(base>UINTPTR_MAX-displacement)return trace.reject();
  begin=base+displacement;return trace.check(trace.write_range(begin,std::size_t(amount)*unit));
 }
 bool take(fps_probe::Core trace={}){
  unsigned expected=used;const bool claimed=__atomic_compare_exchange_n(cursor,&expected,used+amount,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
  if(trace.detail)trace.observe(fps_probe::Value,reinterpret_cast<Address>(cursor),sizeof(expected),&expected,__LINE__);
  return trace.check(claimed);
 }
};
bool gpu(const Pass& p,const fps_mesh::Resource& body,const fps_mesh::Subset& subset,Gpu& g, fps_probe::Core trace={}){
 const auto command=p.command,renderer=p.renderer;Address defs=0;
 if(!trace.get(command,0x10,defs)||!trace.write_range(command+0x28,16))return trace.reject();
 unsigned size=0;
 for(auto entry:{0xb78u,0xb60u}){
  Address def=0,defaults=0;std::uint16_t words=0;
  if(!trace.get(defs,entry,def)||!trace.get(def,0x28,words)||words<(entry==0xb78?24:108)
   ||!trace.get(def,0x38,defaults)||!trace.range(defaults,unsigned(words)*4))return trace.reject();
  size+=(unsigned(words)*4+255)&~255u;if(entry==0xb78)g.light_bytes=size;
 }
 Address ring=0,cpu=0;fps_mesh::Buffer binding;
 if(!trace.get(renderer,0x106f650+(p.serial%3)*8,ring)||!fps_mesh::buffer(ring,0x1cc4420,binding,trace)
  ||!trace.get(renderer,0x106f670,cpu)||cpu!=binding.cpu)return trace.reject();
 const unsigned primitive_bytes=subset.count*56;
 // Native page refills adopt base + oldCursor without realigning it.
 // Preserve the residue for the next native caller as well as our own view.
 Address arena=0;const unsigned bytes=(2*size+255+0x2b0+primitive_bytes+4095u)&~4095u;
 Pool cpu_pool,index_pool;
 if(!trace.get(renderer,0x6f5f8+(p.serial%3)*8,arena)
  ||!cpu_pool.plan(renderer,0x6f610,0x6f614,arena,bytes,1,4096,trace)
  ||!index_pool.plan(renderer,0x106f684,0x106f67c,cpu,subset.index_count,2,3,trace)
  ||index_pool.used>binding.bytes/2||subset.index_count>binding.bytes/2-index_pool.used)return trace.reject();
 // A native fetch-add commits even on failure. Claim only from each validated
 // snapshot, leaving an ordinary native page and triangle available. If the
 // second cursor raced, the first bounded slice dies with its native frame.
 if(!cpu_pool.take(trace)||!index_pool.take(trace))return trace.reject();
 g.world_begin=(cpu_pool.begin+255)&~Address(255);g.set_begin=g.world_begin+size;g.set_end=g.set_begin+size;
 g.model=g.set_end;g.primitive=g.model+0x2b0;g.index=index_pool.begin;g.count=subset.count;
 unsigned serial=0;if(!trace.get(renderer,0x67934,serial)||serial!=p.serial)return trace.reject();
 std::memcpy(reinterpret_cast<void*>(g.model),reinterpret_cast<const void*>(body.rmodel),0x2b0);
 std::memcpy(reinterpret_cast<void*>(g.model+0xd0),&ring,8);
 std::memcpy(reinterpret_cast<void*>(g.model+0x90),&g.primitive,8);
 std::memcpy(reinterpret_cast<void*>(g.model+0x98),&g.count,4);
 std::memcpy(reinterpret_cast<void*>(g.index),subset.indices.data(),subset.index_count*2);
 for(unsigned i=0;i<g.count;++i){
  auto value=subset.primitives[i];
  unsigned offset=fps_mesh::load<unsigned>(value.data()+24)+unsigned((g.index-cpu)/2);
  std::memcpy(value.data()+24,&offset,4);
  std::memcpy(reinterpret_cast<void*>(g.primitive+i*56),value.data(),56);
 }
 return true;
}
struct Camera {Matrix view{},projection{};Rect rect{};float distance=0;};
bool camera(Address command,Camera& c, fps_probe::Core trace={}){
 Address payload=0;
 if(!trace.get(command,0x19f0,payload))return trace.reject();
 payload&=~Address(15);
 return trace.check(trace.get(payload,0x70,c.view)&&trace.get(payload,0xf0,c.projection)&&trace.get(payload,0x5c,c.distance)
  &&std::isfinite(c.distance)&&trace.get(command,0x144,c.rect)&&c.rect.right>c.rect.left&&c.rect.bottom>c.rect.top&&c.rect.right<=16384&&c.rect.bottom<=16384);
}
void set_cursor(Address command,Address start,Address end){const Address range[]{start,end};std::memcpy(reinterpret_cast<void*>(command+0x28),range,sizeof(range));}
re4::ViewmodelMode mode(unsigned action){
 if(action<=8)return re4::ViewmodelMode::Rest;
 if(action==0x1f)return re4::ViewmodelMode::Reload;
 if(action==0x1e)return re4::ViewmodelMode::Fire;
 if(action>=0x1b&&action<=0x1d)return re4::ViewmodelMode::Aim;
 if(action>=0x22&&action<=0x27)return re4::ViewmodelMode::Knife;
 return re4::ViewmodelMode::Native;
}

using Vec=re5::camera_detail::Vec;
struct ModelSource {
 Address model=0,skeleton=0,map=0,materials=0,primitive=0,indices=0,vertices=0,hierarchy=0,local_bind=0,inverse_bind=0;
 unsigned material_count=0,bone_count=0,palette=0;
 bool operator==(const ModelSource&)const=default;
};
struct Sources {
 ModelSource body{},gun{};
 Address actor=0,camera=0,item=0,weapon=0,component=0,neck=0,motion=0,bank=0,ready=0,waist=0,ready_tracks=0,waist_tracks=0;
 unsigned item_id=0,attachment=0,joint=0,side_joint=0;std::uint16_t order=0;
 std::uint8_t sex=0,hand=0,status=0;
 bool operator==(const Sources&)const=default;
};
bool model_source(Address unit,ModelSource& s, fps_probe::Core trace={}){
 return trace.check(trace.get(unit,0x118,s.model)&&s.model&&trace.get(unit,0x8c8,s.skeleton)&&s.skeleton&&trace.get(unit,0x8d0,s.map)
  &&trace.get(unit,0x128,s.materials)&&trace.get(unit,0x130,s.material_count)&&trace.get(unit,0x8c0,s.bone_count)&&trace.get(unit,0x155c,s.palette)
  &&trace.get(s.model,0x70,s.hierarchy)&&trace.get(s.model,0x80,s.local_bind)&&trace.get(s.model,0x88,s.inverse_bind)
  &&trace.get(s.model,0x90,s.primitive)&&trace.get(s.model,0xd0,s.indices)&&trace.get(s.model,0xd8,s.vertices));
}
bool sources(Address actor,Address camera,Address item,Address weapon,Sources& s, fps_probe::Core trace={}){
 s={};s.actor=actor;s.camera=camera;s.item=item;s.weapon=weapon;
 Address owner=0,gun_motion=0,inventory=0;std::uint16_t count=0;
 return trace.check(model_source(actor,s.body,trace)&&model_source(weapon,s.gun,trace)&&trace.get(actor,0x1a80,owner)&&owner==camera
  &&trace.get(camera,0xda0,s.component)&&trace.get(s.component,0x130,owner)&&owner==actor&&trace.get(actor,0x2570,s.neck)
  &&trace.get(item,0x30,owner)&&owner==weapon&&trace.get(weapon,0x48,owner)&&owner==actor&&trace.get(weapon,0x1a10,owner)&&owner==actor
  &&trace.get(item,0x20,s.status)&&trace.get(item,8,s.item_id)&&(s.item_id>>8)==1&&(s.item_id&255)<0x90
  &&trace.get(actor,0x2700,s.sex)&&s.sex<2&&trace.get(actor,0x2701,s.hand)&&s.hand<2
  &&trace.get(actor,s.hand?0x363c:0x3638,s.side_joint)&&trace.get(weapon,0x50,s.joint)&&s.joint==s.side_joint&&trace.get(weapon,0x54,s.order)
  &&trace.get(main_base,0x1aaef28,inventory)&&inventory==main_base+0x1cfc510&&trace.get(inventory,(s.item_id&255)*0x50+0x44,s.attachment)
  &&trace.get(actor,0x15d0,s.motion)&&s.motion&&trace.get(weapon,s.sex?0x15b8:0x15b0,gun_motion)&&gun_motion==s.motion
  &&trace.get(s.motion,0x70,s.bank)&&trace.get(s.bank,6,count)&&count>0x1a&&count<=4096
  &&trace.get(s.bank,8+0x1a*8,s.ready)&&s.ready&&trace.get(s.ready,0,s.ready_tracks)
  &&(count<=0x3d||trace.get(s.bank,8+0x3d*8,s.waist))&&(!s.waist||trace.get(s.waist,0,s.waist_tracks)));
}
bool current(const Sources& expected, fps_probe::Core trace={}){
 Sources live;return trace.check(sources(expected.actor,expected.camera,expected.item,expected.weapon,live,trace)&&live==expected);
}
struct CameraSample {
 Address actor=0,command=0,camera=0,item=0,weapon=0;Sources sources{};Scene scene{};
 std::uint64_t generation=0,presentation_epoch=0,frame=0,tick=0;
 float height=0;re5::CameraPose pose{},native{};
};
re5::FrameSnapshot<CameraSample> camera_samples[2];
__attribute__((noinline)) bool monitored_anchor(const ControlFrame& frame,Address camera,const re5::CameraPose& native,re5::CameraPose& result,fps_probe::Detail& detail){
 // anchored_pose already identifies its precise failure from its original
 // arguments, reads and computed locals. The observer never rereads the rig.
 re5::CameraProbeDecision observation{};
 const bool ok=anchored_pose(frame,camera,native,result,false,&observation);
 detail.anchor_reason=observation.reason;return ok;
}
bool sample_camera(const ControlFrame& frame,Address camera,const re5::CameraPose& native,std::uint64_t now, fps_probe::Core trace={}){
 const auto actor=frame.player.actor;Scene current;
 re5::Settings settings;
 if(!api.equipped||frame.player.local_player>1||!frame.generation||!frame.frame||!runtime_settings(settings)
  ||!settings.players[frame.player.local_player].first_person||!scene(current,trace))return trace.reject();
 Pass admitted;admitted.actor=actor;admitted.camera=camera;admitted.frame=frame;
 const bool admitted_source=admission(admitted,trace);
 if(trace.detail){trace.detail->item=admitted.item;trace.detail->weapon=admitted.weapon;}
 if(!admitted_source)return trace.reject();
 const auto item=admitted.item,weapon=admitted.weapon;const auto action=admitted.action;
 Sources identity;if(!sources(actor,camera,item,weapon,identity,trace))return trace.reject();
 auto& channel=camera_samples[frame.player.local_player];CameraSample sample;
 const bool previous=channel.read(sample)&&sample.actor==actor&&sample.command==frame.player.command&&sample.camera==camera
  &&sample.sources.body==identity.body&&sample.sources.neck==identity.neck&&sample.sources.component==identity.component&&sample.presentation_epoch==frame.presentation_epoch&&sample.scene==current;
 if(previous&&(sample.frame>frame.frame||sample.tick>now))return trace.reject();
 Vec root{};if(!trace.get(actor,0x100,root)||!re5::camera_detail::finite(root))return trace.reject();
 float height=sample.height;
 if(!previous){
  float head[3]{};if(!head_anchor(actor,head))return trace.reject();
  height=head[1]-root[1];if(!std::isfinite(height)||height<=0||height>10000)return trace.reject();
 }
 re5::CameraPose result=native;
 if(action<=8&&frame.settings.free_camera&&frame.settings.unified_controls){
  const bool anchored=trace.detail?monitored_anchor(frame,camera,native,result,*trace.detail):anchored_pose(frame,camera,native,result);
  if(!anchored)return trace.reject();
 }
 auto direction=re5::camera_detail::subtract(result.target,result.eye);
 if(frame.settings.free_camera&&!frame.settings.unified_controls){
  Vec offset{};const bool free=action<=8&&input_unfrozen(actor);
  if(!orbit_offset(frame,now,free,native,offset))return trace.reject();
  direction=re5::camera_detail::scale(offset,-1.f);
 }
 result.eye=root;result.eye[1]+=height;
 result.target=re5::camera_detail::add(result.eye,direction);
 const auto forward=re5::camera_detail::subtract(result.target,result.eye),right=re5::camera_detail::cross(forward,result.up);
 if(!re5::camera_detail::finite(result.eye)||!re5::camera_detail::finite(result.target)||!re5::camera_detail::finite(result.up)
  ||re5::camera_detail::dot(right,right)<.000001f)return trace.reject();
 sample={actor,frame.player.command,camera,item,weapon,identity,current,frame.generation,frame.presentation_epoch,frame.frame,now,height,result,native};
 const bool published=channel.publish(sample);
 if(published&&trace.detail){trace.detail->result=result;trace.detail->has_result=true;}
 return trace.check(published);
}

bool affine(const Matrix& m){
 for(auto& row:m.m)for(float v:row)if(!std::isfinite(v)||std::fabs(v)>1000000.f)return false;
 return m.m[0][3]==0&&m.m[1][3]==0&&m.m[2][3]==0&&m.m[3][3]==1;
}
Matrix product(const Matrix& a,const Matrix& b){
 Matrix result{};
 for(unsigned i=0;i<4;++i)for(unsigned j=0;j<4;++j){
  double v=0;for(unsigned k=0;k<4;++k)v+=double(a.m[i][k])*b.m[k][j];result.m[i][j]=float(v);
 }
 return result;
}
bool bind(const fps_mesh::Resource& r,unsigned logical,Matrix& result,unsigned& index, fps_probe::Core trace={}){
 std::uint8_t joint=255,live=255;Address map=0,locals=0;
 if(logical>255||!trace.get(r.rmodel,0x160+logical,joint)||joint>=r.bone_count
  ||!trace.get(r.model,0x8d0,map)||!trace.get(map,logical,live)||joint!=live
  ||!trace.get(r.rmodel,0x80,locals)||!trace.range(locals,r.bone_count*sizeof(Matrix)))return trace.reject();
 // Inverse skinning matrices also decode quantized vertex positions. The
 // native joint setup takes its authored locals from the separate +80 table.
 // A logical ID can be shared by multiple physical joints, including WP02's roots.
 std::array<std::uint8_t,255> path{};unsigned depth=0;
 for(auto current=joint;current!=255;){
  if(current>=r.bone_count||depth>=r.bone_count)return trace.reject();
  path[depth++]=current;
  if(!trace.get(r.hierarchy,current*24+1,current))return trace.reject();
 }
 Matrix world{};for(unsigned i=0;i<4;++i)world.m[i][i]=1;
 while(depth){
  Matrix local{};if(!trace.get(locals,path[--depth]*sizeof(Matrix),local)||!affine(local))return trace.reject();
  // Native bind-pose FK composes a local quaternion with its parent. A
  // mirrored, scaled or sheared local cannot represent that rotation.
  const Vec right{local.m[0][0],local.m[0][1],local.m[0][2]},up{local.m[1][0],local.m[1][1],local.m[1][2]},back{local.m[2][0],local.m[2][1],local.m[2][2]};
  using namespace re5::camera_detail;
  const auto residual=subtract(cross(right,up),back);
  if(std::fabs(dot(right,right)-1)>.001f||std::fabs(dot(up,up)-1)>.001f||std::fabs(dot(right,up))>.001f
   ||dot(residual,residual)>.000001f)return trace.reject();
  world=product(local,world);
 }
 result=world;index=joint;return trace.check(affine(result));
}
bool descriptor(Address table,Address& object, fps_probe::Core trace={}){
 // The virtual getter for each admitted uWeapon class is a leaf
 // ADRP X0 / ADD X0,X0,imm12 / RET. Resolve its native descriptor without
 // executing a pointer obtained from a potentially stale model.
 Address fn=0;
 if(!trace.get(table,0x28,fn)||fn<main_base||fn-main_base>0x1196000-12||(fn&3))return trace.reject();
 std::array<unsigned,3> code{};
 if(!trace.get(fn,0,code)||(code[0]&0x9f00001f)!=0x90000000||(code[1]&0xffc003ff)!=0x91000000||code[2]!=0xd65f03c0)return trace.reject();
 int pages=int(((code[0]>>5)&0x7ffff)*4+((code[0]>>29)&3));
 if(pages&(1<<20))pages-=1<<21;
 object=Address(std::int64_t(fn&~Address(4095))+std::int64_t(pages)*4096+((code[1]>>10)&4095));
 Address ancestor=object;
 for(unsigned i=0;i<16&&ancestor>=main_base&&ancestor-main_base<re5::profile::main_size-0x38;++i){
  if(ancestor==main_base+0x1d780f0)return true;
  if(!trace.get(ancestor,0x20,ancestor))break;
 }
 return trace.reject();
}
#include "first_person_ready.inc"
struct Bore {
 Matrix neutral{},current{};
 Vec hand_pivot{},up{},sight_offset{},local_sight{};
 unsigned axis=0;float sign=1;
 bool calibrated=false,long_gun=false;
};
template<std::size_t N>
bool model_named(const std::array<char,64>& name,const char (&expected)[N]){
 static_assert(N<=64);
 for(unsigned i=0;i<N;++i){
  char ch=name[i];if(ch>='A'&&ch<='Z')ch+=('a'-'A');if(ch=='/')ch='\\';
  if(ch!=expected[i])return false;
 }
 return true;
}

bool bore(const Pass& p,const fps_mesh::Resource& body,const fps_mesh::Resource& gun,Bore& result, fps_probe::Core trace={}){
 Address desc=0;unsigned flags=0,id=0,selector=0,hand=0,physical=0;
 if(!descriptor(gun.table,desc,trace)||!trace.get(desc,0x34,flags)||!trace.get(p.item,8,id)||(id>>8)!=1||(id&255)>=0x90
  ||!trace.get(main_base,0x1d0f6b0+(id&255)*0x140+0x94,selector)||!trace.get(p.weapon,0x50,hand))return trace.reject();
 const unsigned logical=(flags&0xffff00)==0x13000?17:100;
 std::uint8_t mapping=255;
 if(!trace.get(gun.rmodel,0x160+logical,mapping))return trace.reject();
 Matrix bore_bind{},hand_bind{},grip{},root{};
 if(!bind(gun,mapping==255?0:logical,bore_bind,physical,trace)||!trace.get(gun.bones,physical*0xc0+0x20,result.current)||!affine(result.current)
  ||!ready_hand(p,body,hand,hand_bind,trace)||!authored_grip(p,id,hand,grip,trace)||!trace.get(p.actor,0xd0,root)||!affine(root))return trace.reject();
 const auto hand_world=product(hand_bind,root);
 for(unsigned i=0;i<3;++i)result.hand_pivot[i]=hand_world.m[3][i];
 result.neutral=product(product(bore_bind,grip),hand_world);
 result.axis=selector==1||selector==2?2u:0u;result.sign=selector==1?1.f:-1.f;
 for(unsigned k=0;k<3;++k)result.up[k]=result.neutral.m[1][k];
 std::array<char,64> name{};if(!trace.get(gun.rmodel,0xc,name))return trace.reject();
 const bool wp02_class=desc==main_base+0x1d78498;
 const bool wp02_name=model_named(name,R"(pawn\wp\wp02\model\wp0200)");
 const bool shotgun=desc==main_base+0x1d78508&&model_named(name,R"(pawn\wp\wp04\model\wp0400)");
 if(trace.detail){
  trace.detail->model_name=name;trace.detail->item_id=id;trace.detail->selector=selector;
  trace.detail->calibration=unsigned(wp02_class)|(unsigned(wp02_name)<<1);
 }
 if((wp02_class&&wp02_name)||shotgun){
  // Both resources store the laser and muzzle under the same model joint.
  // WP02's muzzle is above its laser. WP04's laser is next to the barrel.
  const unsigned laser_joint=shotgun?4:5, muzzle_joint=shotgun?7:4;
  Matrix muzzle{};unsigned flash=0;std::array<std::uint8_t,3> laser_record{},flash_record{};
  if(logical!=100||physical!=laser_joint||gun.bone_count!=(shotgun?8u:13u)||result.axis!=0
   ||!bind(gun,101,muzzle,flash,trace)||flash!=muzzle_joint
   ||!trace.get(gun.hierarchy,physical*24,laser_record)||laser_record!=std::array<std::uint8_t,3>{100,1,255}
   ||!trace.get(gun.hierarchy,flash*24,flash_record)||flash_record!=std::array<std::uint8_t,3>{101,1,255})return trace.reject();
  const Vec difference{muzzle.m[3][0]-bore_bind.m[3][0],muzzle.m[3][1]-bore_bind.m[3][1],muzzle.m[3][2]-bore_bind.m[3][2]};
  const Vec authored_offset=shotgun?Vec{-49.725258f,-4.415852f,.012888f}:Vec{-3.571314f,0.f,5.135261f};
  for(unsigned k=0;k<3;++k)if(std::fabs(difference[k]-authored_offset[k])>.001f)return trace.reject();
  // These two authored laser bones have model-aligned bases. This lets
  // the same authored offset be expressed in either the ready or live pose.
  for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)
   if(std::fabs(bore_bind.m[i][j]-(i==j?1.f:0.f))>.0001f)return trace.reject();
  result.local_sight=difference;
  result.calibrated=true;
  result.long_gun=shotgun;
  if(shotgun&&trace.detail)trace.detail->calibration|=4;
  const auto mount=product(grip,hand_world);
  for(unsigned k=0;k<3;++k){
   result.sight_offset[k]=difference[0]*mount.m[0][k]+difference[1]*mount.m[1][k]+difference[2]*mount.m[2][k];
   result.up[k]=shotgun?mount.m[2][k]:result.sight_offset[k];
  }
 }
 return trace.check(affine(result.neutral));
}
bool unit(Vec& v){
 const float length=std::sqrt(re5::camera_detail::dot(v,v));
 if(!std::isfinite(length)||length<.00001f)return false;
 v=re5::camera_detail::scale(v,1/length);return true;
}
bool view(const Camera& camera,const Matrix& displayed,const Bore& source,float aim,Matrix& result,
 re4::ViewmodelMode action,fps_probe::Core trace={}){
 using namespace re5::camera_detail;
 for(auto& row:camera.projection.m)for(float f:row)if(!std::isfinite(f))return trace.reject();
 if(!affine(camera.view)||camera.projection.m[0][0]<=0||camera.projection.m[1][1]<=0||camera.projection.m[2][3]!=-1
  ||camera.projection.m[3][3]!=0)return trace.reject();
 // Track the live mount while holding or aiming. The native third-person
 // gait moves that mount, but should not drag the first-person composition.
 // Fire, reload and knife keep the authored animation reference.
 const bool stabilized=source.calibrated&&(action==re4::ViewmodelMode::Rest||action==re4::ViewmodelMode::Aim);
 const auto& basis=stabilized?source.current:source.neutral;
 auto sight_offset=source.sight_offset;
 auto up=source.up;
 if(stabilized){
  for(unsigned k=0;k<3;++k){
   sight_offset[k]=source.local_sight[0]*basis.m[0][k]+source.local_sight[1]*basis.m[1][k]+source.local_sight[2]*basis.m[2][k];
   up[k]=source.long_gun?basis.m[2][k]:sight_offset[k];
  }
 }
 Vec forward{},anchor{};
 for(unsigned k=0;k<3;++k){
  forward[k]=source.sign*basis.m[source.axis][k];
  anchor[k]=basis.m[3][k]+aim*sight_offset[k];
 }
 if(!unit(forward)||!unit(up))return trace.reject();
 // Keep the shotgun's rear at the original depth as the aim anchor
 // moves forward to its muzzle.
 const float depth=55.f+(source.long_gun?aim*dot(forward,sight_offset):0.f);
 Vec right=cross(forward,up);if(!unit(right))return trace.reject();up=cross(right,forward);
 if(aim>0&&!stabilized){
  // A deliberate aim turn is already present in the native animated gun.
  // Carry the authored neutral hand-to-muzzle frame through the stable
  // commanded yaw/pitch before measuring the remaining pose displacement.
  Vec command{-displayed.m[0][2],-displayed.m[1][2],-displayed.m[2][2]};
  if(!unit(command))return trace.reject();
  Vec heading{forward[0],0,forward[2]},toward{command[0],0,command[2]};
  const float neutral_pitch=std::atan2(forward[1],std::hypot(forward[0],forward[2]));
  const float command_pitch=std::atan2(command[1],std::hypot(command[0],command[2]));
  if(!unit(heading)){
   heading={right[2],0,-right[0]};if(!unit(heading))return trace.reject();
  }
  if(!unit(toward))toward=heading;
  const float turn=aim*std::atan2(cross(heading,toward)[1],dot(heading,toward));
  const Vec pitch_axis=cross(yaw(heading,turn),{0,1,0});
  const float pitch=aim*(command_pitch-neutral_pitch);
  auto commanded=[&](Vec v){return rotate(yaw(v,turn),pitch_axis,pitch);};
  forward=commanded(forward);right=commanded(right);up=commanded(up);
  anchor=add(source.hand_pivot,commanded(subtract(anchor,source.hand_pivot)));
 }
 re4::ViewMatrix3x4 reference{},optical{},delta{};
 for(unsigned k=0;k<3;++k){reference.m[k][0]=right[k];reference.m[k][1]=up[k];reference.m[k][2]=forward[k];reference.m[k][3]=anchor[k];optical.m[k][k]=1;}
 const float tangent=1/camera.projection.m[1][1],aspect=camera.projection.m[1][1]/camera.projection.m[0][0];
 // RE5's optical camera looks down -Z. Build directly in the local optical
 // frame, then transpose into RE5 row storage and restore its -Z convention.
 // This equals transpose(delta_world) * native_view and avoids inverting V.
 if(!re4::viewmodel_matrix(reference,optical,2*std::atan(tangent),aspect,depth,aim,delta))return trace.reject();
 result={};
 for(unsigned k=0;k<4;++k)for(unsigned j=0;j<3;++j)result.m[k][j]=delta.m[j][k]*(j==2?-1.f:1.f);
 result.m[3][3]=1;
 const float lens_x=camera.projection.m[2][0]/camera.projection.m[0][0];
 const float lens_y=camera.projection.m[2][1]/camera.projection.m[1][1];
 if(lens_x!=0||lens_y!=0){
  // The native clip-space translation moves the principal point. Keep the
  // authored anchor at its requested pixel and point the bore along the ray
  // through viewport center. A rigid rotation preserves recoil and FX.
  Vec lens_forward{lens_x,lens_y,-1},lens_right{1,0,lens_x};
  if(!unit(lens_forward)||!unit(lens_right))return trace.reject();
  const Vec lens_up=cross(lens_right,lens_forward);
  Matrix correction{};double pivot[3]{};
  for(unsigned i=0;i<3;++i){
   correction.m[0][i]=lens_right[i];correction.m[1][i]=lens_up[i];correction.m[2][i]=-lens_forward[i];
   pivot[i]=result.m[3][i];for(unsigned j=0;j<3;++j)pivot[i]+=double(anchor[j])*result.m[j][i];
  }
  const Vec shift{depth*lens_x,depth*lens_y,0};
  for(unsigned i=0;i<3;++i){
   double translation=pivot[i]+shift[i];for(unsigned j=0;j<3;++j)translation-=pivot[j]*correction.m[j][i];
   correction.m[3][i]=float(translation);
  }
  correction.m[3][3]=1;result=product(result,correction);
 }
 return trace.check(affine(result));
}
struct Slot {
 std::atomic<std::uint64_t> thread{0};Pass pass{};unsigned nested=0;
 bool active=false,drawn=false,retired=false;Sources sources{};
 // Jobs hold a slot lease. A cockpit can finish reading its copied display
 // after a new scene publishes, so it may withdraw only its own receipt.
 std::uint64_t last_receipt=0;mutable std::atomic<std::uint64_t> live_receipt{0};
 bool source_current(std::uint64_t receipt,const Sources& expected)const{
  if(!receipt||live_receipt.load(std::memory_order_acquire)!=receipt)return false;
  if(!fps::current(expected)){
   live_receipt.compare_exchange_strong(receipt,0,std::memory_order_acq_rel);return false;
  }
  return live_receipt.load(std::memory_order_acquire)==receipt;
 }
 // Native jobs join before the scene end. Readers from unrelated render
 // passes can still overlap retirement; their leases protect receipt reuse.
 static constexpr unsigned published=1u<<31;
 std::atomic<unsigned> readers{0};
 Address children=0,matrices=0,lights=0;unsigned child_count=0,state_size=0;
 alignas(16) std::array<std::uint8_t,0x10218> world_state{},native_state{};
 Matrix world_view{},weapon_view{},projection{};
 std::uint64_t presentation_epoch=0;
 Sources transition_sources{};Scene transition_scene{};re4::ViewmodelTransition transition;
 // The first submitted list is immutable until the next native frame.
 fps_mesh::Subset submitted_subset{},repeat_subset{};
} slots[2];
bool route(Slot& slot,Address core, fps_probe::Core trace={}){
 Address expected=0,table=0,jobs=0;unsigned workers=0;std::uint8_t serial=0;
 if(!trace.get(main_base,0x26aa270,expected)||core!=expected||!trace.get(core,0,table)||table!=main_base+0x1aab7c0
  ||!trace.get(main_base,0x26a8ba8,jobs)||!trace.get(jobs,0xa4,workers)||!workers||workers>3
  ||!trace.get(main_base,0x26a07c0,serial))return trace.reject();
 slot.child_count=!serial&&workers>1?workers:0;slot.children=core+0x1850;
 return trace.check(!slot.child_count||trace.range(slot.children,slot.child_count*0x67610));
}
bool owns_submission(const Slot& slot,Address cmd,Address unit){
 const auto& p=slot.pass;Address owner=0,ptr=0;std::uint64_t tag=0;unsigned depth=0,frame=0;
 if(unit!=p.actor&&unit!=p.weapon)return false;
 if(!memory.get(cmd,0x210,tag)||(tag>>48)!=1||((tag>>32)&255)!=p.view||!memory.get(cmd,0x60df8,depth))return false;
 if(cmd==p.command){
  if(slot.thread.load(std::memory_order_acquire)!=thread_id()||(depth!=p.depth&&depth!=p.depth+1))return false;
 }else{
  if(cmd<slot.children||cmd-slot.children>=slot.child_count*0x67610||(cmd-slot.children)%0x67610||depth!=1)return false;
  unsigned ordinal=0;
  if(!memory.get(cmd,0x98,ordinal)||ordinal!=(cmd-slot.children)/0x67610)return false;
 }
 Scene current;
 const bool accepted=memory.get(cmd,0x19f0,ptr)&&ptr==slot.matrices&&memory.get(cmd,0x1a20,ptr)&&ptr==slot.lights
  &&memory.get(p.renderer,0x67934,frame)&&frame==p.serial&&scene(current)&&current==p.scene
  &&memory.get(main_base,0x26a8550,ptr)&&ptr==p.manager&&memory.get(ptr,0x48+p.view*0x200,ptr)&&ptr==p.camera
  &&memory.get(p.camera,0x130,owner)&&owner==p.actor&&memory.get(p.actor,0x1a80,ptr)&&ptr==p.camera;
 return accepted&&slot.source_current(slot.last_receipt,slot.sources);
}
bool awaiting(const Pass& p,CameraSample& sample, fps_probe::Core trace={}){
 return trace.check(camera_samples[p.frame.player.local_player].read(sample)&&sample.actor==p.actor&&sample.camera==p.camera
  &&sample.command==p.frame.player.command&&sample.item==p.item&&sample.weapon==p.weapon&&sample.scene==p.scene
  &&sample.frame==p.frame.frame&&sample.generation==p.frame.generation);
}
bool camera_synced(const CameraSample& s,const Camera& c, fps_probe::Core trace={}){
 const auto aim=re5::camera_detail::subtract(s.native.target,s.native.eye);
 Vec forward{},eye{};double distance=0;
 for(unsigned i=0;i<3;++i){
  forward[i]=-c.view.m[i][2];
  for(unsigned j=0;j<3;++j)eye[i]-=c.view.m[3][j]*c.view.m[i][j];
  distance+=double(eye[i]-s.native.eye[i])*(eye[i]-s.native.eye[i]);
 }
 auto direction=aim;
 return trace.check(distance<.25&&unit(direction)&&unit(forward)&&re5::camera_detail::dot(forward,direction)>.9999f);
}
bool optical_view(const re5::CameraPose& pose,Matrix& out, fps_probe::Core trace={}){
 using namespace re5::camera_detail;
 auto forward=subtract(pose.target,pose.eye);auto right=cross(forward,pose.up);
 if(!unit(forward)||!unit(right))return trace.reject();
 const auto up=cross(right,forward);out={};
 for(unsigned i=0;i<3;++i){out.m[i][0]=right[i];out.m[i][1]=up[i];out.m[i][2]=-forward[i];}
 for(unsigned j=0;j<3;++j)for(unsigned i=0;i<3;++i)out.m[3][j]-=pose.eye[i]*out.m[i][j];
 out.m[3][3]=1;return trace.check(affine(out));
}
struct Display {Address actor=0,camera=0,command=0,renderer=0;Scene scene{};unsigned view=0,serial=0;
 std::uint64_t frame=0,generation=0,receipt=0;Matrix optical{},projection{};Sources sources{};};
re5::FrameSnapshot<Display> displayed[2];
std::atomic<bool> world_displayed[2];
void submit(const fps_mesh::Resource& resource,Address command,Address model,const std::array<float,4>& bounds){
 api.push(command,0);
 api.prepare(resource.model,command);
 const auto state=api.state(resource.model,command);
 api.draw(resource.model,command,model,resource.materials,bounds.data(),0x3f,state);
 api.pop(command,0);
}
bool render(Slot& slot,const Pass& p,const CameraSample& sample,bool repeated,std::uint64_t receipt, fps_probe::Core trace={}){
 fps_mesh::Resource body{},gun{};Camera cam;Address shaders=0;
 std::array<float,4> body_bounds{},gun_bounds{};
 if(!camera(p.command,cam,trace)||!camera_synced(sample,cam,trace)||!fps_mesh::resource(p.actor,body,p.command,trace)||!fps_mesh::resource(p.weapon,gun,p.command,trace)
  ||body.rmodel!=sample.sources.body.model||body.bones!=sample.sources.body.skeleton||gun.rmodel!=sample.sources.gun.model||gun.bones!=sample.sources.gun.skeleton||!trace.get(main_base,re5::profile::offset<0x26A9AF8>(),shaders)
  ||!trace.get(p.actor,0x4d0,body_bounds)||!trace.get(p.weapon,0x4d0,gun_bounds))return trace.reject();
 for(unsigned i=0;i<3;++i)if(!std::isfinite(body_bounds[i])||!std::isfinite(gun_bounds[i]))return trace.reject();
 body_bounds[3]=gun_bounds[3]=0;
 re4::ViewmodelSample placement;Bore source;Matrix presentation,world;
 auto& subset=repeated?slot.repeat_subset:slot.submitted_subset;
 if(!bore(p,body,gun,source,trace)||!slot.transition.update({{p.actor,p.weapon,p.frame.presentation_epoch},p.frame.frame,p.frame.tick,mode(p.action),true},placement,true)
  ||!optical_view(sample.pose,world,trace)||!view(cam,world,source,placement.aim,presentation,mode(p.action),trace)||!fps_mesh::build(body,shaders,presentation,body_bounds,subset,trace))return trace.reject();
 if(trace.detail)trace.detail->aim=placement.aim;
 Pass live;
 if(!identify(p.command,p.manager,p.view,live,trace)||!same(live,p)||!current(sample.sources,trace))return trace.reject();
 // The full native copy contains the camera, viewport, dirty flags, cached
 // GPU state and every uniform binding. Native packet capture is immutable.
 // Local model scopes and the conditional scope inside D13000 need two
 // additional stack records. The native array ends before the journal.
 unsigned uniforms=0;std::array<Address,2> prior{};
 if(!trace.get(p.command,0x28,prior)||!trace.get(p.command,8,uniforms)||uniforms<0x641||uniforms>4096||p.depth>2
  ||!trace.write_range(p.command+0x118,0x218+uniforms*16)
  ||!trace.write_range(p.command+0x10330+p.depth*0x10218,3*0x10218))return trace.reject();
 const auto bytes=0x218+uniforms*16;auto* live_state=reinterpret_cast<void*>(p.command+0x118);
 if(repeated&&slot.submitted_subset.same_submission(subset)&&slot.live_receipt.load(std::memory_order_acquire)==receipt&&slot.state_size==bytes&&!std::memcmp(slot.native_state.data(),live_state,bytes)
  &&!std::memcmp(&slot.world_view,&world,sizeof(world))&&!std::memcmp(&slot.weapon_view,&presentation,sizeof(presentation))
  &&!std::memcmp(&slot.projection,&cam.projection,sizeof(cam.projection))){
  std::memcpy(live_state,slot.world_state.data(),bytes);return true;
 }
 // A prior pair already belongs to this native frame. An incompatible
 // second pass must retain native forwarding and cannot append another pair.
 if(repeated)return trace.reject();
 Gpu g;if(!gpu(p,body,subset,g,trace))return trace.reject();
 auto set=[&](const Matrix& v,Address start,Address end){
  set_cursor(p.command,start,end);api.view(p.command,&v,&cam.projection,&cam.rect,cam.distance);set_cursor(p.command,prior[0],prior[1]);
  Address planes=0,matrices=0;
  return trace.check(trace.get(p.command,0x1a20,planes)&&planes==start&&trace.get(p.command,0x19f0,matrices)&&matrices==start+g.light_bytes);
 };
 std::memcpy(slot.native_state.data(),live_state,bytes);
 api.push(p.command,1);
 const bool world_ready=set(world,g.world_begin,g.set_begin);
 if(world_ready)std::memcpy(slot.world_state.data(),live_state,bytes);
 api.pop(p.command,1);if(!world_ready)return trace.reject();
 api.push(p.command,1);
 const bool weapon_ready=set(presentation,g.set_begin,g.set_end);
 std::array<float,3> command_eye{};
 const bool committed=weapon_ready&&trace.get(p.command,0x264,command_eye)
  &&fps_mesh::still_visible(p.actor,subset.visibility,command_eye,body_bounds,trace)&&displayed[p.frame.player.local_player].publish({p.actor,p.camera,p.frame.player.command,p.renderer,p.scene,p.view,p.serial,
  p.frame.frame,p.frame.generation,receipt,world,cam.projection,sample.sources});
 if(committed){submit(body,p.command,g.model,body_bounds);submit(gun,p.command,gun.rmodel,gun_bounds);}
 api.pop(p.command,1);
 if(!committed)return trace.reject();
 // Commit only after both camera payloads and the owned meshes exist. The
 // ordinary native scene and its child clones inherit the full world state,
 // including D05E00's new frustum planes and occlusion selector. D01CE0
 // restores the group's previous state after its normal native join.
 std::memcpy(live_state,slot.world_state.data(),bytes);slot.world_view=world;slot.weapon_view=presentation;slot.projection=cam.projection;slot.state_size=bytes;
 slot.matrices=g.world_begin+g.light_bytes;slot.lights=g.world_begin;slot.sources=sample.sources;
 return true;
}
// A large decision record is constructed only in this leased call path.
// Recheck the request after native work so an expired or renewed lease
// cannot receive a decision from the preceding capture.
__attribute__((noinline)) void publish_probe(const fps_probe::Detail& d,unsigned request,const ControlFrame& frame,
 Address actor,Address cam,Address command,Address item,Address weapon,unsigned view,unsigned serial,re5::CameraProbeReason reason,const re5::CameraPose* native=nullptr){
 if(!runtime_probe_recorder.active()||request!=__atomic_load_n(&runtime_probe.applied_sequence,__ATOMIC_ACQUIRE))return;
 re5::CameraProbeDecision value{};value.stage=unsigned(re5::CameraProbeStage::ViewmodelRender);value.reason=unsigned(reason);
 value.actor=actor;value.camera=cam;value.command=frame.player.command;value.tick=svcGetSystemTick();
 unsigned player=2;
 if(frame.valid&&frame.player.actor==actor&&frame.player.local_player<2){
  player=frame.player.local_player;value.available=re5::CameraHasFrame;value.input_frame=frame.frame;value.input_tick=frame.tick;
  value.generation=frame.generation;value.look_epoch=frame.look_epoch;value.look_release=frame.look_release;value.action=frame.action;
  value.flags=re5::CameraFrameValid|(frame.heading_valid?re5::CameraHeadingValid:0u)|(frame.scope?re5::CameraScope:0u)
   |(frame.settings.first_person?re5::CameraFirstPerson:0u)|(frame.settings.free_camera&&frame.settings.unified_controls?re5::CameraModern:0u);
 }
 if(native){value.native=*native;value.available|=re5::CameraHasNativeEyeTarget|re5::CameraHasNativeUp;}
 if(d.has_result){value.result=d.result;value.available|=re5::CameraHasResultEyeTarget|re5::CameraHasResultUp;}
 std::memcpy(value.world.data(),&d.anchor_reason,sizeof(d.anchor_reason));
 if(reason==re5::CameraProbeReason::ViewmodelRendered){
  const unsigned metadata[]{0x39334d56,d.item_id,d.selector,d.calibration};
  std::memcpy(value.world.data()+1,metadata,sizeof(metadata));value.world[5]=d.aim;
  std::memcpy(value.world_again.data(),d.model_name.data(),d.model_name.size());
 }
 value.reserved={d.failure_file,d.failure_line,d.read_file,d.read_line,d.operation};
 auto* bytes=reinterpret_cast<std::uint8_t*>(value.expected_world.data());const std::uint64_t size=d.size;
 std::memcpy(bytes,&d.address,8);std::memcpy(bytes+8,&size,8);std::memcpy(bytes+16,d.raw.data(),d.raw.size());
 std::memcpy(bytes+32,&command,8);std::memcpy(bytes+40,&item,8);std::memcpy(bytes+48,&weapon,8);
 std::memcpy(bytes+56,&view,4);std::memcpy(bytes+60,&serial,4);
 camera_probe_recorder.decision(true,request,player,value);
}
__attribute__((noinline)) void monitored_sample(const ControlFrame& f,Address camera,const re5::CameraPose& native,std::uint64_t now){
 const auto request=__atomic_load_n(&runtime_probe.applied_sequence,__ATOMIC_ACQUIRE);fps_probe::Detail d;
 const bool accepted=sample_camera(f,camera,native,now,fps_probe::Core(&d));
 publish_probe(d,request,f,f.player.actor,camera,0,d.item,d.weapon,UINT32_MAX,0,accepted?re5::CameraProbeReason::ViewmodelSampleAccepted:re5::CameraProbeReason::ViewmodelSampleRejected,&native);
}
}
void viewmodel_camera(const ControlFrame& f,std::uintptr_t camera,const re5::CameraPose& native,std::uint64_t now){
 if(!first_person_verified)return;
 if(runtime_probe_recorder.active())fps::monitored_sample(f,camera,native,now);else fps::sample_camera(f,camera,native,now);
}
// FX and ordinary unit draws share the same joined main-pass receipt. Copy
// its accepted transforms while the reader lease protects the slot.
[[maybe_unused]] bool fps_fx_view(std::uintptr_t command,re5::fps_fx::View& out){
 auto inverse=[](const re5::Matrix& m){
  re5::Matrix result{};
  for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j){
   result.m[i][j]=m.m[j][i];result.m[3][i]-=m.m[3][j]*m.m[i][j];
  }
  result.m[3][3]=1;return result;
 };
 for(auto& slot:fps::slots){
  if(!(slot.readers.load(std::memory_order_acquire)&fps::Slot::published))continue;
  const unsigned prior=slot.readers.fetch_add(1,std::memory_order_acq_rel);
  struct Lease {std::atomic<unsigned>& readers;~Lease(){readers.fetch_sub(1,std::memory_order_release);}} lease{slot.readers};
  if(!(prior&fps::Slot::published))continue;
  const auto& p=slot.pass;ControlFrame live;
  if(!fps::owns_submission(slot,command,p.actor)||!fresh_frame(p.actor,live)||live.frame!=p.frame.frame
   ||live.generation!=p.frame.generation||live.presentation_epoch!=p.frame.presentation_epoch||live.player.command!=p.frame.player.command)continue;
  const auto d=fps::product(slot.weapon_view,inverse(slot.world_view));const auto inv=inverse(d);
  if(!re5::fps_fx::rigid(d,inv))return false;
  out={p.actor,p.weapon,command,p.scene.stage,p.frame.frame,p.frame.generation,p.frame.presentation_epoch,p.view,p.serial,p.scene.room,p.scene.index,d,inv};return true;
 }
 return false;
}
DisplayProjection viewmodel_projection(const ControlFrame& f,std::uintptr_t camera,unsigned view,re5::Matrix& optical,re5::Matrix& projection){
 if(view>1||!fps::world_displayed[view].load(std::memory_order_acquire))return DisplayProjection::Native;
 fps::Display d;fps::Scene scene;unsigned serial=0;
 if(f.player.local_player>1||!fps::displayed[f.player.local_player].read(d)||d.actor!=f.player.actor||d.camera!=camera||d.command!=f.player.command||d.view!=view
  ||d.frame!=f.frame||d.generation!=f.generation||!fps::scene(scene)||!(scene==d.scene)||!memory.get(d.renderer,0x67934,serial)||serial!=d.serial||!fps::slots[view].source_current(d.receipt,d.sources))return DisplayProjection::Unavailable;
 optical=d.optical;projection=d.projection;return DisplayProjection::Presented;
}

namespace fps {
bool begin(exl::hook::InlineFloatCtx* ctx,Pass& p, fps_probe::Core trace={}){
 const auto raw_view=re4::saved_x(ctx,23);p.view=unsigned(raw_view);if(raw_view>=2)return trace.reject();
 const auto id=thread_id();if(!id)return trace.reject();
 auto& slot=slots[raw_view];std::uint64_t empty=0;
 if(!slot.thread.compare_exchange_strong(empty,id,std::memory_order_acq_rel)){
  if(empty==id){++slot.nested;slot.readers.fetch_and(~Slot::published,std::memory_order_acq_rel);}
  return trace.reject();
 }
 const auto manager=re4::saved_x(ctx,22),command=re4::saved_x(ctx,21);p.command=command;
 CameraSample sample;
 Address native_manager=0;std::uint64_t tag=0;
 if(re4::saved_x(ctx,24)!=manager+raw_view*0x200||re4::saved_x(ctx,25)!=manager+raw_view*0x200+0x40
  ||!trace.get(main_base,0x26a8550,native_manager)||native_manager!=manager
  ||!trace.get(command,0x210,tag)||(tag>>48)!=1||((tag>>32)&255)!=raw_view){slot.thread.store(0,std::memory_order_release);return trace.reject();}
 world_displayed[raw_view].store(false,std::memory_order_release);
 if(slot.readers.load(std::memory_order_acquire)){slot.live_receipt.store(0,std::memory_order_release);slot.thread.store(0,std::memory_order_release);return trace.reject();}
 if(!identify(command,manager,unsigned(raw_view),p,trace)||!awaiting(p,sample,trace)||!route(slot,re4::saved_x(ctx,0),trace)){
  slot.retired=true;slot.live_receipt.store(0,std::memory_order_release);slot.thread.store(0,std::memory_order_release);return trace.reject();
 }
 // A fresh, identified source change ends the prior pose even when the new
 // model cannot be prepared or a repeated dispatch must forward natively.
 if(slot.presentation_epoch!=p.frame.presentation_epoch||slot.transition_sources!=sample.sources||!(slot.transition_scene==p.scene)){
  slot.transition.reset();slot.transition_sources=sample.sources;slot.presentation_epoch=p.frame.presentation_epoch;slot.transition_scene=p.scene;
 }
 // Retain the last successful pair through a same-frame handoff. Native GPU
 // packets from the earlier dispatch are immutable and have already captured
 // their resources. Later dispatches in this frame keep native ownership.
 const bool repeated=slot.drawn&&slot.pass.renderer==p.renderer&&slot.pass.serial==p.serial&&slot.pass.manager==p.manager&&slot.pass.scene==p.scene;
 const auto receipt=repeated?slot.last_receipt:slot.last_receipt+1;
 const bool compatible=!repeated||(!slot.retired&&slot.live_receipt.load(std::memory_order_acquire)==receipt&&same(slot.pass,p)&&slot.sources==sample.sources);
 if(!receipt||!compatible||!render(slot,p,sample,repeated,receipt,trace)){
  slot.retired=true;slot.live_receipt.store(0,std::memory_order_release);slot.thread.store(0,std::memory_order_release);return trace.reject();
 }
 slot.drawn=true;slot.retired=false;slot.active=true;slot.pass=p;slot.nested=0;
 if(!repeated){slot.last_receipt=receipt;slot.live_receipt.store(receipt,std::memory_order_release);}
 world_displayed[raw_view].store(true,std::memory_order_release);
 slot.readers.fetch_or(Slot::published,std::memory_order_release);
 return true;
}
__attribute__((noinline)) void monitored_begin(exl::hook::InlineFloatCtx* ctx){
 const auto request=__atomic_load_n(&runtime_probe.applied_sequence,__ATOMIC_ACQUIRE);fps_probe::Detail d;Pass p;
 const bool rendered=begin(ctx,p,fps_probe::Core(&d));
 // Most callbacks already observed the effective player settings in identify.
 // A failure before that point can consult the local controls snapshot without
 // reading native scene state or assigning an unknown owner to a player.
 if(d.requested_players<0){
  re5::Settings settings;if(!runtime_settings(settings))return;
  d.requested_players=int(fps_probe::requested_players(settings));
 }
 if(!d.requested_players)return;
 if(p.frame.valid&&p.frame.player.actor==p.actor&&p.frame.player.local_player<2
  &&(!p.frame.settings.first_person||!(unsigned(d.requested_players)&(1u<<p.frame.player.local_player))))return;
 publish_probe(d,request,p.frame,p.actor,p.camera,p.command,p.item,p.weapon,p.view,p.serial,
  rendered?re5::CameraProbeReason::ViewmodelRendered:re5::CameraProbeReason::ViewmodelRenderRejected);
}
HOOK_DEFINE_INLINE(Re5FpsBegin){static void Callback(exl::hook::InlineFloatCtx* ctx){
 if(runtime_probe_recorder.active()){monitored_begin(ctx);return;}
 Pass p;begin(ctx,p);
}};
HOOK_DEFINE_TRAMPOLINE(Re5FpsWorld){static void Callback(void* model,void* command){
 const auto cmd=reinterpret_cast<Address>(command),unit=reinterpret_cast<Address>(model);
 for(auto& slot:slots){
  if(!(slot.readers.load(std::memory_order_acquire)&Slot::published))continue;
  const unsigned prior=slot.readers.fetch_add(1,std::memory_order_acq_rel);
  const bool omit=(prior&Slot::published)&&owns_submission(slot,cmd,unit);
  slot.readers.fetch_sub(1,std::memory_order_release);
  if(omit)return;
 }
 Orig(model,command);
}};
HOOK_DEFINE_INLINE(Re5FpsEnd){static void Callback(exl::hook::InlineFloatCtx* ctx){
 const auto view=re4::saved_x(ctx,23);if(view>=2)return;
 auto& slot=slots[view];const auto owner=slot.thread.load(std::memory_order_acquire);
 if(!owner||owner!=thread_id()||!slot.active)return;
 if(slot.nested){if(!--slot.nested)slot.readers.fetch_or(Slot::published,std::memory_order_release);return;}
 slot.readers.fetch_and(~Slot::published,std::memory_order_acq_rel);
 slot.active=false;slot.thread.store(0,std::memory_order_release);
}};
void install(){
 api.prepare=reinterpret_cast<Prepare>(main_base+re5::profile::offset<0xdc1990>());
 api.state=reinterpret_cast<decltype(api.state)>(main_base+re5::profile::offset<0xd13000>());
 api.draw=reinterpret_cast<Draw>(main_base+re5::profile::offset<0xdc11b0>());
 api.view=reinterpret_cast<decltype(api.view)>(main_base+re5::profile::offset<0xd05e00>());
 api.equipped=gait_weapon;
 api.euler=reinterpret_cast<decltype(api.euler)>(main_base+re5::profile::offset<0xd28960>());
 api.push=reinterpret_cast<decltype(api.push)>(main_base+re5::profile::offset<0xcfb410>());
 api.pop=reinterpret_cast<decltype(api.pop)>(main_base+re5::profile::offset<0xcfc0c0>());
 Re5FpsBegin::InstallAtOffset(re5::profile::offset<0x104476c>());
 Re5FpsEnd::InstallAtOffset(re5::profile::offset<0x1044774>());
 Re5FpsWorld::InstallAtOffset(re5::profile::offset<0xd16460>());
}
}
