// Included inside ssc_freecam. All call sites are checked by matches().
// These rotations sit between SSC's per-drop matrix push and pop.
template<int Lift> inline void APIENTRY ground_icon(float angle,float x,float y,float z){
    if(!ssc_fp::live){glRotatef(angle,x,y,z);return;}
    float m[16];glGetFloatv(GL_MODELVIEW_MATRIX,m);
    ssc_fp::face_drop(m,ssc_fp::view.pitch,ssc_fp::aim.magnification(),float(Lift));
    glLoadMatrixf(m);
}

// Add a shaft with an amber end cap, visible even when looking straight along
// the shot. The fading cone points back along the current flight direction.
inline void draw_round(const ssc_fp::Flight& f,float alpha){
    auto& gl=ssc_render::dispatch;
    if(!gl.use||!gl.active||!gl.context||wglGetCurrentContext()!=gl.context)return;
    GLint program=0,active=0;
    glGetIntegerv(0x8b8d,&program);glGetIntegerv(0x84e0,&active);
    glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_CURRENT_BIT|GL_DEPTH_BUFFER_BIT|GL_TEXTURE_BIT|GL_LIGHTING_BIT);
    if(program)gl.use(0);
    for(int i=0;i<gl.texture_units;++i){
        gl.active(0x84c0+i);glDisable(GL_TEXTURE_2D);glDisable(GL_TEXTURE_1D);
    }
    gl.active(0x84c0);
    glDisable(GL_CULL_FACE);glDisable(GL_LIGHTING);glDisable(GL_ALPHA_TEST);
    glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    if(gl.equation)gl.equation(0x8006);
    glShadeModel(GL_SMOOTH);
    const auto neck=f.head-f.axis*(f.radius*1.65f);
    const auto base_ring=neck-f.axis*(f.radius*3.f);
    const auto tail=f.head-f.axis*f.length;
    auto vertex=[](Vec3 p){glVertex3f(p.x,p.y,p.z);};
    const auto side=f.side*f.radius,up=f.up*f.radius;
    const Vec3 ring[]={side,(side+up)*.707107f,up,(up-side)*.707107f,side*(-1),
                       (up+side)*(-.707107f),up*(-1),(side-up)*.707107f,side};
    glBegin(GL_TRIANGLES);
    for(int i=0;i<8;i++){
        auto a=ring[i],b=ring[i+1];
        glColor4f(.70f,.40f,.10f,alpha);vertex(f.head);vertex(neck+a);vertex(neck+b);
        glColor4f(.53f,i<4?.31f:.21f,.07f,alpha);
        vertex(neck+a);vertex(base_ring+a);vertex(base_ring+b);
        vertex(base_ring+b);vertex(neck+b);vertex(neck+a);
        // The shooter sees the back of the bullet nearly head-on. A dark
        // rim separates the amber center from light pavement.
        const auto ca=base_ring+a*.62f,cb=base_ring+b*.62f;
        glColor4f(.045f,.055f,.08f,alpha);
        vertex(base_ring+a);vertex(ca);vertex(cb);
        vertex(cb);vertex(base_ring+b);vertex(base_ring+a);
        glColor4f(.76f,.49f,.125f,alpha);vertex(base_ring);vertex(cb);vertex(ca);
        glColor4f(.68f,.39f,.09f,.30f*alpha);vertex(ca);vertex(cb);
        glColor4f(.47f,.23f,.04f,0);vertex(tail);
    }
    glEnd();
    glPopAttrib();gl.active(active);if(program)gl.use(GLuint(program));
}
// Geometry drawn by the native light pass is additive. Reduce both the
// footprint and energy before blending. The two streak pairs and three
// muzzle cones have world positions but no shooter ID at submission.
inline bool on_foot_view(){
    return ssc_fp::live&&!ssc_fp::vehicle&&ssc_fp::actor&&ssc_fp::actor==state.actor&&
        ssc_fp::world&&ssc_fp::world==state.world;
}
inline float light_fraction(Vec3 center){
    if(!ssc_fp::settings.soften||!on_foot_view())return 1;
    const auto delta=center-player_view::anchor;
    const float d2=dot(delta,delta);
    if(!(d2<240.f*240.f))return 1;
    if(d2<=144.f*144.f)return 0;
    float t=(std::sqrt(d2)-144.f)/96.f;
    return t*t*(3-2*t);
}
using SpriteSubmit=void(*)(uintptr_t,GLuint,float,float,float,float,float,float,float,
                            float,float,float,float,float,float,float,float,float);
inline void light_sprite(uintptr_t batch,GLuint texture,float x,float y,float z,
    float left,float top,float width,float height,float u,float v,float du,float dv,
    float red,float green,float blue,float bottom_alpha,float top_alpha){
    const float t=light_fraction({x,y,z});
    if(t<1){
        // Keep the native batch, transforms and flushes balanced even at the eye.
        const float size=.04f+.96f*t;
        left*=size;top*=size;width*=size;height*=size;
        red*=t;green*=t;blue*=t;bottom_alpha*=t;top_alpha*=t;
    }
    reinterpret_cast<SpriteSubmit>(base+0x1c5a20)(batch,texture,x,y,z,left,top,width,height,
        u,v,du,dv,red,green,blue,bottom_alpha,top_alpha);
}
static_assert(std::is_same_v<decltype(&light_sprite),SpriteSubmit>);

using RenderShot=void(*)(uintptr_t,uintptr_t,float,float,unsigned char,float);
inline ssc_fp::Flight local_round(uintptr_t shot,float alpha){
    if(!shot||!(alpha>0)||!on_foot_view())return {};
    // Only local, visible firearm shots submitted by the game.
    uintptr_t owner=0,item=0;int kind=0;unsigned char visible=0;
    Vec3 prev{},next{},velocity{};double weight=0;
    if(!read(shot+0x78,owner)||owner!=ssc_fp::actor||!read(shot+0xbc,visible)||!visible||
       !read(shot+0x98,item)||!item||!read(item+0x228,kind)||kind<2||kind>7||
       !read(shot+0x188,prev)||!read(shot+0x194,next)||!read(shot+0x54,velocity)||
       !read(base+0xfc4ce0,weight))return {};
    return ssc_fp::flight(prev,next,velocity,weight,player_view::anchor);
}
inline float shot_opacity(float alpha,bool mesh){
    return mesh&&ssc_fp::settings.soften?0.f:alpha;
}
inline void render_shot(uintptr_t shot,uintptr_t context,float alpha,float shade,unsigned char flag,float size){
    auto f=local_round(shot,alpha);
    auto& gl=ssc_render::dispatch;
    bool mesh=f.radius>0&&gl.use&&gl.active&&gl.context&&wglGetCurrentContext()==gl.context;
    // Preserve the native submission and all non-visual bookkeeping.
    reinterpret_cast<RenderShot>(base+0x77fd10)(shot,context,shot_opacity(alpha,mesh),shade,flag,size);
    if(mesh)draw_round(f,std::min(1.f,alpha));
}
