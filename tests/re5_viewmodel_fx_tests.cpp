#include "lib.hpp"
#include "re4/hook_context.hpp"
#include "re5/memory.hpp"
#include "re5/profile.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <vector>

namespace fixture {
using A=std::uintptr_t;
using C=exl::hook::InlineFloatCtx;
struct Hook {A site;void(*callback)(C*);};
std::vector<Hook> installed;
template<class H> struct Registered {
 static void InstallAtOffset(A site){installed.push_back({site,H::Callback});}
};
void phase(A site,C& c){for(const auto& hook:installed)if(hook.site==site)hook.callback(&c);}
}
#undef HOOK_DEFINE_INLINE
#define HOOK_DEFINE_INLINE(N) struct N : fixture::Registered<N>

#include "re5/viewmodel_fx.hpp"
#include "re5/first_person_fx_profile.inc"
#include "re5_viewmodel_fx_fixture.hpp"
