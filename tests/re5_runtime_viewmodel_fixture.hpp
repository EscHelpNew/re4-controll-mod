#pragma once
#include <thread>
#include <functional>
namespace re5_viewmodel_test {
using A=std::uintptr_t;
using namespace re5_follow_test;
using M=re5::Matrix;
struct Storage {
 std::vector<std::vector<std::uint8_t>> blocks;
 const std::size_t saved_maps=game_test::memory_maps.size();
 A make(std::size_t n){
  blocks.emplace_back(n);auto address=reinterpret_cast<A>(blocks.back().data());
  game_test::memory_maps.push_back({address,n,3});return address;
 }
 ~Storage(){game_test::memory_maps.resize(saved_maps);}
};
inline M identity(){M m{};for(unsigned i=0;i<4;++i)m.m[i][i]=1;return m;}
// Native CBViewProjection reflects fView at 0x70, fViewI at 0xb0 and fProj at 0xf0.
inline void write_camera_matrices(A payload,const M& view,const M& projection){
 M inverse=identity();
 for(unsigned i=0;i<3;++i){
  for(unsigned j=0;j<3;++j)inverse.m[i][j]=view.m[j][i];
  for(unsigned j=0;j<3;++j)inverse.m[3][i]-=view.m[3][j]*view.m[i][j];
 }
 put(payload,0x70,view);put(payload,0xb0,inverse);put(payload,0xf0,projection);
}
inline A item=0,ring=0,arena=0,command=0,body=0,weapon=0,body_model=0,gun_model=0;
inline A source_vertices=0,source_indices=0,ring_object=0;
inline unsigned used=0,index_used=0,sets=0,draws=0,prepares=0,scopes=0,expected_lod=1;inline bool late_hide_group=false;inline bool deny_indices=false;
inline M current_view{},saved_view{},saved_projection{};inline std::vector<std::uint8_t> saved_state;inline bool fail_camera=false;inline re5::Viewport current_rect{};inline float current_distance=0;
inline std::vector<re5::ScreenPoint> points;
struct QueuedMesh {A indices,matrices;std::array<std::uint16_t,3> triangle;M camera;};
inline std::vector<QueuedMesh> queued;inline A original_payload=0;inline unsigned following_draws=0;
inline A allocate(A renderer,unsigned n){
 const unsigned used=get<unsigned>(renderer,0x6f610);put(renderer,0x6f610,used+n);
 return used+n<get<unsigned>(renderer,0x6f614)?arena+used:0;
}
inline A alloc_indices(A renderer,unsigned n){
 const unsigned used=get<unsigned>(renderer,0x106f684);put(renderer,0x106f684,used+n);
 return used+n<get<unsigned>(renderer,0x106f67c)?ring+used*2:0;
}
inline void setview(A cmd,const M* v,const M* p,const re5::Viewport* rect,float d){
 assert(cmd==command&&d==current_distance&&!std::memcmp(p,&saved_projection,sizeof(M))&&!std::memcmp(rect,&current_rect,sizeof(current_rect)));
 ++sets;current_view=*v;
 const auto cursor=get<A>(cmd,0x28),end=get<A>(cmd,0x30);
 assert(cursor%256==0&&end-cursor>=768);put(cmd,0x28,cursor+768);
 put(cmd,0x1a20,cursor);put(cmd,0x19f0,fail_camera?A(0):cursor+256);
 write_camera_matrices(cursor+256,*v,*p);put(cursor+256,0x5c,d);
 const auto inverse=get<M>(cursor+256,0xb0);put(cmd,0x264,std::array<float,3>{inverse.m[3][0],inverse.m[3][1],inverse.m[3][2]});
 if(late_hide_group)put(body,0x144,0u);
}
inline void draw(A model,A cmd,A rmodel,A materials,const float* bounds,unsigned mask,unsigned state){
 assert(scopes==2&&cmd==command&&materials==get<A>(model,0x128)&&mask==63&&state==0x243&&bounds[3]==0);
 if(model==body){
  assert(rmodel!=body_model&&get<A>(rmodel,0xd0)==ring_object&&get<A>(rmodel,0xd8)==source_vertices);
  const auto count=get<unsigned>(rmodel,0x98);assert(count==4);
  const auto prim=get<A>(rmodel,0x90),indices=ring+2*get<unsigned>(prim,24),matrices=get<A>(cmd,0x19f0);
  queued.push_back({indices,matrices,get<std::array<std::uint16_t,3>>(indices,0),get<M>(matrices,0x70)});
  for(unsigned i=0;i<count;++i){const auto at=prim+i*56;assert((get<std::uint8_t>(at,11)&63)==3&&get<std::uint8_t>(at,7)==expected_lod);
   const auto off=get<unsigned>(at,24);assert(get<unsigned>(at,28)==3);
   assert(get<std::uint16_t>(ring,off*2)==3*i&&get<std::uint16_t>(ring,off*2+2)==3*i+1&&get<std::uint16_t>(ring,off*2+4)==3*i+2);
  }
 }else{assert(model==weapon&&rmodel==gun_model);const auto bones=get<A>(weapon,0x8c8);
  const auto matrix=get<M>(bones,get<std::uint8_t>(rmodel,0x160+100)*0xc0+0x20);float locator[]{matrix.m[3][0],matrix.m[3][1],matrix.m[3][2]};
  re5::ScreenPoint point{};assert(re5::project(current_view,saved_projection,locator,current_rect,point));points.push_back(point);
 }
 put(cmd,0x5000,A(0xfd11));++draws;
}
template<class Publish>void run(unsigned player,A actor,A camera,A laser,Publish publish){
 const auto original_api=fps::api;const auto previous_gait=gait_runtime.backend;Storage storage;const auto actor_backup=get<std::array<std::uint8_t,0x4200>>(actor,0);
 auto remember=[&](unsigned offset){return get<A>(main_base,offset);};
 const auto render_manager=remember(0x26a96a0),old_stage=remember(0x1cf7a40),old_shader=remember(0x26a9af8);
 const auto old_core=remember(0x26aa270),old_jobs=remember(0x26a8ba8);
 const auto core=storage.make(0x1850+3*0x67610),jobs=storage.make(0x58500);
 put(main_base,0x26aa270,core);put(main_base,0x26a8ba8,jobs);put(jobs,0xa4,3u);put(core,0,main_base+0x1aab7c0);
 const auto manager=remember(0x26a8550),old_skin=remember(0x26a9998);
 const auto skin=storage.make(0x300),mapped=storage.make(0x4000*2),previous_map=storage.make(0x4000*2);
 put(main_base,0x26a9998,skin);put(skin,0x2c8,mapped);put(skin,0x2d0,previous_map);put(skin,0x2d8,0x4000u);
 for(unsigned j=0;j<2;++j){put(skin,0x1c8+j*4,0xffffu);put(skin,0xa0+j*8,storage.make(0x20));}
 A renderer=storage.make(0x106f700),stage=storage.make(0x2b000),shaders=storage.make(0x400);
 put(main_base,0x26a96a0,renderer);put(main_base,0x1cf7a40,stage);put(main_base,0x26a9af8,shaders);
 put(stage,0x2c,0);put(stage,0x2af00,77u);
 const A raw=storage.make(8*16),hashes=storage.make(16*16),mfx=storage.make(0x200);
 put(shaders,0x38,raw);put(shaders,0x40,hashes);put(shaders,0x58,15u);put(hashes,16*3,0x14d40u);
 put(raw,8*3,mfx);put(shaders,0x60+3*16,storage.make(64));put(mfx,0x10,9u);put(mfx,0x28,std::uint16_t(12));put(mfx,0x2a,std::uint16_t(28));
 const unsigned layout[]{0x1940,0x1800940,0x2001a40,0x2c00a40,0x3002240,0x4002200,0x5001080,0x6041080,0x5001080,0x5001080,0x5001080,0x5001080};
 const char* semantics[]{"Position","Weight","Normal","Occlusion","Tangent","Joint","TexCoord","Weight","UV_Primary","UV_Secondary","UV_Unique","UV_Extend"};
 auto string=[&](const char* name){const auto ptr=storage.make(32);std::memcpy(reinterpret_cast<void*>(ptr),name,std::strlen(name)+1);return ptr;};
 put(mfx,0,string("IASkinTB4wt"));
 const auto compiled=get<A>(shaders,0x60+3*16);put(compiled,0x28,mfx+0x38);put(compiled,0x30,12u);put(compiled,0x34,28u);
 for(unsigned i=0;i<12;++i){put(mfx,0x38+i*16,string(semantics[i]));put(mfx,0x40+i*16,layout[i]);}
 auto buffer=[&](A table,unsigned bytes){const auto obj=storage.make(0x78),data=storage.make(bytes);put(obj,0,main_base+table);put(obj,0x18,bytes);put(obj,0x20,data);put(obj,0x30,data+0x200);return obj;};
 item=storage.make(64);weapon=storage.make(0x2900);body=actor;put(item,8,0x100u);put(item,0x30,weapon);
 put(weapon,0x48,actor);put(weapon,0x1a10,actor);put(weapon,0x50,8u);auto animated_grip=identity();animated_grip.m[3][0]=7;put(weapon,0x90,animated_grip);
 put(actor,0x3638,8u);put(actor,0x363c,9u);
 put(main_base,0x1cf9de0+0x90,Vec{1,1,1});put(main_base,0x1cf9de0+0xa0,Vec{1,1,1});
 auto model=[&](A unit,bool local){
  const unsigned n=local?(player?147:130):13,meshes=local?(player?188:168):1;
  const auto table=storage.make(0x130),rmodel=storage.make(0x2b0),records=storage.make(n*24),inverse=storage.make(n*64),bones=storage.make(n*0xc0);
  const auto primitives=storage.make(meshes*56),env=storage.make(meshes*144),materials=storage.make(16),material=storage.make(0x160);
  const auto vertex=buffer(0x1cc4940,12*28),indices=buffer(0x1cc4420,12*2);
  const auto ib=get<A>(indices,0x20),vb=get<A>(vertex,0x20);
  // Four native visible rows contribute one elbow or hand triangle per side.
  // Most rows are torso, and adjacent native layers include an unused layout.
  const unsigned groups[]{8,4,10,11};
  for(unsigned i=0;i<12;++i){put(ib,2*i,std::uint16_t(i));put(vb,i*28+6,std::int16_t(32767));put(vb,i*28+16,std::uint8_t(groups[i/3]));}
  for(unsigned i=0;i<meshes;++i){
   const auto a=primitives+i*56;put(a,0,std::uint16_t(0xffff));put(a,2,std::uint16_t(12));put(a,4,1u<<24);
   put(a,8,std::uint16_t(1));put(a,10,std::uint8_t(28));put(a,11,std::uint8_t(4));put(a,20,0x14d40003u);put(a,28,3u);
   put(a,37,std::uint8_t(1));put(a,48,env+i*144);put(env,i*144,6u);
  }
  for(unsigned i=0;i<4&&local;++i)for(unsigned lod=0;lod<3;++lod){
   const unsigned j=20+i*13+lod;put(env,j*144,groups[i]);put(primitives+j*56,24,3*i);put(primitives+j*56,4,(1u<<lod)<<24);
  }
  if(local){put(env,144,8u);put(primitives+56,0,std::uint16_t(0x1020));
   put(env,2*144,8u);put(primitives+2*56,4,8u<<24);put(env,3*144,8u);put(primitives+3*56,20,0xaaa00003u);}
  put(unit,0,table);put(table,0x100,main_base+re5::profile::offset<0xdc1990>());put(table,0x108,main_base+re5::profile::offset<0xdc11b0>());
  put(table,0x118,main_base+re5::profile::offset<0xc1ff0>());put(table,0x120,main_base+re5::profile::offset<0xc2000>());
  const auto binds=storage.make(n*64);for(unsigned i=0;i<n;++i)put(binds,i*64,identity());put(rmodel,0x80,binds);
  put(unit,0x118,rmodel);put(unit,0x128,materials);put(unit,0x130,1u);put(unit,0x8c0,n);put(unit,0x8c8,bones);put(unit,0x8d0,rmodel+0x160);put(unit,0x155c,((n+11)/12<<24)|(local?0u:1u));
  put(rmodel,0x70,records);put(rmodel,0x78,n);put(rmodel,0x88,inverse);put(rmodel,0x90,primitives);put(rmodel,0x98,meshes);put(rmodel,0xa0,env);put(rmodel,0xc0,env+meshes*144);put(rmodel,0xac,1u);
  put(rmodel,0xd0,indices);put(rmodel,0xd8,vertex);put(materials,0,material);
  // The authored standard materials on the default player meshes have ordinary
  // shader parameters and four disabled optional technique slots.
  for(unsigned i=0;i<4;++i)put(material,0x70+i*8,0xffffu);
  const auto param=storage.make(24),order=storage.make(4);
  put(material,0x140,1.f);put(material,0x50,param);put(material,0x1c,1u);put(material,0xb8,order);put(material,0xd4,1u);
  put(param,0,(3u<<20)|1u);put(param,8,storage.make(64));
  std::memset(reinterpret_cast<void*>(rmodel+0x160),255,256);
  for(unsigned i=0;i<n;++i){put(inverse,i*64,identity());put(bones,i*0xc0+0x20,identity());put(records,i*24,std::uint8_t(i));put(records,i*24+1,std::uint8_t(i==0?255:0));put(records,i*24+2,std::uint8_t(i));put(rmodel,0x160+i,std::uint8_t(i));}
  if(local){
   put(unit,0x144,1u);put(unit,0x138,std::uint64_t(1)<<41); // native group 0 and LOD0
   source_vertices=vertex;source_indices=indices;for(auto logical:{56u,57u})put(bones,logical*0xc0+0x50,Vec{0,170,0});
   const std::uint8_t ids[]{0,5,10,4,8,1,2,6,7,11,12,13,9,14,3};const std::uint8_t parents[]{255,6,6,14,8,0,5,1,7,2,9,10,4,11,6};
   for(unsigned j=0;j<std::size(ids);++j){put(records,j*24,ids[j]);put(records,j*24+1,parents[j]);put(rmodel,0x160+ids[j],std::uint8_t(j));put(bones,j*0xc0+0xa3,ids[j]);}
   for(const auto& pair:{std::pair<unsigned,unsigned>{1,2},{7,9},{8,10},{4,11},{12,13},{63,65}}){
    put(records,pair.first*24+2,std::uint8_t(pair.second));put(records,pair.second*24+2,std::uint8_t(pair.first));}
   put(records,63*24+1,std::uint8_t(7));put(records,65*24+1,std::uint8_t(9));
   put(bones,3*0xc0+0x50,Vec{0,170,0});
  }else{
   put(rmodel,0x160+100,std::uint8_t(1));const auto actual=re5::profile::selected_build==re5::profile::Build::Legacy?0x7e8ee0u:0x7e9260u;
   const A desc=main_base+0x1d780f0;const unsigned page_delta=unsigned(((desc&~A(4095))-((main_base+actual)&~A(4095)))>>12);
   put(main_base,actual,std::array<unsigned,3>{0x90000000u|((page_delta&3)<<29)|((page_delta>>2)<<5),0x91000000u|(unsigned(desc&4095)<<10),0xd65f03c0u});
   put(table,0x28,main_base+actual);put(main_base,0x1d780f0+0x34,0u);put(main_base,0x1d0f6b0+0x94,2u);
  }
  return rmodel;
 };
 body_model=model(actor,true);gun_model=model(weapon,false);
 const auto motion=storage.make(0x80),bank=storage.make(8+64*8),ready=storage.make(0x60),channels=storage.make(2*0x30);
 put(actor,0x15d0,motion);put(weapon,0x15b0,motion);put(weapon,0x15b8,motion);put(actor,0x2700,std::uint8_t(player));put(actor,0x2701,std::uint8_t(0));
 put(motion,0x70,bank);put(bank,6,std::uint16_t(64));put(bank,8+26*8,ready);put(ready,0,channels);put(ready,8,2u);put(ready,12,2u);
 put(channels,0,(8u<<24)|2u);put(channels,4,1.f);put(channels,0x18,re5::GaitValue{0,0,0,1});
 put(channels,0x30,(0u<<24)|(1u<<8)|1u);put(channels,0x34,1.f);put(channels,0x48,re5::GaitValue{19,0,0,0});
 gait_runtime.backend.init=[](void*,void* cursor,A track){std::memcpy(cursor,&track,8);return true;};
 gait_runtime.backend.sample=[](void*,void* cursor,float frame,re5::GaitValue& v){A tr=0;std::memcpy(&tr,cursor,8);assert(frame==0);v=get<re5::GaitValue>(tr,0x18);return true;};
 auto displaced=identity();displaced.m[3][0]=19;put(get<A>(weapon,0x8c8),0xc0+0x20,displaced);

 const auto neck=storage.make(0x180);put(actor,0x2570,neck);put(neck,0x30,actor);put(neck,0x100,std::uint16_t(56));put(neck,0x130,std::uint16_t(57));
 const auto action=storage.make(0x40);put(actor,0x1b60,action);put(action,0x30,actor);
 for(unsigned offset:{0x1a71u,0x1b4cu,0x1ab0u,0x3ad8u})put(actor,offset,std::uint8_t(0));
 put(actor,8,std::uint16_t(0x201));put(camera+0xdb0,0x130,actor);put(camera+0xdb0,0x197,std::uint8_t(0));put(camera,0x2ec1,std::uint8_t(0));put(camera,0x344,0.f);
 put(camera,0x198,camera+0xdb0);put(camera,0xda0,camera+0xdb0);put(camera,0x130,actor);put(manager,0x48+player*0x200,camera);put(manager,0x60+player*0x200,std::uint8_t(1));
 command=storage.make(0x61000);const auto defs=storage.make(0x800*8),defa=storage.make(64),defb=storage.make(64),payload=storage.make(0x200);
 put(command,8,0x800u);put(command,0x5000,A(0x5a33));put(command,0x10,defs);put(defs,3*8,mfx);put(defs,0xb78,defa);put(defs,0xb60,defb);put(defa,0x28,24u);put(defb,0x28,108u);put(command,0x19f0,payload);put(defa,0x38,storage.make(96));put(defb,0x38,storage.make(432));
 put(command,0x60df8,1u);const auto tag=(std::uint64_t(1)<<48)|(std::uint64_t(player)<<32);put(command,0x210,tag);
 current_rect=player?re5::Viewport{0,360,1280,720}:re5::Viewport{0,0,1280,360};put(command,0x144,current_rect);
 saved_projection={};saved_projection.m[0][0]=.5f;saved_projection.m[1][1]=2;saved_projection.m[2][2]=-1.001f;saved_projection.m[2][3]=-1;saved_projection.m[3][2]=-1;
 current_distance=2000;put(payload,0x5c,current_distance);
 arena=storage.make(0x200000);ring_object=buffer(0x1cc4420,0x40000);ring=get<A>(ring_object,0x20);put(renderer,0x106f670,ring);
 for(unsigned i=0;i<3;++i){put(renderer,0x106f650+8*i,ring_object);put(renderer,0x6f5f8+8*i,arena);}
 put(renderer,0x6f614,0x200000u);put(renderer,0x106f67c,0x20000u);
 auto index_limit=[&](bool low){put(renderer,0x106f67c,low?get<unsigned>(renderer,0x106f684)+10u:0x20000u);};
 fps::api={[](A,A){++prepares;},[](A,A){return 0x243u;},draw,setview,[](void*,A){return item;},
  [](A c,unsigned full){if(full){assert(!scopes);saved_view=current_view;const auto* start=reinterpret_cast<const std::uint8_t*>(c+0x118);
    saved_state.assign(start,start+0x218+get<unsigned>(c,8)*16);}++scopes;},
  [](A c,unsigned full){assert(scopes);--scopes;if(full){assert(!scopes);std::memcpy(reinterpret_cast<void*>(c+0x118),saved_state.data(),saved_state.size());current_view=saved_view;}}};
 fps::api.euler=[](void* dst,const float* angles){assert(angles[0]==0&&angles[1]==0&&angles[2]==0);const re5::GaitValue q{0,0,0,1};
  std::memcpy(static_cast<std::uint8_t*>(dst)+0x70,&q,sizeof(q));};
 re5::Settings settings;assert(controls_snapshot.read(settings));auto original_settings=settings;
 settings.players[player].reticle=re4::ReticleStyle::Dot;settings.players[player].first_person=true;settings.players[player].free_camera=false;assert(controls_snapshot.publish(settings));
 used=index_used=sets=draws=prepares=scopes=0;points.clear();queued.clear();following_draws=0;original_payload=payload;
 std::vector<std::uint8_t> outer_state;M displayed{};
 observe_world=[](void*,void* cmd){const auto c=reinterpret_cast<A>(cmd);
  assert(get<A>(c,0x19f0)&&get<A>(c,0x5000)==0x5a33);++following_draws;};
 exl::hook::InlineFloatCtx regs{};
 auto scene=[&](bool begin){re4::set_saved_x(&regs,0,core);re4::set_saved_x(&regs,21,command);re4::set_saved_x(&regs,22,manager);re4::set_saved_x(&regs,23,player);re4::set_saved_x(&regs,24,manager+0x200*player);re4::set_saved_x(&regs,25,manager+0x200*player+0x40);
  auto* state=reinterpret_cast<std::uint8_t*>(command+0x118);
  if(begin)outer_state.assign(state,state+0x218+16*get<unsigned>(command,8));
  camera_test::actor_phase((begin?0x104476c:0x1044774)-(re5::profile::selected_build==re5::profile::Build::Legacy?0x160:0),&regs);
  if(begin)displayed=get<M>(get<A>(command,0x19f0),0x70);
  else {std::memcpy(state,outer_state.data(),outer_state.size());current_view=get<M>(get<A>(command,0x19f0),0x70);}
 };
 Vec hit{100,170,-750},ray_origin{0,150,-20},look_direction{0,0,-1};float actor_heading=0;
 auto sample=[&](unsigned native_action,float rx=0,float ry=0,float move=0,bool reset=false){
  re4::set_saved_x(&regs,19,camera);Re5CameraPoseRestore::Callback(&regs);
  publish({0,0,0},actor_heading,native_action,reset,rx,ry,move);put(actor,0x3728,laser);put(laser,0,main_base+re5::profile::offset<0x1b735e0>());put(laser,0x374,unsigned(player_runtime[player].frame.player.actor_slot));put(laser,0x274,std::uint8_t(1));put(laser,0x378,std::uint8_t(0));put(laser,0x280,ray_origin);put(laser,0x290,hit);
  re4::set_saved_x(&regs,19,actor);re4::set_saved_x(&regs,21,laser);Re5RayCapture::Callback(&regs);
  const Vec native_eye{0,170,50};Vec target{};for(unsigned i=0;i<3;++i)target[i]=native_eye[i]+550*look_direction[i];
  put(camera,0x60,native_eye);put(camera,0x70,Vec{0,1,0});put(camera,0x80,target);
  re4::set_saved_x(&regs,19,camera);camera_test::actor_phase(offset(0x2406cc),&regs);
  auto eye=get<Vec>(camera,0x60),f=unit(sub(get<Vec>(camera,0x80),eye)),r=unit(cross(f,{0,1,0})),u=cross(r,f);
  current_view=identity();for(unsigned i=0;i<3;++i){current_view.m[i][0]=r[i];current_view.m[i][1]=u[i];current_view.m[i][2]=-f[i];}
  for(unsigned k=0;k<3;++k){current_view.m[3][k]=0;for(unsigned i=0;i<3;++i)current_view.m[3][k]-=eye[i]*current_view.m[i][k];}
  write_camera_matrices(payload,current_view,saved_projection);put(renderer,0x67934,get<unsigned>(renderer,0x67934)+1);
 };
 auto native_handoff=[&](unsigned action){
  sample(action);assert((get<Vec>(camera,0x60)==Vec{0,170,50})&&(get<Vec>(camera,0x80)==Vec{0,170,-500}));
  const auto count=draws;scene(true);assert(get<A>(command,0x19f0)==payload&&draws==count);scene(false);};
 put(camera,0x344,1.f);native_handoff(1);put(camera,0x344,0.f);
 for(const auto& pair:{std::pair<A,unsigned>{camera,0x2ec1},{camera+0xdb0,0x197},{actor,0x1a71},{actor,0x1b4c},{actor,0x1ab0}}){
  put(pair.first,pair.second,std::uint8_t(1));native_handoff(1);put(pair.first,pair.second,std::uint8_t(0));}
 first_person_verified=false;native_handoff(1);first_person_verified=true;
 const auto material_list=get<A>(weapon,0x128),instance=get<A>(material_list,0);
 put(instance,0x70,0u);native_handoff(1);put(instance,0x70,0xffffu);
 index_limit(true);native_handoff(1);index_limit(false);
 sample(1);assert((get<Vec>(camera,0x60)==Vec{0,170,50}));
 fps::Pass pass;assert(fps::identify(command,manager,player,pass));
 fps::CameraSample accepted;assert(fps::awaiting(pass,accepted));fps::Camera optics;assert(fps::camera(command,optics));assert(fps::camera_synced(accepted,optics));
 const auto before_view=current_view;scene(true);scene(false);assert(draws==2&&sets==2&&get<A>(command,0x5000)==0x5a33&&prepares==2&&points.size()==1&&!std::memcmp(&current_view,&before_view,sizeof(M)));
 fps_mesh::Resource local{},held{};assert(fps_mesh::resource(actor,local,command));assert(fps_mesh::resource(weapon,held,command));
 fps_mesh::Subset checked{};assert(fps_mesh::build(local,shaders,queued.back().camera,{},checked));fps::Bore reference;A desc=0;assert(fps::descriptor(held.table,desc));
 unsigned joint=255;M joint_bind{};assert(fps::bind(held,100,joint_bind,joint));assert(fps::bind(local,8,joint_bind,joint));
 assert(fps::affine(get<M>(pass.weapon,0x90)));assert(fps::affine(get<M>(pass.actor,0xd0)));assert(fps::bore(pass,local,held,reference));
 assert(std::fabs(points.back().x-1024)<.02f&&std::fabs(points.back().y-(current_rect.top+306))<.02f);
 const auto native_reads=sets;scene(true);assert(draws==2&&sets==native_reads&&get<A>(command,0x19f0)!=payload);scene(false);
 // A second visit may reuse only the exact submitted descriptors and indices.
 // All changes below retain the four anatomical witnesses and native LOD.
 const auto repeat_rows=get<A>(body_model,0x90),repeat_indices=get<A>(source_indices,0x20);
 auto repeat_handoff=[&](){
  const auto rendered=draws,view_sets=sets;
  scene(true);assert(get<A>(command,0x19f0)==payload&&draws==rendered&&sets==view_sets);scene(false);
 };
 auto original_pair=[&](){
  const auto rendered=draws;sample(1);scene(true);assert(draws==rendered+2);scene(false);
 };
 put(repeat_rows+56,0,std::uint16_t(0xffff));repeat_handoff();put(repeat_rows+56,0,std::uint16_t(0x1020));
 original_pair();
 put(repeat_rows+20*56,0,std::uint16_t(0xfffd));repeat_handoff();put(repeat_rows+20*56,0,std::uint16_t(0xffff));
 original_pair();
 put(repeat_indices,0,std::uint16_t(1));put(repeat_indices,2,std::uint16_t(0));repeat_handoff();
 put(repeat_indices,0,std::uint16_t(0));put(repeat_indices,2,std::uint16_t(1));

 // Stock WP02 has two logical-zero entries and model-index path 5 -> 1 -> 0.
 // Its skin palette normalizes positions. Only the authored local matrices are
 // in the same model space as the animated weapon locator used by the draw.
 {
  const auto joints=get<A>(gun_model,0x70),local=get<A>(gun_model,0x80),skin_bind=get<A>(gun_model,0x88),live=get<A>(weapon,0x8c8);
  const auto saved_records=get<std::array<std::uint8_t,13*24>>(joints,0);const auto saved_map=get<std::array<std::uint8_t,256>>(gun_model,0x160);
  const std::uint8_t logical[]{0,0,2,3,101,100,103,4,5,1,102,7,6},parent[]{255,0,1,1,1,1,5,1,7,1,1,1,1};
  for(unsigned j=0;j<13;++j){put(joints,j*24,logical[j]);put(joints,j*24+1,parent[j]);put(gun_model,0x160+logical[j],std::uint8_t(j));}
  auto authored=identity(),compressed=identity();
  const Vec locator{-27.46375846862793f,-2.493062973022461f,3.66866397857666f};
  const Vec offset{-3.280855178833008f,-2.093459129333496f,-10.530241012573242f};
  for(unsigned i=0;i<3;++i){authored.m[3][i]=locator[i];compressed.m[i][i]=41.33935546875f;compressed.m[3][i]=offset[i];}
  put(local,5*64,authored);put(skin_bind,5*64,compressed);
  authored.m[3][0]+=19;put(live,5*0xc0+0x20,authored);
  constexpr char wp02_name[]=R"(pawn\wp\wp02\model\wp0200)";
  std::array<char,sizeof(wp02_name)> name{};std::memcpy(name.data(),wp02_name,sizeof(wp02_name));
  const auto saved_name=get<decltype(name)>(gun_model,0xc);put(gun_model,0xc,name);
  const auto prior_getter=get<A>(held.table,0x28);const auto fn=main_base+(re5::profile::selected_build==re5::profile::Build::Legacy?0x826e90u:0x827210u);
  const auto old_code=get<std::array<unsigned,3>>(fn,0);const auto desc=main_base+0x1d78498;
  const unsigned pages=unsigned(((desc&~A(4095))-(fn&~A(4095)))>>12);
  put(fn,0,std::array<unsigned,3>{0x90000000u|((pages&3)<<29)|((pages>>2)<<5),0x91000000u|(unsigned(desc&4095)<<10),0xd65f03c0u});
  put(held.table,0x28,fn);put(desc,0x20,main_base+0x1d780f0);

  const Vec flash{-31.035072326660156f,-2.493062973022461f,8.803924560546875f};
  const Vec grip_bottom{-10.288779742302928f,-3.1205248778713384f,-6.861577033996582f};
  M flash_bind=identity();for(unsigned i=0;i<3;++i)flash_bind.m[3][i]=flash[i];
  put(local,4*64,flash_bind);put(joints,4*24+2,std::uint8_t(255));put(joints,5*24+2,std::uint8_t(255));
  auto project_world=[&](Vec world){
   const float xyz[]{world[0],world[1],world[2]};re5::ScreenPoint out{};
   assert(re5::project(queued.back().camera,saved_projection,xyz,current_rect,out));return out;
  };
  auto ready_world=[](Vec v){v[0]+=19;return v;};
  auto visible_flash=ready_world(flash);auto visible_grip=ready_world(grip_bottom);
  auto centered=[&](re5::ScreenPoint p){return std::fabs(p.x-640.f)<.03f&&std::fabs(p.y-(current_rect.top+180.f))<.03f;};
  flash_bind.m[3][0]+=19;put(live,4*0xc0+0x20,flash_bind);
  look_direction={-1,0,0};put(main_base,0x1d0f6b0+0x94,0u);
  sample(0x1f);scene(true);scene(false);
  assert(std::fabs(points.back().x-1024.f)<.03f&&std::fabs(points.back().y-(current_rect.top+306.f))<.03f);
  re5::fps_fx::View wp02_fx{};
  for(unsigned n=0;n<14;++n){sample(0x1c);scene(true);assert(fps_fx_view(command,wp02_fx));scene(false);}
  assert(centered(project_world(visible_flash)));
  const auto lower=project_world(visible_grip);
  assert(lower.y>current_rect.top+240.f&&std::fabs(lower.x-640.f)<15.f);
  auto front=visible_flash;front[0]-=750;assert(centered(project_world(front)));
  float emitted[]{visible_flash[0],visible_flash[1],visible_flash[2]};re5::ScreenPoint fx_pixel{};
  assert(re5::fps_fx::displace(emitted,wp02_fx.world_d)&&re5::project(displayed,saved_projection,emitted,current_rect,fx_pixel)&&centered(fx_pixel));
  // A live native recoil still moves the submitted muzzle and its forward line.
  const auto aim_view=queued.back().camera;M recoiled=flash_bind;recoiled.m[0][0]=std::cos(.08f);recoiled.m[0][2]=std::sin(.08f);
  recoiled.m[2][0]=-recoiled.m[0][2];recoiled.m[2][2]=recoiled.m[0][0];recoiled.m[3][2]+=2;
  put(live,4*0xc0+0x20,recoiled);sample(0x1e);scene(true);scene(false);
  auto recoil_origin=visible_flash;recoil_origin[2]+=2;
  auto recoil_front=recoil_origin;for(unsigned k=0;k<3;++k)recoil_front[k]-=750*recoiled.m[0][k];
  assert(!std::memcmp(&aim_view,&queued.back().camera,sizeof(M))&&!centered(project_world(recoil_origin))&&!centered(project_world(recoil_front)));
  assert(rays[player].endpoint[0]==hit[0]&&rays[player].endpoint[1]==hit[1]&&rays[player].endpoint[2]==hit[2]);
  put(live,4*0xc0+0x20,flash_bind);
  // A walking pose moves the held gun in world space. The resting
  // first-person placement should stay at the same point on screen.
  sample(0x1f);scene(true);scene(false);
  const auto laser_world=get<M>(live,5*0xc0+0x20);
  auto gait_pose=laser_world;gait_pose.m[3][1]+=5;gait_pose.m[3][2]+=9;
  put(live,5*0xc0+0x20,gait_pose);
  sample(2,0,0,.8f);scene(true);scene(false);
  const auto held_pixel=project_world({gait_pose.m[3][0],gait_pose.m[3][1],gait_pose.m[3][2]});
  assert(std::fabs(held_pixel.x-1024.f)<.03f&&std::fabs(held_pixel.y-(current_rect.top+306.f))<.03f);
  // The same movement offset must not push a settled pistol away from aim.
  const Vec displaced_tip{visible_flash[0],visible_flash[1]+5,visible_flash[2]+9};
  for(unsigned i=0;i<14;++i){sample(0x1c,0,0,.8f);scene(true);scene(false);}
  assert(centered(project_world(displaced_tip)));
  put(live,5*0xc0+0x20,laser_world);
  sample(0x1f);scene(true);scene(false);
  assert(std::fabs(points.back().x-1024.f)<.03f&&std::fabs(points.back().y-(current_rect.top+306.f))<.03f);
  // The same rig under a different resource name retains its existing baseline.
  name[11]='3';put(gun_model,0xc,name);
  for(unsigned n=0;n<14;++n){sample(0x1c);scene(true);scene(false);}
  assert(centered(points.back())&&!centered(project_world(visible_flash)));
  name[11]=wp02_name[11];put(gun_model,0xc,name);
  look_direction={0,0,-1};put(main_base,0x1d0f6b0+0x94,2u);native_handoff(1);
  put(main_base,0x1d0f6b0+0x94,0u);put(gun_model,0x160+101,std::uint8_t(255));native_handoff(1);put(gun_model,0x160+101,std::uint8_t(4));
  auto bad_flash=flash_bind;bad_flash.m[3][2]=locator[2];put(local,4*64,bad_flash);native_handoff(1);
  put(main_base,0x1d0f6b0+0x94,2u);put(local,4*64,identity());put(gun_model,0xc,saved_name);put(held.table,0x28,prior_getter);put(fn,0,old_code);
  put(joints,1*24+1,std::uint8_t(5));native_handoff(1);
  put(joints,1*24+1,std::uint8_t(42));native_handoff(1);
  put(joints,24+1,std::uint8_t(0));auto invalid=get<M>(local,5*64);invalid.m[3][1]=std::numeric_limits<float>::quiet_NaN();
  put(local,5*64,invalid);native_handoff(1);put(local,5*64+48,locator);
  const auto map_copy=storage.make(256);put(map_copy,0,get<std::array<std::uint8_t,256>>(gun_model,0x160));put(map_copy,100,std::uint8_t(6));
  put(weapon,0x8d0,map_copy);native_handoff(1);put(weapon,0x8d0,gun_model+0x160);

  // A rotated physical parent rotates its child's local translation.
  M parent_bind=identity();parent_bind.m[0][0]=0;parent_bind.m[0][2]=-1;parent_bind.m[2][0]=1;parent_bind.m[2][2]=0;
  parent_bind.m[3][1]=4;put(local,64,parent_bind);put(joints,24+1,std::uint8_t(0));
  unsigned selected=255;M reference{};assert(fps::bind(held,100,reference,selected)&&selected==5);
  assert(std::fabs(reference.m[3][0]-locator[2])<.001f&&std::fabs(reference.m[3][1]-(locator[1]+4))<.001f&&std::fabs(reference.m[3][2]+locator[0])<.001f);
  put(local,64,identity());put(local,5*64,identity());put(skin_bind,5*64,identity());
  put(joints,0,saved_records);put(gun_model,0x160,saved_map);
 }

 // This shotgun's visible muzzle and laser are almost level. Its model
 // uses +Z as up and its muzzle is farther forward than the pistol's.
 {
  const auto joints=get<A>(gun_model,0x70),local=get<A>(gun_model,0x80),live=get<A>(weapon,0x8c8);
  const auto old_records=get<std::array<std::uint8_t,8*24>>(joints,0);
  const auto old_map=get<std::array<std::uint8_t,256>>(gun_model,0x160);
  const auto old_locals=get<std::array<M,8>>(local,0);
  const auto old_laser=get<M>(live,4*0xc0+0x20),old_muzzle=get<M>(live,7*0xc0+0x20);
  const auto old_name=get<std::array<char,64>>(gun_model,0xc);
  const auto old_getter=get<A>(held.table,0x28);
  const auto old_palette=get<unsigned>(weapon,0x155c);
  const auto old_item=get<unsigned>(item,8);
  const unsigned old_count=get<unsigned>(gun_model,0x78);
  const unsigned pc=re5::profile::selected_build==re5::profile::Build::Legacy?0x826cd0:0x827050;
  const A desc=main_base+0x1d78508;
  const auto old_code=get<std::array<unsigned,3>>(main_base,pc);
  const unsigned pages=unsigned(((desc&~A(4095))-((main_base+pc)&~A(4095)))>>12);
  put(main_base,pc,std::array<unsigned,3>{0x90000000u|((pages&3)<<29)|((pages>>2)<<5),0x91000000u|(unsigned(desc&4095)<<10),0xd65f03c0u});
  put(held.table,0x28,main_base+pc);put(desc,0x20,main_base+0x1d780f0);
  std::array<char,64> name{};constexpr char pathname[]=R"(pawn\wp\wp04\model\wp0400)";
  std::memcpy(name.data(),pathname,sizeof(pathname));put(gun_model,0xc,name);
  put(gun_model,0x78,8u);put(weapon,0x8c0,8u);put(weapon,0x155c,(1u<<24)|1u);
  const std::uint8_t logical[]{0,0,1,2,100,103,102,101},parent[]{255,0,1,1,1,4,1,1};
  for(unsigned j=0;j<8;++j){
   put(joints,j*24,std::array<std::uint8_t,3>{logical[j],parent[j],std::uint8_t(j<2?j:255)});
   put(gun_model,0x160+logical[j],std::uint8_t(j));
  }
  auto place=[&](unsigned joint,Vec v){
   M pose=identity();for(unsigned i=0;i<3;++i)pose.m[3][i]=v[i];put(local,joint*64,pose);
   pose.m[3][0]+=19;put(live,joint*0xc0+0x20,pose);
  };
  const Vec laser{-32.7292328f,2.0401781f,11.7888689f},muzzle{-82.4544907f,-2.3756740f,11.8017569f};
  place(4,laser);place(7,muzzle);
  const unsigned selector_offset=0x1d0f6b0+4*0x140+0x94;
  const auto previous_selector=get<unsigned>(main_base,selector_offset);
  put(main_base,selector_offset,0u);put(item,8,0x104u);look_direction={-1,0,0};
  for(unsigned i=0;i<14;++i){
   sample(0x1c);const auto before=draws;scene(true);assert(draws==before+2);scene(false);
  }
  auto projected=[&](Vec p){
   const float world[]{p[0]+19,p[1],p[2]};re5::ScreenPoint pixel{};
   assert(re5::project(queued.back().camera,saved_projection,world,current_rect,pixel));return pixel;
  };
  const auto tip=projected(muzzle);
  assert(std::fabs(tip.x-640.f)<.03f&&std::fabs(tip.y-current_rect.top-180.f)<.03f);
  const auto stock=projected(Vec{-4,-2.38f,0.f});
  assert(stock.y>tip.y&&std::fabs(stock.x-tip.x)<.1f);
  sample(0x1f);scene(true);scene(false);
  assert(std::fabs(points.back().x-1024.f)<.03f);
  look_direction={0,0,-1};
  put(item,8,old_item);put(main_base,selector_offset,previous_selector);
  put(weapon,0x155c,old_palette);put(weapon,0x8c0,old_count);put(gun_model,0x78,old_count);
  put(main_base,pc,old_code);put(held.table,0x28,old_getter);put(gun_model,0xc,old_name);
  put(joints,0,old_records);put(gun_model,0x160,old_map);put(local,0,old_locals);
  put(live,4*0xc0+0x20,old_laser);put(live,7*0xc0+0x20,old_muzzle);
 }
 // The base constructor's transient table shares the scene virtual. Only the
 // completed concrete singleton owns this identified scene/worker lifetime.
 for(const A wrong_table:{main_base+0x1cd4560,main_base+0x1aab7c8}){
  put(core,0,wrong_table);native_handoff(1);
 }
 put(core,0,main_base+0x1aab7c0);
 const auto arm_rows=get<A>(body_model,0x90),hand_row=arm_rows+59*56,arm_env=get<A>(body_model,0xa0);
 const auto joint_records=get<A>(body_model,0x70),local_binds=get<A>(body_model,0x80);
 auto anatomy_handoff=[&](){
  const auto frame_used=get<unsigned>(renderer,0x6f610),ring_used=get<unsigned>(renderer,0x106f684);
  native_handoff(1);assert(get<unsigned>(renderer,0x6f610)==frame_used&&get<unsigned>(renderer,0x106f684)==ring_used);
 };
 put(hand_row,8,std::uint16_t(0));anatomy_handoff();put(hand_row,8,std::uint16_t(1));
 put(hand_row,4,(1u<<24)|1u);anatomy_handoff();put(hand_row,4,1u<<24);
 put(hand_row,20,0xaaa00003u);anatomy_handoff();put(hand_row,20,0x14d40003u);
 put(hand_row,0,std::uint16_t(0x1020));anatomy_handoff();put(hand_row,0,std::uint16_t(0xffff));
 put(get<A>(source_vertices,0x20),11*28+16,std::uint8_t(3));anatomy_handoff();put(get<A>(source_vertices,0x20),11*28+16,std::uint8_t(11));
 put(joint_records,17*24+1,std::uint8_t(17));anatomy_handoff();put(joint_records,17*24+1,std::uint8_t(0));
 put(joint_records,1*24+2,std::uint8_t(1));anatomy_handoff();put(joint_records,1*24+2,std::uint8_t(2));
 put(local_binds,63*64+48,1.f);anatomy_handoff();put(local_binds,63*64+48,0.f);
 const auto end_envelopes=get<A>(body_model,0xc0);
 put(body_model,0xc0,end_envelopes-144);anatomy_handoff();put(body_model,0xc0,end_envelopes);
 for(unsigned j=90;j<=93;++j)put(arm_env,j*144,8u);
 anatomy_handoff();for(unsigned j=90;j<=93;++j)put(arm_env,j*144,6u);
 auto material_draw=[&](){
  const auto before=draws;sample(1);scene(true);assert(draws==before+2&&get<A>(command,0x19f0)!=payload);scene(false);
 };
 for(unsigned lod:{2u,4u}){
  put(actor,0x138,std::uint64_t(lod)<<41);expected_lod=lod;material_draw();
 }
 put(actor,0x138,std::uint64_t(15)<<41);
 for(unsigned lod:{1u,2u,4u}){
  put(actor,0x190,lod==4?-1.f:1000000.f);put(actor,0x194,lod==1?1000000.f:-1.f);expected_lod=lod;material_draw();
 }
 // Exercise the native, noncontracted distance rounding in an installed scene.
 // Scaling by a power of two keeps the original rounding difference exact.
 {
  const Vec delta{0x1.74e892p+3f*64,0x1.bfc3f4p+0f*64,0x1.028e8cp+4f*64};
  const auto presentation=get<M>(queued.back().matrices,0xb0);
  std::array<float,4> bounds{};
  for(unsigned i=0;i<3;++i){
   const float eye=presentation.m[3][i];
   bounds[i]=eye+delta[i];
   if(bounds[i]-eye!=delta[i])bounds[i]=eye-delta[i];
   assert(std::fabs(bounds[i]-eye)==delta[i]);
  }
  const auto original_bounds=get<std::array<float,4>>(actor,0x4d0);put(actor,0x4d0,bounds);
  put(actor,0x190,1279.f);put(actor,0x194,0.f);expected_lod=4;material_draw();put(actor,0x4d0,original_bounds);
 }
 put(actor,0x138,std::uint64_t(1)<<41);expected_lod=1;
 sample(1);const auto before_late_mask=draws;late_hide_group=true;scene(true);late_hide_group=false;
 assert(draws==before_late_mask&&get<A>(command,0x19f0)==payload);scene(false);put(actor,0x144,1u);
 // A complete, unused second material is legal. Preparation visits both.
 put(weapon,0x130,2u);put(gun_model,0xac,2u);put(material_list,8,get<A>(get<A>(actor,0x128),0));material_draw();
 put(weapon,0x130,1u);put(gun_model,0xac,1u);put(material_list,8,A(0));
 const auto effect=storage.make(32),directory=storage.make(24),tech=storage.make(16);
 put(effect,0x18,directory);put(directory,0,1u);put(directory,8,tech);put(directory,16,tech);
 put(instance,0x98,effect);put(instance,0x70,0u);put(tech,4,2u);
 material_draw(); // An enabled, zero-uniform technique has no bindings object.
 put(instance,0x70,1u);native_handoff(1);put(instance,0x70,0u); // slot outside authored count
 const auto ids=storage.make(4),bindings=storage.make(32),gpu=storage.make(64),dest=storage.make(8);
 put(tech,4,(1u<<18)|2u);put(tech,8,ids);put(ids,0,3u);
 native_handoff(1); // A technique referring to a shader needs its bindings wrapper.
 put(instance,0xa0,bindings);material_draw(); // Native skips a null GPU object.
 put(bindings,0x18,gpu);put(gpu,0x14,std::uint16_t(1));put(gpu,0x18,ids);
 for(unsigned i=0;i<3;++i)put(gpu,0x20+i*8,dest);
 native_handoff(1); // Missing destination for a matched nonempty uniform.
 put(dest,0,storage.make(64));material_draw();
 // The native constant lookup uses the middle equal key for three records
 // and the first equal key for two. Observe the source range actually checked.
 const auto previous_records=get<A>(instance,0x50),previous_order=get<A>(instance,0xb8);
 const auto duplicates=storage.make(3*24),duplicate_order=storage.make(3*4);
 static std::array<A,3> duplicate_sources{};static std::array<unsigned,3> observed_sources{};
 for(unsigned i=0;i<3;++i){
  duplicate_sources[i]=storage.make(64);put(duplicates,i*24,(3u<<20)|1u);
  put(duplicates,i*24+8,duplicate_sources[i]);put(duplicate_order,i*4,i);
 }
 put(instance,0x50,duplicates);put(instance,0xb8,duplicate_order);put(instance,0x1c,3u);
 const auto source_observer=camera_test::query_observer;
 camera_test::query_observer=[](A address,Result&){for(unsigned i=0;i<3;++i)if(address==duplicate_sources[i])++observed_sources[i];};
 put(instance,0xd4,3u);observed_sources={};material_draw();assert(observed_sources[1]>observed_sources[0]&&observed_sources[0]==observed_sources[2]);
 put(instance,0xd4,2u);observed_sources={};material_draw();assert(observed_sources[0]>observed_sources[1]&&observed_sources[1]==observed_sources[2]);
 camera_test::query_observer=source_observer;
 put(instance,0x1c,1u);put(instance,0xd4,1u);put(instance,0xb8,previous_order);put(instance,0x50,previous_records);
 const A source=get<A>(previous_records,8);put(previous_records,8,A(0));native_handoff(1);put(previous_records,8,source);
 put(instance,0x70,0xffffu);put(instance,0x98,A(0));put(instance,0xa0,A(0));
 // F7E470 visits the entire ordinary table independently of the optional
 // selectors and the +B8 constant index. The draw copies raw source+8.
 put(instance,0xd4,0u);put(previous_records,8,A(0));native_handoff(1);
 const auto ordinary_shader=storage.make(64),ordinary_source=storage.make(64);
 put(ordinary_shader,0x28,12u);put(defs,3*8,ordinary_shader);
 // Give the synthetic memory query an explicit boundary inside this live
 // allocation. Older fixture registrations can overlap reused heap addresses.
 auto& maps=game_test::memory_maps;
 maps.insert(maps.begin(),{{ordinary_source,48,1},{ordinary_source+48,16,0}});
 put(previous_records,8,ordinary_source+1);native_handoff(1);
 put(previous_records,8,ordinary_source);material_draw();
 maps.erase(maps.begin(),maps.begin()+2);
 put(ordinary_shader,0x28,0u);put(previous_records,8,A(0));material_draw();
 put(defs,3*8,A(0));native_handoff(1);put(defs,3*8,ordinary_shader);
 put(previous_records,0,(0x800u<<20)|1u);native_handoff(1);
 // CBMaterial also copies for a nonconstant record. An unrelated texture
 // binding can carry a null value without becoming a CPU memcpy source.
 put(previous_records,0,(0x385u<<20)|3u);material_draw();
 put(previous_records,0,(0x216u<<20)|3u);put(defs,0x216*8,ordinary_shader);
 put(ordinary_shader,0x28,12u);native_handoff(1);
 put(previous_records,8,ordinary_source);material_draw();
 put(ordinary_shader,0x28,0u);put(previous_records,8,A(0));material_draw();
 put(instance,0x140,.5f);native_handoff(1);put(instance,0x140,1.f);
 put(previous_records,0,(0x385u<<20)|1u);native_handoff(1);
 put(previous_records,0,(3u<<20)|1u);put(previous_records,8,source);put(instance,0xd4,1u);put(defs,3*8,mfx);
 const auto sorted=get<A>(instance,0xb8);put(sorted,0,1u);native_handoff(1);put(sorted,0,0u);
 sample(0x1c);for(unsigned i=0;i<13;++i){sample(0x1c);scene(true);scene(false);}
 assert(std::fabs(points.back().x-640)<.02f&&std::fabs(points.back().y-(current_rect.top+180))<.02f);
 re5::ScreenPoint projected;float endpoint[]{hit[0],hit[1],hit[2]};assert(re5::project(displayed,saved_projection,endpoint,current_rect,projected));assert(std::fabs(projected.x-(640.f+640.f*.5f*100.f/750.f))<.02f);
 const auto cockpit=storage.make(0x300),polygon=storage.make(0x130);const auto saved_gui=native_gui[player];
 const auto saved_hud_slot=remember(0x1cd9fc0);put(main_base,0x1cd9fc0,main_base+0x26a8ba8);
 put(cockpit,0,main_base+re5::profile::offset<0x1b32820>());put(cockpit,0xeb,std::uint8_t(1));put(cockpit,0x1d0,actor);put(actor,0x3660,cockpit);
 put(polygon,0,main_base+re5::profile::offset<0x1cc0da8>());put(polygon,0xf8,0x10u);native_gui[player].initialized=true;native_gui[player].polygons[0]=polygon;
 const auto quads=gui_quads;auto hud=[&]{Re5CockpitDraw::Callback(reinterpret_cast<void*>(cockpit),reinterpret_cast<void*>(command));};
 fps::displayed[player].lock.test_and_set();hud();assert(gui_quads==quads);fps::displayed[player].lock.clear();
 hud();assert(gui_quads==quads+1);
 const float dot_width=float(2+unsigned(settings.players[player].reticle_size));
 assert(std::fabs(get<M>(polygon,0x10).m[3][0]-(projected.x-dot_width*.5f))<.02f);
 // A second, genuinely native dispatch in this same input/render frame
 // must withdraw the displayed optical matrices before the cockpit consumes them.
 const auto prior_gui=gui_api.view;static unsigned native_gui_reads=0;const auto reads=native_gui_reads;
 gui_api.view=[](A c){++native_gui_reads;return gui_matrix(c);};put(camera,0x344,1.f);scene(true);scene(false);
 ++rays[player].sequence;hud();assert(native_gui_reads==reads+1);put(camera,0x344,0.f);
 gui_api.view=prior_gui;
 auto animated=displaced;animated.m[3][0]+=3.f;put(get<A>(weapon,0x8c8),0xc0+0x20,animated);sample(0x1e);scene(true);scene(false);
 assert(std::fabs(points.back().x-640.f)>5.f);put(get<A>(weapon,0x8c8),0xc0+0x20,displaced);
 sample(0x1f);scene(true);assert(std::fabs(points.back().x-1024)<.02f);
 const auto original=original_models;fps::Re5FpsWorld::Callback(reinterpret_cast<void*>(actor),reinterpret_cast<void*>(command));assert(original==original_models);
 put(command,0x210,(std::uint64_t(2)<<48)|(std::uint64_t(player)<<32));fps::Re5FpsWorld::Callback(reinterpret_cast<void*>(actor),reinterpret_cast<void*>(command));assert(original_models==original+1);put(command,0x210,tag);scene(false);
 const auto good=draws;sample(1);index_limit(true);scene(true);fps::Re5FpsWorld::Callback(reinterpret_cast<void*>(actor),reinterpret_cast<void*>(command));scene(false);index_limit(false);assert(draws==good&&original_models==original+2&&following_draws==2);
 assert(queued.size()>4&&queued.front().indices!=queued.back().indices&&queued.front().matrices!=queued.back().matrices);
 for(const auto& entry:queued){const auto kept=get<M>(entry.matrices,0x70);
  assert((get<std::array<std::uint16_t,3>>(entry.indices,0)==entry.triangle)&&!std::memcmp(&entry.camera,&kept,sizeof(kept)));}
 sample(1);put(weapon,0x130,2u);scene(true);scene(false);assert(draws==good);put(weapon,0x130,1u);
 sample(1);put(weapon,0x130,2u);put(gun_model,0xac,2u);scene(true);scene(false);assert(draws==good);
 put(weapon,0x130,1u);put(gun_model,0xac,1u);
 put(instance,0x70,0u);native_handoff(1);put(instance,0x70,0xffffu);
 sample(1);put(skin,0x2c8,A(0));scene(true);scene(false);assert(draws==good);put(skin,0x2c8,mapped);
 sample(1);put(skin,0x1c8,0u);scene(true);scene(false);assert(draws==good);put(skin,0x1c8,0xffffu);
 sample(1);put(command,0x60df8,3u);scene(true);scene(false);assert(draws==good);put(command,0x60df8,1u);
 sample(1);put(manager,0x60+player*0x200,std::uint8_t(0));scene(true);scene(false);assert(draws==good);put(manager,0x60+player*0x200,std::uint8_t(1));
 sample(1);fail_camera=true;scene(true);scene(false);fail_camera=false;assert(draws==good&&get<A>(command,0x19f0)==payload);
 sample(1);put(mfx,0x44,1u);scene(true);scene(false);assert(draws==good);put(mfx,0x44,0u);
 sample(1);put(mfx,0x40,0u);scene(true);scene(false);assert(draws==good);put(mfx,0x40,layout[0]);
 sample(1);put(stage,0x2af00,78u);scene(true);scene(false);assert(draws==good);put(stage,0x2af00,77u);
 sample(1);put(weapon,0x48,A(0));scene(true);scene(false);assert(draws==good);put(weapon,0x48,actor);
 sample(1);put(actor,0x3ad8,std::uint8_t(1));scene(true);scene(false);assert(draws==good);put(actor,0x3ad8,std::uint8_t(0));
 sample(1);assert(controls_snapshot.publish(original_settings));scene(true);scene(false);assert(draws==good);
 assert(controls_snapshot.publish(settings));sample(1);
 const auto arena_start=get<unsigned>(renderer,0x6f610),index_start=get<unsigned>(renderer,0x106f684);
 index_limit(true);scene(true);scene(false);
 assert(get<unsigned>(renderer,0x6f610)==arena_start&&get<unsigned>(renderer,0x106f684)==index_start);
 assert(alloc_indices(renderer,3)==ring+2*index_start);index_limit(false);
 sample(1);const auto prior_index=get<unsigned>(renderer,0x106f684);
 put(renderer,0x6f614,arena_start+160u);scene(true);scene(false);
 assert(get<unsigned>(renderer,0x6f610)==arena_start&&get<unsigned>(renderer,0x106f684)==prior_index);
 assert(allocate(renderer,48)==arena+arena_start);put(renderer,0x6f614,0x200000u);
 sample(1);put(command,0x60df8,3u);const auto rejected_cursor=get<unsigned>(renderer,0x6f610);
 scene(true);scene(false);assert(get<unsigned>(renderer,0x6f610)==rejected_cursor);put(command,0x60df8,1u);
 assert(controls_snapshot.publish(settings));sample(1);scene(true);
 const auto before_children=original_models;auto child_command=[&](unsigned n){
  const auto child=core+0x1850+n*0x67610;
  std::memcpy(reinterpret_cast<void*>(child+0x118),reinterpret_cast<const void*>(command+0x118),0x218+get<unsigned>(command,8)*16);
  put(child,0x60df8,1u);put(child,0x98,n);return child;};
 const auto child0=child_command(0),child1=child_command(1),child2=child_command(2);
 auto world=[](A unit,A cmd){fps::Re5FpsWorld::Callback(reinterpret_cast<void*>(unit),reinterpret_cast<void*>(cmd));};
 world(weapon,child0);assert(original_models==before_children);
 re5::fps_fx::View effect_view;
 assert(fps_fx_view(child0,effect_view)&&effect_view.actor==actor&&effect_view.weapon==weapon&&effect_view.view==player
  &&effect_view.command==child0&&effect_view.stage==stage&&effect_view.presentation_epoch==player_runtime[player].frame.presentation_epoch);
 const auto placed=fps::product(effect_view.world_d,displayed);
 for(unsigned row=0;row<4;++row)for(unsigned col=0;col<4;++col)
  assert(std::fabs(placed.m[row][col]-queued.back().camera.m[row][col])<.01f);

 const auto main_thread=game_test::thread_id;
 game_test::thread_id=77;std::thread worker([&]{world(actor,child1);world(weapon,child2);});worker.join();assert(original_models==before_children);
 put(child1,0x210,(std::uint64_t(1)<<48)|(std::uint64_t(1-player)<<32));world(actor,child1);assert(original_models==before_children+1);
 put(child1,0x210,tag);put(child1,0x98,0u);world(actor,child1);assert(original_models==before_children+2);
 game_test::thread_id=main_thread;scene(false);world(actor,child0);assert(original_models==before_children+3&&!fps_fx_view(child0,effect_view));
 const auto before_failed_job=draws;sample(1);index_limit(true);scene(true);child_command(2);game_test::thread_id=77;
 world(weapon,child2);game_test::thread_id=main_thread;index_limit(false);scene(false);
 assert(original_models==before_children+4&&draws==before_failed_job);
 assert(controls_snapshot.publish(original_settings));
 settings.players[player].free_camera=true;settings.players[player].unified_controls=false;assert(controls_snapshot.publish(settings));
 for(float motion:{0.f,.8f}){
  sample(1);auto frame=player_runtime[player].frame;frame.axes.rx=.7f;frame.axes.ry=.4f;frame.axes.ly=motion;assert(published_frames[player].publish(frame));
  re4::set_saved_x(&regs,19,camera);Re5CameraPoseRestore::Callback(&regs);
  put(camera,0x60,Vec{0,170,50});put(camera,0x70,Vec{0,1,0});put(camera,0x80,Vec{0,170,-500});
  orbits[player]={actor,frame.generation,frame.tick-320000,0,0};
  camera_test::actor_phase(offset(0x2406cc),&regs);
  fps::CameraSample requested;assert(fps::camera_samples[player].read(requested));
  const auto dir=sub(requested.pose.target,requested.pose.eye);assert(std::fabs(dir[0])>1&&std::fabs(dir[1])>1);
 }
 assert(controls_snapshot.publish(original_settings));
 settings.players[player].unified_controls=true;settings.players[player].free_camera=true;settings.players[player].right_deadzone=0;assert(controls_snapshot.publish(settings));
 for(float move:{0.f,.8f}){
  sample(1,0,0,move,true);scene(true);scene(false);const auto reference_view=displayed;const auto counter=draws;
  for(unsigned n=0;n<5;++n){sample(1,.7f,.4f,move);scene(true);scene(false);}
  assert(draws==counter+10&&std::fabs(displayed.m[0][2]-reference_view.m[0][2])>.005f&&std::fabs(displayed.m[1][2]-reference_view.m[1][2])>.005f);
 }
 settings.players[player].free_camera=false;settings.players[player].first_person=true;assert(controls_snapshot.publish(settings));
 for(unsigned handoff=0;handoff<3;++handoff){
  for(unsigned j=0;j<14;++j){sample(0x1c);scene(true);scene(false);}
  assert(std::fabs(points.back().x-640)<.02f);
  if(handoff==0){settings.players[player].first_person=false;assert(controls_snapshot.publish(settings));}
  if(handoff==1)put(actor,0x3ad8,std::uint8_t(1));
  sample(handoff==2?0x61:1);scene(true);scene(false);
  put(actor,0x3ad8,std::uint8_t(0));settings.players[player].first_person=true;assert(controls_snapshot.publish(settings));
  sample(handoff==1?0x1c:1);scene(true);scene(false);assert(std::fabs(points.back().x-1024)<.02f);
 }
 settings.players[player].free_camera=false;settings.players[player].unified_controls=false;settings.players[player].first_person=true;assert(controls_snapshot.publish(settings));
 sample(1);const auto initial_cursor=get<unsigned>(renderer,0x6f610),prior_pair_count=draws;scene(true);scene(false);
 const auto native_page=allocate(renderer,4096);
 assert(draws==prior_pair_count+2&&native_page&&((native_page-(arena+initial_cursor))%4096)==0);
 // A second scene with the same renderer serial cannot withdraw an earlier
 // native packet. A replacement source belongs to ordinary rendering until
 // the next frame, even when its neutral transforms are byte-identical.
 for(unsigned change=0;change<8;++change){
  sample(0x1c);scene(true);const auto pair_count=draws;re5::fps_fx::View before;
  assert(fps_fx_view(command,before));
  const A owner=change<=1?weapon:change==5?motion:change==6?bank:change==7?ready:actor;
  const unsigned field=change==0?0x118u:change==1?0x8c8u:change==2?0x15d0u:change==3?0x2570u:change==4?0x8c8u:change==5?0x70u:change==6?8+0x1au*8:0u;
  const auto original=get<A>(owner,field);
  const unsigned bytes=change==0?0x2b0u:change==1?13*0xc0u:change==2?0x80u:change==3?0x180u:change==4?14*0xc0u:change==5?8+64*8u:0x60u;
  const A replacement=storage.make(bytes);std::memcpy(reinterpret_cast<void*>(replacement),reinterpret_cast<const void*>(original),bytes);
  put(owner,field,replacement);if(change==2){put(weapon,0x15b0,replacement);put(weapon,0x15b8,replacement);}
  re5::Matrix optical{},projector{};
  if(change==0){
   const auto prior_quads=gui_quads;hud();assert(gui_quads==prior_quads);
   put(owner,field,original);
   assert(viewmodel_projection(player_runtime[player].frame,camera,player,optical,projector)==DisplayProjection::Unavailable);
   assert(!fps_fx_view(command,before));
  }else{
   assert(!fps_fx_view(command,before)&&viewmodel_projection(player_runtime[player].frame,camera,player,optical,projector)==DisplayProjection::Unavailable);
  }
  const auto ordinary=original_models;world(weapon,command);assert(original_models==ordinary+1);scene(false);
  put(owner,field,replacement);
  re4::set_saved_x(&regs,19,camera);camera_test::actor_phase(offset(0x2406cc),&regs);
  scene(true);assert(draws==pair_count&&get<A>(command,0x19f0)==payload&&!fps_fx_view(command,before));
  world(weapon,command);assert(original_models==ordinary+2);scene(false);
  assert(viewmodel_projection(player_runtime[player].frame,camera,player,optical,projector)==DisplayProjection::Native);
  scene(true);assert(draws==pair_count&&get<A>(command,0x19f0)==payload);scene(false);
  put(owner,field,original);if(change==2){put(weapon,0x15b0,original);put(weapon,0x15b8,original);}
  sample(1);scene(true);assert(draws==pair_count+2);scene(false);
 }
 // An older HUD read can fail after another native serial has published.
 // Drive that interleaving at the actual memory-query boundary.
 sample(0x1c);scene(true);scene(false);const auto older=player_runtime[player].frame;
 re5::Matrix optical{},projector{};const auto prior_observer=camera_test::query_observer;
 static std::function<void()> advance;static A watched_address=0;
 watched_address=actor+0x118;advance=[&]{sample(0x1c);scene(true);};
 camera_test::query_observer=[](A address,Result& result){
  if(address==watched_address){watched_address=0;advance();result=1;}
 };
 assert(viewmodel_projection(older,camera,player,optical,projector)==DisplayProjection::Unavailable);
 camera_test::query_observer=prior_observer;advance={};assert(!watched_address);
 assert(viewmodel_projection(player_runtime[player].frame,camera,player,optical,projector)==DisplayProjection::Presented);
 re5::fps_fx::View newest;assert(fps_fx_view(command,newest));
 const auto suppressed=original_models;world(weapon,command);assert(original_models==suppressed);scene(false);
 {
  const auto prior_hit=hit,prior_origin=ray_origin;
  const auto root_track=get<re5::GaitValue>(channels,0x48);const auto joint=get<A>(weapon,0x8c8)+0xc0+0x20;
  const auto local=get<A>(gun_model,0x80)+sizeof(M),attachment=main_base+0x1cf9de0+0x10+player*0x40;
  const auto prior_bind=get<M>(local,0),prior_pose=get<M>(joint,0);const auto prior_grip=get<Vec>(attachment,0);
  const Vec pivot{0,170,0};put(channels,0x48,re5::GaitValue{0,170,0,0});
  put(attachment,0,Vec{0,0,-10});M locator=identity();locator.m[3][2]=-24;put(local,0,locator);
  auto direction=[](float yaw,float pitch)->Vec{return {-std::sin(yaw)*std::cos(pitch),std::sin(pitch),-std::cos(yaw)*std::cos(pitch)};};
  auto along=[](Vec point,const Vec& direction,float d){for(unsigned i=0;i<3;++i)point[i]+=d*direction[i];return point;};
  auto pose=[&](float yaw,float pitch,Vec origin){
   const auto forward=direction(yaw,pitch),right=unit(cross(forward,{0,1,0})),up=cross(right,forward);M m=identity();
   for(unsigned i=0;i<3;++i){m.m[0][i]=right[i];m.m[1][i]=up[i];m.m[2][i]=-forward[i];m.m[3][i]=origin[i];}put(joint,0,m);
  };
  auto screen=[&](const M& view,Vec point){float position[]{point[0],point[1],point[2]};re5::ScreenPoint projected;
   assert(re5::project(view,saved_projection,position,current_rect,projected));return projected;};
  const Vec optical_center{640.f,current_rect.top+180.f,0};
  auto centered=[&](const re5::ScreenPoint& point){return std::fabs(point.x-optical_center[0])<.03f&&std::fabs(point.y-optical_center[1])<.03f;};
  auto corner=[&]{return std::fabs(points.back().x-1024.f)<.03f&&std::fabs(points.back().y-(current_rect.top+306.f))<.03f;};
  for(const auto headings:{std::array<float,2>{0,0},std::array<float,2>{.31f,-.18f}}){
   actor_heading=headings[0];const float yaw=headings[1];const auto flat=direction(actor_heading,0);
   // Native scene setup postmultiplies P by a clip-space translation using
   // 2*pixelOffset/viewportExtent. The optical ray follows that native shift.
   const float offset_x=actor_heading?(player?-3.f:3.f):0.f,offset_y=actor_heading?(player?2.f:-2.f):0.f;
   saved_projection.m[2][0]=-2*offset_x/(current_rect.right-current_rect.left);
   saved_projection.m[2][1]=-2*offset_y/(current_rect.bottom-current_rect.top);
   auto native_centered=[&](const re5::ScreenPoint& point){
    return std::fabs(point.x-optical_center[0]-offset_x)<.03f&&std::fabs(point.y-optical_center[1]+offset_y)<.03f;
   };
   for(const float pitch:{0.f,.261799388f,-.261799388f}){
    look_direction=direction(yaw,pitch);const auto muzzle=along(pivot,look_direction,34);ray_origin=muzzle;hit=along(muzzle,look_direction,750);
    pose(actor_heading,0,along(pivot,flat,34));sample(0x1f);scene(true);scene(false);assert(corner());
    re5::fps_fx::View flash;
    for(unsigned i=0;i<14;++i){
     const float t=std::min(float(i+1)/10.8f,1.f),raise=t*t*(3-2*t);
     const float live_yaw=actor_heading+raise*(yaw-actor_heading),live_pitch=raise*pitch;
     pose(live_yaw,live_pitch,along(pivot,direction(live_yaw,live_pitch),34));
     sample(0x1c);scene(true);assert(fps_fx_view(command,flash));scene(false);
    }
    const auto& weapon_view=queued.back().camera;const auto& shot=rays[player];
    const Vec captured{shot.endpoint[0],shot.endpoint[1],shot.endpoint[2]};
    assert(shot.valid&&shot.input_frame==player_runtime[player].frame.frame&&captured==hit);
    const auto actual=screen(displayed,captured),front=screen(weapon_view,hit);
    assert(native_centered(actual)&&centered(front)&&centered(points.back()));
    const auto before_dot=gui_quads;hud();assert(gui_quads==before_dot+1);
    const auto dot=get<M>(polygon,0x10);
    assert(std::fabs(dot.m[3][0]+dot_width*.5f-actual.x)<.03f
     &&std::fabs(current_rect.top+dot.m[3][1]+dot_width*.5f-actual.y)<.03f);
    for(const auto point:{muzzle,hit}){
     float effect[]{point[0],point[1],point[2]};assert(re5::fps_fx::displace(effect,flash.world_d));
     assert(centered(screen(displayed,{effect[0],effect[1],effect[2]})));
    }
    const float recoil_pitch=pitch+.08f;pose(yaw,recoil_pitch,muzzle);sample(0x1e);scene(true);scene(false);
    const auto recoiled=screen(queued.back().camera,along(muzzle,direction(yaw,recoil_pitch),750));
    assert(centered(points.back())&&std::fabs(recoiled.y-actual.y)>12.f&&native_centered(screen(displayed,hit)));
    const auto right=unit(cross(look_direction,{0,1,0}));pose(yaw,pitch,along(muzzle,right,3));sample(0x1e);scene(true);scene(false);
    assert(std::fabs(points.back().x-640.f)>8.f&&native_centered(screen(displayed,hit)));
    pose(actor_heading,0,along(pivot,flat,34));sample(0x1f);scene(true);scene(false);assert(corner());
   }
  }
  saved_projection.m[2][0]=saved_projection.m[2][1]=0;
  // Native arm motion raises and releases over several frames at a sustained
  // upward look angle. The first transition frame at either end stays near
  // the preceding pose, with the complete travel visible before it settles.
  actor_heading=0;look_direction=direction(0,.261799388f);
  float last_x=1024;
  for(bool raising:{true,false}){
   for(unsigned n=1;n<=14;++n){
    const float progress=std::min(n/10.8f,1.f),phase=raising?progress:1-progress;
    const float native_pitch=.261799388f*phase;pose(0,native_pitch,along(pivot,direction(0,native_pitch),34));
    sample(raising?0x1cu:1u);scene(true);scene(false);const auto x=points.back().x;
    assert((raising?x<=last_x+.05f:x>=last_x-.05f)&&std::fabs(x-last_x)<62.f);last_x=x;
   }
   if(raising)assert(centered(points.back()));else assert(corner());
  }
  actor_heading=0;look_direction={0,0,-1};hit=prior_hit;ray_origin=prior_origin;
  put(channels,0x48,root_track);put(joint,0,prior_pose);put(local,0,prior_bind);put(attachment,0,prior_grip);
 }
 {
  auto present=[&](unsigned native_action,float lateral=0.f){
   const auto count=draws;sample(native_action,0,0,lateral);ControlFrame fresh{};assert(fresh_frame(actor,fresh));
   scene(true);assert(draws==count+2);scene(false);fps::CameraSample s{};assert(fps::camera_samples[player].read(s));return s;
  };
  auto head=[&](float h){const auto bones=get<A>(actor,0x8c8);for(unsigned j:{56u,57u})put(bones,j*0xc0+0x50,Vec{0,h,0});};
  auto show=[&](bool enabled){settings.players[player].first_person=enabled;assert(controls_snapshot.publish(settings));};
  auto centered=[&](){return std::fabs(points.back().x-640.f)<.03f;};
  show(false);sample(1);head(169);show(true);
  const auto initial=present(0x1c);assert(std::fabs(initial.height-169)<.001f);
  for(unsigned n=0;n<14;++n)present(0x1c);
  assert(centered());const auto stable=player_runtime[player].frame;
  head(155);game_test::tick+=2240000;const auto reseeded=present(0x1c,.8f);
  assert(reseeded.generation>stable.generation&&std::fabs(reseeded.height-169)<.001f&&centered());
  assert(player_runtime[player].frame.presentation_epoch==stable.presentation_epoch);
  // A stale or unqualified scene forwards the native draw and cannot publish
  // an optical receipt. The next newly authorized input can resume the held pose.
  const auto before=draws;game_test::tick=player_runtime[player].frame.tick+1920001;
  ControlFrame stale{};assert(!fresh_frame(actor,stale));scene(true);assert(draws==before&&get<A>(command,0x19f0)==payload&&!fps::slots[player].live_receipt.load());scene(false);
  present(0x1c);assert(centered());
  put(core,0,main_base+0x1cd4560);scene(true);assert(!fps::slots[player].live_receipt.load()&&get<A>(command,0x19f0)==payload);scene(false);put(core,0,main_base+0x1aab7c0);
  game_test::tick+=9600000;present(0x1e);assert(centered());
  // A freshly identified replacement revokes the previous presentation even
  // if its native mesh cannot be displayed by the owned first-person pass.
  const auto old_model=get<A>(weapon,0x118),unsupported=storage.make(0x2b0);
  std::memcpy(reinterpret_cast<void*>(unsupported),reinterpret_cast<const void*>(old_model),0x2b0);
  put(unsupported,0x288,A(1));put(weapon,0x118,unsupported);
  const auto previous_draws=draws;sample(0x1c);scene(true);
  assert(draws==previous_draws&&!fps::slots[player].live_receipt.load()&&get<A>(command,0x19f0)==payload);scene(false);
  put(weapon,0x118,old_model);present(0x1c);assert(std::fabs(points.back().x-1024.f)<.03f);
  assert(std::fabs(present(0x1f).height-169)<.001f&&std::fabs(points.back().x-1024.f)<.03f);
  head(155);put(actor,0x3ad8,std::uint8_t(1));sample(0x1c);scene(true);scene(false);put(actor,0x3ad8,std::uint8_t(0));
  const auto resumed=present(0x1c);assert(std::fabs(resumed.height-155)<.001f&&std::fabs(points.back().x-1024.f)<.03f);
  show(false);sample(1);head(170);show(true);present(1);
 }
 native_gui[player]=saved_gui;put(main_base,0x1cd9fc0,saved_hud_slot);
 first_person_verified=false;settings.players[player].free_camera=true;
 auto fallback=[&](bool saved_fps){
  settings.players[player].first_person=saved_fps;assert(controls_snapshot.publish(settings));sample(1,.7f,.4f,0.f,true);
  auto f=player_runtime[player].frame;f.axes.rx=.7f;f.axes.ry=.4f;assert(published_frames[player].publish(f));orbits[player]={actor,f.generation,f.tick-320000,0,0};
  re4::set_saved_x(&regs,19,camera);Re5CameraPoseRestore::Callback(&regs);
  put(camera,0x60,Vec{0,170,50});put(camera,0x70,Vec{0,1,0});put(camera,0x80,Vec{0,170,-500});camera_test::actor_phase(offset(0x2406cc),&regs);
  return get<Vec>(camera,0x60);};
 const auto saved_on=fallback(true),saved_off=fallback(false);
 assert(std::fabs(saved_off[0])>.1f&&std::fabs(saved_off[1]-170)>.1f&&saved_on==saved_off);
 settings.players[player].unified_controls=true;settings.players[player].first_person=true;settings.players[player].third_person_distance=1.3f;
 assert(controls_snapshot.publish(settings));sample(1,.7f,.4f,.8f,true);const auto effective=player_runtime[player].frame;
 re5::Settings stored;assert(controls_snapshot.read(stored)&&stored.players[player].first_person&&!effective.settings.first_person);
 assert(framing_settings_current(effective)&&ordinary_locomotion_detail::allowed(effective));
 const auto component=camera+0xdb0;put(component,0x160,Vec{0,170,50});put(component,0x170,Vec{0,1,0});put(component,0x180,Vec{0,170,-500});
 re4::set_saved_x(&regs,19,component);camera_test::actor_phase(offset(0x24aa54),&regs);
 assert((get<Vec>(component,0x160)!=Vec{0,170,50}));
 first_person_verified=true;
 // The existing Monitor lease is the only switch for camera/render evidence.
 settings.players[player].free_camera=false;settings.players[player].first_person=true;assert(controls_snapshot.publish(settings));
 auto decision=[](const volatile re5::CameraProbeDecision& source){
  re5::CameraProbeDecision copy{};const auto* in=reinterpret_cast<const volatile std::uint8_t*>(&source);
  auto* out=reinterpret_cast<std::uint8_t*>(&copy);for(unsigned i=0;i<sizeof(copy);++i)out[i]=in[i];return copy;};
 auto& probe=camera_probe.players[player];const auto idle_calls=camera_probe.calls;assert(!runtime_probe_recorder.active());
 sample(1);scene(true);scene(false);assert(camera_probe.calls==idle_calls);
 const unsigned request=runtime_probe.applied_sequence+1;__atomic_store_n(&runtime_probe.request_sequence,request,__ATOMIC_RELEASE);
 runtime_probe_recorder.poll(game_test::tick);assert(runtime_probe_recorder.active());
 put(camera,0x344,1.f);sample(1);
 auto failure=decision(probe.last_failure);
 assert(probe.reasons[28]==1&&failure.stage==3&&failure.reason==28&&failure.actor==actor&&failure.camera==camera
  &&failure.reserved[0]==1&&failure.reserved[1]&&failure.reserved[2]==1&&failure.reserved[3]&&failure.reserved[4]==1);
 assert(get<A>(reinterpret_cast<A>(failure.expected_world.data()),0)==camera+0x344
  &&get<std::uint64_t>(reinterpret_cast<A>(failure.expected_world.data()),8)==4&&get<float>(reinterpret_cast<A>(failure.expected_world.data()),16)==1.f);
 const auto rejected_sample=decision(probe.last_post_desired);
 assert(rejected_sample.stage==3&&rejected_sample.reason==28&&(rejected_sample.available&re5::CameraHasNativeEyeTarget)
  &&(rejected_sample.native.eye==Vec{0,170,50})&&!(rejected_sample.available&re5::CameraHasResultEyeTarget));
 put(camera,0x344,0.f);sample(1);assert(probe.reasons[29]==1);
 const auto accepted_sample=decision(probe.last_post_desired);
 assert(accepted_sample.stage==3&&accepted_sample.reason==29&&(accepted_sample.available&re5::CameraHasResultEyeTarget)
  &&(accepted_sample.native.eye==Vec{0,170,50})&&(accepted_sample.result.eye==Vec{0,170,0}));
 const auto before_reject=draws;put(camera,0x344,2.f);scene(true);assert(draws==before_reject&&get<A>(command,0x19f0)==payload);scene(false);
 failure=decision(probe.last_failure);assert(probe.reasons[30]==1&&failure.reason==30&&failure.actor==actor&&failure.reserved[0]==1);
 put(camera,0x344,0.f);sample(1);put(instance,0xd4,4097u);scene(true);assert(draws==before_reject&&get<A>(command,0x19f0)==payload);scene(false);
 failure=decision(probe.last_failure);const A detail=reinterpret_cast<A>(failure.expected_world.data());
 assert(probe.reasons[30]==2&&failure.reason==30&&failure.actor==actor&&failure.reserved[0]==2&&failure.reserved[1]
  &&failure.reserved[2]==2&&failure.reserved[3]&&failure.reserved[4]==1);
 assert(get<A>(detail,0)==instance+0xd4&&get<std::uint64_t>(detail,8)==4&&get<unsigned>(detail,16)==4097&&get<A>(detail,32)==command
  &&get<A>(detail,40)==item&&get<A>(detail,48)==weapon&&get<unsigned>(detail,56)==player);
 put(instance,0xd4,1u);put(hand_row,8,std::uint16_t(0));sample(1);scene(true);scene(false);
 failure=decision(probe.last_failure);
 assert(failure.reason==30&&failure.reserved[0]==2&&failure.reserved[4]==fps_probe::Value
  &&get<A>(detail,0)==body_model&&get<std::uint64_t>(detail,8)==16
  &&get<unsigned>(detail,16)==get<unsigned>(body_model,0x78)&&get<unsigned>(detail,20)==get<unsigned>(body_model,0x98)
  &&get<unsigned>(detail,24)==((1u<<16)|3)&&get<unsigned>(detail,28)==7);
 put(hand_row,8,std::uint16_t(1));sample(1);scene(true);scene(false);
 const auto success=decision(probe.last_success);assert(draws==before_reject+2&&probe.reasons[31]==1&&success.stage==3&&success.reason==31
  &&success.actor==actor&&success.camera==camera&&success.input_frame==player_runtime[player].frame.frame
  &&get<unsigned>(reinterpret_cast<A>(success.expected_world.data()),56)==player);
 const auto metadata=reinterpret_cast<A>(success.world.data());
 assert(get<unsigned>(metadata,4)==0x39334d56&&get<unsigned>(metadata,8)==get<unsigned>(item,8)
  &&get<unsigned>(metadata,12)==2&&get<unsigned>(metadata,16)==0&&success.world[5]==0);
 settings.players[player].free_camera=true;settings.players[player].unified_controls=true;assert(controls_snapshot.publish(settings));
 assert(!anchored_locks[player].test_and_set());sample(1);anchored_locks[player].clear();
 const auto anchor_failure=decision(probe.last_post_desired);assert(anchor_failure.reason==28
  &&get<unsigned>(reinterpret_cast<A>(anchor_failure.world.data()),0)==unsigned(re5::CameraProbeReason::AnchorBusy));
 settings.players[player].free_camera=false;assert(controls_snapshot.publish(settings));
 runtime_probe_recorder.poll(game_test::tick+re5::kRuntimeProbeTicks);assert(!runtime_probe_recorder.active());
 const auto paused=camera_probe.calls;sample(1);scene(true);scene(false);assert(camera_probe.calls==paused&&decision(probe.last_success).call==success.call);
 // The installed scene hook keeps native query order for ordinary TPS and early, unknown scene owners.
 static std::vector<A> scene_reads;
 auto capture_scene_reads=[&](){
  scene_reads.clear();const auto saved_observer=camera_test::query_observer;
  camera_test::query_observer=[](A address,Result&){scene_reads.push_back(address);};
  scene(true);scene(false);camera_test::query_observer=saved_observer;
  return scene_reads;
 };
 unsigned unexpected_tps=0,unobserved_fps=0;
 for(unsigned mode=0;mode<4;++mode){
  const bool other_fps=mode&1,early=mode&2;
  settings.players[player].first_person=false;settings.players[1-player].first_person=other_fps;
  assert(controls_snapshot.publish(settings));sample(1);
  const auto tag=get<std::uint64_t>(command,0x210);if(early)put(command,0x210,std::uint64_t(0));
  const auto ordinary_queries=capture_scene_reads();assert(!ordinary_queries.empty());
  const auto next_request=runtime_probe.applied_sequence+1;__atomic_store_n(&runtime_probe.request_sequence,next_request,__ATOMIC_RELEASE);
  runtime_probe_recorder.poll(game_test::tick);assert(runtime_probe_recorder.active());
  const auto calls=camera_probe.calls,unrouted=camera_probe.unrouted_calls,previous_failure=decision(probe.last_failure).call;
  const auto monitored_queries=capture_scene_reads();assert(ordinary_queries==monitored_queries);
  if(early&&other_fps){
   const auto unknown=decision(camera_probe.last_unrouted);
   if(camera_probe.calls!=calls+1||camera_probe.unrouted_calls!=unrouted+1||unknown.reason!=30||unknown.stage!=3)++unobserved_fps;
  }else if(camera_probe.calls!=calls||camera_probe.unrouted_calls!=unrouted||decision(probe.last_failure).call!=previous_failure)++unexpected_tps;
  runtime_probe_recorder.poll(game_test::tick+re5::kRuntimeProbeTicks);assert(!runtime_probe_recorder.active());
  put(command,0x210,tag);
 }
 assert(!unexpected_tps&&!unobserved_fps);
 assert(controls_snapshot.publish(original_settings));
 put(main_base,0x26aa270,old_core);put(main_base,0x26a8ba8,old_jobs);
 observe_world=nullptr;put(main_base,0x26a9998,old_skin);fps::api=original_api;gait_runtime.backend=previous_gait;put(actor,0,actor_backup);put(main_base,0x26a96a0,render_manager);put(main_base,0x26a9af8,old_shader);put(main_base,0x1cf7a40,old_stage);
}
}
