// Stable producer-owned storage. Only immutable geometry and TPL descriptors
// are shared by the three native frame slots. Worker markers protect the
// per-slot deformation arrays. A separate GPU fence retires each generation.
namespace fps {
using Matrix=re4::ViewMatrix3x4;
using Point=re4::ViewVec3;
using Bytes=re4::CharacterBytes;
constexpr unsigned part_limit=12,pack_limit=12,vertex_limit=20000;
struct Arena {
    std::uint8_t* base;
    std::size_t capacity,used=0;
    template<class T> T* take(std::size_t n){
        const auto begin=(used+31)&~std::size_t(31);
        if(!n||begin>capacity||n>(capacity-begin)/sizeof(T))return nullptr;
        used=begin+n*sizeof(T);
        return reinterpret_cast<T*>(base+begin);
    }
};
struct Piece {
    std::uintptr_t source=0,source_bin=0,source_tpl=0;
    std::uint8_t* bin=nullptr;
    std::uint8_t* tpl=nullptr;
    re4::ViewmodelSkinInput skin{};
    std::uint16_t* source_vertices=nullptr;
    bool forearm=false;
    unsigned first=0,model=0,rigid=256;
};
struct RenderHeader {
    alignas(16) std::uint8_t model[0x3C0]{};
    alignas(16) std::uint8_t root[0x48]{};
};
struct Packet {
    RenderHeader header[2]{};
    alignas(16) std::uint8_t parts[part_limit][0x1A8]{};
    Matrix reference{},view{},effective{},flash_world{};
    re4::ViewMatrix4x4 projection{};
    std::uintptr_t flash_node=0;
    Point eye{};
    std::uint64_t prepared=0,accepted=0,submitted=0,generation=0,tick=0;
    float aim=0;
};
struct Identity {
    std::uintptr_t state=0,model[2]{},chain[2]{},root[2]{},archive[2]{};
    unsigned serial[2]{},image_mode=0;
    std::uint64_t renderer=0,donor=0;
    std::uint16_t room=0;
    std::uint8_t character=0,costume=0,item=0,variant=0;
    std::uintptr_t handler=0;
};
enum class Phase:unsigned {Free,Building,Probe,Reserving,Active,Retiring};
struct Bank {
    Identity id{};
    Piece pieces[part_limit]{};
    re4::ViewmodelTransition transition{};
    unsigned pieces_used=0,vertices=0,ids_used=0;
    Point eye_local{};
    Matrix idle_reference{},aim_reference{};
    bool idle_calibrated=false,aim_calibrated=false;
    std::uint64_t calibration_tick=0;
    float aim_pitch=0;
    bool newest_is_aim=false;
    std::atomic<unsigned> pack_ids[pack_limit]{},pins{0};
    std::atomic<Phase> phase{Phase::Free};
    std::atomic<bool> fault{false};
    std::atomic<std::uint64_t> retire{0},retired{0},probe{0},probed{0},token[3]{},ack[3]{};
    Packet packet[3]{};
};
struct Storage {
    alignas(32) std::uint8_t mesh[2*1024*1024];
    alignas(32) Point positions[3][vertex_limit],normals[3][vertex_limit];
};
Bank banks[2];
Storage storage[2];
unsigned index(const Bank& bank){return unsigned(&bank-banks);}
std::uint64_t serial(){return character_serial.fetch_add(1,std::memory_order_acq_rel)+1;}
bool finite(const Matrix& matrix){
    for(auto& row:matrix.m)for(auto v:row)if(!std::isfinite(v))return false;
    return true;
}
Bytes bytes(const void* value,std::size_t n){return {static_cast<const std::uint8_t*>(value),n};}
bool contains(Bytes span,std::uintptr_t address,std::size_t length){
    const auto begin=reinterpret_cast<std::uintptr_t>(span.data);
    return span.data&&address>=begin&&length<=span.size&&address-begin<=span.size-length;
}
// Relocated DAT members retain their ordered offset/type directory. An entry
// needs a proven upper bound. A last entry without a following offset falls
// outside this route unless its owner's exact byte length is separately known.
bool member(std::uintptr_t dat,std::uintptr_t address,const char* tag,Bytes& result,int required=-1){
    unsigned n=0;
    if(!character_read(dat,n)||n<2||n>256||!character_region(dat,16+8*n))return false;
    for(unsigned i=0;i<n;++i){
        if(required>=0&&unsigned(required)!=i)continue;
        const auto ptr=reinterpret_cast<const void*>(dat);
        const auto begin=character_value<unsigned>(ptr,16+i*4);
        if(begin<16+8*n||address<dat||address-dat!=begin||std::memcmp(reinterpret_cast<const void*>(dat+16+n*4+i*4),tag,4))continue;
        // DAT aliases and out-of-order entries occur in original costumes.
        unsigned end=UINT32_MAX;
        for(unsigned j=0;j<n;++j){
            const auto offset=character_value<unsigned>(ptr,16+j*4);
            if(offset>begin&&offset<end)end=offset;
        }
        if(end>character_bank_size)return false;
        if(!character_region(address,end-begin))return false;
        result=bytes(reinterpret_cast<const void*>(address),end-begin);
        return true;
    }
    return false;
}
bool span_field(Bytes bin,unsigned offset,std::size_t size,Bytes& result){
    std::uintptr_t address=0;
    if(!re4::character_read(bin,offset,address)||!contains(bin,address,size))return false;
    result=bytes(reinterpret_cast<const void*>(address),size);
    return true;
}
bool pack_allowed(std::uint32_t pack,unsigned model,std::uint8_t character){
    if(model){
        // Exact installed model packs. The full native file mapping must also
        // contain the ID. It is never inferred from the weapon group number.
        if((pack>>24)!=2)return false;
        for(unsigned i=0;i<341;++i)
            if(character_value<unsigned>(reinterpret_cast<void*>(main_base+0x11807D8),4*i)==pack)return true;
        return false;
    }
    if(character==2)return pack==0x0100000B||pack==0x0100000C||pack==0x01000016;
    return pack==0x01000000||pack==0x01000008||pack==0x01000009||pack==0x01000010||pack==0x01000019;
}
bool add_pack(Bank& bank,unsigned id){
    for(unsigned i=0;i<bank.ids_used;++i)if(bank.pack_ids[i].load(std::memory_order_relaxed)==id)return true;
    if(bank.ids_used==pack_limit)return false;
    bank.pack_ids[bank.ids_used++].store(id,std::memory_order_relaxed);
    return true;
}
bool clone_tpl(Bank& bank,Arena& arena,Piece& part,Bytes tpl){
    std::uint32_t count=0;
    Bytes table;
    if(tpl.size<16||character_value<unsigned>(tpl.data,0)!=0||!re4::character_read(tpl,4,count)||!count||count>256||!span_field(tpl,8,16*count,table))return false;
    auto* header=arena.take<std::uint8_t>(16);
    auto* entries=arena.take<std::uint8_t>(16*count);
    auto* images=arena.take<std::uint8_t>(0x28*count);
    auto* refs=arena.take<std::uint8_t>(8*count);
    if(!header||!entries||!images||!refs)return false;
    std::memcpy(header,tpl.data,8);
    character_store(header,8,entries);
    std::memset(entries,0,16*count);
    for(unsigned i=0;i<count;++i){
        auto* image=images+0x28*i;
        auto* ref=refs+8*i;
        const auto source=character_value<std::uintptr_t>(table.data,i*16);
        if(!contains(tpl,source,0x28)||character_value<std::uintptr_t>(table.data,i*16+8))return false;
        std::memcpy(image,reinterpret_cast<const void*>(source),0x28);
        if(image[0x27]!=1)return false;
        const auto reference=character_value<std::uintptr_t>(image,8);
        if(!contains(tpl,reference,8))return false;
        std::memcpy(ref,reinterpret_cast<const void*>(reference),8);
        const auto id=character_value<unsigned>(ref,0);
        const bool native_pack=pack_allowed(id,(id>>24)==2,bank.id.character);
        bool donor_pack=false;
        if(bank.id.donor&&!part.model)for(auto& cosmetic:character_banks){
            donor_pack|=cosmetic.token.load(std::memory_order_acquire)==bank.id.donor
                &&cosmetic.pinned.load(std::memory_order_acquire)&&cosmetic.pack.load(std::memory_order_relaxed)==id;
        }
        if((!native_pack&&!donor_pack)||!add_pack(bank,id))return false;
        character_store(image,8,ref);
        character_store(entries,16*i,image);
    }
    part.tpl=header;
    return true;
}
bool texture_index(const std::uint8_t* ref,unsigned& dds){
    const auto pack=character_value<unsigned>(ref,0),raw=character_value<unsigned>(ref,4);
    const bool encoded=ref[7]==0xFF;
    const auto idx=raw&0x00ffffff;
    if(encoded&&idx>=3000)return false;
    const auto* table=reinterpret_cast<const std::uint8_t*>(main_base+0x11519A0);
    dds=encoded?character_value<unsigned>(table+idx*0x40,0x38):raw;
    std::uintptr_t metadata=0;
    if(!character_texture_metadata(character_texture_blob(pack),pack,dds,metadata))return false;
    const auto linked=character_value<unsigned>(reinterpret_cast<void*>(metadata),4);
    if(encoded&&linked!=idx)return false;
    if(linked==UINT32_MAX)return !encoded;
    if(linked>=3000)return false;
    const auto* desc=table+linked*0x40;
    return character_value<unsigned>(desc,0x28)==linked&&character_value<unsigned>(desc,0x2C)==pack
        &&character_value<unsigned>(desc,0x38)==dds;
}
bool reserve(Bank& bank){
    if(!character_native.texture_object)return false;
    struct Texture {const std::uint8_t* image;unsigned pack,dds;};
    Texture unique[256]{};
    unsigned total=0,missing=0;
    for(unsigned p=0;p<bank.pieces_used;++p){
        const auto* tpl=bank.pieces[p].tpl;
        const auto n=character_value<unsigned>(tpl,4);
        const auto* table=character_value<const std::uint8_t*>(tpl,8);
        for(unsigned i=0;i<n;++i){
            const auto* image=character_value<const std::uint8_t*>(table,i*16);
            const auto* ref=character_value<const std::uint8_t*>(image,8);
            unsigned dds=0;
            if(!texture_index(ref,dds))return false;
            const auto pack=character_value<unsigned>(ref,0);
            unsigned j=0;
            while(j<total&&(unique[j].pack!=pack||unique[j].dds!=dds))++j;
            if(j<total)continue;
            if(total==256)return false;
            unique[total++]={image,pack,dds};
            std::uintptr_t meta=0;
            if(!character_texture_metadata(character_texture_blob(pack),pack,dds,meta))return false;
            missing+=character_value<unsigned>(reinterpret_cast<const void*>(meta),4)==UINT32_MAX;
        }
    }
    unsigned free=0;
    for(unsigned i=0;i<3000&&free<missing;++i){
        const auto* desc=reinterpret_cast<const void*>(main_base+0x11519A0+0x40*i);
        if(!character_value<unsigned>(desc,8)&&!character_value<unsigned>(desc,0x2C))++free;
    }
    if(missing>free)return false;
    for(unsigned i=0;i<total;++i){
        if(bank.fault.load(std::memory_order_acquire))return false;
        const auto* image=unique[i].image;
        auto* ref=character_value<const std::uint8_t*>(image,8);
        alignas(16) std::uint8_t out[32]{};
        character_native.texture_object(out,ref,character_value<std::uint16_t>(image,2),character_value<std::uint16_t>(image,0),
            character_value<unsigned>(image,4),character_value<unsigned>(image,0x10),character_value<unsigned>(image,0x14),image[0x25]!=image[0x26]);
        unsigned dds=0;
        if(!character_value<std::uintptr_t>(out,0)||!texture_index(ref,dds)||dds!=unique[i].dds)return false;
    }
    return true;
}
void retire(Bank& bank){
    const auto phase=bank.phase.load(std::memory_order_acquire);
    if(phase==Phase::Retiring||phase==Phase::Free)return;
    bank.retire.store(serial(),std::memory_order_release);
    bank.phase.store(Phase::Retiring,std::memory_order_release);
}
bool io_terminal(const Bank& bank){
    // A full-ID resident pack cannot start a new load while pinned. A load
    // already in flight when the pin was published must complete first.
    for(unsigned i=0;i<20;++i){
        auto* request=reinterpret_cast<const void*>(main_base+0x1184300+i*0x58);
        if(character_value<unsigned>(request,0x50)!=1)continue;
        const auto callback=character_value<std::uintptr_t>(request,0x18);
        if(callback!=main_base+0x24E300&&callback!=main_base+0x24DCE0)continue;
        const auto copied=main_base+0x11849E0+i*0x60;
        if(character_value<std::uintptr_t>(request,0)!=copied)return false;
        const auto entry=character_value<std::uintptr_t>(reinterpret_cast<void*>(copied),0x40);
        const auto base=main_base+0x11829B0;
        if(entry<base||entry-base>=64*16||(entry-base)%16)return false;
        const auto id=character_value<unsigned>(reinterpret_cast<void*>(entry),8);
        for(unsigned j=0;j<bank.pins.load(std::memory_order_acquire);++j)
            if(bank.pack_ids[j].load(std::memory_order_relaxed)==id)return false;
    }
    return true;
}
bool queued(const Packet& packet,std::uint64_t frame){
    return (frame&&packet.accepted==frame)||(packet.submitted&&frame>=packet.submitted&&frame-packet.submitted<=1);
}
bool queued(const Bank& bank){
    const auto frame=view_frame.load(std::memory_order_acquire);
    for(const auto& packet:bank.packet)if(queued(packet,frame))return true;
    return false;
}
void collect(Bank& bank){
    if(bank.phase.load(std::memory_order_acquire)==Phase::Retiring&&!queued(bank)
        &&bank.retired.load(std::memory_order_acquire)>=bank.retire.load(std::memory_order_acquire)&&io_terminal(bank)){
        bank.pins.store(0,std::memory_order_release);
        bank.phase.store(Phase::Free,std::memory_order_release);
    }
}
}
void fps_marker_owner(std::atomic<std::uint64_t>* ack,bool& owned,bool& gpu_finish){
    for(auto& b:fps::banks){
        if(ack==&b.retired){owned=true;gpu_finish=true;}
        if(ack==&b.probed)owned=true;
        for(auto& slot:b.ack)if(ack==&slot)owned=true;
    }
}
void fps_frame_end(){
    for(auto& b:fps::banks){
        auto phase=b.phase.load(std::memory_order_acquire);
        if(b.fault.load(std::memory_order_acquire)&&(phase==fps::Phase::Active||phase==fps::Phase::Probe)){
            fps::retire(b);phase=fps::Phase::Retiring;
        }
        if(phase==fps::Phase::Retiring&&!fps::queued(b))character_appearance_queue_marker(b.retired,b.retire.load(std::memory_order_acquire));
        if(phase==fps::Phase::Probe)character_appearance_queue_marker(b.probed,b.probe.load(std::memory_order_acquire));
        for(unsigned i=0;i<3;++i)character_appearance_queue_marker(b.ack[i],b.token[i].load(std::memory_order_acquire));
    }
}
void fps_texture_pins(re4::CharacterTexturePins& pins){
    for(auto& b:fps::banks){
        const auto n=b.pins.load(std::memory_order_acquire);
        for(unsigned i=0;i<n;++i){
            const auto id=b.pack_ids[i].load(std::memory_order_relaxed);
            if(std::find(pins.ids.begin(),pins.ids.begin()+pins.count,id)==pins.ids.begin()+pins.count)pins.ids[pins.count++]=id;
        }
    }
}
void fps_texture_fault(){
    for(auto& b:fps::banks)if(b.pins.load(std::memory_order_acquire))b.fault.store(true,std::memory_order_release);
}
void fps_renderer_stopped(){
    for(auto& b:fps::banks){
        for(unsigned i=0;i<3;++i)character_appearance_ack(b.ack[i],b.token[i].load(std::memory_order_acquire));
        character_appearance_ack(b.retired,b.retire.load(std::memory_order_acquire));
        character_appearance_ack(b.probed,b.probe.load(std::memory_order_acquire));
        b.pins.store(0,std::memory_order_release);
        b.phase.store(fps::Phase::Free,std::memory_order_release);
    }
}
