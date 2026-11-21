#pragma once
#include "re4/version.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <type_traits>

namespace re4 {
// Immutable optional metadata follows each game's existing exported data. It is
// an observation only: neither this tag nor a version ever authorizes a write.
inline constexpr char kModuleVersionMarker[16]="REMOD_VERSION_1";
inline constexpr std::uint32_t kModuleVersionAbi=1;
struct alignas(8) ModuleVersionRecord {
    char marker[16];
    std::uint32_t abi,game;
    char version[16];
};
static_assert(sizeof(ModuleVersionRecord)==40&&alignof(ModuleVersionRecord)==8);
static_assert(offsetof(ModuleVersionRecord,abi)==16&&offsetof(ModuleVersionRecord,game)==20
    &&offsetof(ModuleVersionRecord,version)==24);
static_assert(std::is_standard_layout_v<ModuleVersionRecord>&&std::is_trivially_copyable_v<ModuleVersionRecord>);
constexpr ModuleVersionRecord make_module_version_record(std::uint32_t game,const char* version){
    ModuleVersionRecord value{};
    for(unsigned i=0;i<16;++i)value.marker[i]=kModuleVersionMarker[i];
    value.abi=kModuleVersionAbi;value.game=game;
    for(unsigned i=0;i<15&&version[i];++i)value.version[i]=version[i];
    return value;
}
inline std::string module_version_text(const char (&text)[16]){
    std::size_t end=0;
    while(end<sizeof(text)&&text[end])++end;
    if(!end||end==sizeof(text))return {};
    for(std::size_t i=end;i<sizeof(text);++i)if(text[i])return {};
    std::size_t at=0;
    for(unsigned part=0;part<3;++part){
        const auto begin=at;
        while(at<end&&text[at]>='0'&&text[at]<='9')++at;
        if(at==begin||(at-begin>1&&text[begin]=='0'))return {};
        if(part<2){if(at==end||text[at++]!='.')return {};}
    }
    return at==end?std::string(text,end):std::string{};
}
inline std::string module_version_text(const ModuleVersionRecord& value,std::uint32_t game){
    if(std::memcmp(value.marker,kModuleVersionMarker,sizeof(value.marker))
        ||value.abi!=kModuleVersionAbi||value.game!=game)return {};
    return module_version_text(value.version);
}
inline std::string module_versions_caption(const std::string& loaded,bool russian){
    const auto overlay=std::string(russian?"Оверлей ":"Overlay ")+kVersion;
    if(loaded.empty())return overlay+(russian?" / Версия мода неизвестна":" / Mod unknown");
    return overlay+(russian?" / Мод ":" / Mod ")+loaded;
}
}
