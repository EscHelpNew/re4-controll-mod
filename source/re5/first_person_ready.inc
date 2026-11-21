// Evaluate neutral layer 0 (ready 0x51A) and the neutral waist root, when
// present, into private channel values. Nothing changes the live pose/layers.
struct ReadyClip {Address tracks=0;unsigned count=0,frames=0;};
bool clip(Address table,unsigned index,ReadyClip& c,bool required, fps_probe::Ready trace={}){
 unsigned short count=0;Address record=0;
 if(!trace.get(table,6,count)||count>4096)return trace.reject();
 if(index>=count)return trace.check(!required);
 if(!trace.get(table,8+index*8,record))return trace.reject();
 if(!record)return trace.check(!required);
 return trace.check(trace.get(record,0,c.tracks)&&trace.get(record,8,c.count)&&c.count&&c.count<=512
  &&trace.get(record,12,c.frames)&&c.frames>=1&&c.frames<=65536&&trace.range(c.tracks,c.count*0x30));
}
bool at_zero(const std::uint8_t* t,unsigned format,re5::GaitValue& result, fps_probe::Ready trace={}){
 if(format!=1&&format!=2){
  const unsigned stride=format==6?8u:format==5||format==7||format==11||format==12?4u:format==15?5u:0u;
  const auto bytes=trace.raw<unsigned>(t+8);const auto keys=trace.raw<Address>(t+0x10),quant=trace.raw<Address>(t+0x28);
  if(!stride||bytes<stride||bytes>0x100000||bytes%stride||!trace.range(keys,bytes)||!trace.range(quant,32))return trace.reject();
  // A newly initialized native cursor samples only the first key at frame zero.
  for(unsigned i=0;i<8;++i)if(!std::isfinite(trace.raw<float>(reinterpret_cast<const void*>(quant+i*4))))return trace.reject();
 }
 auto& backend=gait_runtime.backend;alignas(16) std::uint8_t cursor[32]{};
 return trace.check(backend.init&&backend.sample&&backend.init(backend.context,cursor,reinterpret_cast<Address>(t))&&backend.sample(backend.context,cursor,0.f,result)
  &&std::isfinite(result.x)&&std::isfinite(result.y)&&std::isfinite(result.z)&&std::isfinite(result.w));
}
struct Channels {
 re5::GaitValue q{0,0,0,1},t{0,0,0,0},s{1,1,1,0};unsigned present=0;
};
bool channels(const ReadyClip& c,unsigned logical,Channels& result,bool root_only, fps_probe::Ready trace={}){
 const auto* records=reinterpret_cast<const std::uint8_t*>(c.tracks);
 for(unsigned i=0;i<c.count;++i){
  const auto* t=records+i*0x30;const unsigned word=trace.raw<unsigned>(t),type=(word>>8)&255;
  if((word>>24)!=logical||(root_only?type!=1:type>2))continue;
  if((result.present&(1u<<type))||trace.raw<float>(t+4)!=1.f)return trace.reject();
  if(!at_zero(t,word&255,type==0?result.q:type==1?result.t:result.s,trace))return trace.reject();
  result.present|=1u<<type;
 }
 return true;
}
void rotation(const re5::GaitValue& q,Matrix& m){
  const auto x=q.x,y=q.y,z=q.z,w=q.w;

  m.m[0][0]=1-2*(y*y+z*z);m.m[0][1]=2*(x*y+w*z);m.m[0][2]=2*(x*z-w*y);
  m.m[1][0]=2*(x*y-w*z);m.m[1][1]=1-2*(x*x+z*z);m.m[1][2]=2*(y*z+w*x);
  m.m[2][0]=2*(x*z+w*y);m.m[2][1]=2*(y*z-w*x);m.m[2][2]=1-2*(x*x+y*y);
}
bool authored_grip(const Pass& p,unsigned id,unsigned joint,Matrix& grip, fps_probe::Ready trace={}){
 std::uint8_t sex=0,hand=0,force_left=0,force_right=0;std::uint16_t order=0;
 unsigned parent=0,row=0;Address inventory=0;
 if(!api.euler||!trace.get(p.actor,0x2700,sex)||sex>1||!trace.get(p.actor,0x2701,hand)||hand>1
  ||!trace.get(p.weapon,0x2883,force_left)||force_left||!trace.get(p.weapon,0x2884,force_right)||force_right
  ||!trace.get(p.actor,hand?0x363c:0x3638,parent)||parent!=joint||!trace.get(p.weapon,0x54,order)||order>5
  ||!trace.get(main_base,0x1aaef28,inventory)||inventory!=main_base+0x1cfc510
  ||!trace.get(inventory,(id&255)*0x50+0x44,row)||row>=57)return trace.reject();
 const auto attach=main_base+0x1cf9de0+row*0xb0;
 const unsigned offset=0x10+sex*0x40+hand*0x20;
 Vec position{},angles{},scale{};
 if(!trace.get(attach,offset,position)||!trace.get(attach,offset+0x10,angles)||!trace.get(attach,sex?0xa0:0x90,scale)
  ||!re5::camera_detail::finite(position)||!re5::camera_detail::finite(angles)||!re5::camera_detail::finite(scale))return trace.reject();
 for(float v:scale)if(v<=0.f||v>100.f)return trace.reject();
 alignas(16) std::uint8_t owned[0x80]{};std::memcpy(owned+0x54,&order,2);api.euler(owned,angles.data());
 const auto q=fps_mesh::load<re5::GaitValue>(owned+0x70);
 const double norm=double(q.x)*q.x+double(q.y)*q.y+double(q.z)*q.z+double(q.w)*q.w;
 if(!std::isfinite(norm)||std::fabs(norm-1)>.01)return trace.reject();
 grip={};grip.m[3][3]=1;rotation(q,grip);
 for(unsigned i=0;i<3;++i){grip.m[3][i]=position[i];for(unsigned j=0;j<3;++j)grip.m[i][j]*=scale[i];}
 return trace.check(affine(grip));
}
bool ready_hand(const Pass& p,const fps_mesh::Resource& body,unsigned hand,Matrix& result, fps_probe::Ready trace={}){
 Address resource=0,weapon_resource=0,table=0,local=0,live_map=0;std::uint8_t sex=0,mirror=0,index=255;
 if(!trace.get(p.actor,0x2700,sex)||sex>1||!trace.get(p.actor,0x2701,mirror)||mirror>1||!trace.get(p.actor,0x15d0,resource)
  ||!trace.get(p.weapon,sex?0x15b8:0x15b0,weapon_resource)||!resource||weapon_resource!=resource||!trace.get(resource,0x70,table)
  ||!trace.get(body.rmodel,0x80,local)||!trace.range(local,body.bone_count*64)
  ||hand>255||!trace.get(body.rmodel,0x160+hand,index)||index>=body.bone_count||!trace.get(p.actor,0x8d0,live_map))return trace.reject();
 ReadyClip ready{},waist{};
 if(!clip(table,0x1a,ready,true,trace)||!clip(table,0x3d,waist,false,trace))return trace.reject();
 std::array<unsigned,24> path{};unsigned depth=0;const auto* hierarchy=reinterpret_cast<const std::uint8_t*>(body.hierarchy);
 for(unsigned j=index;j!=255;j=trace.raw<std::uint8_t>(hierarchy+j*24+1)){
  if(j>=body.bone_count||depth==path.size())return trace.reject();
  path[depth++]=j;
 }
 Matrix accum{};for(unsigned i=0;i<4;++i)accum.m[i][i]=1;
 while(depth){
  const unsigned j=path[--depth];const auto target=body.bones+j*0xc0;
  unsigned source=j;
  if(mirror){
   std::uint8_t reflected=255,reverse=255;
   if(!trace.get(target,0xa4,reflected)||reflected>=body.bone_count||trace.raw<std::uint8_t>(hierarchy+j*24+2)!=reflected
    ||!trace.get(body.bones+reflected*0xc0,0xa4,reverse)||reverse!=j)return trace.reject();
   source=reflected;
  }
  const unsigned id=trace.raw<std::uint8_t>(hierarchy+source*24);std::uint8_t mapped=255,live_id=255;
  if(!trace.get(live_map,id,mapped)||mapped!=source||!trace.get(body.bones+source*0xc0,0xa3,live_id)||live_id!=id)return trace.reject();
  Matrix original{};if(!trace.get(local,j*64,original)||!affine(original))return trace.reject();
  // Both qualified default hand chains have identity local bind rotation.
  for(unsigned a=0;a<3;++a)for(unsigned b=0;b<3;++b)if(std::fabs(original.m[a][b]-(a==b?1.f:0.f))>.0001f)return trace.reject();
  Channels value;if(!channels(ready,id,value,false,trace))return trace.reject();
  if(!id&&waist.count){Channels override_root;
   if(!channels(waist,0,override_root,true,trace))return trace.reject();
   if(override_root.present&2){value.t=override_root.t;value.present|=2;}
  }
  if(mirror&&(value.present&3)){
   auto& backend=gait_runtime.backend;
   if(!backend.mirror||!backend.mirror(backend.context,p.actor,target,value.present&2?&value.t:nullptr,value.present&1?&value.q:nullptr))return trace.reject();
  }
  const auto q=value.q;const double norm=double(q.x)*q.x+double(q.y)*q.y+double(q.z)*q.z+double(q.w)*q.w;
  if(!std::isfinite(norm)||std::fabs(norm-1)>.01||value.s.x!=1||value.s.y!=1||value.s.z!=1)return trace.reject();
  Matrix m=original;rotation(value.q,m);
  if(value.present&2){m.m[3][0]=value.t.x;m.m[3][1]=value.t.y;m.m[3][2]=value.t.z;}
  if(!affine(m))return trace.reject();
  accum=product(m,accum);
 }
 result=accum;return trace.check(affine(result));
}
