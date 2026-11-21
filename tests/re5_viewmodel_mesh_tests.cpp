#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <limits>
#if __has_include("re5/viewmodel_mesh.hpp")
#include "re5/viewmodel_mesh.hpp"
#endif

int main(){
#ifdef RE5_VIEWMODEL_MESH_HPP
 using namespace re5::viewmodel;
 std::array<std::uint8_t,6*28> vertices{};
 std::array<std::uint8_t,256> arm{};
 arm[1]=1;
 const std::uint8_t bones=4;
 for(unsigned i=0;i<6;++i){
  auto* v=vertices.data()+i*28;
  const std::int16_t weight=32767;
  std::memcpy(v+6,&weight,2);
  v[16]=1;
 }
 vertices[4*28+16]=2; // Torso on one triangle of a shared primitive.
 const std::uint16_t indices[]{10,11,12,13,14,15,65535,15,12,10};
 SkinStrip strip{vertices.data(),vertices.size(),28,10,6,Declaration::Skin4,indices,10,bones,arm.data()};
 std::array<std::uint16_t,32> out{};
 std::uint32_t used=0;
 assert(partition(strip,out.data(),out.size(),used));
 const std::uint16_t expected[]{10,11,12,12,11,13,15,12,10};
 assert(used==9&&std::equal(out.begin(),out.begin()+used,expected));
 assert(!partition(strip,out.data(),8,used)&&used==0);
 auto invalid=strip;invalid.stride=36;assert(!partition(invalid,out.data(),32,used));
 invalid=strip;invalid.bytes--;assert(!partition(invalid,out.data(),32,used));
 invalid=strip;invalid.first=11;assert(!partition(invalid,out.data(),32,used));
 vertices[3*28+17]=4;assert(!partition(strip,out.data(),32,used));vertices[3*28+17]=0;
 // A triangle spanning the two arms is never a forearm surface.
 arm[2]=4;
 assert(partition(strip,out.data(),out.size(),used)&&used==9);
 arm[2]=0;
 const std::int16_t nearly_full=32766;std::memcpy(vertices.data()+6,&nearly_full,2);
 assert(partition(strip,out.data(),32,used)&&used==9);
 const std::uint16_t smallest=1;std::memcpy(vertices.data()+24,&smallest,2); // Explicit half denormal belongs to torso.
 assert(partition(strip,out.data(),32,used)&&used==3);
 const std::uint16_t nan=0x7e00;std::memcpy(vertices.data()+24,&nan,2);
 assert(!partition(strip,out.data(),32,used));
#else
 assert(false&&"No RE5 CPU arm partition for mixed native strips");
#endif
}
