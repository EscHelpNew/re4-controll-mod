#pragma once
#include <fstream>
#include <string>
#include "re5/shared.hpp"

namespace fixture {
using Buffer=std::vector<std::uint8_t>;
struct Arena {
 std::vector<Buffer> owned;
 A create(unsigned bytes){
    owned.emplace_back(bytes);const auto p=reinterpret_cast<A>(owned.back().data());
    game_test::memory_maps.push_back({p,bytes,3});return p;
 }
};
template<class T> void put(A p,unsigned off,const T& v){std::memcpy(reinterpret_cast<void*>(p+off),&v,sizeof(v));}
template<class T> T get(A p,unsigned off=0){T v{};std::memcpy(&v,reinterpret_cast<void*>(p+off),sizeof(v));return v;}
inline bool range(void*,A p,std::size_t n){
 ++game_test::memory_queries;
 for(const auto& r:game_test::memory_maps)if(p>=r.addr&&p-r.addr<=r.size&&n<=r.size-(p-r.addr))return true;
 return false;
}
inline bool read(void*,A p,void* out,std::size_t n){if(!range(nullptr,p,n))return false;std::memcpy(out,reinterpret_cast<void*>(p),n);return true;}
using Point=std::array<float,3>;
using Records=std::array<std::uint8_t,0x80>;
re5::fps_fx::View receipt{};
A current_item=0,efl=0,ean=0;
std::array<std::uint8_t,0x1130> efl_snapshot{};
std::array<std::uint8_t,2248> ean_snapshot{};
bool has_view=true;
unsigned digest_calls=0;
}
namespace {
using fixture::A;
std::uintptr_t main_base=0;
std::atomic<bool> game_active{true},settings_loaded{true};
struct Settings {re5::Settings value{};bool read(re5::Settings& v)const{v=value;return true;}}controls_snapshot;
std::uint64_t thread_id(){return game_test::thread_id;}
const re5::MemoryReader memory{nullptr,fixture::read,fixture::range};
bool writable(void*,A p,std::size_t n){return fixture::range(nullptr,p,n);}
struct ControlFrame {struct {unsigned local_player=0;} player;struct {bool first_person=true;} settings;
 std::uint64_t generation=0,presentation_epoch=0;bool scope=false;};
bool fresh_frame(A actor,ControlFrame& f){
 const auto& v=fixture::receipt;f.generation=v.generation;f.presentation_epoch=v.presentation_epoch;
 return actor==v.actor;
}
namespace fps {
struct Scene {A stage=0;int index=-1;unsigned room=0;};
bool scene(Scene& s){const auto& v=fixture::receipt;s={v.stage,v.stage_index,v.room};return true;}
A equipped(void*,A){return fixture::current_item;}
struct {A(*equipped)(void*,A)=fps::equipped;} api;
}
bool fps_fx_view(A cmd,re5::fps_fx::View& v){if(!fixture::has_view||cmd!=fixture::receipt.command)return false;v=fixture::receipt;return true;}

#include "../source/re5/first_person_fx.inc"
// The fixture authenticates its constructed resource bodies by exact byte comparison.
// The command-line asset replay additionally checks the production SHA-256 on both originals.
re5::fps_fx::Digest fixture_hash(const std::uint8_t* source,std::size_t n){
 using namespace fixture;++digest_calls;
 auto result=weapon_flash::Digest{};
 if(n==efl_snapshot.size()&&!std::memcmp(source,efl_snapshot.data(),n))result=weapon_flash::list_sha;
 if(n==ean_snapshot.size()&&!std::memcmp(source,ean_snapshot.data(),n))result=weapon_flash::anim_sha;
 return result;
}
}
namespace fixture {
using namespace re5::fps_fx;
enum class Fault {None,UV,Writer,Count,Stale,ForeignFrame,OtherThread,NoReceipt,Reentered,MutateHandle,Epoch,WrongView,WrongActor,Serial,ReboundNode,SwappedGroup,BoundEan,BoundMaterial,Joint,Definition,RuntimeRow,EanReload,EflReload,Mode};
struct World {
 Arena storage;
 A weapon,item,effect,group,list,records,properties,common,frame,writer,uv,points,nodes[2],table,anim,draw_fp;
 World():weapon(storage.create(0x2100)),item(storage.create(0x48)),effect(storage.create(0x270)),group(storage.create(0x50)),
  list(storage.create(0xb8)),records(storage.create(8*0x78)),properties(storage.create(5*0x150)),common(storage.create(0x98)),
  frame(storage.create(32)),writer(storage.create(0x180)),uv(storage.create(8)),points(storage.create(128)),table(storage.create(9*8)),
  anim(storage.create(0x80)),draw_fp(storage.create(0x300)+0x200){
  const auto actor=storage.create(0x100),cmd=storage.create(0x220),stage=storage.create(0x100);
  receipt={};receipt.actor=actor;receipt.weapon=weapon;receipt.command=cmd;receipt.stage=stage;receipt.stage_index=3;
  receipt.frame=37;receipt.generation=7;receipt.presentation_epoch=9;receipt.room=18;receipt.serial=33;
  auto& d=receipt.world_d.m;auto& inv=receipt.inverse_d.m;
  d[0][1]=1;d[1][0]=-1;d[2][2]=d[3][3]=1;d[3][0]=10;d[3][1]=20;d[3][2]=30;
  inv[0][1]=-1;inv[1][0]=1;inv[2][2]=inv[3][3]=1;inv[3][0]=-20;inv[3][1]=10;inv[3][2]=-30;
  put(weapon,0x48,actor);put(weapon,0x1a10,actor);put(weapon,0x20d8,common);
  put(item,0x30,weapon);current_item=item;
  put(common,0,main_base+0x1ac0ce0);put(common,0xc,R"(effect\cef\wp\wp02)");put(common,0x78,9u);put(common,0x88,table);
  put(table,5*8,group);put(group,8,list);
  put(effect,0,main_base+0x1ad12a0);put(effect,0x48,weapon);put(effect,0x50,-1);put(effect,0x118,list);put(effect,0x260,0x12345u);
  put(effect,0x230,properties);put(writer,0xa8,1u);put(writer,0x28,cmd);
  efl=storage.create(0x1130);ean=storage.create(2248);
  for(unsigned i=0;i<efl_snapshot.size();++i)efl_snapshot[i]=std::uint8_t(i*31+7);
  for(unsigned i=0;i<ean_snapshot.size();++i)ean_snapshot[i]=std::uint8_t(i*17+11);
  put(efl,0,efl_snapshot);put(ean,0,ean_snapshot);
  put(list,0,main_base+0x1ccbed8);put(list,0x70,efl);put(list,0x78,0x1130u);put(list,0x80,records);
  put(list,0x88,0x00050008u);put(list,0x8e,std::uint16_t(0x80));
  put(anim,0,main_base+0x1ccbf90);put(anim,0x6c,2248u);put(anim,0x70,8u);put(anim,0x78,ean);
  const A texture=storage.create(0x100);
  put(texture,0xc,R"(effect\tex\0008\tx0008_BM)");put(list,0xc,R"(effect\efl\wp\wp02\wp0200)");put(anim,0xc,R"(effect\tex\0008\tx0008)");
  for(unsigned i=0;i<2;++i){
   const A n=nodes[i]=storage.create(0x240),prop=properties+i*0x150,row=records+(i+2)*0x78;
   put(n,0,main_base+(i?0x1cc38b8:0x1cc1858));put(n,0x10,effect);put(n,0x24,((i+2)<<16)|1u);
   put(n,0x28,prop);put(n,0x30,static_cast<std::uint16_t>(i));put(n,0x32,static_cast<std::uint16_t>(i));
   put(n,0x40,row);put(n,0x50,efl+0xa0);put(n,0x58,efl+(i?0x880:0x6e0));
   put(n,0x70,static_cast<std::uint8_t>(i));put(n,0x76,static_cast<std::uint8_t>(i?0x1a:0));
   put(n,0x80,0x01000000u);put(n,0xb0,200.f);put(n,0xc0,0x40u);
   put(prop,0x30,Point{1,2,3});put(prop,0x8c,101);put(prop,0xfc,1.f);
   put(prop,0x100,effect);put(prop,0x108,efl+(i?0xf70:0xf00));put(row,8,texture);put(row,0x20,anim);
  }
  put(effect,0x228,nodes[0]);put(nodes[0],0x18,nodes[1]);put(frame,8,main_base+weapon_flash::offset(0x7ec9e4,0x7ec664));
  Records bytes;for(unsigned i=0;i<bytes.size();++i)bytes[i]=std::uint8_t(i+1);
  put(points,0,bytes);put(points,0,Point{1,2,3});put(points,64,Point{5,6,7});
 }
};
World* world;Fault fault=Fault::None;
int draws=0,visits=0,submits=0,nesting=0;bool transformed=false,adjusted_helper=false,adjusted_eye=false;
Records queued{};
using F=exl::hook::InlineFloatCtx;
A off(unsigned a,unsigned b){return weapon_flash::offset(a,b);}
void call(unsigned a,unsigned b,F& c){phase(off(a,b),c);}
void x(F& c,unsigned i,A v){re4::set_saved_x(&c,i,v);}
A x(F& c,unsigned i){return re4::saved_x(&c,i);}
void mint(){
 F c{};x(c,0,world->effect);x(c,1,1);x(c,20,world->weapon);x(c,21,world->group);x(c,29,world->frame);
 const auto before=c;call(0x172934,0x172754,c);assert(!std::memcmp(&c,&before,sizeof(c)));
}
void phase_node(unsigned row,bool visibility);
unsigned visible(A n,A cmd){
 ++visits;F c{};x(c,0,n);x(c,1,cmd);call(0xf5708c,0xf56f2c,c);
 adjusted_helper=x(c,0)!=n;
 if(adjusted_helper){
  const A private_prop=get<A>(x(c,0),0x28);
  assert(private_prop!=get<A>(n,0x28)&&get<Point>(private_prop,0x30)==(Point{8,21,33}));
  assert(get<float>(x(c,0),0xb0)==200.f&&get<float>(private_prop,0xfc)==1.f);
 }
 // Real B0 would run pass/list checks before this BL and return its original result.
 return 0x61;
}
void drawing(A n,A cmd,unsigned opacity,A scratch){
 assert(opacity==0x95&&scratch==world->points);++draws;
 const unsigned row=n==world->nodes[1]?3:2;
 F c{};x(c,0,n);x(c,1,cmd);x(c,29,world->draw_fp+0x40*nesting);
 const A actual_fp=x(c,29);
 if(row==2)call(0xeedd10,0xeedbb0,c);else call(0xf26640,0xf264e0,c);
 adjusted_helper=x(c,0)!=n;
 if(adjusted_helper)assert(get<Point>(get<A>(x(c,0),0x28),0x30)==(Point{8,21,33}));
 x(c,0,n);x(c,1,cmd);x(c,2,world->writer);
 if(row==2)call(0xeedd00,0xeedba0,c);else call(0xf266a8,0xf26548,c);
 assert((x(c,0)!=n)==adjusted_helper);
 if(row==3){
  put(actual_fp-0xe0,0,Point{10,20,30});put(actual_fp-0xe0,12,0x12345678u);
  x(c,8,0xdead);x(c,21,n);x(c,23,cmd);call(0xf266e8,0xf26588,c);
  adjusted_eye=get<Point>(actual_fp-0xe0)==(Point{0,0,0});
  assert(get<unsigned>(actual_fp-0xe0,12)==0x12345678u);
 }
 if(fault==Fault::Reentered&&!nesting){
  ++nesting;phase_node(row,true);phase_node(row,false);--nesting;
 }
 put(world->uv,0,row==2?Cell{0,768,128,128}:Cell{512,768,128,256});
 if(fault==Fault::UV)put(world->uv,0,Cell{0,0,128,128});
 if(fault==Fault::Writer)put(world->writer,0x28,cmd+8);
 if(fault==Fault::Stale)++receipt.frame;
 if(fault==Fault::Epoch)++receipt.presentation_epoch;
 if(fault==Fault::WrongView)receipt.view^=1;
 if(fault==Fault::WrongActor)++receipt.actor;
 if(fault==Fault::Serial)++receipt.serial;
 if(fault==Fault::NoReceipt)has_view=false;
 if(fault==Fault::MutateHandle)put(world->effect,0x260,55u);
 if(fault==Fault::ReboundNode)put(n,0x10,A(0));
 if(fault==Fault::SwappedGroup)put(world->group,8,A(0));
 const A run=get<A>(n,0x40),prop=get<A>(n,0x28),tex=get<A>(run,8);
 const auto definition=get<A>(prop,0x108);const auto mode=get<std::uint8_t>(n,0x76);
 if(fault==Fault::BoundEan||fault==Fault::BoundMaterial){
  const A original=fault==Fault::BoundEan?world->anim:tex;
  const A clone=world->storage.create(0x80);std::memcpy(reinterpret_cast<void*>(clone),reinterpret_cast<void*>(original),0x80);
  put(run,fault==Fault::BoundEan?0x20:8,clone);
 }
 if(fault==Fault::Joint)put(prop,0x8c,103);
 if(fault==Fault::Definition)put(prop,0x108,definition+4);
 if(fault==Fault::RuntimeRow)put(n,0x40,run+0x78);
 if(fault==Fault::EanReload)put(ean,111,std::uint8_t(ean_snapshot[111]^1));
 if(fault==Fault::EflReload)put(efl,733,std::uint8_t(efl_snapshot[733]^1));
 if(fault==Fault::Mode)put(n,0x76,std::uint8_t(mode+1));
 const auto tid=game_test::thread_id;
 if(fault==Fault::OtherThread)game_test::thread_id=tid+1;
 const auto input=get<Records>(world->points);
 F writer{};std::memset(writer.bytes,0xc5,sizeof(writer.bytes));for(unsigned j=0;j<31;++j)x(writer,j,0x1920+j);
 x(writer,29,actual_fp+(fault==Fault::ForeignFrame?0x20:0));x(writer,21,n);
 x(writer,0,world->writer);x(writer,1,world->points);x(writer,2,fault==Fault::Count?3:2);x(writer,3,world->uv);
 const F original=writer;
 if(row==2)call(0xeedfc8,0xeede68,writer);else call(0xf26ea0,0xf26d40,writer);
 const A used=x(writer,1);
 transformed=used!=world->points;queued.fill(0);std::memcpy(queued.data(),reinterpret_cast<void*>(used),row==2?12:128);++submits;
 x(writer,1,world->points);assert(!std::memcmp(&writer,&original,sizeof(writer)));assert(get<Records>(world->points)==input);
 if(transformed){
  auto expected=input;const Point p0{8,21,33},p1{4,25,37};
  std::memcpy(expected.data(),p0.data(),12);std::memcpy(expected.data()+64,p1.data(),12);
  assert(!std::memcmp(expected.data(),queued.data(),row==2?12:128));
 }
 game_test::thread_id=tid;has_view=true;
 if(fault==Fault::Stale)--receipt.frame;
 if(fault==Fault::Epoch)--receipt.presentation_epoch;
 if(fault==Fault::WrongView)receipt.view^=1;
 if(fault==Fault::WrongActor)--receipt.actor;
 if(fault==Fault::Serial)--receipt.serial;
 put(world->writer,0x28,cmd);put(world->effect,0x260,0x12345u);
 put(n,0x10,world->effect);put(world->group,8,world->list);
 put(run,8,tex);put(run,0x20,world->anim);put(prop,0x8c,101);put(prop,0x108,definition);put(n,0x40,run);
 put(ean,111,ean_snapshot[111]);put(efl,733,efl_snapshot[733]);put(n,0x76,mode);
}
void phase_node(unsigned row,bool visibility){
 const A n=world->nodes[row-2],cmd=receipt.command;
 F c{};x(c,0,n);x(c,1,cmd);x(c,2,0x95);x(c,3,world->points);
 const A original=main_base+(visibility?off(0xec4e50,0xec4cf0):row==2?off(0xeedc60,0xeedb00):off(0xf24ec0,0xf24d60));
 x(c,8,original);
 if(visibility)call(0xe4609c,0xe45f3c,c);else call(0xe460bc,0xe45f5c,c);
 const auto callee=x(c,8);
 if(visibility){const auto real=callee==original?visible:reinterpret_cast<unsigned(*)(A,A)>(callee);assert(real(n,cmd)==0x61);}
 else {const auto real=callee==original?drawing:reinterpret_cast<void(*)(A,A,unsigned,A)>(callee);real(n,cmd,0x95,world->points);}
}
unsigned nested_calls=0,nested_admitted=0,level=0;
bool rejected_child=false;
void nested_draw(A n,A cmd,unsigned opacity,A scratch){
 assert(opacity==0x95&&scratch==world->points);
 ++nested_calls;++level;
 const A prop=get<A>(n,0x28);
 const bool rejected=rejected_child;rejected_child=false;
 if(rejected)put(prop,0x8c,101); // Identical live node again inside the denied virtual.
 const bool expect=level<=4&&!rejected;
 auto evaluate=[&](){
  F c{};x(c,0,n);x(c,1,cmd);x(c,2,world->writer);x(c,29,world->draw_fp);
  call(0xeedd00,0xeedba0,c);assert((x(c,0)!=n)==expect);
  put(world->uv,0,Cell{0,768,128,128});
  x(c,0,world->writer);x(c,1,world->points);x(c,3,world->uv);
  call(0xeedfc8,0xeede68,c);assert((x(c,1)!=world->points)==expect);
 };
 evaluate();
 if(expect)++nested_admitted;
 if(!rejected&&level==1){
  rejected_child=true;put(prop,0x8c,103);phase_node(2,false);
 }
 if(!rejected&&level<24)phase_node(2,false);
 if(level==24){phase_node(2,true);assert(!adjusted_helper);}
 evaluate();--level;
}
void run(re5::profile::Build build){
 re5::profile::selected_build=build;main_base=0x7100000000ULL;installed.clear();game_test::memory_maps.clear();
 World state;world=&state;controls_snapshot.value.players[0].first_person=true;has_view=true;
 weapon_flash::install();assert(installed.size()==11);
 for(const auto& hook:installed){
  bool verified=false;
  for(const auto& r:re5::fps_fx::profile::ranges){
   const auto start=off(r.latest,r.legacy);
   if(hook.site>=start && hook.site<start+r.count*4){verified=true;break;}
  }
  assert(verified);
 }
 weapon_flash::native={visible,drawing,drawing,fixture_hash};
 const auto inputs=get<Records>(world->points);const auto unit=get<std::array<std::uint8_t,0x270>>(state.effect);
 const auto node=get<std::array<std::uint8_t,0x240>>(state.nodes[0]);const auto props=get<std::array<std::uint8_t,0x690>>(state.properties);
 put(state.frame,8,A(0));mint();phase_node(2,false);assert(!transformed);
 put(state.frame,8,main_base+off(0x7ec9e4,0x7ec664));mint();
 // A light from the very same stamped unit has its own generator and never enters a wrapper.
 const A light=state.storage.create(0x240);
 put(light,0,main_base+0x1cc2778);put(light,0x10,state.effect);put(light,0x24,5u<<16);
 F foreign{};x(foreign,0,light);x(foreign,1,receipt.command);x(foreign,8,main_base+off(0xec4e50,0xec4cf0));
 const F previous=foreign;const auto foreign_queries=game_test::memory_queries;
 call(0xe4609c,0xe45f3c,foreign);
 assert(!std::memcmp(&foreign,&previous,sizeof(foreign))&&game_test::memory_queries==foreign_queries);
 for(unsigned row:{2u,3u}){
  auto before=digest_calls;phase_node(row,true);assert(adjusted_helper&&digest_calls==before+2);
  before=digest_calls;phase_node(row,false);assert(transformed&&adjusted_helper&&digest_calls==before+2);if(row==3)assert(adjusted_eye);
  for(auto deny:{Fault::UV,Fault::Writer,Fault::Stale,Fault::NoReceipt,Fault::ForeignFrame,Fault::OtherThread,Fault::Epoch,Fault::MutateHandle,Fault::WrongView,Fault::WrongActor,Fault::Serial,Fault::ReboundNode,Fault::SwappedGroup,Fault::BoundEan,Fault::BoundMaterial,Fault::Joint,Fault::Definition,Fault::RuntimeRow,Fault::EanReload,Fault::EflReload,Fault::Mode}){
   fault=deny;phase_node(row,false);assert(!transformed);
  }
  fault=Fault::Reentered;const int count=draws;phase_node(row,false);assert(transformed&&draws==count+2);
  fault=Fault::None;
 }
 weapon_flash::native.billboard=nested_draw;nested_calls=nested_admitted=0;
 const auto nested_hashes=digest_calls;phase_node(2,false);
 assert(nested_calls==25&&nested_admitted==4&&!level&&digest_calls==nested_hashes+2);
 weapon_flash::native.billboard=drawing;
 fault=Fault::Count;phase_node(3,false);assert(!transformed);fault=Fault::None;
 // Each mismatch below occurs before the native virtual. It preserves the original cull and submit.
 auto deny=[&](A p,unsigned offset,auto invalid){
  auto saved=get<decltype(invalid)>(p,offset);put(p,offset,invalid);phase_node(2,false);assert(!transformed&&!adjusted_helper);put(p,offset,saved);
 };
 deny(state.common,0xc,char('x'));deny(state.effect,0x48,A(8));deny(state.effect,0x260,0x20u);deny(state.effect,0x118,A(7));deny(state.group,8,A(7));
 deny(state.nodes[0],0x24,4u<<16);deny(state.nodes[0],0x76,std::uint8_t(0x19));deny(state.nodes[0],0x228,A(1));
 deny(state.properties,0x8c,103);deny(state.nodes[0],0x80,0x02000000u);
 deny(efl,133,std::uint8_t(0));deny(ean,135,std::uint8_t(0));deny(state.list,0x78,0x112fu);
 deny(get<A>(state.records+2*0x78,8),0xc,char('x'));deny(state.anim,0xc,char('x'));
 ++receipt.generation;phase_node(2,false);assert(!transformed);--receipt.generation;
 ++receipt.room;phase_node(2,false);assert(!transformed);--receipt.room;
 controls_snapshot.value.players[0].first_person=false;phase_node(2,false);assert(!transformed);
 controls_snapshot.value.players[0].first_person=true;
 ++receipt.presentation_epoch;phase_node(2,false);assert(!transformed);mint();phase_node(2,false);assert(transformed);
 has_view=false;phase_node(3,false);assert(!transformed&&!adjusted_helper);has_view=true;
 F closed{};x(closed,1,world->points);const auto queries=game_test::memory_queries;
 call(0xeedfc8,0xeede68,closed);assert(x(closed,1)==world->points&&queries==game_test::memory_queries);
 assert((get<Records>(world->points)==inputs&&get<std::array<std::uint8_t,0x270>>(state.effect)==unit));
 assert((get<std::array<std::uint8_t,0x240>>(state.nodes[0])==node&&get<std::array<std::uint8_t,0x690>>(state.properties)==props));
}
bool original(const char* image,const char* manifest,re5::profile::Build b){
 using namespace re5::fps_fx::profile;
 std::ifstream raw(image,std::ios::binary),in(manifest);assert(raw&&in);
 std::vector<std::uint8_t> data{std::istreambuf_iterator<char>(raw),{}};
 assert(data.size()==30324312);data.resize(re5::profile::main_size);
 const A p=reinterpret_cast<A>(data.data());
 assert(!matches(data.data(),data.size(),b));
 std::string kind;unsigned site,value;
 while(in>>kind>>std::hex>>site>>value){
  if(kind=="word"){assert(get<unsigned>(p,site)==value);}
  else {assert(kind=="pointer");put(p,site,p+value);}
 }
 assert(matches(data.data(),data.size(),b));
 const unsigned first=address(b,ranges[0].latest,ranges[0].legacy);
 for(const auto site:{first,address(b,0xf591bc,0xf5905c),address(b,0xf591d0,0xf59070),
      address(b,0x181bd50,0x181bd70),address(b,0x181ab90,0x181abb0),address(b,0x181ab94,0x181abb4),
      address(b,0x61caa0,0x61c720),address(b,0xeedd34,0xeedbd4),address(b,0xf6901c,0xf68ebc)}){
  data[site]^=1;assert(!matches(data.data(),data.size(),b));data[site]^=1;
 }
 put(p,pointers[0].cell,A(0));assert(!matches(data.data(),data.size(),b));return true;
}
}
int main(int argc,char** argv){
 assert(argc==1||argc==7);
 if(argc==7){
  fixture::original(argv[5],argv[1],re5::profile::Build::Latest);
  fixture::original(argv[6],argv[2],re5::profile::Build::Legacy);
  for(unsigned i=0;i<2;++i){
   std::ifstream stream(argv[3+i],std::ios::binary);assert(stream);const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(stream),{}};
   const unsigned start=i?16u:48u;assert(bytes.size()==(i?2264u:4448u));
   assert(re5::fps_fx::sha256(bytes.data()+start,bytes.size()-start)==(i?weapon_flash::anim_sha:weapon_flash::list_sha));
  }
  std::puts("PASS: relocated full original mains, original range corruption, relocated pointer corruption and both original asset SHA-256 digests.");
 }
 fixture::run(re5::profile::Build::Latest);fixture::run(re5::profile::Build::Legacy);
 assert(fixture::draws==fixture::submits);
 std::puts("PASS: RE5 owned fire provenance, two copied particles, bounds, sort, LOD, cone, both callback registrations and native fallback.");
 return 0;
}
