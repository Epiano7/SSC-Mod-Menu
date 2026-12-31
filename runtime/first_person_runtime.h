// Included inside ssc_freecam. Shares only the raw mouse and existing world-pass hooks.
namespace player_view {
namespace fp=ssc_fp;
inline bool supported=false,held=false;
inline Vec3 anchor{};
inline fp::Landing current_toss{};


// Track only a button-down that we owned. Never swallow the matching up of a
// button that the game already received before entering the preview.
inline int captured=0;
inline bool ground_aim=false;
// A draft is a screen-space interaction. Keep the 3D camera and listener
// active and release only the mouse and ADS until Ctrl is released.
inline void skill_cursor(){
    if(!fp::live)return;
    fp::selecting=true;fp::aim.held=false;fp::aim.phase=0;
    ssc_creator::freecam_hide=false;
    if(mouse_window)release_mouse();
}
inline void pause(bool retain_ground=false){
    current_toss={};fp::selecting=false;
    if(!retain_ground)ground_aim=false;
    fp::foot={};fp::walk_latch={};fp::loss={};fp::aim={};ear.sync(false);
    fp::feedback.bind(0);fp::magazine={};
    if(fp::live){fp::live=false;release_mouse();restore_bounds();}
    if(!state.active)ssc_creator::freecam_hide=false;
}
inline bool button(int which,bool down){
    if(!down){
        if(!captured||which!=captured)return false;
        captured=0;ground_aim=false;fp::aim.held=false;return true;
    }
    if(captured)return captured==which;
    if(!fp::live||fp::selecting||fp::vehicle||!which||which!=fp::settings.ads)return false;
    if(fp::throwable(fp::aim.item)){
        captured=which;ground_aim=true;pause(true);return true;
    }
    if(!fp::sighted(fp::aim.item))return false;
    captured=which;fp::aim.held=true;return true;
}
inline void end(){
    pause();fp::clear();held=false;
}
// First person belongs to the local player in any game mode. Always verify
// the current roster slot, including between world draws during a respawn.
// Detached Freecam and photo capture have their own separate eligibility.
inline bool allowed(uint64_t now=GetTickCount64()){
    const auto a=state.actor,w=state.world;
    if(!supported||state.active||pending_since||!state.ready||now<state.seen||now-state.seen>500||
       !a||!w||!base)return false;
    uintptr_t current=0,first=0,last=0;
    int id=-1,slot=-1,kind=-1,mode=-1;
    unsigned char active=0,host=0,dedicated=0;
    if(!read(base+0xdf75d0,current)||current!=w||
       !read(w+0x6a38,host)||!read(w+0x120,dedicated)||(host&&dedicated)||
       !read(w+0x6ba0,id)||id<0||id>=2048||
       !read(w+0xa688,first)||!read(w+0xa690,last)||!first||last<first||
       (last-first)%0x34e0||(last-first)/0x34e0>2048||(last-first)/0x34e0<=unsigned(id)||
       a!=first+uintptr_t(id)*0x34e0)return false;
    return read(a+0x78,slot)&&slot==id&&read(a+0x81,active)&&active==1&&
           read(a+0x7dc,kind)&&kind==0&&read(a+0x8a0,mode)&&mode!=3;
}
inline bool sample(uint64_t now,double frame_ms=-1,bool firing=false,bool advance=true){
    if(!allowed(now))return false;
    const auto a=state.actor,w=state.world;
    uintptr_t car=0;
    Vec3 point{};
    if(!read(a+0x2c,point)||!read(a+0x2b08,car)||
       !std::isfinite(point.x)||!std::isfinite(point.y)||!std::isfinite(point.z)||
       std::abs(point.z)>100000||point.x< -256||point.y< -256||
       point.x>state.max_x+256||point.y>state.max_y+256)return false;
    if(fp::world&&(fp::world!=w||fp::actor!=a))return false;
    fp::world=w;fp::actor=a;
    if(car){
        float heading=0;
        if(!read(car+0x90,heading)||!std::isfinite(heading))return false;
        heading=std::remainder(heading,360.f)*fp::rad;
        // update() validates input too. Only the world pass advances the chase.
        if(advance||fp::local_car!=car)
            fp::chase.step(fp::view,heading,fp::local_car!=car,frame_ms<0?double(now):frame_ms,point,firing);
    }else if(fp::local_car){
        // Keep the exact orbit yaw and pitch when stepping out.
        fp::chase={};
    }
    if(car||fp::local_car||!fp::settings.smooth_walk)fp::foot={};
    if(!car&&advance&&fp::settings.smooth_walk){
        bool on_step=false;
        if(fp::foot.ready&&point.z!=fp::foot.previous_z&&std::abs(point.z-fp::foot.previous_z)<=fp::FootCamera::step_limit){
            const auto surface=floor_at(point.x,point.y);
            on_step=surface&&std::abs(surface->z-point.z)<1.5f;
        }
        fp::foot.step(point,frame_ms<0?double(now):frame_ms,on_step);
    }
    fp::local_car=car;fp::vehicle=car!=0;
    anchor=car?fp::chase.eye(fp::view,fp::settings.fov):fp::foot.eye(point);
    if(car&&advance){
        horizon::Grid grid;
        if(grid.load()){
            anchor=fp::chase.clipped(anchor,frame_ms<0?double(now):frame_ms,[&](Vec3 p){
                if(p.x<0||p.y<0||p.x>=grid.w*32.f||p.y>=grid.h*32.f)return true;
                return grid.cell_top(int(p.x/32),int(p.y/32))>=p.z-12.f;
            });
        }
    }
    return true;
}
inline bool local_pick(){
    uintptr_t car=0;
    return fp::live&&!fp::selecting&&!ground_aim&&fp::actor&&fp::actor==state.actor&&fp::world==state.world&&
        read(fp::actor+0x2b08,car)&&car==fp::local_car&&bool(car)==fp::vehicle&&
        !focus_suspended&&std::isfinite(fp::view.yaw)&&std::isfinite(fp::view.pitch)&&allowed();
}
// Use the same eye as the renderer for the center ray. If native input has
// advanced beyond the bounded camera offset, use the new position immediately.
inline Vec3 pick_eye(){
    // Skip the chase arm so picking cannot start behind the car or hit its rear.
    if(fp::vehicle)return fp::chase.pivot();
    Vec3 now{};
    if(read(fp::actor+0x2c,now)&&std::isfinite(now.x)&&std::isfinite(now.y)&&std::isfinite(now.z))
        return fp::foot.eye(now);
    return anchor;
}
inline bool shot_point(uintptr_t actor,uintptr_t item,float* out){
    if(!fp::live||actor!=fp::actor||fp::selecting||ground_aim||!local_pick())return false;
    int category=-1,mode=-1,slot=-1;
    uintptr_t first=0;
    Vec3 cursor{};
    float arc=0;
    if(!read(item+0x228,category)||category<2||category>7||
       !read(item+0x4b4,arc)||arc!=0||
       !read(actor+0x8a4,mode)||mode!=0||
       !read(actor+0x12a0,first)||!first||!read(actor+0x2920,slot)||slot<0||slot>=16||
       item!=first+uintptr_t(slot)*0x758||!read(actor+0x295c,cursor))return false;
    const auto point=fp::center_target(fp::view,pick_eye(),cursor);
    if(!std::isfinite(point.x)||!std::isfinite(point.y)||!std::isfinite(point.z))return false;
    out[0]=point.x;out[1]=point.y;out[2]=point.z;return true;
}
// Read the active gravity multiplier from the same indexed entry
// as the normal throw solver. A missing multiplier uses normal gravity.
inline bool rule(int index,float& value){
    uintptr_t first=0,last=0;
    const uintptr_t config=base+0xfbe260;
    if(!read(config+0x468,first)||!first||!read(config+0x470,last)||last<=first||
       (last-first)%56||size_t(index)>=(last-first)/56)return false;
    float key=0;
    auto row=first+56*uintptr_t(index);
    return read(row+32,key)&&key==float(index)&&read(row+36,value)&&value>0&&value<=30;
}
inline fp::Landing toss(){
    // The equipped inventory slot is current even on the first frame after G.
    // The weapon model and magazine observer may still describe the old gun.
    if(fp::vehicle||fp::selecting||ground_aim||!local_pick())return {};
    const auto held=fp::held_item(fp::actor,[](uintptr_t p,auto& v){return read(p,v);});
    if(!held.record||!fp::throwable(held.id))return {};
    float speed=0,scale=0,g=0,gravityRule=1;
    Vec3 hand{},root{};
    if(!read(held.record+0x44c,speed)||!(speed>0&&speed<=375)||
       !read(held.record+0x4b4,scale)||!(scale>0&&scale<=30)||
       !read(base+0xfbfd88,g)||!(g>=1&&g<=50000)||
       !read(fp::actor+0x2974,hand)||!read(fp::actor+0x2c,root))return {};
    // SSC's native trajectory test uses record speed * 32 and gravity rule 90.
    if(!rule(0x5a,gravityRule))gravityRule=1;
    if(!(std::abs(hand.x-root.x)<160&&std::abs(hand.y-root.y)<160&&hand.z>root.z&&hand.z-root.z<256))
        hand=fp::standing_eye(root);
    auto hit=fp::landing(fp::view,hand,root.z,32.f*speed,g*scale*gravityRule,floor_at);
    if(!hit.valid)return {};
    // At an edge, clip along the aiming direction. Falling back to the generic
    // 960-unit eye ray here made a whole band of upward angles identical.
    const auto delta=hit.point-hand;
    float f=1;
    auto bound=[&](float start,float diff,float size){
        if(diff>0)f=std::min(f,(size-1-start)/diff);
        if(diff<0)f=std::min(f,(1-start)/diff);
    };
    bound(hand.x,delta.x,state.max_x);bound(hand.y,delta.y,state.max_y);
    if(!(f>0))return {};
    if(f<1){
        hit.fraction*=f;hit.point=hand+delta*f;
        auto surface=floor_at(hit.point.x,hit.point.y);
        hit.point.z=surface?surface->z:root.z;
    }
    return hit;
}
// The native pick first casts into the world, then may ask again at the
// player's ground plane. Use the same landing XY for both queries.

using CursorPoint=Vec3*(*)(uintptr_t,Vec3*,float,float,float);
using CursorOrigin=Vec3*(*)(uintptr_t,Vec3*);
inline Vec3* cursor_point(uintptr_t scene,Vec3* target,float x,float y,float plane){
    if(local_pick()&&target&&std::isfinite(plane)){
        current_toss=toss();
        *target=current_toss.valid?current_toss.point:fp::pick_end(fp::view,pick_eye(),plane);
        return target;
    }
    return reinterpret_cast<CursorPoint>(base+0x1d2e20)(scene,target,x,y,plane);
}
inline Vec3* cursor_origin(uintptr_t scene,Vec3* origin){
    if(local_pick()&&origin){
        *origin=pick_eye();
        if(current_toss.valid&&!fp::selecting){
            *origin=current_toss.point-fp::view.forward()*.25f;
            origin->z=std::max(current_toss.point.z+64.f,current_toss.peak+8.f);
        }
        current_toss={};
        return origin;
    }
    return reinterpret_cast<CursorOrigin>(base+0x1d3860)(scene,origin);
}
inline void toggle(){
    if(fp::enabled){end();return;}
    if(!supported||state.active||pending_since){
        reject(GetTickCount64(),L"First person needs compatible controls and Freecam off.");return;
    }
    fp::enabled=true;
}
inline void update(uint64_t now,bool menu,HWND window){
    if(!fp::enabled)return;
    if(state.active||pending_since){end();return;}
    if(menu||focus_suspended||!window||GetForegroundWindow()!=window||GetKeyState(VK_MENU)<0){
        pause();return;
    }
    if(ground_aim){pause(true);return;}
    if(!sample(now,ssc_perf::clock_ms(),false,false)){
        if(fp::world)end();
        return;
    }
    fp::live=true;
    float hp=0,maximum=0;int mode=0;
    if(!fp::vehicle&&read(fp::actor+0x13a4,hp)&&read(fp::actor+0x858,maximum)&&read(fp::actor+0x8a4,mode))
        fp::loss.observe(hp,maximum,mode,now);
    else fp::loss={};
    if(fp::vehicle){fp::walk_latch={};fp::magazine={};fp::aim={};}
    fp::feedback.bind(fp::vehicle?0:fp::actor);
    if(GetKeyState(VK_CONTROL)<0){skill_cursor();return;}
    fp::selecting=false;
    capture_mouse(window,false);
    if(!mouse_window){end();reject(now,L"First person could not capture the mouse.");return;}
    // Keep cursor-based native picking on the optical axis. Raw deltas still drive mouse look.
    POINT p=mouse_center;
    if(!ClientToScreen(window,&p)||GetForegroundWindow()!=window){end();return;}
    RECT lock{p.x,p.y,p.x+1,p.y+1};
    RECT existing{};
    if((!GetClipCursor(&existing)||!EqualRect(&existing,&lock))&&!ClipCursor(&lock)){end();return;}
    ssc_creator::freecam_hide=true;
}
inline bool render(bool mainWorld=false){
    if(!fp::live)return false;
    if(!sample(GetTickCount64(),ssc_perf::clock_ms(),GetKeyState(VK_LBUTTON)<0)){end();return false;}
    float p[16]{};glGetFloatv(GL_PROJECTION_MATRIX,p);
    Camera eye;
    // Measure draw distance from the car so the chase arm doesn't eat into it.
    const Vec3 arm=fp::vehicle?fp::chase.pivot()-anchor:Vec3{};
    if(!fp::view.pose(anchor,eye,p,fp::settings,std::sqrt(dot(arm,arm)))){
        end();reject(GetTickCount64(),L"First person stopped. Unsupported world projection.");return false;
    }
    auto matrix=eye.matrix();
    glLoadMatrixf(matrix.data());glMatrixMode(GL_PROJECTION);glLoadMatrixf(p);glMatrixMode(GL_MODELVIEW);
    if(mainWorld)horizon::draw(eye,p);
    float bounds[4]{};
    if(eye.visible_bounds(p,state.max_x,state.max_y,bounds)){
        if(!bounds_saved){std::memcpy(saved_bounds,reinterpret_cast<void*>(base+0xfbeea8),sizeof saved_bounds);bounds_saved=true;}
        std::memcpy(reinterpret_cast<void*>(base+0xfbeea8),bounds,sizeof bounds);
    }
    return true;
}
inline fp::Dashes local_dashes(){
    int normal=0,minimum=0,limit=0;
    float left=0,extra=0,refill=0;
    auto a=fp::actor;
    if(!a||a!=state.actor||fp::world!=state.world||!base||
       !read(a+0x1818,left)||!read(a+0x218,normal)||!read(a+0x207c,extra)||
       !read(base+0xfc27e8,minimum)||!read(base+0xfc27f0,limit))return {};
    read(a+0x182c,refill);
    return fp::charges(normal,minimum,limit,extra,left,refill);
}
inline void indicators(float x,float y,float radius,float px,fp::Reload reload,bool empty,fp::Dashes dash){
    if(reload.active||empty){
        auto arc=[&](float progress,float half){
            glBegin(GL_TRIANGLE_STRIP);
            int steps=std::max(1,int(std::ceil(96.f*progress)));
            for(int i=0;i<=steps;++i){
                float angle=360.f*fp::rad*progress*i/steps;
                float dx=std::sin(angle),dy=-std::cos(angle);
                glVertex2f(x+dx*(radius-half),y+dy*(radius-half));
                glVertex2f(x+dx*(radius+half),y+dy*(radius+half));
            }
            glEnd();
        };
        glColor4ub(10,17,30,187);arc(1,2.55f*px);
        if(reload.active){
            glColor4ub(255,211,39,75);arc(1,1.55f*px);
            glColor4ub(255,213,35,255);arc(reload.progress,1.65f*px);
        }else{
            glColor4ub(255,162,37,245);arc(1,1.2f*px);
        }
    }
    // Dash wedges sweep clockwise from twelve o'clock like the SSC cursor.
    const float dist=radius+8*px;
    const float step=std::min(19.f,330.f/std::max(1,dash.slots));
    for(int i=0;i<dash.slots;i++){
        float a=i*step*fp::rad;
        float dx=std::sin(a),dy=-std::cos(a);
        auto tri=[&](float w,float h,float offset){
            glBegin(GL_TRIANGLES);
            glVertex2f(x+dx*(dist+h),y+dy*(dist+h));
            for(float sign:{-1.f,1.f})
                glVertex2f(x+dx*(dist+offset)+sign*w*dy,y+dy*(dist+offset)-sign*w*dx);
            glEnd();
        };
        glColor4ub(10,17,30,190);tri(5*px,8*px,-px);
        if(i<dash.ready)glColor4ub(239,248,255,252);else glColor4ub(117,138,161,145);
        tri(3.6f*px,6*px,0);
        if(i==dash.ready&&dash.refill>0){
            glColor4ub(128,213,255,240);tri(3.6f*px*dash.refill,6*px*dash.refill,0);
        }
    }
}
inline void reticle(int width,int height){
    if(!fp::live||fp::selecting)return;
    const auto& s=fp::settings;
    bool scoped=fp::aim.scope()>.5f;
    int x=width/2,y=height/2,g=s.gap+(s.dynamic?int(std::lround(fp::aim.extra*std::clamp(height/1080.f,.65f,2.f))):0),r=g+s.size;
    glDisable(GL_TEXTURE_2D);
    float px=std::clamp(height/1080.f,.75f,2.f);
    bool empty=fp::sighted(fp::aim.item)&&fp::magazine.player==fp::actor&&fp::magazine.loaded==0;
    if(!fp::vehicle)indicators(float(x),float(y),std::max(21.f*px,r+6.f*px),px,fp::aim.reload,empty,local_dashes());
    // Use the same first-contact estimate as the pick. The five segments
    // indicate how much of this throwable's level-ground range is in use.
    if(!fp::vehicle&&fp::throwable(fp::aim.item)){
        const auto hit=toss();
        if(hit.valid&&hit.fraction>=0){
            const float left=x-28*px,top=y+std::max(31.f*px,r+14.f*px);
            glColor4ub(9,17,28,210);glRectf(left-2*px,top-2*px,left+58*px,top+5*px);
            for(int i=0;i<5;++i){
                float x0=left+11.5f*i*px;
                glColor4ub(101,119,140,210);glRectf(x0,top,x0+10*px,top+3*px);
                float fill=std::clamp(hit.fraction*5-i,0.f,1.f);
                if(hit.fraction>.97f)glColor4ub(255,206,76,255);else glColor4ub(108,232,220,255);
                glRectf(x0,top,x0+10*px*fill,top+3*px);
            }
        }
    }
    if(scoped)return;
    for(int b:{1,0}){
        const auto& c=fp::reticle_colors[s.color];
        if(b)glColor4ub(12,18,26,220);else glColor4ub(c[0],c[1],c[2],255);
        glRecti(x-1-b,y-1-b,x+1+b,y+1+b);
        glRecti(x-1-b,y-r-b,x+1+b,y-g+b);glRecti(x-1-b,y+g-b,x+1+b,y+r+b);
        glRecti(x-r-b,y-1-b,x-g+b,y+1+b);glRecti(x+g-b,y-1-b,x+r+b,y+1+b);
    }
}
}
