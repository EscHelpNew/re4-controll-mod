// Included inside the module's anonymous namespace, after the committed-view bridge.
// These inline callbacks let exlaunch replay each original BL/BLR with its native ABI.
namespace weapon_flash {
using Address=std::uintptr_t;
using Ctx=exl::hook::InlineFloatCtx;
using View=re5::fps_fx::View;
using Cell=re5::fps_fx::Cell;
namespace profile=re5::fps_fx::profile;
using Draw=void(*)(Address,Address,unsigned,Address);
using Visible=unsigned(*)(Address,Address);
struct Native {
    Visible visible=nullptr;Draw billboard=nullptr,polyline=nullptr;
    decltype(&re5::fps_fx::sha256) hash=re5::fps_fx::sha256;
} native;
inline Address offset(unsigned current,unsigned old){return profile::address(re5::profile::selected_build,current,old);}
inline Address reg(Ctx* c,unsigned n){return re4::saved_x(c,n);}
inline void set(Ctx* c,unsigned n,Address v){re4::set_saved_x(c,n,v);}
template<class T> T load(Address p,unsigned off){
    T out;std::memcpy(&out,reinterpret_cast<const void*>(p+off),sizeof(out));return out;
}
template<class T> bool equal(Address p,unsigned off,T expected){
    T value{};return memory.get(p,off,value) && value==expected;
}
using Digest=std::array<std::uint8_t,32>;
constexpr Digest list_sha={0x1b,0x9a,0xf0,0x6e,0xc6,0x05,0x88,0x1e,0x99,0xd7,0x1f,0xad,0xc0,0x9c,0x2f,0x55,0x78,0x6f,0x6e,0x7c,0x8e,0x3c,0xca,0xb0,0x2e,0x0a,0x3b,0x53,0x15,0x8c,0xb4,0x31};
constexpr Digest anim_sha={0x86,0xc8,0xc7,0x4c,0x1c,0xd2,0xb5,0x10,0x79,0x8d,0xdb,0xb6,0x7a,0x40,0x87,0xe8,0xb8,0x78,0xbe,0xd5,0x3f,0xac,0x76,0xc7,0xac,0x64,0xcb,0xdc,0xdd,0x47,0xf9,0xda};
// Authenticated only for one outer native traversal. Nested records may share the
// immutable reference bytes. Every proposed input replacement checks both live bodies.
struct Bodies {
    std::array<std::uint8_t,4400> list{};
    std::array<std::uint8_t,2248> animation{};
    bool authenticated=false;
    bool verify(Address body,Address frames){
        if(!authenticated){
            if(!memory.read(memory.context,body,list.data(),list.size())
                ||!memory.read(memory.context,frames,animation.data(),animation.size())
                ||native.hash(list.data(),list.size())!=list_sha
                ||native.hash(animation.data(),animation.size())!=anim_sha)return false;
            authenticated=true;
            return true;
        }
        return memory.range(body,list.size())&&memory.range(frames,animation.size())
            &&!std::memcmp(reinterpret_cast<const void*>(body),list.data(),list.size())
            &&!std::memcmp(reinterpret_cast<const void*>(frames),animation.data(),animation.size());
    }
};
template<std::size_t N> bool path(Address resource,const char (&expected)[N]){
    static_assert(N<=64,"rResource path capacity");
    std::array<char,N> value{};
    if(!memory.get(resource,0xc,value))return false;
    for(unsigned i=0;i<N;++i){
        auto a=value[i],b=expected[i];
        if(a>='A'&&a<='Z')a=char(a-'A'+'a');
        if(b>='A'&&b<='Z')b=char(b-'A'+'a');
        if(a=='/')a='\\';
        if(a!=b)return false;
    }
    return true;
}
struct Stamp {
    Address effect=0,resource=0,actor=0,weapon=0,item=0,group=0;
    unsigned handle=0;
    std::uint64_t generation=0,epoch=0;
    fps::Scene scene{};
};
// Evicting colliding or contended entries leaves those particles on the ordinary native path.
struct Entry {std::atomic<Address> key{0};std::atomic_flag guard=ATOMIC_FLAG_INIT;Stamp value{};};
Entry stamps[32]{};
std::atomic<bool> stamped{false};
Entry& entry(Address effect){return stamps[((effect>>4)^(effect>>9))%std::size(stamps)];}
bool recall(Address effect,Stamp& out){
    auto& e=entry(effect);
    if(e.key.load(std::memory_order_acquire)!=effect||e.guard.test_and_set(std::memory_order_acquire))return false;
    const bool ok=e.value.effect==effect;
    if(ok)out=e.value;
    e.guard.clear(std::memory_order_release);return ok;
}
bool group_slot(Address weapon,Address& group,Address& resource){
    Address common=0,array=0;unsigned count=0;
    return memory.get(weapon,0x20d8,common)&&equal(common,0,main_base+0x1ac0ce0)
        &&path(common,R"(effect\cef\wp\wp02)")&&memory.get(common,0x78,count)&&count>=6&&memory.get(common,0x88,array)
        &&memory.get(array,5*sizeof(Address),group)&&memory.get(group,8,resource)&&resource;
}
bool enabled(){
    re5::Settings s;
    return game_active.load(std::memory_order_acquire)&&settings_loaded.load(std::memory_order_acquire)
        &&controls_snapshot.read(s)&&(s.players[0].first_person||s.players[1].first_person);
}
HOOK_DEFINE_INLINE(Re5FxEvent){static void Callback(Ctx* c){
    if(!enabled())return;
    Stamp s;const Address fp=reg(c,29);
    // 172890 saved its caller's LR at FP+8 before entering the native slot loop.
    if(!equal(fp,8,main_base+offset(0x7ec9e4,0x7ec664))||reg(c,1)!=1)return;
    s.weapon=reg(c,20);s.effect=reg(c,0);
    if(!group_slot(s.weapon,s.group,s.resource)||s.group!=reg(c,21)
        ||!equal(s.effect,0,main_base+0x1ad12a0)||!equal(s.effect,0x48,s.weapon)
        ||!equal(s.effect,0x50,std::int32_t(-1))||!equal(s.effect,0x118,s.resource)
        ||!memory.get(s.effect,0x260,s.handle)||!s.handle||!memory.get(s.weapon,0x48,s.actor)
        ||!equal(s.weapon,0x1a10,s.actor)||!fps::api.equipped)return;
    ControlFrame f;
    if(!fresh_frame(s.actor,f)||f.scope||!f.settings.first_person||f.player.local_player>1||!fps::scene(s.scene))return;
    s.item=fps::api.equipped(nullptr,s.actor);
    if(!equal(s.item,0x30,s.weapon))return;
    s.generation=f.generation;s.epoch=f.presentation_epoch;
    auto& e=entry(s.effect);if(e.guard.test_and_set(std::memory_order_acquire))return;
    e.value=s;e.key.store(s.effect,std::memory_order_release);e.guard.clear(std::memory_order_release);
    stamped.store(true,std::memory_order_release);
}};
struct Binding {
    Address body=0,rows=0,runtime_row=0,material=0,ean=0,frames=0,properties=0,definition=0;
    int joint=0;
    bool operator==(const Binding& b)const{
        return body==b.body&&rows==b.rows&&runtime_row==b.runtime_row&&material==b.material
            &&ean==b.ean&&frames==b.frames&&properties==b.properties&&definition==b.definition&&joint==b.joint;
    }
};
struct Work {
    Binding binding{};
    Bodies* bodies=nullptr;
    View view{};Address node=0,property=0,effect=0,resource=0,group=0,draw_frame=0,bound_writer=0;unsigned row=0,handle=0;bool drawing=false;
    alignas(16) std::array<std::uint8_t,0x138> node_copy{};
    alignas(16) std::array<std::uint8_t,0x100> property_copy{};
    alignas(16) std::array<std::uint8_t,0x80> vertices{};
};
bool resources(const Work& w,Binding& binding){
    const Address list=w.resource,node=w.node,prop=w.property;
    const unsigned row=w.row;
    auto& body=binding.body;auto& rows=binding.rows;auto& run=binding.runtime_row;
    auto& ean=binding.ean;auto& frames=binding.frames;auto& material=binding.material;auto& properties=binding.properties;
    if(!equal(list,0,main_base+0x1ccbed8)||!path(list,R"(effect\efl\wp\wp02\wp0200)")||!equal(list,0x78,0x1130u)||!equal(list,0x88,0x00050008u)
        ||!equal(list,0x8e,std::uint16_t(0x80))||!equal(list,0xac,0u)||!memory.get(list,0x70,body)
        ||!memory.get(list,0x80,rows)||!rows||rows>UINTPTR_MAX-8*0x78
        ||!memory.get(node,0x40,run)||run!=rows+row*0x78||!memory.get(run,8,material)||!path(material,R"(effect\tex\0008\tx0008_BM)")
        ||!memory.get(run,0x20,ean)||!equal(ean,0,main_base+0x1ccbf90)
        ||!path(ean,R"(effect\tex\0008\tx0008)")||!equal(ean,0x6c,2248u)||!equal(ean,0x70,8u)||!memory.get(ean,0x78,frames))return false;
    const unsigned ordinal=row-2;
    std::uint16_t runtime_slot=0;
    if(!memory.get(node,0x30,runtime_slot)||runtime_slot>=5||!memory.get(w.effect,0x230,properties)
        ||!properties||properties>UINTPTR_MAX-5*0x150||prop!=properties+0x150*runtime_slot)return false;
    return equal(node,0x32,std::uint16_t(ordinal))&&equal(node,0x50,body+0xa0)
        &&equal(node,0x58,body+(ordinal?0x880:0x6e0))&&equal(prop,0x100,w.effect)
        &&memory.get(prop,0x108,binding.definition)&&binding.definition==body+(ordinal?0xf70:0xf00)
        &&memory.get(prop,0x8c,binding.joint)&&binding.joint==101&&w.bodies->verify(body,frames);
}
bool mode(const Work& w){
    const auto node=w.node;unsigned flags=0;
    return (w.row==2||w.row==3)&&equal(node,0,main_base+(w.row==2?0x1cc1858:0x1cc38b8))
        &&equal(node,0x70,std::uint8_t(w.row==2?0:1))&&equal(node,0x76,std::uint8_t(w.row==2?0:0x1a))
        &&equal(node,0xc0,0x40u)&&equal(node,0xd0,0u)&&equal(node,0x228,Address(0))
        &&memory.get(node,0x80,flags)&&((flags>>24)&15)==1&&equal(node,0xb0,200.f);
}
bool prepare(Address node,Address command,Work& w){
    Stamp s;unsigned id=0;Address group=0,list=0;
    if(!memory.get(node,0x10,w.effect)||!recall(w.effect,s)||!fps_fx_view(command,w.view))return false;
    const View& v=w.view;
    if(v.command!=command||v.actor!=s.actor||v.weapon!=s.weapon||v.stage!=s.scene.stage
        ||v.stage_index!=s.scene.index||v.room!=s.scene.room||v.generation!=s.generation||v.presentation_epoch!=s.epoch
        ||!re5::fps_fx::rigid(v.world_d,v.inverse_d)||!equal(s.effect,0,main_base+0x1ad12a0)
        ||!equal(s.effect,0x260,s.handle)||!equal(s.effect,0x48,s.weapon)||!equal(s.effect,0x50,std::int32_t(-1))
        ||!equal(s.effect,0x118,s.resource)||!group_slot(s.weapon,group,list)||group!=s.group||list!=s.resource
        ||!fps::api.equipped||fps::api.equipped(nullptr,s.actor)!=s.item||!equal(s.item,0x30,s.weapon)
        ||!equal(s.weapon,0x48,s.actor)||!equal(s.weapon,0x1a10,s.actor)||!memory.get(node,0x24,id))return false;
    w.node=node;w.row=id>>16;w.resource=s.resource;w.group=s.group;w.handle=s.handle;
    return mode(w)&&memory.get(node,0x28,w.property)&&resources(w,w.binding);
}
bool copy_bounds(Work& w){
    if(!memory.read(memory.context,w.node,w.node_copy.data(),w.node_copy.size())
        ||!memory.read(memory.context,w.property,w.property_copy.data(),w.property_copy.size())
        ||!re5::fps_fx::displace(w.property_copy.data()+0x30,w.view.world_d))return false;
    const Address private_prop=reinterpret_cast<Address>(w.property_copy.data());
    std::memcpy(w.node_copy.data()+0x28,&private_prop,sizeof(private_prop));return true;
}
// Each thread owns four reusable, correctly aligned records. An overflow or rejected
// invocation hides the parent until the original virtual returns, including reentry.
constexpr unsigned max_depth=4;
struct alignas(Work) Storage {std::array<std::uint8_t,sizeof(Work)> bytes{};};
struct Thread {
    std::atomic<std::uint64_t> id{0};
    Work* top=nullptr;
    unsigned depth=0;
    Storage frames[max_depth]{};
    Bodies bodies{};
};
Thread threads[8]{};std::atomic<unsigned> active{0};
struct Scope {
    Thread* slot=nullptr;
    Work* previous=nullptr;
    Work* record=nullptr;
    bool claimed=false;
    Scope(Address node,Address command,bool drawing){
        const auto id=thread_id();if(!id)return;
        for(auto& t:threads)if(t.id.load(std::memory_order_acquire)==id){slot=&t;break;}
        if(!slot)for(auto& t:threads){
            std::uint64_t empty=0;
            if(t.id.compare_exchange_strong(empty,id,std::memory_order_acq_rel)){slot=&t;claimed=true;break;}
        }
        if(!slot)return;
        if(claimed){
            slot->bodies.authenticated=false;
            active.fetch_add(1,std::memory_order_release);
        }
        previous=slot->top;slot->top=nullptr;
        if(slot->depth==max_depth||(!claimed&&(!previous||!previous->node)))return;
        record=new(slot->frames[slot->depth++].bytes.data()) Work{};
        record->bodies=&slot->bodies;
        if(prepare(node,command,*record)){
            record->drawing=drawing;
            slot->top=record;
        }
    }
    ~Scope(){
        if(!slot)return;
        slot->top=previous;
        if(record){record->~Work();--slot->depth;}
        if(claimed){
            slot->bodies.authenticated=false;
            active.fetch_sub(1,std::memory_order_release);
            slot->id.store(0,std::memory_order_release);
        }
    }
};
Work* current(){
    if(!active.load(std::memory_order_acquire))return nullptr;
    const auto id=thread_id();if(!id)return nullptr;
    for(auto& t:threads)if(t.id.load(std::memory_order_acquire)==id)return t.top;
    return nullptr;
}
bool live(Work& w){
    View v;Address group=0,list=0;unsigned id=0;Binding now;
    const bool valid=fps_fx_view(w.view.command,v)&&re5::fps_fx::same(v,w.view)
        &&equal(w.effect,0x260,w.handle)&&equal(w.effect,0x48,w.view.weapon)&&equal(w.effect,0x118,w.resource)
        &&equal(w.node,0x10,w.effect)&&equal(w.node,0x28,w.property)&&memory.get(w.node,0x24,id)&&(id>>16)==w.row
        &&group_slot(w.view.weapon,group,list)&&group==w.group&&list==w.resource
        &&mode(w)&&resources(w,now)&&now==w.binding;
    if(!valid)w.node=0;
    return valid;
}
bool writer(Work& w,Address object){
    unsigned depth=0;
    return memory.get(object,0xa8,depth)&&depth>=1&&depth<=6
        &&equal(object,0x28+(depth-1)*0x18,w.view.command);
}
unsigned visibility(Address n,Address cmd){
    Scope scope(n,cmd,false);
    return native.visible(n,cmd);
}
void draw_node(Draw original,Address n,Address cmd,unsigned opacity,Address scratch){
    Scope scope(n,cmd,true);
    original(n,cmd,opacity,scratch);
}
void draw_billboard(Address n,Address cmd,unsigned opacity,Address scratch){
    draw_node(native.billboard,n,cmd,opacity,scratch);
}
void draw_polyline(Address n,Address cmd,unsigned opacity,Address scratch){
    draw_node(native.polyline,n,cmd,opacity,scratch);
}
void dispatch(Ctx* c,bool draw){
    if(!stamped.load(std::memory_order_acquire))return;
    const auto target=reg(c,8);
    const bool radial=target==main_base+offset(0xeedc60,0xeedb00);
    const bool line=target==main_base+offset(0xf24ec0,0xf24d60);
    if(draw?!radial&&!line:target!=main_base+offset(0xec4e50,0xec4cf0))return;
    // Native E4608C/E460A4 just read this live node. All supported classes have +10.
    const Address n=reg(c,0),effect=load<Address>(n,0x10);
    if(!effect||entry(effect).key.load(std::memory_order_acquire)!=effect||!enabled())return;
    // Only the two original vtables can receive the qualified wrappers.
    const Address table=load<Address>(n,0);
    const unsigned row=load<unsigned>(n,0x24)>>16;
    if((row!=2||table!=main_base+0x1cc1858)&&(row!=3||table!=main_base+0x1cc38b8))return;
    if(draw&&(radial!=(table==main_base+0x1cc1858)))return;
    const auto draw_target=radial?&draw_billboard:&draw_polyline;
    set(c,8,draw?reinterpret_cast<Address>(draw_target):reinterpret_cast<Address>(&visibility));
}
HOOK_DEFINE_INLINE(Re5FxVisible){static void Callback(Ctx* c){dispatch(c,false);}};
HOOK_DEFINE_INLINE(Re5FxDraw){static void Callback(Ctx* c){dispatch(c,true);}};
void helper(Ctx* c,unsigned row,bool sort){
    auto* w=current();
    if(!w||!w->node||w->drawing!=(row!=0)||reg(c,0)!=w->node||reg(c,1)!=w->view.command||(row&&row!=w->row)
        ||(sort&&!writer(*w,reg(c,2))))return;
    const Address frame=reg(c,29);
    if(row&&(!frame||(w->draw_frame&&w->draw_frame!=frame)))return;
    if(!live(*w)||!copy_bounds(*w))return;
    if(row){
        w->draw_frame=frame;
        if(sort)w->bound_writer=reg(c,2);
    }
    set(c,0,reinterpret_cast<Address>(w->node_copy.data()));
}
HOOK_DEFINE_INLINE(Re5FxCull){static void Callback(Ctx* c){helper(c,0,false);}};
HOOK_DEFINE_INLINE(Re5FxRadialLod){static void Callback(Ctx* c){helper(c,2,false);}};
HOOK_DEFINE_INLINE(Re5FxFlameLod){static void Callback(Ctx* c){helper(c,3,false);}};
HOOK_DEFINE_INLINE(Re5FxRadialSort){static void Callback(Ctx* c){helper(c,2,true);}};
HOOK_DEFINE_INLINE(Re5FxFlameSort){static void Callback(Ctx* c){helper(c,3,true);}};
HOOK_DEFINE_INLINE(Re5FxEye){static void Callback(Ctx* c){
    Work* w=current();
    if(!w||!w->node||!w->draw_frame||reg(c,29)!=w->draw_frame||w->row!=3||reg(c,21)!=w->node||reg(c,23)!=w->view.command||!live(*w))return;
    // F266E4 returned its X8 sret to SP+50. The current F265E0 frame has FP=SP+130.
    // Only the private 12-byte xyz part of that result is replaced.
    const Address fp=reg(c,29);
    if(fp<0xe0||!writable(nullptr,fp-0xe0,16))return;
    re5::fps_fx::displace(reinterpret_cast<void*>(fp-0xe0),w->view.inverse_d);
}};
void submit(Ctx* c,unsigned row){
    auto* w=current();
    if(!w||!w->node||!w->drawing||!w->draw_frame||reg(c,29)!=w->draw_frame||reg(c,0)!=w->bound_writer||row!=w->row||(row==3&&(reg(c,2)!=2||reg(c,21)!=w->node))||!writer(*w,reg(c,0))||!live(*w))return;
    Cell cell;
    if(!memory.get(reg(c,3),0,cell)||!re5::fps_fx::flash_cell(row,cell))return;
    const auto size=row==2?12u:0x80u;
    if(!memory.read(memory.context,reg(c,1),w->vertices.data(),size)
        ||!re5::fps_fx::displace(w->vertices.data(),w->view.world_d)
        ||(row==3&&!re5::fps_fx::displace(w->vertices.data()+0x40,w->view.world_d)))return;
    set(c,1,reinterpret_cast<Address>(w->vertices.data()));
}
HOOK_DEFINE_INLINE(Re5FxRadialWrite){static void Callback(Ctx* c){submit(c,2);}};
HOOK_DEFINE_INLINE(Re5FxFlameWrite){static void Callback(Ctx* c){submit(c,3);}};
void install(){
    native.visible=reinterpret_cast<Visible>(main_base+offset(0xec4e50,0xec4cf0));
    native.billboard=reinterpret_cast<Draw>(main_base+offset(0xeedc60,0xeedb00));
    native.polyline=reinterpret_cast<Draw>(main_base+offset(0xf24ec0,0xf24d60));
    Re5FxEvent::InstallAtOffset(offset(0x172934,0x172754));
    Re5FxVisible::InstallAtOffset(offset(0xe4609c,0xe45f3c));
    Re5FxDraw::InstallAtOffset(offset(0xe460bc,0xe45f5c));
    Re5FxCull::InstallAtOffset(offset(0xf5708c,0xf56f2c));
    Re5FxRadialLod::InstallAtOffset(offset(0xeedd10,0xeedbb0));
    Re5FxFlameLod::InstallAtOffset(offset(0xf26640,0xf264e0));
    Re5FxRadialSort::InstallAtOffset(offset(0xeedd00,0xeedba0));
    Re5FxFlameSort::InstallAtOffset(offset(0xf266a8,0xf26548));
    Re5FxEye::InstallAtOffset(offset(0xf266e8,0xf26588));
    Re5FxRadialWrite::InstallAtOffset(offset(0xeedfc8,0xeede68));
    Re5FxFlameWrite::InstallAtOffset(offset(0xf26ea0,0xf26d40));
}
}
