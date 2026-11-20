#include "first_person_resources.inc"
namespace fps {
struct Pose {
    std::uintptr_t actor=0,root=0,chain=0,archive=0,nodes[255]{},parents[255]{};
    Matrix world[255]{},palette[255]{};
    unsigned count=0,owner_serial=0;
    std::uint64_t frame=0,renderer=0;
};
Pose pose[2];
struct Observation {Identity id{};std::uint64_t frame=0;};
Observation observed[2];
struct Selected {
    Bank* bank=nullptr;
    unsigned slot=0;
    bool appended=false;
} drawing;
bool eligible(void* actor){
    return fps_profile_ready&&(view_settings_snapshot.load(std::memory_order_acquire)&1)
        &&character_renderer_ready.load(std::memory_order_acquire)&&!character_teardown.load(std::memory_order_acquire)
        &&actor&&view_actor_state(actor)&&!scoped_camera_owner(actor);
}
CharacterBank* donor(const Identity& id){
    for(auto& candidate:character_banks)
        if(candidate.phase.load(std::memory_order_acquire)==CharacterPhase::Active
            &&!candidate.fault.load(std::memory_order_acquire)&&candidate.identity.actor==id.model[0]
            &&candidate.identity.chain==id.chain[0]&&candidate.identity.state==id.state
            &&candidate.identity.room==id.room&&candidate.identity.renderer==id.renderer
            &&candidate.identity.bones==id.root[0]&&candidate.prepared
            &&candidate.appearance==settings.character_appearance)return &candidate;
    return nullptr;
}
bool ordinary_draw(std::uint16_t room){
    return (!character_value<unsigned>(reinterpret_cast<void*>(main_base),0x1272CBC)||room!=0x101)
        &&!character_value<unsigned>(reinterpret_cast<void*>(main_base),0x1272CB8)
        &&!character_value<std::uint8_t>(reinterpret_cast<void*>(main_base),0x1271B40);
}
bool identity(void* actor,Identity& id){
    if(!eligible(actor))return false;
    // Active knife and thrown/special weapons have different presentation
    // anchors. Leave their complete native view in control.
    if(static_cast<const std::uint8_t*>(actor)[0x115]==11)return false;
    CharacterEmitterReader read;
    id.model[0]=reinterpret_cast<std::uintptr_t>(actor);
    id.state=modern_move_slot(0xB1AE08);
    id.handler=modern_move_slot(0x1265A28);
    const auto handler=re4::modern_weapon(id.handler-main_base);
    if(handler==re4::ModernWeapon::Unsupported||handler==re4::ModernWeapon::Grenade||handler==re4::ModernWeapon::Launcher)return false;
    id.renderer=character_renderer_generation.load(std::memory_order_acquire);
    std::uintptr_t context=0,owner=0,table=0,update=0,base=0;
    if(!read.region(id.model[0],0x960)||!read.region(id.state,0x50A0)
        ||!read.value(id.state+0x503C,id.character)||(id.character!=0&&id.character!=2)
        ||!read.value(id.state+0x503D,id.costume)||!read.value(id.state+0x5034,id.item)
        ||!read.value(id.state+0x5035,id.variant)||!read.value(id.state+0x5020,id.room)
        ||!read.value(main_base+0xAF65B0,id.image_mode)||!read.value(id.state+0x70,id.archive[0])
        ||!read.value(id.state+0x58,id.archive[1])||!id.archive[0]||!id.archive[1]
        ||!read.value(id.model[0]+0x938,context)||!context||!read.value(context+0x38,id.model[1])
        ||!read.region(id.model[1],0x408)||!read.value(id.model[1]+0x3F8,owner)||owner!=id.model[0]
        ||!read.value(id.model[1],table)||!read.value(table+0x28,update)||update!=main_base+0x2E8590
        ||!read.value(table+0x98,base)||base!=main_base+0x2E8D80)return false;
    for(unsigned i=0;i<2;++i){
        std::uintptr_t alt=0,remap=0;
        if(!read.value(id.model[i]+0x108,id.root[i])||!id.root[i]||!read.value(id.model[i]+0x110,id.serial[i])
            ||!read.value(id.model[i]+0x180,id.chain[i])||!id.chain[i]
            ||!read.value(id.model[i]+0x188,alt)||alt||!read.value(id.model[i]+0x3B8,remap)||remap)return false;
    }
    if(settings.character_appearance!=re4::CharacterAppearance::Leon&&id.character==0){
        auto* b=donor(id);
        if(!b)return false;
        id.donor=b->token.load(std::memory_order_acquire);
    }
    return ordinary_draw(id.room);
}
bool same(const Identity& a,const Identity& b){
    return a.handler==b.handler&&a.state==b.state&&a.room==b.room&&a.character==b.character&&a.costume==b.costume&&a.item==b.item
        &&a.variant==b.variant&&a.image_mode==b.image_mode&&a.renderer==b.renderer&&a.donor==b.donor
        &&std::equal(a.model,a.model+2,b.model)&&std::equal(a.chain,a.chain+2,b.chain)&&std::equal(a.root,a.root+2,b.root)
        &&std::equal(a.archive,a.archive+2,b.archive)&&std::equal(a.serial,a.serial+2,b.serial);
}
bool capture(Pose& p,const Identity& id,unsigned model){
    p.frame=0;
    auto node=id.root[model];
    std::uint8_t count=0;
    if(!character_read(id.model[model]+0x11A,count)||!count||(model==0&&count<26))return false;
    Matrix inverse_root{};
    CharacterEmitterReader read;
    for(unsigned i=0;i<count;++i){
        if(!node||std::find(p.nodes,p.nodes+i,node)!=p.nodes+i)return false;
        Matrix inv{};
        if(!read.region(node,0x140)||!read.value(node+0x18,p.world[i])||!finite(p.world[i])
            ||!read.value(node+0x110,inv)||!finite(inv)||!read.value(node+0x78,p.parents[i]))return false;
        p.nodes[i]=node;
        if(i==0&&!re4::character_emitter_detail::inverse(p.world[0],inverse_root))return false;
        if(!character_matrix_product(inverse_root,p.world[i],p.palette[i])||!character_matrix_product(p.palette[i],inv,p.palette[i]))return false;
        if(!read.value(node+0x108,node))return false;
    }
    if(node)return false;
    p.root=id.root[model];p.actor=id.model[model];p.chain=id.chain[model];p.archive=id.archive[model];
    p.count=count;p.owner_serial=id.serial[model];p.renderer=id.renderer;
    p.frame=view_frame.load(std::memory_order_relaxed);
    return true;
}
bool fresh(const Identity& id){
    for(unsigned i=0;i<2;++i)
        if(pose[i].frame!=view_frame.load(std::memory_order_relaxed)||pose[i].actor!=id.model[i]||pose[i].root!=id.root[i]
            ||pose[i].chain!=id.chain[i]||pose[i].archive!=id.archive[i]||pose[i].owner_serial!=id.serial[i]
            ||pose[i].renderer!=id.renderer)return false;
    return pose[0].parents[0]==id.model[0]&&(pose[1].parents[0]==pose[0].nodes[10]
        ||pose[1].parents[0]==pose[0].nodes[16]||pose[1].parents[0]==pose[0].nodes[17]);
}
struct Source {unsigned model=0;std::uintptr_t part=0;Bytes bin{},tpl{};bool arm=false,body_piece=false;};
struct Sources {
    Source pieces[part_limit]{};
    Bytes bind[2]{};
    unsigned count=0;
    bool add(unsigned model,std::uintptr_t part,Bytes bin,Bytes tpl,bool arm,bool body_piece=false){
        if(count==part_limit||bin.size<0x98||tpl.size<16)return false;
        pieces[count++]={model,part,bin,tpl,arm,body_piece};return true;
    }
};
bool source_chain(const Identity& id,unsigned model,Sources& sources){
    const auto dat=id.archive[model];
    std::uintptr_t face=0,right=0,left=0;
    if(!model&&(!character_read(id.model[0]+0x950,face)||!face
        ||!character_read(face+0x38,right)||!character_read(face+0x40,left)))return false;
    auto node=id.chain[model];std::uintptr_t seen[64]{};
    unsigned n=0,found=0;
    while(node){
        if(n==64||std::find(seen,seen+n,node)!=seen+n||!character_region(node,0x1A8))return false;
        seen[n++]=node;
        const bool main=node==id.chain[model];
        if(model||main||node==right||node==left){
            auto* ptr=reinterpret_cast<const void*>(node);
            const auto bin=character_value<std::uintptr_t>(ptr,0x18),tpl=character_value<std::uintptr_t>(ptr,0x20);
            Bytes geometry,textures;
            if(model||main){
                if(!member(dat,bin,"BIN",geometry,model?-1:0)||!member(dat,tpl,"TPL",textures,model?-1:1))return false;
            }else {
                if(!member(dat,bin,"BIN",geometry)&&!member(id.archive[1],bin,"BIN",geometry))return false;
                if(!member(dat,tpl,"TPL",textures)&&!member(id.archive[1],tpl,"TPL",textures))return false;
                if(node==right)found|=1;
                if(node==left)found|=2;
            }
            if(main){
                const auto count=character_value<std::uint8_t>(geometry.data,0x29);
                if(!count||count>pose[model].count||!span_field(geometry,0,count*16,sources.bind[model]))return false;
                for(unsigned i=0;i<count;++i){
                    const auto* row=sources.bind[model].data+16*i;
                    if(row[0]!=i||(i&&(row[1]>=i||pose[model].parents[i]!=pose[model].nodes[row[1]])))return false;
                }
                if(!model){
                    if(id.character==0&&count!=111&&count!=119)return false;
                    if(id.character==2&&count!=(id.costume==1||id.costume==3?100:81))return false;
                }
            }
            if(!sources.add(model,node,geometry,textures,!model,!model&&main))return false;
        }
        node=character_value<std::uintptr_t>(reinterpret_cast<void*>(node),0x28);
    }
    return model||((!right||(found&1))&&(!left||(found&2)));
}
bool source_list(const Identity& id,Sources& sources){
    if(!source_chain(id,0,sources)||!source_chain(id,1,sources))return false;
    if(!id.donor)return true;
    auto* b=donor(id);
    if(!b||b->token.load(std::memory_order_acquire)!=id.donor||!b->ready.piece_count)return false;
    Sources replaced;
    replaced.bind[1]=sources.bind[1];
    for(unsigned p=0;p<b->ready.piece_count;++p){
        const auto& piece=b->ready.pieces[p];
        if(p==0&&!span_field(bytes(piece.bin.data,piece.bin.size),0,16*b->ready.body_bone_count,replaced.bind[0]))return false;
        if(piece.role==re4::CharacterAssetRole::Knife)continue;
        if(!replaced.add(0,reinterpret_cast<std::uintptr_t>(b->parts[p]),bytes(piece.bin.data,piece.bin.size),
            bytes(piece.tpl.data,piece.tpl.size),true,piece.role==re4::CharacterAssetRole::Body))return false;
    }
    for(unsigned i=0;i<sources.count;++i)if(sources.pieces[i].model){
        const auto& s=sources.pieces[i];if(!replaced.add(1,s.part,s.bin,s.tpl,false))return false;
    }
    sources=replaced;
    return true;
}
bool normalize(Arena& arena,const Source& s,Bytes dense,re4::ViewmodelMeshInput& in,unsigned& rigid){
    const auto* bin=s.bin.data;
    in.bones=dense;in.bone_count=unsigned(dense.size/16);
    in.flags=character_value<unsigned>(bin,0x38);
    if((in.flags&0x300000)!=0x300000)return false;
    in.weight_count=std::max<unsigned>(bin[0x28],character_value<std::uint16_t>(bin,0x42));
    in.vertex_count=character_value<std::uint16_t>(bin,0x58);in.normal_count=character_value<std::uint16_t>(bin,0x5A);
    in.material_count=character_value<std::uint16_t>(bin,0x2A);
    if(!in.vertex_count||in.vertex_count!=in.normal_count||!in.material_count||!bin[0x29]
        ||!span_field(s.bin,0x48,12*in.vertex_count,in.positions)||!span_field(s.bin,0x50,12*in.normal_count,in.normals)
        ||!span_field(s.bin,0x18,8*in.vertex_count,in.uv)
        ||((in.flags&0x80000000)&&!span_field(s.bin,0x10,4*in.vertex_count,in.colors)))return false;
    const auto materials=character_value<std::uintptr_t>(bin,0x30);
    if(!contains(s.bin,materials,32))return false;
    std::size_t length=0;
    for(unsigned i=0;i<in.material_count;++i){
        if(length>s.bin.size||!contains(s.bin,materials+length,32))return false;
        const auto n=character_value<unsigned>(reinterpret_cast<const void*>(materials+length),24);
        if(n>s.bin.size||n+32ull>s.bin.size-length)return false;
        length+=32+n;
    }
    if(!contains(s.bin,materials,length))return false;
    in.materials=bytes(reinterpret_cast<const void*>(materials),length);
    const auto flags=character_value<unsigned>(reinterpret_cast<const void*>(s.part),8);
    if(bin[0x29]==1&&bin[0x28]<=1&&character_value<std::uint16_t>(bin,0x42)<=255&&!(flags&2)){
        Bytes node;
        if(!span_field(s.bin,0,16,node)||node.data[0]>=in.bone_count)return false;
        rigid=node.data[0];in.weight_count=1;
        auto* w=arena.take<re4::CharacterWeight8>(1);auto* selectors=arena.take<std::uint16_t>(in.vertex_count);
        if(!w||!selectors)return false;
        *w={};w->bone[0]=std::uint8_t(rigid);w->links=1;
        std::fill_n(selectors,in.vertex_count,0);in.weights=bytes(w,8);
        in.position_weights=in.normal_weights=bytes(selectors,2*in.vertex_count);
    }else if(!in.weight_count||in.weight_count>255||!span_field(s.bin,0x20,in.weight_count*8,in.weights)
        ||!span_field(s.bin,0x70,in.vertex_count*2,in.position_weights)||!span_field(s.bin,0x78,in.normal_count*2,in.normal_weights))return false;
    return true;
}
bool build_piece(Bank& b,Arena& arena,const Source& s,Bytes dense){
    auto& p=b.pieces[b.pieces_used];
    p={};p.model=s.model;p.source=s.part;
    p.source_bin=reinterpret_cast<std::uintptr_t>(s.bin.data);p.source_tpl=reinterpret_cast<std::uintptr_t>(s.tpl.data);
    re4::ViewmodelMeshInput in;re4::ViewmodelMeshResult result;
    if(!normalize(arena,s,dense,in,p.rigid))return false;
    // Donor face/hair/clothing pieces without arm triangles may be omitted
    // only after a fully validated full-mesh parse.
    if(s.arm&&b.id.donor&&!re4::viewmodel_arm_mesh_requirements(in,result)){
        return re4::viewmodel_mesh_requirements(in,result);
    }
    if(!(s.arm?re4::viewmodel_arm_mesh_requirements(in,result):re4::viewmodel_mesh_requirements(in,result)))return false;
    const auto n=result.vertex_count;
    const auto padded=(n+7)&~7u;
    if(padded>vertex_limit-b.vertices)return false;
    re4::ViewmodelMeshBuffers out{arena.take<Point>(n),arena.take<Point>(n),arena.take<re4::ViewmodelUv>(n),
        result.colored?arena.take<std::uint32_t>(n):nullptr,arena.take<std::uint16_t>(n),arena.take<std::uint16_t>(n),
        arena.take<std::uint16_t>(n),arena.take<std::uint8_t>(result.material_bytes),n,result.material_bytes};
    if(!(s.arm?re4::viewmodel_arm_mesh_build(in,out,result):re4::viewmodel_mesh_build(in,out,result)))return false;
    if(s.body_piece){
        // A sparse hand piece may contain wrist/finger weights with an arm
        // ancestor. Require a retained body surface with a genuine arm link.
        for(unsigned v=0;v<n&&!p.forearm;++v){
            re4::CharacterWeight8 w{};
            if(!re4::character_read(in.weights,8*out.position_weights[v],w))return false;
            unsigned used=0;
            for(unsigned k=0;k<w.links;++k){
                const unsigned fraction=k+1==w.links?100-used:w.percent[k];
                used+=fraction;
                const auto bone=w.bone[k];
                if(fraction&&((bone>=7&&bone<=9)||(bone>=13&&bone<=15)))p.forearm=true;
            }
        }
    }
    auto* weights=arena.take<std::uint8_t>(in.weights.size);
    p.bin=arena.take<std::uint8_t>(0x98);
    if(!weights||!p.bin||!clone_tpl(b,arena,p,s.tpl))return false;
    std::memcpy(weights,in.weights.data,in.weights.size);
    std::memset(p.bin,0,0x98);
    character_store(p.bin,0x10,out.colors);character_store(p.bin,0x18,out.uv);character_store(p.bin,0x30,out.materials);
    character_store(p.bin,0x38,in.flags);p.bin[0x40]=s.bin.data[0x40];
    character_store(p.bin,0x2A,std::uint16_t(result.material_count));
    character_store(p.bin,0x58,std::uint16_t(n));character_store(p.bin,0x5A,std::uint16_t(n));
    p.bin[0x28]=std::uint8_t(in.weight_count);p.bin[0x29]=std::uint8_t(in.bone_count);
    character_store(p.bin,0x42,std::uint16_t(in.weight_count));
    p.skin={bytes(out.positions,12*n),bytes(out.normals,12*n),bytes(out.position_weights,2*n),bytes(out.normal_weights,2*n),
        bytes(weights,in.weights.size),nullptr,0,n,n,in.weight_count};
    p.source_vertices=out.source_vertices;p.first=b.vertices;b.vertices+=padded;++b.pieces_used;
    return true;
}
bool build(Bank& bank,const Identity& id,const Sources& src){
    bank.aim_calibrated=bank.idle_calibrated=false;bank.aim_pitch=0;
    bank.id=id;bank.pieces_used=bank.vertices=bank.ids_used=0;bank.transition.reset();
    bank.fault.store(false,std::memory_order_release);
    for(auto& p:bank.packet){p.prepared=p.accepted=p.submitted=0;}
    auto& data=storage[index(bank)];Arena arena{data.mesh,sizeof(data.mesh)};
    for(unsigned i=0;i<src.count;++i)if(!build_piece(bank,arena,src.pieces[i],src.bind[src.pieces[i].model]))return false;
    if(std::none_of(bank.pieces,bank.pieces+bank.pieces_used,[](const Piece& p){return p.forearm;}))return false;
    // Use the actual neutral head/neck pivot, independent of animated bob.
    Point head{};
    unsigned joint=4;
    for(;;){
        Point local;
        if(!re4::character_read(src.bind[0],16*joint+4,local)||!re4::view_store_point(double(head.x)+local.x,double(head.y)+local.y,double(head.z)+local.z,head))return false;
        if(!joint)break;
        const auto parent=src.bind[0].data[16*joint+1];if(parent>=joint)return false;
        joint=parent;
    }
    bank.eye_local=head;
    bank.pins.store(bank.ids_used,std::memory_order_release);
    bank.probe.store(serial(),std::memory_order_release);
    bank.phase.store(Phase::Probe,std::memory_order_release);
    return true;
}
}

#include "first_person_draw.inc"
