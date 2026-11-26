#pragma once
#include "view.hpp"
#include <cstdint>

namespace re4 {
// CPU-only presentation. Engine adapters must qualify their actual action,
// resource generation, submitted scene and native main-view owner first.
enum class ViewmodelMode : std::uint8_t {Rest,Aim,Fire,Reload,Knife,Scope,Native};
struct ViewmodelKey {
 std::uintptr_t actor=0,weapon=0;std::uint64_t generation=0;
 bool operator==(const ViewmodelKey& other) const{return actor==other.actor&&weapon==other.weapon&&generation==other.generation;}
};
struct ViewmodelInput {
 ViewmodelKey key{};std::uint64_t frame=0,tick=0;ViewmodelMode mode=ViewmodelMode::Native;bool enabled=false;
};
struct ViewmodelSample {
 ViewmodelKey key{};std::uint64_t frame=0,tick=0;float aim=0;bool visible=false;
};
class ViewmodelTransition {
 static constexpr std::uint64_t transition_ticks=3456000,maximum_gap=4800000; //180ms/250ms at19.2MHz
 ViewmodelSample sample_{};ViewmodelMode mode_=ViewmodelMode::Native;double phase_=0;bool active_=false;
public:
 void reset(){sample_={};mode_=ViewmodelMode::Native;phase_=0;active_=false;}
 bool update(const ViewmodelInput& in,ViewmodelSample& out,bool keep_settled_aim=false){
  if(!in.enabled){reset();return false;}
  const bool same=active_&&sample_.key==in.key;
  // A previous submitted scene cannot revoke a newer accepted view.
  if(same&&(in.frame<sample_.frame||in.tick<sample_.tick))return false;
  if(unsigned(in.mode)>=unsigned(ViewmodelMode::Scope)||!in.key.actor||!in.key.weapon
   ||!in.key.generation||!in.frame||!in.tick){reset();return false;}
  if(same&&in.frame==sample_.frame){
   if(in.tick==sample_.tick&&in.mode==mode_){out=sample_;return true;}
   // Native reload can supersede an earlier shot observation in this scene.
   // Later held-aim observations cannot reverse that same-frame decision.
   if(in.mode!=ViewmodelMode::Reload||mode_==ViewmodelMode::Reload)return false;
  }
  double next=phase_;
  const bool aimed=in.mode==ViewmodelMode::Aim||in.mode==ViewmodelMode::Fire;
  if(!same)next=0;
  else if(in.tick-sample_.tick>maximum_gap){
   const bool was_aimed=mode_==ViewmodelMode::Aim||mode_==ViewmodelMode::Fire;
   next=keep_settled_aim&&aimed&&was_aimed&&phase_==1?1:0;
  }
  else if(in.mode==ViewmodelMode::Reload)next=0;
  else{
   const double step=double(in.tick-sample_.tick)/double(transition_ticks);
   next=std::clamp(next+(aimed?step:-step),0.,1.);
  }
  ViewmodelSample value{in.key,in.frame,in.tick,float(next*next*(3-2*next)),true};
  sample_=value;phase_=next;mode_=in.mode;active_=true;out=value;return true;
 }
};
namespace viewmodel_detail {
inline bool camera_basis(const ViewMatrix3x4& matrix){
 for(const auto& row:matrix.m)for(float v:row)if(!std::isfinite(v))return false;
 for(unsigned i=0;i<3;++i)for(unsigned j=i;j<3;++j){
  double dot=0;for(unsigned k=0;k<3;++k)dot+=double(matrix.m[k][i])*matrix.m[k][j];
  if(std::fabs(dot-(i==j?1.:0.))>.005)return false;
 }
 const double determinant=double(matrix.m[0][0])*(double(matrix.m[1][1])*matrix.m[2][2]-double(matrix.m[1][2])*matrix.m[2][1])
  -double(matrix.m[0][1])*(double(matrix.m[1][0])*matrix.m[2][2]-double(matrix.m[1][2])*matrix.m[2][0])
  +double(matrix.m[0][2])*(double(matrix.m[1][0])*matrix.m[2][1]-double(matrix.m[1][1])*matrix.m[2][0]);
 return std::isfinite(determinant)&&determinant>.99&&determinant<1.01;
}
inline bool inverse(const ViewMatrix3x4& matrix,double (&out)[3][4]){
 double scale=0;
 for(unsigned i=0;i<3;++i)for(unsigned j=0;j<4;++j){
  if(!std::isfinite(matrix.m[i][j]))return false;
  if(j<3)scale=std::max(scale,std::fabs(double(matrix.m[i][j])));
 }
 if(!(scale>0))return false;
 double a[3][3];for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)a[i][j]=matrix.m[i][j]/scale;
 const double c00=a[1][1]*a[2][2]-a[1][2]*a[2][1],c01=a[1][2]*a[2][0]-a[1][0]*a[2][2],c02=a[1][0]*a[2][1]-a[1][1]*a[2][0];
 const double determinant=a[0][0]*c00+a[0][1]*c01+a[0][2]*c02;
 if(!std::isfinite(determinant)||std::fabs(determinant)<=1e-12)return false;
 const double divisor=determinant*scale;
 out[0][0]=c00/divisor;out[0][1]=(a[0][2]*a[2][1]-a[0][1]*a[2][2])/divisor;out[0][2]=(a[0][1]*a[1][2]-a[0][2]*a[1][1])/divisor;
 out[1][0]=c01/divisor;out[1][1]=(a[0][0]*a[2][2]-a[0][2]*a[2][0])/divisor;out[1][2]=(a[0][2]*a[1][0]-a[0][0]*a[1][2])/divisor;
 out[2][0]=c02/divisor;out[2][1]=(a[0][1]*a[2][0]-a[0][0]*a[2][1])/divisor;out[2][2]=(a[0][0]*a[1][1]-a[0][1]*a[1][0])/divisor;
 for(unsigned i=0;i<3;++i){out[i][3]=0;for(unsigned j=0;j<3;++j)out[i][3]-=out[i][j]*matrix.m[j][3];}
 return true;
}
}
// Source reference follows the actor root but excludes animation residuals.
// Its +Z is the qualified weapon sight axis. Current animated arm/weapon
// transforms retain their residuals when multiplied by this draw-only delta.
// Camera columns are right/up/forward; FOV is vertical radians, depth is in
// native world units. Engine adapters remain responsible for clip clearance.
inline bool viewmodel_matrix(const ViewMatrix3x4& source_reference,const ViewMatrix3x4& camera_world,
 float vertical_fov_radians,float aspect,float depth,float aim,ViewMatrix3x4& out){
 if(!std::isfinite(vertical_fov_radians)||vertical_fov_radians<=0||vertical_fov_radians>=3.14159265f
  ||!std::isfinite(aspect)||aspect<=0||!std::isfinite(depth)||depth<=0
  ||!std::isfinite(aim)||aim<0||aim>1||!viewmodel_detail::camera_basis(camera_world))return false;
 double inverse[3][4];if(!viewmodel_detail::inverse(source_reference,inverse))return false;
 const double tangent=std::tan(double(vertical_fov_radians)*.5);
 const double local[3]={.6*(1-double(aim))*depth*tangent*aspect,-.7*(1-double(aim))*depth*tangent,depth};
 double target[3][4];
 for(unsigned i=0;i<3;++i){
  target[i][3]=camera_world.m[i][3];
  for(unsigned j=0;j<3;++j){target[i][j]=camera_world.m[i][j];target[i][3]+=target[i][j]*local[j];}
 }
 ViewMatrix3x4 value{};
 for(unsigned i=0;i<3;++i)for(unsigned j=0;j<4;++j){
  double v=j==3?target[i][3]:0.;for(unsigned k=0;k<3;++k)v+=target[i][k]*inverse[k][j];
  value.m[i][j]=float(v);if(!std::isfinite(value.m[i][j]))return false;
 }
 out=value;return true;
}
}
