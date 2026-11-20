// Evaluate neutral layer 0 (ready 0x51A) and the neutral waist root, when
// present, into private channel values. Nothing changes the live pose/layers.
struct ReadyClip {Address tracks=0;unsigned count=0,frames=0;};
bool clip(Address table,unsigned index,ReadyClip& c,bool required){
 unsigned short count=0;Address record=0;
 if(!memory.get(table,6,count)||count>4096)return false;
 if(index>=count)return !required;
 if(!memory.get(table,8+index*8,record))return false;
 if(!record)return !required;
 return memory.get(record,0,c.tracks)&&memory.get(record,8,c.count)&&c.count&&c.count<=512
  &&memory.get(record,12,c.frames)&&c.frames>=1&&c.frames<=65536&&memory.range(c.tracks,c.count*0x30);
}
bool at_zero(const std::uint8_t* t,unsigned format,re5::GaitValue& result){
 using fps_mesh::load;
 if(format!=1&&format!=2){
  const unsigned stride=format==6?8u:format==5||format==7||format==11||format==12?4u:format==15?5u:0u;
  const auto bytes=load<unsigned>(t+8);const auto keys=load<Address>(t+0x10),quant=load<Address>(t+0x28);
  if(!stride||bytes<stride||bytes>0x100000||bytes%stride||!memory.range(keys,bytes)||!memory.range(quant,32))return false;
  // A newly initialized native cursor samples only the first key at frame zero.
  for(unsigned i=0;i<8;++i)if(!std::isfinite(load<float>(reinterpret_cast<const void*>(quant+i*4))))return false;
 }
 auto& backend=gait_runtime.backend;alignas(16) std::uint8_t cursor[32]{};
 return backend.init&&backend.sample&&backend.init(backend.context,cursor,reinterpret_cast<Address>(t))&&backend.sample(backend.context,cursor,0.f,result)
  &&std::isfinite(result.x)&&std::isfinite(result.y)&&std::isfinite(result.z)&&std::isfinite(result.w);
}
struct Channels {
 re5::GaitValue q{0,0,0,1},t{0,0,0,0},s{1,1,1,0};unsigned present=0;
};
bool channels(const ReadyClip& c,unsigned logical,Channels& result,bool root_only){
 const auto* records=reinterpret_cast<const std::uint8_t*>(c.tracks);
 for(unsigned i=0;i<c.count;++i){
  const auto* t=records+i*0x30;const unsigned word=fps_mesh::load<unsigned>(t),type=(word>>8)&255;
  if((word>>24)!=logical||(root_only?type!=1:type>2))continue;
  if((result.present&(1u<<type))||fps_mesh::load<float>(t+4)!=1.f)return false;
  if(!at_zero(t,word&255,type==0?result.q:type==1?result.t:result.s))return false;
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
bool authored_grip(const Pass& p,unsigned id,unsigned joint,Matrix& grip){
 std::uint8_t sex=0,hand=0,force_left=0,force_right=0;std::uint16_t order=0;
 unsigned parent=0,row=0;Address inventory=0;
 if(!api.euler||!memory.get(p.actor,0x2700,sex)||sex>1||!memory.get(p.actor,0x2701,hand)||hand>1
  ||!memory.get(p.weapon,0x2883,force_left)||force_left||!memory.get(p.weapon,0x2884,force_right)||force_right
  ||!memory.get(p.actor,hand?0x363c:0x3638,parent)||parent!=joint||!memory.get(p.weapon,0x54,order)||order>5
  ||!memory.get(main_base,0x1aaef28,inventory)||inventory!=main_base+0x1cfc510
  ||!memory.get(inventory,(id&255)*0x50+0x44,row)||row>=57)return false;
 const auto attach=main_base+0x1cf9de0+row*0xb0;
 const unsigned offset=0x10+sex*0x40+hand*0x20;
 Vec position{},angles{},scale{};
 if(!memory.get(attach,offset,position)||!memory.get(attach,offset+0x10,angles)||!memory.get(attach,sex?0xa0:0x90,scale)
  ||!re5::camera_detail::finite(position)||!re5::camera_detail::finite(angles)||!re5::camera_detail::finite(scale))return false;
 for(float v:scale)if(v<=0.f||v>100.f)return false;
 alignas(16) std::uint8_t owned[0x80]{};std::memcpy(owned+0x54,&order,2);api.euler(owned,angles.data());
 const auto q=fps_mesh::load<re5::GaitValue>(owned+0x70);
 const double norm=double(q.x)*q.x+double(q.y)*q.y+double(q.z)*q.z+double(q.w)*q.w;
 if(!std::isfinite(norm)||std::fabs(norm-1)>.01)return false;
 grip={};grip.m[3][3]=1;rotation(q,grip);
 for(unsigned i=0;i<3;++i){grip.m[3][i]=position[i];for(unsigned j=0;j<3;++j)grip.m[i][j]*=scale[i];}
 return affine(grip);
}
bool ready_hand(const Pass& p,const fps_mesh::Resource& body,unsigned hand,Matrix& result){
 Address resource=0,weapon_resource=0,table=0,local=0,live_map=0;std::uint8_t sex=0,mirror=0,index=255;
 if(!memory.get(p.actor,0x2700,sex)||sex>1||!memory.get(p.actor,0x2701,mirror)||mirror>1||!memory.get(p.actor,0x15d0,resource)
  ||!memory.get(p.weapon,sex?0x15b8:0x15b0,weapon_resource)||!resource||weapon_resource!=resource||!memory.get(resource,0x70,table)
  ||!memory.get(body.rmodel,0x80,local)||!memory.range(local,body.bone_count*64)
  ||hand>255||!memory.get(body.rmodel,0x160+hand,index)||index>=body.bone_count||!memory.get(p.actor,0x8d0,live_map))return false;
 ReadyClip ready{},waist{};
 if(!clip(table,0x1a,ready,true)||!clip(table,0x3d,waist,false))return false;
 std::array<unsigned,24> path{};unsigned depth=0;const auto* hierarchy=reinterpret_cast<const std::uint8_t*>(body.hierarchy);
 for(unsigned j=index;j!=255;j=hierarchy[j*24+1]){
  if(j>=body.bone_count||depth==path.size())return false;
  path[depth++]=j;
 }
 Matrix accum{};for(unsigned i=0;i<4;++i)accum.m[i][i]=1;
 while(depth){
  const unsigned j=path[--depth];const auto target=body.bones+j*0xc0;
  unsigned source=j;
  if(mirror){
   std::uint8_t reflected=255,reverse=255;
   if(!memory.get(target,0xa4,reflected)||reflected>=body.bone_count||hierarchy[j*24+2]!=reflected
    ||!memory.get(body.bones+reflected*0xc0,0xa4,reverse)||reverse!=j)return false;
   source=reflected;
  }
  const unsigned id=hierarchy[source*24];std::uint8_t mapped=255,live_id=255;
  if(!memory.get(live_map,id,mapped)||mapped!=source||!memory.get(body.bones+source*0xc0,0xa3,live_id)||live_id!=id)return false;
  Matrix original{};if(!memory.get(local,j*64,original)||!affine(original))return false;
  // Both qualified default hand chains have identity local bind rotation.
  for(unsigned a=0;a<3;++a)for(unsigned b=0;b<3;++b)if(std::fabs(original.m[a][b]-(a==b?1.f:0.f))>.0001f)return false;
  Channels value;if(!channels(ready,id,value,false))return false;
  if(!id&&waist.count){Channels override_root;
   if(!channels(waist,0,override_root,true))return false;
   if(override_root.present&2){value.t=override_root.t;value.present|=2;}
  }
  if(mirror&&(value.present&3)){
   auto& backend=gait_runtime.backend;
   if(!backend.mirror||!backend.mirror(backend.context,p.actor,target,value.present&2?&value.t:nullptr,value.present&1?&value.q:nullptr))return false;
  }
  const auto q=value.q;const double norm=double(q.x)*q.x+double(q.y)*q.y+double(q.z)*q.z+double(q.w)*q.w;
  if(!std::isfinite(norm)||std::fabs(norm-1)>.01||value.s.x!=1||value.s.y!=1||value.s.z!=1)return false;
  Matrix m=original;rotation(value.q,m);
  if(value.present&2){m.m[3][0]=value.t.x;m.m[3][1]=value.t.y;m.m[3][2]=value.t.z;}
  if(!affine(m))return false;
  accum=product(m,accum);
 }
 result=accum;return affine(result);
}
