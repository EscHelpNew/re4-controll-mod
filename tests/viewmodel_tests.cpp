#if !__has_include("re4/viewmodel.hpp")
#include <cstdio>
int main(){std::fputs("FAIL: first-person presentation implementation is missing\n",stderr);return 1;}
#else
#include "re4/viewmodel.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#define CHECK(why,c) do{if(!(c)){std::fprintf(stderr,"line %d: %s\n",__LINE__,why);std::exit(1);}}while(0)
using namespace re4;
bool near(float a,float b){return std::fabs(a-b)<.00002f;}
ViewmodelInput input(){return {{0x1000,0x2000,1},1,19200000,ViewmodelMode::Rest,true};}
void advance(ViewmodelInput& in,std::uint64_t ticks,ViewmodelMode mode){++in.frame;in.tick+=ticks;in.mode=mode;}
ViewmodelSample sentinel(){return {{47,48,49},50,51,42,true};}
void unchanged(const ViewmodelSample& s){CHECK("rejected sample published a pose",s.key.actor==47&&s.key.weapon==48&&s.key.generation==49&&s.frame==50&&s.tick==51&&s.aim==42&&s.visible);}
void transitions(){
 ViewmodelTransition state;auto in=input();ViewmodelSample s;
 CHECK("resting view missing",state.update(in,s)&&s.visible&&near(s.aim,0));
 advance(in,1728000,ViewmodelMode::Aim);
 CHECK("90ms aim must be halfway",state.update(in,s)&&near(s.aim,.5f));
 advance(in,864000,ViewmodelMode::Fire);
 CHECK("fire reset the active aim transition",state.update(in,s)&&near(s.aim,.84375f));
 advance(in,864000,ViewmodelMode::Aim);
 CHECK("180ms aim never reaches center",state.update(in,s)&&near(s.aim,1));
 advance(in,864000,ViewmodelMode::Rest);
 CHECK("return from aim snaps instead of blending",state.update(in,s)&&near(s.aim,.84375f));
 advance(in,2592000,ViewmodelMode::Rest);
 CHECK("rest failed to return to corner",state.update(in,s)&&near(s.aim,0));
}
void reload_corner(){
 ViewmodelTransition state;auto in=input();ViewmodelSample s;CHECK("initial rest",state.update(in,s));
 advance(in,3456000,ViewmodelMode::Fire);CHECK("fire should center",state.update(in,s)&&near(s.aim,1));
 // Reload can start after an earlier actor/draw observation in the same frame.
 in.mode=ViewmodelMode::Reload;++in.tick;
 CHECK("first reload sample must override shot recovery in the same frame",state.update(in,s)&&near(s.aim,0));
 auto held=in;held.mode=ViewmodelMode::Aim;auto rejected=sentinel();
 CHECK("held aim re-centered a reload in the same frame",!state.update(held,rejected));unchanged(rejected);
 advance(in,320000,ViewmodelMode::Reload);
 CHECK("reload drifts toward center while aim is held",state.update(in,s)&&near(s.aim,0));
 advance(in,864000,ViewmodelMode::Aim);
 CHECK("aim after completed reload must begin from corner",state.update(in,s)&&near(s.aim,.15625f));
}
void rates_and_identity(){
 ViewmodelSample s;float result[2]{};
 for(unsigned rate=0;rate<2;++rate){ViewmodelTransition state;auto in=input();CHECK("rest",state.update(in,s));
  for(unsigned n=0;n<(rate?6u:3u);++n){advance(in,rate?320000:640000,ViewmodelMode::Aim);CHECK("rate sample",state.update(in,s));}
  result[rate]=s.aim;
 }
 CHECK("30Hz differs from 60Hz",near(result[0],result[1]));
 CHECK("100ms projection weight is not time based",near(result[0],425.f/729.f));
 ViewmodelTransition a,b;auto ia=input(),ib=input();ib.key.actor=0x3000;ib.key.weapon=0x4000;
 CHECK("initial independent actors",a.update(ia,s)&&b.update(ib,s));
 advance(ia,1728000,ViewmodelMode::Aim);CHECK("player1",a.update(ia,s)&&near(s.aim,.5f));
 advance(ib,1728000,ViewmodelMode::Rest);CHECK("player2 inherited player1 aim",b.update(ib,s)&&near(s.aim,0));
 ia.key.weapon=0x5000;advance(ia,320000,ViewmodelMode::Aim);
 CHECK("changed weapon inherited old aim pose",a.update(ia,s)&&near(s.aim,0));
 ia.key.actor=0x6000;advance(ia,320000,ViewmodelMode::Aim);
 CHECK("changed actor inherited old pose",a.update(ia,s)&&near(s.aim,0));
 ++ia.key.generation;advance(ia,320000,ViewmodelMode::Aim);
 CHECK("new resource generation inherited old pose",a.update(ia,s)&&near(s.aim,0));
}
void rejected_frames(){
 ViewmodelTransition state;auto in=input();ViewmodelSample s;
 CHECK("initial rest",state.update(in,s));advance(in,1728000,ViewmodelMode::Aim);CHECK("halfway",state.update(in,s)&&near(s.aim,.5f));
 CHECK("same sample advanced twice",state.update(in,s)&&near(s.aim,.5f));
 auto old=in;--old.frame;--old.tick;auto out=sentinel();CHECK("old frame accepted",!state.update(old,out));unchanged(out);
 old=in;--old.tick;++old.frame;out=sentinel();CHECK("backward clock accepted",!state.update(old,out));unchanged(out);
 old=in;--old.frame;--old.tick;old.mode=ViewmodelMode::Scope;out=sentinel();
 CHECK("old scope sample accepted",!state.update(old,out));unchanged(out);
 advance(in,1728000,ViewmodelMode::Aim);CHECK("stale rejection reset current owner",state.update(in,s)&&near(s.aim,1));
 advance(in,4800001,ViewmodelMode::Aim);CHECK("pause gap reused old pose",state.update(in,s)&&near(s.aim,0));
 advance(in,1728000,ViewmodelMode::Aim);CHECK("gap failed to reacquire",state.update(in,s)&&near(s.aim,.5f));
 for(auto mode:{ViewmodelMode::Scope,ViewmodelMode::Native,static_cast<ViewmodelMode>(255)}){
  in.mode=mode;out=sentinel();CHECK("native/scope/invalid route remained rendered",!state.update(in,out));unchanged(out);
 }
 in=input();in.enabled=false;out=sentinel();CHECK("disabled view rendered",!state.update(in,out));unchanged(out);
 for(unsigned bad=0;bad<5;++bad){in=input();if(bad==0)in.key.actor=0;if(bad==1)in.key.weapon=0;if(bad==2)in.key.generation=0;if(bad==3)in.frame=0;if(bad==4)in.tick=0;
  out=sentinel();CHECK("invalid ownership/time rendered",!state.update(in,out));unchanged(out);
 }
 in=input();in.mode=ViewmodelMode::Aim;CHECK("reset must reacquire from corner",state.update(in,s)&&near(s.aim,0));
 state.reset();CHECK("explicit reset retains state",state.update(in,s)&&near(s.aim,0));
}
ViewVec3 apply(const ViewMatrix3x4& m,ViewVec3 p){return {m.m[0][0]*p.x+m.m[0][1]*p.y+m.m[0][2]*p.z+m.m[0][3],m.m[1][0]*p.x+m.m[1][1]*p.y+m.m[1][2]*p.z+m.m[1][3],m.m[2][0]*p.x+m.m[2][1]*p.y+m.m[2][2]*p.z+m.m[2][3]};}
void point(const ViewVec3& p,float x,float y,float z){CHECK("wrong composed camera-relative point",near(p.x,x)&&near(p.y,y)&&near(p.z,z));}
void geometry(){
 constexpr float fov=1.57079632679f;const ViewMatrix3x4 id{{{1,0,0,0},{0,1,0,0},{0,0,1,0}}};ViewMatrix3x4 out;
 for(float aspect:{16.f/9.f,8.f/9.f}){
  CHECK("corner matrix rejected",viewmodel_matrix(id,id,fov,aspect,2,0,out));auto p=apply(out,{});
  CHECK("resting sight reference moved outside lower-right viewport anchor",near((p.x/(p.z*aspect)+1)*.5f,.8f)&&near((1-p.y/p.z)*.5f,.85f));
  CHECK("ADS matrix rejected",viewmodel_matrix(id,id,fov,aspect,2,1,out));point(apply(out,{}),0,0,2);
  // Native animation residue stays native relative to its stable source reference.
  point(apply(out,{0,.1f,-.05f}),0,.1f,1.95f);
 }
 const ViewMatrix3x4 source{{{0,0,2,10},{0,2,0,20},{-2,0,0,30}}};
 const ViewMatrix3x4 camera{{{0,0,1,-5},{0,1,0,6},{-1,0,0,8}}};
 const auto before_source=source,before_camera=camera;
 CHECK("scaled source/rotated camera rejected",viewmodel_matrix(source,camera,fov,16.f/9.f,2,1,out));
 point(apply(out,{10,20,30}),-3,6,8);point(apply(out,{9.9f,20.2f,30}),-3.05f,6.1f,8);
 CHECK("native source matrices changed",!std::memcmp(&source,&before_source,sizeof(source))&&!std::memcmp(&camera,&before_camera,sizeof(camera)));
 auto alias=source;CHECK("aliased matrix output rejected",viewmodel_matrix(alias,camera,fov,16.f/9.f,2,1,alias));point(apply(alias,{10,20,30}),-3,6,8);
}
void sustained_aim_gap(){
 for(bool enabled:{false,true}){
  ViewmodelTransition state;ViewmodelSample out{};auto in=input();
  CHECK("rest",state.update(in,out,enabled));advance(in,3456000,ViewmodelMode::Aim);
  CHECK("raise",state.update(in,out,enabled)&&near(out.aim,1));
  advance(in,9600000,ViewmodelMode::Fire);CHECK("settled aim gap policy",state.update(in,out,enabled)&&near(out.aim,enabled?1.f:0.f));
  advance(in,9600000,ViewmodelMode::Reload);CHECK("reload gap",state.update(in,out,enabled)&&near(out.aim,0));
  advance(in,1728000,ViewmodelMode::Aim);CHECK("partial raise",state.update(in,out,enabled)&&near(out.aim,.5f));
  advance(in,9600000,ViewmodelMode::Aim);CHECK("partial raise after gap",state.update(in,out,enabled)&&near(out.aim,0));
 }
}
void bad_geometry(){
 const ViewMatrix3x4 id{{{1,0,0,0},{0,1,0,0},{0,0,1,0}}};const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
 auto verify=[&](const ViewMatrix3x4& source,const ViewMatrix3x4& cam,float fov,float aspect,float depth,float aim){auto out=id;out.m[0][3]=42;const auto before=out;
  CHECK("bad geometry was accepted",!viewmodel_matrix(source,cam,fov,aspect,depth,aim,out));CHECK("failure partially replaced draw matrix",!std::memcmp(&out,&before,sizeof(out)));
 };
 for(float f:{0.f,-1.f,3.14159265f,nan,inf})verify(id,id,f,1,2,0);
 for(float a:{0.f,-1.f,nan,inf})verify(id,id,1,a,2,0);
 for(float d:{0.f,-1.f,nan,inf})verify(id,id,1,1,d,0);
 for(float a:{-.01f,1.01f,nan,inf})verify(id,id,1,1,2,a);
 auto bad=id;bad.m[0][0]=nan;verify(bad,id,1,1,2,0);bad={};verify(bad,id,1,1,2,0);
 bad=id;bad.m[0][0]=2;verify(id,bad,1,1,2,0);bad=id;bad.m[0][0]=-1;verify(id,bad,1,1,2,0);
}
int main(){sustained_aim_gap();transitions();reload_corner();rates_and_identity();rejected_frames();geometry();bad_geometry();std::puts("viewmodel presentation: all cases passed");}
#endif
