namespace fps {
bool mesh_match(const Bank& bank,const Sources& sources){
    unsigned j=0;
    for(unsigned i=0;i<sources.count;++i){
        const auto& s=sources.pieces[i];
        if(j<bank.pieces_used&&bank.pieces[j].source==s.part
            &&bank.pieces[j].source_bin==reinterpret_cast<std::uintptr_t>(s.bin.data)
            &&bank.pieces[j].source_tpl==reinterpret_cast<std::uintptr_t>(s.tpl.data)){++j;continue;}
        if(!bank.id.donor||s.model)return false;
    }
    return j==bank.pieces_used;
}
Bank* obtain(const Identity& id,const Sources& sources){
    Bank* free=nullptr;
    for(auto& b:banks){
        collect(b);
        const auto phase=b.phase.load(std::memory_order_acquire);
        if(phase==Phase::Free){if(!free)free=&b;continue;}
        if(phase==Phase::Retiring)continue;
        if(!same(b.id,id)||b.fault.load(std::memory_order_acquire)||!mesh_match(b,sources)){retire(b);continue;}
        if(phase==Phase::Active)return &b;
        if(phase==Phase::Probe&&b.probed.load(std::memory_order_acquire)>=b.probe.load(std::memory_order_acquire)){
            if(!io_terminal(b))return nullptr;
            b.phase.store(Phase::Reserving,std::memory_order_release);
            const auto generation=b.probe.load(std::memory_order_acquire);
            const bool reserved=reserve(b);
            if(b.phase.load(std::memory_order_acquire)!=Phase::Reserving||b.probe.load(std::memory_order_acquire)!=generation)return nullptr;
            if(!reserved||b.fault.load(std::memory_order_acquire)){retire(b);return nullptr;}
            Identity after;
            Sources final_sources;
            if(!identity(reinterpret_cast<void*>(id.model[0]),after)||!same(after,id)
                ||!source_list(after,final_sources)||!mesh_match(b,final_sources)){retire(b);return nullptr;}
            b.phase.store(Phase::Active,std::memory_order_release);return &b;
        }
        return nullptr;
    }
    if(free){
        free->phase.store(Phase::Building,std::memory_order_release);
        if(!build(*free,id,sources))free->phase.store(Phase::Free,std::memory_order_release);
    }
    return nullptr;
}
re4::ViewmodelMode action(const Identity& id){
    using M=re4::ViewmodelMode;
    const auto* actor=reinterpret_cast<const std::uint8_t*>(id.model[0]);
    const auto phase=actor[0x116],sub=actor[0x117];
    if(actor[0x115]<=4)return M::Rest;
    if(actor[0x115]==11)return M::Native;
    if(actor[0x115]!=6&&actor[0x115]!=15)return M::Native;
    const auto weapon=re4::modern_weapon(id.handler-main_base);
    if(phase==4&&actor[0x115]==6){
        bool reload=false;
        switch(weapon){
        case re4::ModernWeapon::Pistol:case re4::ModernWeapon::Shotgun:reload=sub<=3;break;
        case re4::ModernWeapon::Automatic:reload=character_value<int>(reinterpret_cast<const void*>(main_base),0x11C7D68)==1
            ?sub<=4:sub<=1||sub==3;break;
        case re4::ModernWeapon::Mine:case re4::ModernWeapon::Rifle:reload=sub<=1;break;
        default:break;
        }
        return reload?M::Reload:M::Native;
    }
    if(phase==2)return M::Fire;
    if(aiming_predicate&&aiming_predicate(reinterpret_cast<void*>(id.model[0])))return M::Aim;
    return M::Rest;
}
bool model_header(RenderHeader& to,std::uintptr_t model,unsigned m){
    const auto* src=reinterpret_cast<const std::uint8_t*>(model);
    const auto flags=character_value<unsigned>(src,8);
    if(flags&0x4000||src[0x14B]==7||src[0x15A]==1||src[0x15A]==2||src[0x159]>2)return false;
    const auto scale=character_value<Point>(src,0xBC);
    if(!re4::view_finite(scale)||!scale.x||!scale.y||!scale.z||!finite(character_value<Matrix>(src,0x18))
        ||!std::isfinite(character_value<float>(src,0x178))||!std::isfinite(character_value<float>(src,0x17C)))return false;
    std::memset(to.model,0,sizeof(to.model));
    character_store(to.model,8,flags&~0x02004000u);
    std::memcpy(to.model+0x18,src+0x18,48);
    character_store(to.model,0xBC,scale);character_store(to.model,0x108,to.root);
    for(auto n:{0x118,0x11B,0x149,0x14B,0x159,0x15A})to.model[n]=src[n];
    std::memcpy(to.model+0x178,src+0x178,8);
    character_store(to.root,0x18,pose[m].world[0]);
    return true;
}
bool part_header(Bank& bank,unsigned slot,unsigned i,const Matrix& local){
    auto& p=bank.pieces[i];auto& packet=bank.packet[slot];auto& data=storage[index(bank)];
    auto* dst=packet.parts[i];auto* src=reinterpret_cast<const std::uint8_t*>(p.source);
    if(character_value<std::uintptr_t>(src,0)!=main_base+0xB02088||!finite(local)
        ||character_value<std::uint16_t>(src,0x148)||character_value<unsigned>(src,0x198)
        ||character_value<std::uintptr_t>(src,0x1A0)||!std::isfinite(character_value<float>(src,0x144)))return false;
    const auto flags=character_value<unsigned>(src,8);
    if(flags&2)for(auto off:{0xF0,0x100,0x110,0x120,0x130})if(character_value<std::uintptr_t>(src,off))return false;
    std::memset(dst,0,0x1A8);
    character_store(dst,8,flags|2);character_store(dst,0x18,p.bin);character_store(dst,0x20,p.tpl);
    character_store(dst,0x74,local);std::memcpy(dst+0xA4,src+0xA4,8);
    dst[0x140]=src[0x140];std::memcpy(dst+0x144,src+0x144,4);
    for(unsigned j=0;j<3;++j){
        character_store(dst,0xB0+j*8,data.positions[j]+p.first);
        character_store(dst,0xC8+j*8,data.normals[j]+p.first);
    }
    if(!i||p.model!=bank.pieces[i-1].model)character_store(packet.header[p.model].model,0x180,dst);
    else character_store(packet.parts[i-1],0x28,dst);
    return true;
}
bool unit(Point p,Point& out){
    const double length=std::hypot(double(p.x),double(p.y),double(p.z));
    return length>1e-5&&re4::view_store_point(p.x/length,p.y/length,p.z/length,out);
}
Point cross(Point a,Point b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
bool axes(Point position,Point forward,Point up,Matrix& out){
    Point back{},right{},top{};
    if(!unit({-forward.x,-forward.y,-forward.z},back)||!unit(cross(up,back),right)||!unit(cross(back,right),top))return false;
    out={{{right.x,top.x,back.x,position.x},{right.y,top.y,back.y,position.y},{right.z,top.z,back.z,position.z}}};return finite(out);
}
// Interpolate two rigid endpoints of the current sight transition. The relative
// quaternion takes the shortest arc, including near-opposite barrel axes.
bool blend_reference(const Matrix& from,const Matrix& to,float t,Matrix& out){
    if(t<=0){out=from;return true;}
    if(t>=1){out=to;return true;}
    Matrix inverse{},relative{};
    if(!re4::character_emitter_detail::inverse(from,inverse)||!character_matrix_product(inverse,to,relative))return false;
    const auto& r=relative.m;
    const float trace=r[0][0]+r[1][1]+r[2][2];
    float q[4]{};
    if(trace>0){
        const float s=2*std::sqrt(trace+1);
        q[3]=s/4;q[0]=(r[2][1]-r[1][2])/s;q[1]=(r[0][2]-r[2][0])/s;q[2]=(r[1][0]-r[0][1])/s;
    }else{
        unsigned i=r[1][1]>r[0][0]?1u:0u;
        if(r[2][2]>r[i][i])i=2;
        const unsigned j=(i+1)%3,k=(i+2)%3;
        const float s=2*std::sqrt(1+r[i][i]-r[j][j]-r[k][k]);
        q[i]=s/4;q[j]=(r[j][i]+r[i][j])/s;q[k]=(r[k][i]+r[i][k])/s;q[3]=(r[k][j]-r[j][k])/s;
    }
    const float weight=q[3]<0?-t:t;
    for(auto& v:q)v*=weight;
    q[3]+=1-t;
    const float norm=q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3];
    if(!(norm>0)||!std::isfinite(norm))return false;
    const float f=2/norm,x=q[0],y=q[1],z=q[2],w=q[3];
    const Matrix turn{{{1-f*(y*y+z*z),f*(x*y-z*w),f*(x*z+y*w),0},
        {f*(x*y+z*w),1-f*(x*x+z*z),f*(y*z-x*w),0},
        {f*(x*z-y*w),f*(y*z+x*w),1-f*(x*x+y*y),0}}};
    if(!character_matrix_product(from,turn,out))return false;
    for(unsigned i=0;i<3;++i)out.m[i][3]=(1-t)*from.m[i][3]+t*to.m[i][3];
    return finite(out);
}
bool reference(Bank& b,re4::ViewmodelMode mode,std::uint64_t tick,float aim,Matrix& out){
    using M=re4::ViewmodelMode;
    const auto& id=b.id;
    auto* actor=reinterpret_cast<std::uint8_t*>(id.model[0]);
    const bool aimed=mode==M::Aim||mode==M::Fire;
    const float yaw=character_value<float>(actor,0xB4);
    if(aimed){
        const float pitch=unified_view_ready(actor)?unified_pitch:
            character_value<float>(reinterpret_cast<void*>(main_base),0x1265A08)*1.57079632679f;
        if(!std::isfinite(pitch))return false;
        b.aim_pitch=pitch;
    }
    if(!std::isfinite(yaw))return false;
    const auto actor_world=character_value<Matrix>(actor,0x18);
    const Point origin{actor_world.m[0][3],actor_world.m[1][3],actor_world.m[2][3]};
    const auto sh=std::sin(yaw),ch=std::cos(yaw),sp=std::sin(b.aim_pitch),cp=std::cos(b.aim_pitch);
    Matrix idle_command{},aim_command{};
    if(!axes(origin,{sh,0,ch},{0,1,0},idle_command)
        ||!axes(origin,{sh*cp,sp,ch*cp},{-sh*sp,cp,-ch*sp},aim_command))return false;
    auto& calibrated=aimed?b.aim_calibrated:b.idle_calibrated;
    const bool settled=aimed?(mode==M::Aim&&actor[0x116]==1&&actor[0x117]==1):mode==M::Rest;
    if(!calibrated&&settled){
        // Only ordinary bone-derived sight rays have an authored local axis.
        if(id.item==9||id.item==10||id.item==13||(id.item==14&&id.variant==1))return false;
        const unsigned bone=id.item==46||id.item==14?1:0;
        if(bone>=pose[1].count)return false;
        const auto& world=pose[1].world[bone];
        const float sign=id.item==28?1.f:-1.f;
        Point muzzle{};
        const auto offset=character_value<Point>(reinterpret_cast<void*>(main_base),0xA09B00+12*id.item);
        if(!re4::view_transform_point(world,offset,muzzle))return false;
        Matrix anchor{},inv{};
        auto& saved=aimed?b.aim_reference:b.idle_reference;
        if(!axes(muzzle,{sign*world.m[0][0],sign*world.m[1][0],sign*world.m[2][0]},{0,1,0},anchor)
            ||!re4::character_emitter_detail::inverse(aimed?aim_command:idle_command,inv)
            ||!character_matrix_product(inv,anchor,saved))return false;
        calibrated=true;b.newest_is_aim=aimed;b.calibration_tick=tick;
    }
    if(!b.idle_calibrated)return b.aim_calibrated&&character_matrix_product(aim_command,b.aim_reference,out);
    if(!b.aim_calibrated)return character_matrix_product(idle_command,b.idle_reference,out);
    Matrix idle{},sight{};
    if(!character_matrix_product(idle_command,b.idle_reference,idle)
        ||!character_matrix_product(aim_command,b.aim_reference,sight))return false;
    // Native aim pitch can reset immediately on release. Only the aimed
    // endpoint carries the last accepted pitch. Its full rigid transform
    // eases with the same blend as the on-screen anchor on every reversal.
    if(mode!=M::Reload&&tick>=b.calibration_tick&&tick-b.calibration_tick<3456000){
        const float t=float(tick-b.calibration_tick)/3456000.f;
        const float available=t*t*(3-2*t);
        aim=b.newest_is_aim?aim*available:1-(1-aim)*available;
    }
    return blend_reference(idle,sight,aim,out);
}
bool sample_action(Bank& b,Packet& p,re4::ViewmodelMode mode,std::uint64_t frame,std::uint64_t tick){
    auto transition=b.transition;
    re4::ViewmodelSample sample;
    Matrix fixed{};
    if(!transition.update({{b.id.model[0],b.id.model[1],b.probe.load(std::memory_order_acquire)},frame,tick,mode,true},sample)
        ||!reference(b,mode,tick,sample.aim,fixed))return false;
    b.transition=transition;
    p.tick=sample.tick;p.aim=sample.aim;p.reference=fixed;
    return true;
}
Matrix donor_palette[255];
bool deform(Bank& bank,unsigned slot){
    auto& packet=bank.packet[slot];
    auto& data=storage[index(bank)];
    if(!model_header(packet.header[0],bank.id.model[0],0)||!model_header(packet.header[1],bank.id.model[1],1))return false;
    CharacterBank* cosmetic=bank.id.donor?donor(bank.id):nullptr;
    re4::CharacterRetargetPose fitted{};
    Point shift{};
    if(bank.id.donor){
        if(!cosmetic||cosmetic->token.load(std::memory_order_acquire)!=bank.id.donor
            ||!re4::character_grip_pose(cosmetic->map,pose[0].palette,pose[0].count,character_grip_enabled(*cosmetic,*cosmetic),fitted))return false;
        for(unsigned i=0;i<cosmetic->map.count;++i)donor_palette[i]=fitted.core[cosmetic->map.bones[i].source];
        const auto bone=pose[1].parents[0]==pose[0].nodes[10]?10:pose[1].parents[0]==pose[0].nodes[16]?16:17;
        auto body=pose[0].world[0],weapon=pose[1].world[0];
        for(unsigned r=0;r<3;++r)body.m[r][3]=weapon.m[r][3]=0;
        if(!re4::view_transform_point(body,fitted.joint_shift[bone],shift)||!re4::view_inverse_point(weapon,shift,shift))return false;
    }
    bool visible[2]{};
    for(unsigned i=0;i<bank.pieces_used;++i){
        const auto& p=bank.pieces[i];const auto m=p.model;
        auto local=character_value<Matrix>(reinterpret_cast<void*>(p.source),0x74);
        auto* positions=data.positions[slot]+p.first;
        auto* normals=data.normals[slot]+p.first;
        if(p.rigid<255){
            // The native rigid route is selectedBoneWorld * sourcePart74 * raw.
            // Fold only the root-relative bone into our header. Native Draw now
            // derives its inverse-transpose from that entire composed matrix.
            if(p.rigid>=pose[m].count)return false;
            Matrix root_inverse{},relative{};
            if(!re4::character_emitter_detail::inverse(pose[m].world[0],root_inverse)
                ||!character_matrix_product(root_inverse,pose[m].world[p.rigid],relative)
                ||!character_matrix_product(relative,local,local))return false;
            std::memcpy(positions,p.skin.positions.data,p.skin.positions.size);
            std::memcpy(normals,p.skin.normals.data,p.skin.normals.size);
        }else{
            auto skin=p.skin;
            skin.palette=cosmetic&&!m?donor_palette:pose[m].palette;
            skin.palette_count=cosmetic&&!m?cosmetic->map.count:pose[m].count;
            if(!re4::viewmodel_skin(skin,positions,skin.position_count,normals,skin.normal_count))return false;
        }
        if(cosmetic&&m&&!character_matrix_product(character_translation(shift),local,local))return false;
        if(!part_header(bank,slot,i,local))return false;
        visible[m]|=(m||p.forearm)&&(character_value<unsigned>(packet.parts[i],8)&8)!=0;
    }
    return visible[0]&&visible[1];
}
bool prepare(void* actor,Selected& selected){
    Identity id;
    if(!identity(actor,id))return false;
    const auto frame=view_frame.load(std::memory_order_relaxed);
    for(const auto& stamp:observed)if(stamp.frame!=frame||!same(stamp.id,id))return false;
    unsigned slot=3;if(!character_read(id.state+0x2C,slot)||slot>=3)return false;
    Sources src;
    if(pose[0].frame!=frame||pose[1].frame!=frame||!fresh(id)){
        if(!capture(pose[0],id,0)||!capture(pose[1],id,1)||!fresh(id))return false;
    }
    if(!source_list(id,src))return false;
    auto* b=obtain(id,src);
    if(!b||b->ack[slot].load(std::memory_order_acquire)<b->token[slot].load(std::memory_order_acquire))return false;
    auto& p=b->packet[slot];
    if(queued(p,frame)&&p.prepared!=frame)return false;
    if(p.prepared!=frame){
        p.prepared=p.accepted=p.submitted=0;p.flash_node=0;
        if(!deform(*b,slot)
            ||!re4::view_transform_point(character_value<Matrix>(actor,0x18),b->eye_local,p.eye))return false;
    }
    const auto tick=p.prepared==frame?p.tick:svcGetSystemTick();
    if(!sample_action(*b,p,action(id),frame,tick))return false;
    p.prepared=frame;
    if(id.item==1&&pose[1].count==4&&character_value<std::uintptr_t>(reinterpret_cast<void*>(id.model[1]),0)==main_base+0xB0A668){
        p.flash_node=pose[1].nodes[3];p.flash_world=pose[1].world[3];
    }
    selected={b,slot,false};return true;
}
bool effective_view(Packet& packet,std::uintptr_t state){
    auto& proj=packet.projection;
    if(!character_read(state+0xD8,packet.view)||!character_read(state+0x10C,proj)||!re4::view_projection_valid(proj)
        ||proj.m[0][0]<=0||proj.m[1][1]<=0||std::fabs(proj.m[3][2]+1.f)>.001f||std::fabs(proj.m[3][3])>.001f)return false;
    Matrix camera{},delta{};
    if(!re4::character_emitter_detail::inverse(packet.view,camera))return false;
    // Native perspective looks along camera -Z. The helper places the
    // reference at positive depth, so translate the origin by two depths
    // along native forward before applying its viewport-relative X/Y shift.
    constexpr float depth=525.f;
    for(unsigned r=0;r<3;++r)camera.m[r][3]-=2*depth*camera.m[r][2];
    if(!re4::viewmodel_matrix(packet.reference,camera,2*std::atan(1/proj.m[1][1]),proj.m[1][1]/proj.m[0][0],depth,packet.aim,delta)
        ||!character_matrix_product(packet.view,delta,packet.effective))return false;
    return true;
}

}
void fps_begin_teardown(){
    fps::drawing={};
    for(auto& stamp:fps::observed)stamp={};
    for(auto& pose:fps::pose)pose.frame=0;
    first_person_frame.store(0,std::memory_order_release);
    for(auto& b:fps::banks)fps::retire(b);
}
void fps_capture_worlds(void* model){
    if(!fps_profile_ready||!(view_settings_snapshot.load(std::memory_order_acquire)&1))return;
    auto* actor=reinterpret_cast<void*>(modern_move_slot(re4::profile::player_slot));
    if(!actor||!model)return;
    if(model!=actor){
        std::uintptr_t holder=0,weapon=0;
        if(!character_read(reinterpret_cast<std::uintptr_t>(actor)+0x938,holder)||!holder
            ||!character_read(holder+0x38,weapon)||reinterpret_cast<std::uintptr_t>(model)!=weapon)return;
    }
    fps::Identity id;
    if(!fps::identity(actor,id))return;
    const unsigned i=model!=actor;
    fps::observed[i]={id,view_frame.load(std::memory_order_relaxed)};
    // Final action pitch/IK may run after this world update. Defer the linked
    // palette copy until the current ordinary camera/scene producer needs it.
    fps::pose[i].frame=0;
}
void fps_new_camera(){
    if(!fps_profile_ready)return;
    for(auto& b:fps::banks)for(auto& p:b.packet)p.accepted=0;
}
bool fps_camera_view(void* actor,const re4::ViewQfpsOutput& native,const re4::ViewMatrix3x4& basis,re4::ViewQfpsOutput& result){
    fps::Selected selected;
    if(!fps::prepare(actor,selected))return false;
    auto& b=*selected.bank;
    auto& p=b.packet[selected.slot];
    if(!re4::first_person_view(native,basis,p.eye,result))return false;
    // This eye is about to enter native collision. Reserve its copied header,
    // CPU slot and exact packs before a worker can request retirement.
    p.generation=b.probe.load(std::memory_order_acquire);
    p.accepted=p.prepared;
    return true;
}
void fps_submit(void* actor){
    if(!fps_profile_ready)return;
    const auto frame=view_frame.load(std::memory_order_acquire);
    const auto state=modern_move_slot(0xB1AE08);
    unsigned slot=3;std::uint16_t room=0;
    const bool scene=state&&actor&&character_renderer_ready.load(std::memory_order_acquire)
        &&!character_teardown.load(std::memory_order_acquire)&&character_read(state+0x2C,slot)&&slot<3
        &&character_read(state+0x5020,room)&&fps::ordinary_draw(room);
    fps::Identity current;
    const bool live=fps::identity(actor,current);
    for(auto& b:fps::banks){
        const auto phase=b.phase.load(std::memory_order_acquire);
        const bool same=live&&fps::same(current,b.id);
        if(scene&&(phase==fps::Phase::Active||phase==fps::Phase::Retiring)&&b.id.state==state
            &&b.id.room==room&&b.id.model[0]==reinterpret_cast<std::uintptr_t>(actor)
            &&b.id.renderer==character_renderer_generation.load(std::memory_order_acquire)){
            auto& p=b.packet[slot];
            if(p.accepted==frame&&frame&&p.generation==b.probe.load(std::memory_order_acquire)&&b.pins.load(std::memory_order_acquire)){
                // Reload can supersede a shot within one native simulation.
                // A protected retiring packet still owns the camera it supplied.
                if(same&&fps::action(current)==re4::ViewmodelMode::Reload)
                    fps::sample_action(b,p,re4::ViewmodelMode::Reload,frame,p.tick);
                if(fps::effective_view(p,state)){p.submitted=frame;p.accepted=0;}
            }
        }
        if(!same||b.fault.load(std::memory_order_acquire))fps::retire(b);
        fps::collect(b);
    }
}
void fps_begin_draw(void* actor){
    fps::drawing={};
    if(!fps_profile_ready||!native_projection||!actor||!character_renderer_ready.load(std::memory_order_acquire)
        ||character_teardown.load(std::memory_order_acquire))return;
    const auto state=modern_move_slot(0xB1AE08);
    unsigned slot=3;std::uint16_t room=0;
    if(!state||!character_read(state+0x2C,slot)||slot>=3||!character_read(state+0x5020,room)||!fps::ordinary_draw(room))return;
    const auto frame=view_frame.load(std::memory_order_acquire);
    const auto renderer=character_renderer_generation.load(std::memory_order_acquire);
    if(frame<2)return;
    // SceneSubmit committed every array, header, view and resource generation
    // together. The next input/weapon selection already belongs to a new scene.
    for(auto& b:fps::banks){
        const auto& p=b.packet[slot];
        const auto phase=b.phase.load(std::memory_order_acquire);
        if((phase!=fps::Phase::Active&&phase!=fps::Phase::Retiring)||b.id.state!=state||b.id.room!=room
            ||b.id.model[0]!=reinterpret_cast<std::uintptr_t>(actor)||b.id.renderer!=renderer
            ||p.submitted!=frame-1||p.generation!=b.probe.load(std::memory_order_acquire)||!b.pins.load(std::memory_order_acquire)
            ||std::memcmp(reinterpret_cast<const void*>(state+0xD8),&p.view,sizeof(p.view))
            ||std::memcmp(reinterpret_cast<const void*>(state+0x10C),&p.projection,sizeof(p.projection)))continue;
        fps::drawing={&b,slot,false};return;
    }
}
void fps_end_draw(){
    if(auto* b=fps::drawing.bank)b->packet[fps::drawing.slot].submitted=0;
    fps::drawing={};
}
bool fps_hide_world(void* actor,void* chain,const float* view,unsigned flags){
    const auto* b=fps::drawing.bank;
    if(!b||fps::drawing.appended||flags||view!=reinterpret_cast<const float*>(b->id.state+0xD8)
        ||std::memcmp(view,&b->packet[fps::drawing.slot].view,sizeof(fps::Matrix)))return false;
    if(!fps::ordinary_draw(character_value<std::uint16_t>(reinterpret_cast<void*>(b->id.state),0x5020))){fps::drawing={};return false;}
    for(unsigned i=0;i<2;++i)if(actor==reinterpret_cast<void*>(b->id.model[i])&&chain==reinterpret_cast<void*>(b->id.chain[i])
        &&character_value<unsigned>(actor,0x110)==b->id.serial[i])return true;
    return false;
}
HOOK_DEFINE_INLINE(FirstPersonWorldDraw){
    static void Callback(exl::hook::InlineFloatCtx* ctx){
        auto* b=fps::drawing.bank;
        if(!b||fps::drawing.appended||!native_projection||re4::saved_x(ctx,20)!=main_base+0xB1AE08
            ||modern_move_slot(0xB1AE08)!=b->id.state)return;
        auto& p=b->packet[fps::drawing.slot];
        fps::drawing.appended=true;
        native_projection(&p.projection,0);
        b->token[fps::drawing.slot].store(fps::serial(),std::memory_order_release);
        for(auto& h:p.header)CharacterDraw::Orig(h.model,character_value<void*>(h.model,0x180),&p.effective.m[0][0],0);
    }
};

// These five callers still issue their original BL; the intervening displaced
// instruction only sets x2. Keep both the particle world and cosmetic operand
// correction intact by changing solely the view at the original call site.
HOOK_DEFINE_INLINE(FirstPersonSpriteView){
    static void Callback(exl::hook::InlineFloatCtx* ctx){
        const auto current=fps::drawing;
        if(!current.bank)return;
        const auto& b=*current.bank;
        const auto& p=b.packet[current.slot];
        const auto particle=re4::saved_x(ctx,28);
        const auto lhs=re4::saved_x(ctx,0),rhs=re4::saved_x(ctx,1);
        if(!p.flash_node||lhs!=b.id.state+0xD8||rhs!=p.flash_node+0x18
            ||b.fault.load(std::memory_order_acquire)||modern_move_slot(0xB1AE08)!=b.id.state
            ||std::memcmp(reinterpret_cast<const void*>(lhs),&p.view,sizeof(p.view)))return;
        CharacterEmitterReader read;
        std::uintptr_t data=0,pool=0,owner=0,parent=0,table=0;
        unsigned count=0,generation=0,current_generation=0;
        std::uintptr_t holder=0,weapon=0;std::uint8_t item=0,variant_id=0;
        std::uint8_t active=0,type=0,group=0,variant=0;
        fps::Matrix current_world;
        if(!read.value(main_base+0x113B140,data)||!data||!read.value(data+0x10C20,pool)||!pool
            ||!read.value(data+0x10C30,count)||!count||count>65535||particle<pool||(particle-pool)%0x1F8
            ||(particle-pool)/0x1F8>=count||!read.region(particle,0x148)
            ||!read.value(particle,table)||table!=main_base+0xAF19F0||!read.value(particle+0x20,active)||!(active&1)
            ||!read.value(particle+0x21,type)||type!=0||!read.value(particle+0xB,group)||group!=0x3B
            ||!read.value(particle+0x18,variant)||variant>1||!read.value(particle+0x30,owner)||owner!=b.id.model[1]
            ||!read.value(particle+0x38,generation)||!read.value(owner+0x110,current_generation)
            ||generation!=current_generation||generation!=b.id.serial[1]||!read.value(particle+0x40,parent)||parent!=p.flash_node
            ||!read.value(b.id.model[0]+0x938,holder)||!holder||!read.value(holder+0x38,weapon)||weapon!=owner
            ||!read.value(b.id.state+0x5034,item)||item!=b.id.item||!read.value(b.id.state+0x5035,variant_id)||variant_id!=b.id.variant
            ||!read.value(rhs,current_world)||std::memcmp(&current_world,&p.flash_world,sizeof(current_world)))return;
        re4::set_saved_x(ctx,0,reinterpret_cast<std::uintptr_t>(&p.effective));
    }
};
