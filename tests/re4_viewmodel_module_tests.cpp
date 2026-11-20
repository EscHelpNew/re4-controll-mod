#define main game_module_baseline_main
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#include "game_module_tests.cpp"
#pragma GCC diagnostic pop
#undef main
#include <deque>

namespace {
const re4::ViewMatrix3x4 unit_matrix{{{1,0,0,0},{0,1,0,0},{0,0,1,0}}};
void map_read(void* p,std::size_t n){game_test::memory_maps.push_back({reinterpret_cast<std::uintptr_t>(p),n,3});}
struct ModelFixture {
    alignas(32) std::uint8_t dat[0x3000]{},part[0x1A8]{},rigid_part[0x1A8]{},blob[32]{},meta[32]{};
    std::vector<std::array<std::uint8_t,0x1F0>> bones;
    unsigned pack;
    ModelFixture(unsigned count,unsigned id):bones(count),pack(id){}
    void init(Fixture& f,std::uint8_t* actor,unsigned model,std::uint8_t* parent){
        for(auto& b:bones)std::fill(b.begin(),b.end(),0);
        map_read(this,sizeof(*this));map_read(bones.data(),bones.size()*sizeof(bones[0]));
        auto* bin=dat+0x80;auto* tpl=dat+0x1400;
        character_store(dat,0,4u);character_store(dat,16,0x80u);character_store(dat,20,0x1400u);character_store(dat,24,0x1600u);
        character_store(dat,28,0x2900u);std::memcpy(dat+32,"BIN\0TPL\0BIN\0END",16);
        character_store(actor,8,0x02000011u);character_store(actor,0xBC,re4::ViewVec3{1,1,1});
        character_store(actor,0x108,bones[0].data());actor[0x11A]=std::uint8_t(bones.size());actor[0x11B]=255;
        character_store(actor,0x178,1.f);character_store(actor,0x17C,1.f);character_store(actor,0x180,part);
        character_store(actor,0x18,unit_matrix);
        const auto address=[&](unsigned off,unsigned target){character_store(bin,off,bin+target);};
        address(0,0x100);address(0x20,0x900);address(0x48,0x940);address(0x50,0xA00);address(0x18,0xAC0);
        address(0x10,0xB40);address(0x70,0xB80);address(0x78,0xBC0);address(0x30,0xC00);
        character_store(bin,0x38,0xA0300300u);bin[0x28]=2;bin[0x29]=std::uint8_t(bones.size());character_store(bin,0x42,std::uint16_t(2));
        character_store(bin,0x58,std::uint16_t(6));character_store(bin,0x5A,std::uint16_t(6));character_store(bin,0x2A,std::uint16_t(1));
        for(unsigned i=0;i<bones.size();++i){
            auto* b=bones[i].data();const auto up=i==0?255:!model&&i<26?re4::character_core_parents[i]:0;
            bin[0x100+16*i]=std::uint8_t(i);bin[0x101+16*i]=std::uint8_t(up);
            if(i==4)character_store(bin,0x104+16*i,re4::ViewVec3{0,1500,0});
            character_store(b,0x78,up==255?parent:bones[up].data());character_store(b,0x18,unit_matrix);
            character_store(b,0x110,unit_matrix);if(i+1<bones.size())character_store(b,0x108,bones[i+1].data());
        }
        for(unsigned i=0;i<2;++i){
            re4::CharacterWeight8 w{};w.bone[0]=i?(model?1:7):0;w.links=1;character_store(bin,0x900+8*i,w);
        }
        for(unsigned i=0;i<6;++i){
            character_store(bin,0x940+12*i,re4::ViewVec3{float(i),0,0});
            character_store(bin,0xA00+12*i,re4::ViewVec3{0,1,0});
            character_store(bin,0xB80+2*i,std::uint16_t(i/3));character_store(bin,0xBC0+2*i,std::uint16_t(i/3));
        }
        character_store(bin,0xC18,32u);character_store(bin,0xC1C,2u);character_store(bin,0xC20,1u);
        character_store(bin,0xC24,std::uint16_t(5));character_store(bin,0xC26,std::uint16_t(6));
        character_store(part,0,main_base+0xB02088);character_store(part,8,9u);
        character_store(part,0x18,bin);character_store(part,0x20,tpl);character_store(part,0x74,unit_matrix);character_store(part,0x144,1.f);
        character_store(tpl,0,0u);tpl[0x67]=1;character_store(tpl,4,1u);character_store(tpl,8,tpl+0x20);
        character_store(tpl,0x20,tpl+0x40);character_store(tpl,0x40,std::uint16_t(4));character_store(tpl,0x42,std::uint16_t(4));
        character_store(tpl,0x48,tpl+0x80);character_store(tpl,0x80,pack);character_store(tpl,0x84,0xFF000000u|model);
        character_store(blob,0,pack);character_store(blob,4,1u);character_store(blob,8,meta);
        character_store(meta,0,16u);character_store(meta,4,model);character_store(meta,8,pack);
        auto* reg=f.image.data()+0x11829B0+16*model;character_store(reg,0,blob);character_store(reg,8,pack);reg[15]=1;
        auto* desc=f.image.data()+0x11519A0+0x40*model;
        character_store(desc,0x28,model);character_store(desc,0x2C,pack);character_store(desc,0x34,pack);character_store(desc,0x38,0u);
        if(model){
            auto* rigid=dat+0x1600;std::memcpy(rigid,bin,0xC40);
            for(auto off:{0,0x10,0x18,0x20,0x30,0x48,0x50,0x70,0x78})
                character_store(rigid,off,rigid+(character_value<std::uint8_t*>(bin,off)-bin));
            rigid[0x29]=1;rigid[0x28]=1;rigid[0x100]=1;character_store(rigid,0x42,std::uint16_t(1));
            std::memcpy(rigid_part,part,sizeof(part));character_store(rigid_part,0x18,rigid);character_store(part,0x28,rigid_part);
            const re4::ViewMatrix3x4 bone{{{0,-1,0,5},{1,0,0,7},{0,0,1,0}}},part_local{{{2,0,0,4},{0,3,0,0},{0,0,1,0}}};
            character_store(bones[1].data(),0x18,bone);character_store(rigid_part,0x74,part_local);
        }
        character_store(f.input_state.data(),model?0x58:0x70,dat);
    }
};
std::deque<std::array<std::uint8_t,32>> commands;
std::vector<std::pair<void*,void*>> draws;
std::vector<re4::ViewMatrix3x4> matrices;
unsigned finishes=0,projections=0,reservations=0,aligned_flashes=0;
std::uint8_t* flash_particle=nullptr;
bool check_flash=false,cull_world=false;
unsigned native_skins=0;
std::vector<unsigned> native_frees;
void* queued_actor=nullptr;void* queued_gun=nullptr;
void* alloc_marker(std::uint64_t n){assert(n==32);commands.emplace_back();auto& c=commands.back();character_store(c.data(),8,std::uint16_t(32));return c.data();}
void execute_markers(){
    while(!commands.empty()){
        auto c=commands.front();commands.pop_front();assert(character_value<std::uint16_t>(c.data(),8)==32);
        character_value<void(*)(void*)>(c.data(),0)(c.data());
    }
}
void draw_scene(){
    auto* actor=queued_actor;auto* gun=queued_gun;assert(actor&&gun);
    const auto state=modern_move_slot(0xB1AE08);auto* view=reinterpret_cast<const float*>(state+0xD8);
    if(!cull_world)CharacterDraw::Callback(actor,character_value<void*>(actor,0x180),view,0);
    CharacterDraw::Callback(gun,character_value<void*>(gun,0x180),view,1);
    if(!cull_world)CharacterDraw::Callback(gun,character_value<void*>(gun,0x180),view,0);
    exl::hook::InlineFloatCtx context;
    re4::set_saved_x(&context,20,main_base+0xB1AE08);FirstPersonWorldDraw::Callback(&context);
    if(check_flash){
        auto* parent=character_value<std::uint8_t*>(flash_particle,0x40);
        const auto sample=[&]{
            exl::hook::InlineFloatCtx registers;
            re4::set_saved_x(&registers,0,reinterpret_cast<std::uintptr_t>(view));
            re4::set_saved_x(&registers,1,reinterpret_cast<std::uintptr_t>(parent+0x18));
            re4::set_saved_x(&registers,28,reinterpret_cast<std::uintptr_t>(flash_particle));
            FirstPersonSpriteView::Callback(&registers);
            assert(re4::saved_x(&registers,1)==reinterpret_cast<std::uintptr_t>(parent+0x18));
            return re4::saved_x(&registers,0);
        };
        const auto aligned=sample();
        assert(aligned!=reinterpret_cast<std::uintptr_t>(view)&&!std::memcmp(reinterpret_cast<void*>(aligned),&matrices.back(),sizeof(matrices.back())));
        ++aligned_flashes;
        flash_particle[0xB]=0x38;assert(sample()==reinterpret_cast<std::uintptr_t>(view));flash_particle[0xB]=0x3B;
        ++flash_particle[0x38];assert(sample()==reinterpret_cast<std::uintptr_t>(view));--flash_particle[0x38];
    }
}
void capture_draw(void* actor,void* chain,const float* view,unsigned){
    draws.emplace_back(actor,chain);re4::ViewMatrix3x4 m;std::memcpy(&m,view,sizeof(m));matrices.push_back(m);
}
void check_teardown(Fixture& f,const ModelFixture& gun){
    auto* entry=f.image.data()+0x11829B0+16;
    auto* request=f.image.data()+0x1184300;
    auto* info=f.image.data()+0x11849E0;
    auto* wrapper=f.image.data()+0x20000;
    character_store(request,0,info);character_store(request,8,gun.blob);
    character_store(request,0x18,main_base+0x24E300);character_store(request,0x50,1u);
    character_store(info,0x40,entry);character_store(wrapper,0x18,main_base+0x21000);
    character_store(f.image.data(),0x11852A0,wrapper);
    character_store(f.image.data()+0x1180D40,0x14,2u);
    static unsigned flushes,joins;
    flushes=joins=0;native_frees.clear();
    character_free_probe=+[](void*,unsigned id){
        native_frees.push_back(id);
        if(id==0x02000001){
            auto* entry=reinterpret_cast<void*>(main_base+0x11829B0+16);
            character_store(entry,0,std::uintptr_t(0));character_store(entry,8,UINT32_MAX);
        }
    };
    character_broad_free_probe=+[]{assert(false&&"draining native group or sweep would free the pinned weapon");};
    character_native.flush=+[]{
        ++flushes;
        if(flushes!=1)return;
        CharacterTextureFree::Callback(nullptr,0x02000001);
        CharacterTextureGroup::Callback(nullptr,2,0);
        CharacterTextureMasked::Callback(nullptr,2,0,1);
        CharacterTextureSweep::Callback(nullptr);
        execute_markers();
    };
    character_native.wait_thread=+[](void* value){
        assert(value==reinterpret_cast<void*>(main_base+0x21000)&&flushes==2);
        ++joins;
    };
    character_destroy_probe=+[]{
        assert(flushes==2&&joins==1&&std::find(native_frees.begin(),native_frees.end(),0x02000001u)==native_frees.end());
        CharacterTextureFree::Callback(nullptr,0x02000001);
        assert(native_frees.back()==0x02000001);
    };
    CharacterRendererDestroy::Callback();
    assert(!character_texture_pins().count);
    character_broad_free_probe=nullptr;character_destroy_probe=nullptr;character_native.flush=nullptr;character_native.wait_thread=nullptr;
}
void run_callbacks(unsigned character,bool drain=false){
    Fixture f;f.view_mode();fps_renderer_stopped();fps_profile_ready=true;
    ModelFixture body(character==2?81:119,character==2?0x0100000B:0x01000000),gun(4,0x02000001);
    map_read(f.image.data(),f.image.size());map_read(f.actor,sizeof(f.actor));map_read(f.weapon,sizeof(f.weapon));
    map_read(f.weapon_context,sizeof(f.weapon_context));map_read(f.input_state.data(),f.input_state.size());
    alignas(16) std::uint8_t face[0x80]{},particle[0x1F8]{};
    std::vector<std::uint8_t> system(0x10C40);
    auto* vtable=f.image.data()+0xB0A668;
    map_read(face,sizeof(face));map_read(particle,sizeof(particle));map_read(system.data(),system.size());
    character_store(f.image.data(),0x113B140,system.data());character_store(system.data(),0x10C20,particle);
    character_store(system.data(),0x10C30,1u);character_store(particle,0,main_base+0xAF19F0);
    particle[0x20]=1;particle[0xB]=0x3B;character_store(particle,0x30,f.weapon);
    character_store(particle,0x40,gun.bones[3].data());flash_particle=particle;
    body.init(f,f.actor,0,f.actor);gun.init(f,f.weapon,1,body.bones[10].data());
    character_store(f.actor,0x950,face);character_store(f.weapon,0x3F8,f.actor);character_store(f.weapon,0,vtable);
    character_store(vtable,0x28,main_base+0x2E8590);character_store(vtable,0x98,main_base+0x2E8D80);
    f.input_state[0x5034]=1;f.input_state[0x503C]=std::uint8_t(character);
    character_store(f.image.data(),0x11807D8+7*4,gun.pack);character_store(f.image.data(),0x1265A28,main_base+0x31CC60);
    character_renderer_ready=true;settings.first_person=true;publish_view_settings();
    character_native.command=alloc_marker;character_native.context=+[](unsigned)->void*{static unsigned context=0;return &context;};
    character_native.finish=+[](void*){++finishes;};character_store(f.image.data(),0x1180D40+0x140,reinterpret_cast<void*>(0x123456));
    character_native.texture_object=+[](void* out,const void*,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned){++reservations;character_store(out,0,std::uintptr_t(1));};
    native_projection=+[](const void*,unsigned mode){assert(mode==0);++projections;};
    scene_draw_probe=draw_scene;character_draw_probe=capture_draw;
    const auto update=[&]{ModernRoot::Callback(f.actor,nullptr);ModernRoot::Callback(f.weapon,nullptr);CameraInput::Callback(f.camera());};
    const auto present=[&]{
        submit_models=true;submitted_models.clear();SceneSubmit::Callback();
        assert(submitted_models.size()==3&&submitted_models.front()==f.actor);
        ++view_frame;draws.clear();matrices.clear();SceneDraw::Callback();
    };
    model_submit_probe=+[](void* model){
        if(model==reinterpret_cast<void*>(modern_move_slot(re4::profile::player_slot))){
            queued_actor=model;
            CharacterSkin::Callback(model,character_value<void*>(model,0x180));
        }
        if(model==test_weapon)queued_gun=model;
    };
    character_skin_probe=+[](void* model,void* chain){
        assert(chain==character_value<void*>(model,0x180));++native_skins;return 1;
    };
    const unsigned start=finishes,start_skins=native_skins;
    // A special renderer mode already active on the producer must retain its
    // native camera and model, including room101's pre-null-chain TPL access.
    character_store(f.input_state.data(),0x5020,std::uint16_t(0x101));
    character_store(f.image.data(),0x1272CBC,1u);
    update();assert(!first_person_frame.load()&&!std::memcmp(&camera_collision_input,&native_profile,sizeof(native_profile)));
    present();assert(draws.size()==3&&draws.front().second==body.part);
    character_store(f.image.data(),0x1272CBC,0u);character_store(f.input_state.data(),0x5020,std::uint16_t(0));
    // A body containing only gripped fingers cannot stand in for a forearm.
    auto* arm_weight=body.dat+0x80+0x908;
    *arm_weight=10;update();CharacterFrameEnd::Callback(nullptr,0);execute_markers();
    ++view_frame;game_test::tick+=320000;update();assert(!first_person_frame.load());
    *arm_weight=7;++view_frame;game_test::tick+=320000;
    update();assert(!first_person_frame.load()); // first worker barrier has not run
    native_frees.clear();character_free_probe=+[](void*,unsigned id){native_frees.push_back(id);};
    CharacterTextureFree::Callback(nullptr,gun.pack);CharacterTextureFree::Callback(nullptr,body.pack);
    CharacterTextureFree::Callback(nullptr,0x02000033);
    assert(native_frees==std::vector<unsigned>{0x02000033});
    CharacterFrameEnd::Callback(nullptr,0);execute_markers();
    ++view_frame;game_test::tick+=320000;update();
    assert(first_person_frame.load()==view_frame.load());
    assert(near(camera_collision_input.eye0.y,1500));
    if(drain){
        check_teardown(f,gun);
        character_free_probe=nullptr;character_skin_probe=nullptr;model_submit_probe=nullptr;
        character_draw_probe=nullptr;scene_draw_probe=nullptr;flash_particle=nullptr;
        return;
    }
    const auto original_body=body.bones,original_gun=gun.bones;
    check_flash=true;present();check_flash=false;
    assert(draws.size()==5&&draws[0].first==f.actor&&!draws[0].second
        &&draws[1].first==f.weapon&&draws[1].second==gun.part&&!draws[2].second);
    const auto arms=draws[3],weapon=draws[4];
    assert(arms.first!=f.actor&&weapon.first!=f.weapon&&arms.second!=body.part&&weapon.second!=gun.part);
    assert(character_value<void*>(arms.first,0x180)==arms.second&&character_value<void*>(arms.first,0x3A0)==nullptr);
    assert((character_value<unsigned>(arms.first,8)&0x02004000u)==0);
    auto* bin=character_value<void*>(arms.second,0x18);
    assert(character_value<std::uint16_t>(bin,0x58)==3&&character_value<std::uint16_t>(character_value<void*>(weapon.second,0x18),0x58)==6);
    const auto* positions=character_value<const re4::ViewVec3*>(arms.second,0xB0);
    assert(near(positions[0].x,3)&&near(positions[2].x,5));
    auto* rigid=character_value<void*>(weapon.second,0x28);
    assert(rigid&&rigid!=gun.rigid_part);
    const re4::ViewMatrix3x4 expected_rigid{{{0,-3,0,5},{2,0,0,11},{0,0,1,0}}};
    assert(!std::memcmp(static_cast<std::uint8_t*>(rigid)+0x74,&expected_rigid,sizeof(expected_rigid)));
    const auto* raw=character_value<const re4::ViewVec3*>(rigid,0xB0);assert(raw[1].x==1&&raw[1].y==0);
    const auto* normals=character_value<const re4::ViewVec3*>(rigid,0xC8);assert(normals[0].x==0&&normals[0].y==1);
    assert(body.bones==original_body&&gun.bones==original_gun&&finishes==start);
    // Slot is still held by the worker. Reusing native state2C=0 cannot
    // overwrite the packet merely because a new simulation began.
    game_test::tick+=320000;update();assert(first_person_frame.load()!=view_frame.load());
    CharacterFrameEnd::Callback(nullptr,0);execute_markers();assert(finishes==start);
    const auto resting=matrices.back();
    f.aim();f.camera()[0x26C]=0;f.actor[0x117]=4;
    auto animated=unit_matrix;animated.m[1][3]=12;character_store(gun.bones[0].data(),0x18,animated);
    game_test::tick+=320000;update();
    assert(first_person_frame.load()==view_frame.load()&&near(camera_collision_input.eye0.y,1500));
    present();assert(draws.size()==5&&matrices.back().m[0][3]<resting.m[0][3]);
    assert(near(character_value<re4::ViewMatrix3x4>(character_value<void*>(draws.back().first,0x108),0x18).m[1][3],12));
    CharacterFrameEnd::Callback(nullptr,0);execute_markers();
    f.actor[0x116]=2;animated.m[1][3]=42;character_store(gun.bones[0].data(),0x18,animated);
    game_test::tick+=320000;update();present();assert(draws.size()==5);
    assert(near(character_value<re4::ViewMatrix3x4>(character_value<void*>(draws.back().first,0x108),0x18).m[1][3],42));
    const auto early=matrices.back();
    CharacterFrameEnd::Callback(nullptr,0);execute_markers();
    f.actor[0x116]=1;f.actor[0x117]=1;animated.m[1][3]=90;
    animated.m[0][0]=animated.m[2][2]=.8660254f;
    animated.m[0][2]=.5f;animated.m[2][0]=-.5f;
    character_store(gun.bones[0].data(),0x18,animated);
    game_test::tick+=320000;update();present();
    // Latching a raised settled sight must not subtract all 90 units from
    // this first sample. Its own animated root still arrives unchanged.
    assert(matrices.back().m[1][3]>early.m[1][3]);
    assert(near(character_value<re4::ViewMatrix3x4>(character_value<void*>(draws.back().first,0x108),0x18).m[1][3],90));
    assert(draws.size()==5);
    CharacterFrameEnd::Callback(nullptr,0);execute_markers();
    for(unsigned i=0;i<12;++i){
        character_store(f.input_state.data(),0x2C,i%3);
        game_test::tick+=320000;update();present();assert(draws.size()==5);
        CharacterFrameEnd::Callback(nullptr,0);execute_markers();
    }
    cull_world=true;game_test::tick+=320000;update();present();cull_world=false;
    assert(draws.size()==3&&draws[0].second==gun.part&&draws[1].first!=f.actor&&draws[2].first!=f.weapon);
    assert(native_skins>start_skins);
    CharacterFrameEnd::Callback(nullptr,0);execute_markers();
    // An already calibrated sight and the rest reference differ in height
    // and orientation. The native pad resets its aim-only pitch on release.
    // Keep the gun pose fixed while reversing the transition at a nonzero pitch.
    *f.pitch()=.35f;game_test::tick+=320000;update();present();const auto ads=matrices.back();
    CharacterFrameEnd::Callback(nullptr,0);execute_markers();
    f.camera_mode();*f.pitch()=0;game_test::tick+=320000;update();present();
    assert(draws.size()==5);
    const auto release=matrices.back();
    assert(release.m[0][3]>ads.m[0][3]&&std::fabs(release.m[1][3]-ads.m[1][3])<24);
    for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)assert(std::fabs(release.m[i][j]-ads.m[i][j])<.08f);
    CharacterFrameEnd::Callback(nullptr,0);execute_markers();
    f.aim();f.camera()[0x26C]=0;f.actor[0x117]=4;*f.pitch()=.35f;game_test::tick+=320000;update();present();
    assert(draws.size()==5);const auto sight=matrices.back();
    assert(std::fabs(sight.m[1][3]-release.m[1][3])<24);
    for(unsigned i=0;i<3;++i)for(unsigned j=0;j<4;++j)assert(std::fabs(sight.m[i][j]-ads.m[i][j])<.001f);
    CharacterFrameEnd::Callback(nullptr,0);execute_markers();
    // Preserve a real native recoil translation once the ready reference is latched.
    f.actor[0x116]=2;auto kick=unit_matrix;kick.m[1][3]=40;character_store(gun.bones[0].data(),0x18,kick);
    game_test::tick+=320000;update();present();assert(draws.size()==5);
    assert(!std::memcmp(&sight,&matrices.back(),sizeof(sight)));
    auto* root=character_value<void*>(draws.back().first,0x108);assert(near(character_value<re4::ViewMatrix3x4>(root,0x18).m[1][3],40));
    CharacterFrameEnd::Callback(nullptr,0);execute_markers();
    f.actor[0x116]=4;f.actor[0x117]=0;game_test::tick+=320000;update();
    // New input normalization before the draw cannot turn the submitted reload into ADS.
    submit_models=true;SceneSubmit::Callback();f.actor[0x116]=1;f.actor[0x117]=1;
    ++view_frame;draws.clear();matrices.clear();SceneDraw::Callback();assert(draws.size()==5);
    assert(matrices.back().m[0][3]>sight.m[0][3]&&matrices.back().m[1][3]<sight.m[1][3]);
    CharacterFrameEnd::Callback(nullptr,0);execute_markers();
    game_test::tick+=320000;update();
    assert(first_person_frame.load()==view_frame.load()&&near(camera_collision_input.eye0.y,1500));
    const auto retire_while_owed=[&]{
        character_store(f.image.data()+0x1180D40,0x14,3001u);
        CharacterTextureSweep::Callback(nullptr);CharacterFrameEnd::Callback(nullptr,0);execute_markers();
        assert(finishes==start&&re4::character_texture_detail::pinned(character_texture_pins(),gun.pack));
        character_store(f.image.data()+0x1180D40,0x14,2u);
    };
    if(character==2)retire_while_owed(); // worker fault after CameraApply and before SceneSubmit
    SceneSubmit::Callback();++view_frame;
    ++f.input_state[0x5035];
    auto* native_bin=character_value<void*>(gun.part,0x18);
    character_store(gun.part,0x18,std::uintptr_t(0)); // old equip source already recycled
    character_store(f.weapon_context,0x38,std::uintptr_t(0)); // current holder no longer references the submitted weapon
    if(character==0){settings.first_person=false;publish_view_settings();}
    if(character==0)retire_while_owed(); // the same worker fault after SceneSubmit
    draws.clear();SceneDraw::Callback();
    assert(draws.size()==5&&draws[0].first==f.actor&&!draws[0].second&&!draws[2].second);
    auto* committed=character_value<void*>(draws.back().second,0x18);
    assert(committed!=native_bin&&character_value<std::uint16_t>(committed,0x58)==6);
    CharacterFrameEnd::Callback(nullptr,0);execute_markers();assert(finishes==start+1);
    character_store(f.weapon_context,0x38,f.weapon);character_store(gun.part,0x18,native_bin);
    // Ada keeps FPS requested. With the old generation closed, the next
    // simulation is native while a newly built generation waits for its probe.
    --f.input_state[0x5035];game_test::tick+=320000;update();
    assert(!first_person_frame.load()&&!std::memcmp(&camera_collision_input,&native_profile,sizeof(native_profile)));
    present();assert(draws.size()==3&&draws.front().second==body.part);
    settings.first_person=true;publish_view_settings();
    f.actor[0x115]=11;f.actor[0x116]=1;
    character_store(f.weapon,0,main_base+0xB0AAF8);game_test::tick+=320000;update();present();
    assert(!first_person_frame.load()&&draws.front().first==f.actor&&draws.front().second==body.part);
    settings.first_person=false;publish_view_settings();SceneSubmit::Callback();
    CharacterFrameEnd::Callback(nullptr,0);execute_markers();assert(finishes==start+(character==2?2u:1u));
    SceneSubmit::Callback();CharacterTextureFree::Callback(nullptr,gun.pack);assert(native_frees.back()==gun.pack);
    character_free_probe=nullptr;flash_particle=nullptr;
    CharacterRendererDestroy::Callback();
    character_draw_probe=nullptr;scene_draw_probe=nullptr;character_skin_probe=nullptr;model_submit_probe=nullptr;
}
}
int main(){
    {
        Fixture f;f.view_mode();settings.first_person=true;publish_view_settings();
        CameraInput::Callback(f.camera());submit_models=true;SceneSubmit::Callback();
        assert(submitted_models.size()==3&&submitted_models[0]==f.actor);
        assert(!first_person_frame.load()&&!std::memcmp(&camera_collision_input,&native_profile,sizeof(native_profile)));
    }
    run_callbacks(2,true);run_callbacks(0);run_callbacks(2);assert(projections&&reservations>=4&&aligned_flashes==2);
}
