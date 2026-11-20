#pragma once
#include "profile.hpp"
#include "first_person_fx_profile.inc"

namespace re5::profile {
// ABI2:0 verifies core FPS and effects;2 verifies core FPS;1 is controls only.
// Counts come from both profiles so an effect guard update cannot leave an old
// reader accepting a claim of full verification with the preceding word count.
constexpr std::size_t verified_words(Build build,bool first_person,bool effects){
 return verified_words(build,first_person)+(first_person&&effects?re5::fps_fx::profile::verified_words:0);
}
constexpr bool verified_identity(Build build,unsigned abi,unsigned count,unsigned flags){
 if(build==Build::None||abi!=2)return false;
 switch(flags){
 case 0:return count==verified_words(build,true,true);
 case 1:return count==verified_words(build,false,false);
 case 2:return count==verified_words(build,true,false);
 default:return false;
 }
}
}
