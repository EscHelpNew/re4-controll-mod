#include "re5/identity_profile.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#undef assert
#define assert(c) do{if(!(c)){std::fprintf(stderr,"RE5 profile line %d: %s\n",__LINE__,#c);std::exit(1);}}while(false)
template<class Sites>void seed(std::vector<std::uint8_t>& bytes,std::size_t offset,const re5::profile::BuildId& id,const Sites& sites){
 std::memcpy(bytes.data()+offset,id.data(),id.size());for(auto site:sites)std::memcpy(bytes.data()+site.offset,&site.instruction,4);
}
int main(){
 using namespace re5::profile;
 std::vector<std::uint8_t> main(main_size),sdk(sdk_size);
 seed(main,build_id_offset,build_id,main_sites);seed(sdk,sdk_build_id_offset,sdk_build_id,sdk_sites);
 assert(matches(main.data(),main.size())&&sdk_matches(sdk.data(),sdk.size()));
 assert(!matches(nullptr,main.size())&&!matches(main.data(),main_size-1));
 assert(!sdk_matches(nullptr,sdk.size())&&!sdk_matches(sdk.data(),sdk_size-1));
 for(unsigned i=0;i<32;++i){main[build_id_offset+i]^=1;assert(!matches(main.data(),main.size()));main[build_id_offset+i]^=1;}
 for(auto site:main_sites){main[site.offset]^=1;assert(!matches(main.data(),main.size()));main[site.offset]^=1;}
 for(auto site:sdk_sites){sdk[site.offset]^=1;assert(!sdk_matches(sdk.data(),sdk.size()));sdk[site.offset]^=1;}
 std::vector<std::uint8_t> old(main_size);
 seed(old,legacy_build_id_offset,legacy_build_id,legacy_main_sites);
 assert(detect(old.data(),old.size())==Build::Legacy&&detect(main.data(),main.size())==Build::Latest);
 for(unsigned i=0;i<32;++i){old[legacy_build_id_offset+i]^=1;assert(!matches(old.data(),old.size()));old[legacy_build_id_offset+i]^=1;}
 for(auto site:legacy_main_sites){old[site.offset]^=1;assert(!matches(old.data(),old.size()));old[site.offset]^=1;}
 assert(!matches(old.data(),main_size-1));
 selected_build=Build::Legacy;
 assert(offset<0x7CA660>()==0x7CA2E0&&offset<0x24AAE8>()==0x24A908&&offset<0x4D2FD0>()==0x4D2DF0);
 assert(offset<0x1CF8CC8>()==0x1CF8CC8&&legacy_offset(0x1234)==0);
 selected_build=Build::Latest;assert(offset<0x7CA660>()==0x7CA660);
 assert(!matches(sdk.data(),sdk.size()));
 for(auto build:{Build::Latest,Build::Legacy}){
  const auto mandatory=verified_words(build,false),core=verified_words(build,true),full=verified_words(build,true,true);
  assert(mandatory<core&&core<full);
  assert(verified_identity(build,2,mandatory,1)&&verified_identity(build,2,core,2)&&verified_identity(build,2,full,0));
  assert(!verified_identity(build,2,core,0)&&!verified_identity(build,2,full,2)&&!verified_identity(build,2,mandatory,2));
  assert(!verified_identity(build,1,full,0)&&!verified_identity(build,2,full,3)&&!verified_identity(Build::None,2,full,0));
  // Independent concrete Switch renderer contract. The temporary base
  // class has the same draw implementation, but is not the installed object.
  std::vector<std::uint8_t> fps_image(main_size);
  const auto sites=first_person_sites(build);
  for(std::size_t i=0;i<sites.count;++i)std::memcpy(fps_image.data()+sites.sites[i].offset,&sites.sites[i].instruction,4);
  const auto address=reinterpret_cast<std::uintptr_t>(fps_image.data());
  for(const auto& p:first_person_pointers(build)){const auto v=address+p.target;std::memcpy(fps_image.data()+p.offset,&v,8);}
  const auto target=build==Build::Latest?0x1114210u:0x11140b0u;
  for(const auto& cell:{std::pair<unsigned,unsigned>{0x1aab830,target},{0x1ce82a0,0x1cd4550}}){
   const auto v=address+cell.second;std::memcpy(fps_image.data()+cell.first,&v,8);
  }
  const auto install=build==Build::Latest?0x17a268u:0x17a088u;
  const std::uint32_t concrete_store=0xf90002c8;std::memcpy(fps_image.data()+install,&concrete_store,4);
  assert(first_person_matches(fps_image.data(),fps_image.size(),build));
  fps_image[0x1aab830]^=4;assert(!first_person_matches(fps_image.data(),fps_image.size(),build));fps_image[0x1aab830]^=4;
  fps_image[0x1ce82a0]^=8;assert(!first_person_matches(fps_image.data(),fps_image.size(),build));fps_image[0x1ce82a0]^=8;
  fps_image[install]^=1;assert(!first_person_matches(fps_image.data(),fps_image.size(),build));fps_image[install]^=1;
  // Independently pinned native optional-material constructor and bounds.
  const auto material_delta=build==Build::Legacy?0x160u:0u;
  for(const auto& word:{std::pair<unsigned,unsigned>{0xf74c2c,0xa909fe7f},
      {0xf750b4,0xf9400d0c},{0xf75d40,0x9240214a},{0xf7e4b0,0xf9402a88},{0xf7e76c,0x94084dd5},{0xf757ac,0x8b090149},{0xd06b98,0xb90072c8},{0xd06c98,0xb900f2c8}}){
   const auto at=word.first-material_delta;std::memcpy(fps_image.data()+at,&word.second,4);
   assert(first_person_matches(fps_image.data(),fps_image.size(),build));
   fps_image[at]^=1;assert(!first_person_matches(fps_image.data(),fps_image.size(),build));fps_image[at]^=1;
  }
  // Independently pinned native skeleton/envelope/visibility operands from
  // the paired original-image semantic audit; not obtained from the profile.
  for(const auto& word:{std::pair<unsigned,unsigned>
   {0xd06ea8u,0xb85303a8u},
   {0xd06eacu,0xb9026668u},
   {0xd06eb0u,0xb85343a8u},
   {0xd06eb4u,0xb9026a68u},
   {0xd06eb8u,0xb85383a8u},
   {0xd06ebcu,0xb9026e68u},
   {0xdc1228u,0x2d4006c0u},
   {0xdc1238u,0xbd400ac2u},
   {0xdc138cu,0x2d4006c0u},
   {0xdc1390u,0xbd400ac2u},
   {0xdc139cu,0xbd426663u},
   {0xdc13a0u,0xbd426a64u},
   {0xdc13a4u,0x1e233800u},
   {0xdc13a8u,0xbd426e65u},
   {0xdc13acu,0x1e243821u},
   {0xdc13b0u,0x1e253842u},
   {0xdc13b4u,0x1e200800u},
   {0xdc13b8u,0x1e210821u},
   {0xdc13bcu,0x1e212800u},
   {0xdc13c0u,0x1e220841u},
   {0xdc13c4u,0x1e212801u},
   {0xdc13c8u,0x1e21c020u},
   {0xdc13ccu,0x1e202000u},
   {0xdc13d0u,0xf90017ecu},
   {0xdc13d4u,0x540000c6u},
   {0xdc13d8u,0x1e290941u},
   {0xdc13dcu,0xf9409ea8u},
   {0xdc13e0u,0x9369b108u},
   {0xdc13e4u,0x36f80268u},
   {0xdc13e8u,0x14000007u},
   {0xdc1404u,0x1e380008u},
   {0xdc1408u,0xbd4192a2u},
   {0xdc140cu,0x1e220100u},
   {0xdc1410u,0x1e202040u},
   {0xdc1414u,0x54000065u},
   {0xdc1418u,0x321e03e8u},
   {0xdc141cu,0x14000005u},
   {0xdc1420u,0xbd4196a2u},
   {0xdc1424u,0x1e202040u},
   {0xdc1428u,0x321f03e8u},
   {0xdc142cu,0x1a9f4508u},
   {0xdc14c0u,0xb9003ffbu},
   {0xdc14c4u,0x12003f76u},
   {0xdc14c8u,0x12001d1bu},
   {0xdc14ecu,0x9101c319u},
   {0xdc14f0u,0x320003f8u},
   {0x1005678u,0xd101a3a0u},
   {0x100567cu,0x97f21525u},
   {0x1005680u,0x2a0003f5u},
   {0x1005684u,0x52801219u},
   {0x1005688u,0x79400fe8u},
   {0x100568cu,0x9bb97eb4u},
   {0x1005690u,0xb94023eau},
   {0x1005694u,0x0b081e89u},
   {0x100581cu,0xd101a3a0u},
   {0x1005820u,0x97f217f8u}}){
   const auto at=word.first-material_delta;std::memcpy(fps_image.data()+at,&word.second,4);
   assert(first_person_matches(fps_image.data(),fps_image.size(),build));
   fps_image[at]^=1;assert(!first_person_matches(fps_image.data(),fps_image.size(),build));fps_image[at]^=1;
  }
  // Native loader +80 local bind, parent MODEL indices and row FK.
  for(const auto& word:{std::pair<unsigned,unsigned>
   {0xdbed70u,0xf9408e68u},
   {0xdbed74u,0xb4000bc8u},
   {0xdbed78u,0xf9403917u},
   {0xdbed7cu,0xb9407914u},
   {0xdbed80u,0x91058109u},
   {0xdbed84u,0xf9404118u},
   {0xdbed88u,0xf9046a69u},
   {0xdbefc8u,0xb94002e9u},
   {0xdbefccu,0x92781d29u},
   {0xdbefd0u,0xf85f82c8u},
   {0xdbefd4u,0x9268bd08u},
   {0xdbefd8u,0xaa090108u},
   {0xdbefdcu,0xf81f82c8u},
   {0xdbf024u,0xb940030bu},
   {0xdbf028u,0xb81782cbu},
   {0xdbf02cu,0xb940070bu},
   {0xdbf030u,0xb817c2cbu},
   {0xdbf034u,0xb9400b0bu},
   {0xdbf038u,0xb81802cbu},
   {0xdbf03cu,0xb9400f0bu},
   {0xdbf040u,0xb81842cbu},
   {0xdbf044u,0xb940130bu},
   {0xdbf048u,0xb81882cbu},
   {0xdbf04cu,0xb940170bu},
   {0xdbf050u,0xb818c2cbu},
   {0xdbf054u,0xb9401b0bu},
   {0xdbf058u,0xb81902cbu},
   {0xdbf05cu,0xb9401f0bu},
   {0xdbf060u,0xb81942cbu},
   {0xdbf064u,0xb940230bu},
   {0xdbf068u,0xb81982cbu},
   {0xdbf06cu,0xb940270bu},
   {0xdbf070u,0xb819c2cbu},
   {0xdbf074u,0xb9402b0bu},
   {0xdbf078u,0xb81a02cbu},
   {0xdbf07cu,0xb9402f0bu},
   {0xdbf080u,0xb81a42cbu},
   {0xdbf084u,0xb940330bu},
   {0xdbf088u,0xb81a82cbu},
   {0xdbf08cu,0xb940370bu},
   {0xdbf090u,0xb81ac2cbu},
   {0xdbf094u,0xb9403b0bu},
   {0xdbf098u,0xb81b02cbu},
   {0xdbf09cu,0xb9403f0bu},
   {0xdbf0a0u,0xb81b42cbu},
   {0xdbf270u,0x91010318u},
   {0xdbf274u,0x910302b5u},
   {0xdbf278u,0x910062f7u},
   {0xdbf27cu,0xb816c2dfu},
   {0xdbf280u,0xa93fcec8u},
   {0xdbf284u,0x293c7ec9u},
   {0xdbf288u,0x54ffe9c1u},
   {0xdd37bcu,0x91008101u},
   {0xdd37c0u,0x910003e0u},
   {0xdd37c4u,(build==Build::Legacy?0x97cb327fu:0x97cb3227u)}}){
   const auto at=word.first-material_delta;std::memcpy(fps_image.data()+at,&word.second,4);
   assert(first_person_matches(fps_image.data(),fps_image.size(),build));
   fps_image[at]^=1;assert(!first_person_matches(fps_image.data(),fps_image.size(),build));fps_image[at]^=1;
  }
  // Constructor unit/current-joint origins and the +A8 copy cursor.
  for(const auto& word:{std::pair<unsigned,unsigned>{0xdbeb24,0xaa0003f3},
      {0xdbefb8,0x52801515},{0xdbefc0,0xf9446668},{0xdbefc4,0x8b150116},{0xdd36e0,0xaa0103f3}}){
   const auto at=word.first-material_delta;std::memcpy(fps_image.data()+at,&word.second,4);
   assert(first_person_matches(fps_image.data(),fps_image.size(),build));
   fps_image[at]^=1;assert(!first_person_matches(fps_image.data(),fps_image.size(),build));fps_image[at]^=1;
  }
  // Independent original-backed model path and concrete WP02 getter operands.
  // RVA deltas differ between the model helper and the weapon getter.
  for(const auto& word:{
   std::array<unsigned,4>{0xd0ff20u,0xd0fdc0u,0xf9408c08u,0xf9408c08u},
   std::array<unsigned,4>{0xd0ff24u,0xd0fdc4u,0xb4000348u,0xb4000348u},
   std::array<unsigned,4>{0xd0ff28u,0xd0fdc8u,0xaa1f03edu,0xaa1f03edu},
   std::array<unsigned,4>{0xd0ff38u,0xd0fdd8u,0x910031acu,0x910031acu},
   std::array<unsigned,4>{0xd0ff3cu,0xd0fddcu,0x386c690du,0x386c690du},
   std::array<unsigned,4>{0xd0ff40u,0xd0fde0u,0x350001adu,0x350001adu},
   std::array<unsigned,4>{0xd0ff64u,0xd0fe04u,0x9100058cu,0x9100058cu},
   std::array<unsigned,4>{0xd0ff6cu,0xd0fe0cu,0x386c690du,0x386c690du},
   std::array<unsigned,4>{0xd0ff70u,0xd0fe10u,0x3400008du,0x3400008du},
   std::array<unsigned,4>{0xd0ff74u,0xd0fe14u,0x710171bfu,0x710171bfu},
   std::array<unsigned,4>{0xd0ff78u,0xd0fe18u,0x54ffff61u,0x54ffff61u},
   std::array<unsigned,4>{0xd0ff84u,0xd0fe24u,0x91003100u,0x91003100u},
   std::array<unsigned,4>{0xd0ff88u,0xd0fe28u,0xd65f03c0u,0xd65f03c0u},
   std::array<unsigned,4>{0x827210u,0x826e90u,0xb000aa80u,0xd000aa80u},
   std::array<unsigned,4>{0x827214u,0x826e94u,0x91126000u,0x91126000u},
   std::array<unsigned,4>{0x827218u,0x826e98u,0xd65f03c0u,0xd65f03c0u},
   std::array<unsigned,4>{0x827050u,0x826cd0u,0xb000aa80u,0xd000aa80u},
   std::array<unsigned,4>{0x827054u,0x826cd4u,0x91142000u,0x91142000u},
   std::array<unsigned,4>{0x827058u,0x826cd8u,0xd65f03c0u,0xd65f03c0u}}){
   const bool legacy=build==Build::Legacy;
   const auto at=word[legacy?1:0],instruction=word[legacy?3:2];
   std::memcpy(fps_image.data()+at,&instruction,4);
   assert(first_person_matches(fps_image.data(),fps_image.size(),build));
   fps_image[at]^=1;assert(!first_person_matches(fps_image.data(),fps_image.size(),build));fps_image[at]^=1;
  }
  assert(!verified_identity(build,2,6100,2)&&!verified_identity(build,2,11009,0));
  assert(!verified_identity(build,2,6084,2)&&!verified_identity(build,2,10993,0));
  assert(!verified_identity(build,2,5968,2)&&!verified_identity(build,2,10877,0));
  assert(!verified_identity(build,2,5636,2)&&!verified_identity(build,2,10545,0));
  assert(!verified_identity(build,2,5681,2)&&!verified_identity(build,2,10590,0));
  assert(!verified_identity(build,2,5904,2)&&!verified_identity(build,2,10813,0));
 }
 std::puts("RE5 native identity: full Build IDs, module bounds and every protected instruction PASS");
}
