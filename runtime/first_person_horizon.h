#pragma once
// Included in ssc_freecam. Static local terrain and its surface materials.
// The full-detail pass owns picking, object visibility and the depth buffer.
namespace horizon {
// Decode the local city sheet once away from the render thread. A swatch is
// the mean of a tile's interior, excluding the gutter. Even opaque city walls have low alpha in this sheet.
struct Color {
    uint8_t r=0,g=0,b=0;
    bool valid()const{return r||g||b;}
};
struct Palette {
    Color colors[32][32]{};
    bool ready=false;
    Color get(unsigned u,unsigned v)const{
        return u<32&&v<32?colors[v][u]:Color{};
    }
    void build(const unsigned char* rgba){
        for(int v=0;v<32;++v)for(int u=0;u<32;++u){
            unsigned r=0,g=0,b=0,n=0;
            for(int y=2;y<62;y+=2)for(int x=2;x<62;x+=2){
                const auto* c=rgba+4*((64*v+y)*2048+64*u+x);
                r+=c[0];g+=c[1];b+=c[2];++n;
            }
            if(n)colors[v][u]={uint8_t(r/n),uint8_t(g/n),uint8_t(b/n)};
        }
        ready=true;
    }
};
inline Palette load_palette(const std::filesystem::path& file){
    Palette result;
    if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))return result;
    struct Cleanup{~Cleanup(){CoUninitialize();}} cleanup;
    using ssc_freecam::capture::Com;
    Com<IWICImagingFactory> factory;Com<IWICBitmapDecoder> decoder;
    Com<IWICBitmapFrameDecode> bitmap;Com<IWICFormatConverter> convert;
    UINT w=0,h=0;
    if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(factory.put())))||
       FAILED(factory->CreateDecoderFromFilename(file.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,decoder.put()))||
       FAILED(decoder->GetFrame(0,bitmap.put()))||FAILED(bitmap->GetSize(&w,&h))||w!=2048||h!=2048||
       FAILED(factory->CreateFormatConverter(convert.put()))||
       FAILED(convert->Initialize(bitmap.p,GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom)))return result;
    std::vector<unsigned char> pixels(w*h*4);
    if(SUCCEEDED(convert->CopyPixels(nullptr,w*4,UINT(pixels.size()),pixels.data())))result.build(pixels.data());
    return result;
}
inline Palette palette;
inline void prepare(){
    static std::future<Palette> pending;
    static bool started=false;
    if(palette.ready)return;
    try{
        if(!started){
            started=true;
            wchar_t path[32768];
            auto n=GetModuleFileNameW(nullptr,path,32768);if(!n||n>=32768)return;
            auto file=std::filesystem::path(path).parent_path()/L"data/maps/mapTextures/bencelot_01.png";
            pending=std::async(std::launch::async,load_palette,file);
        }else if(pending.valid()&&pending.wait_for(std::chrono::seconds(0))==std::future_status::ready){
            palette=pending.get();
        }
    }catch(...){/* Missing resources leave the geometric fallback available. */}
}
struct Budget {
    double last=0,slow=0,fast=0;
    bool coarse=false;
    void tick(double now){
        double dt=now-last;last=now;
        if(dt<=0||dt>100){slow=fast=0;return;}
        slow=dt>13.9?slow+dt:std::max(0.,slow-dt);
        fast=dt<11.1?fast+dt:std::max(0.,fast-dt);
        if(!coarse&&slow>600){coarse=true;fast=slow=0;}
        if(coarse&&fast>2000){coarse=false;fast=slow=0;}
    }
};
inline Budget budget;
struct Grid {
    uintptr_t data=0;
    int w=0,h=0;
    bool load(){
        uintptr_t map=0;
        uint32_t count=0;
        if(!ground_supported||!base||!read(base+0xdf95d8,map)||!map||map>UINTPTR_MAX-0x82620||
           !read(map+0x98,w)||!read(map+0x9c,h)||w<1||h<1||w>10000||h>10000||
           w*h>4194304||!read(map+0x8261c,count)||count<unsigned(w*h)||
           !read(map+0x825b8,data)||!data||data>UINTPTR_MAX-uintptr_t(w*h)*0xb0)return false;
        // Validate the complete contiguous range once per pass. A retired
        // map, guard page or partially allocated array skips the background.
        const uintptr_t end=data+uintptr_t(w*h)*0xb0;
        uintptr_t start=data;
        for(int i=0;start<end&&i<64;++i){
            MEMORY_BASIC_INFORMATION info{};
            if(!VirtualQuery(reinterpret_cast<const void*>(start),&info,sizeof info)||
               info.State!=MEM_COMMIT||(info.Protect&PAGE_GUARD)||
               !(info.Protect&(PAGE_READONLY|PAGE_READWRITE|PAGE_WRITECOPY|
                               PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY)))return false;
            auto next=reinterpret_cast<uintptr_t>(info.BaseAddress)+info.RegionSize;
            if(next<=start)return false;
            start=next;
        }
        return start>=end;
    }
    int cell_top(int x,int y)const{
        const auto cell=reinterpret_cast<const unsigned char*>(data+uintptr_t(y*w+x)*0xb0);
        int16_t ground=0,roof=0;
        std::memcpy(&ground,cell+6,2);std::memcpy(&roof,cell+0x8a,2);
        return roof>ground&&roof<=2048?roof:ground;
    }
    // Nine samples per patch. Keep the second-highest roof to reject thin
    // poles, and ignore small details such as curbs at skyline distances.
    int height(int x,int y,int step)const{
        int first=-1024,second=-1024,ground=-1024;
        for(int j:{0,step/2,step-1})for(int i:{0,step/2,step-1}){
            const int idx=std::min(y+j,h-1)*w+std::min(x+i,w-1);
            auto cell=reinterpret_cast<const unsigned char*>(data+uintptr_t(idx)*0xb0);
            int16_t floor=0,roof=0;
            std::memcpy(&floor,cell+6,2);std::memcpy(&roof,cell+0x8a,2);
            int z=std::clamp<int>(floor,-1024,2048);
            ground=std::max(ground,z);
            if(roof>=z+48&&roof<=2048)z=roof;
            second=std::max(second,std::min(first,z));first=std::max(first,z);
        }
        return std::max(ground,second);
    }
};
// Subvein City stores RGB lighting at 8 samples per tile on each axis.
// The first plane is split into independent 64 KiB LZO1X blocks. Decode only
// that plane, pooling 4 interior samples per tile. No textures are uploaded.
struct CityLight {
    static constexpr int w=832,h=512;
    std::vector<Color> samples;
    bool matches(const Grid& g)const{
        if(samples.size()!=w*h||g.w!=w||g.h!=h)return false;
        // Reject unrelated custom maps even if their dimensions coincide.
        int hits=0;
        constexpr int marks[][3]={{390,252,344},{368,267,328},{290,277,488},{298,307,736},
            {415,315,584},{316,326,520},{394,349,336},{323,369,336}};
        for(const auto& mark:marks)hits+=g.cell_top(mark[0],mark[1])==mark[2];
        return hits>=7;
    }
    static bool expand(const uint8_t* s,size_t len,uint8_t* dst){
        constexpr size_t size=65536;
        size_t i=0,j=0,last=0;
        if(len<3||len>69696)return false;
        auto copy=[&](size_t n){
            if(n>len-i||n>size-j)return false;
            std::memcpy(dst+j,s+i,n);j+=n;i+=n;last=n;return true;
        };
        auto count=[&](size_t n,size_t mask){
            if(n)return n;
            while(i<len&&s[i]==0){mask+=255;++i;}
            return i<len?mask+s[i++]:size+1;
        };
        if(s[0]>17){size_t n=s[0]-17;++i;if(!copy(n))return false;}
        while(i<len){
            const unsigned token=s[i++];
            size_t n=0,d=0,tail=token&3;
            if(token<16&&!last){
                if(!copy(count(token,15)+3))return false;
                continue;
            }
            if(token<16){
                if(i==len)return false;
                n=last>=4?3:2;
                d=1+(last>=4?2048:0)+(token>>2)+4*s[i++];
            }else if(token>=64){
                if(i==len)return false;
                n=(token>>5)+1;d=1+((token>>2)&7)+8*s[i++];
            }else{
                unsigned mask=token>=32?31:7;
                n=count(token&mask,mask)+2;
                if(len-i<2)return false;
                tail=s[i]&3;d=(s[i]>>2)+64*s[i+1];i+=2;
                if(token>=32)++d;
                else{
                    d+=(token&8)*2048;
                    if(!d)return token==17&&tail==0&&i==len&&j==size;
                    d+=16384;
                }
            }
            if(d>j||n>size-j)return false;
            for(size_t k=0;k<n;++k){dst[j]=dst[j-d];++j;}
            if(!copy(tail))return false;
        }
        return false;
    }
    static CityLight load(const std::filesystem::path& file){
        std::ifstream in(file,std::ios::binary);
        uint32_t header[2]{};
        constexpr unsigned blocks=w*h*64/16384;
        if(!in.read(reinterpret_cast<char*>(header),8)||header[0]!=1482||header[1]!=blocks)return {};
        CityLight out;
        out.samples.resize(w*h);
        std::vector<uint8_t> src(69696),row(65536);
        std::vector<unsigned> sums(w*3);
        for(unsigned k=0;k<blocks;k++){
            uint32_t sizes[2]{};
            if(!in.read(reinterpret_cast<char*>(sizes),8)||sizes[0]>src.size()||sizes[1]!=row.size()||
               !in.read(reinterpret_cast<char*>(src.data()),sizes[0])||!expand(src.data(),sizes[0],row.data()))return {};
            for(unsigned i=2;i<16384;i+=4){
                unsigned pix=k*16384+i,y=pix/(w*8);
                if(y%8!=2&&y%8!=6)continue;
                unsigned x=(pix/8)%w;
                auto sum=sums.data()+3*x;
                for(int c=0;c<3;++c)sum[c]+=row[4*i+c];
                if(y%8==6&&i%8==6){
                    out.samples[(y/8)*w+x]={uint8_t(sum[0]/4),uint8_t(sum[1]/4),uint8_t(sum[2]/4)};
                    sum[0]=sum[1]=sum[2]=0;
                }
            }
        }
        return out;
    }
};
inline CityLight lights;
inline void prepare_light(const Grid& g){
    static std::future<CityLight> job;
    static bool started=false;
    if(g.w!=CityLight::w||g.h!=CityLight::h||!lights.samples.empty())return;
    try{
        if(!started){
            started=true;
            wchar_t path[32768];auto n=GetModuleFileNameW(nullptr,path,32768);
            if(!n||n>=32768)return;
            auto file=std::filesystem::path(path).parent_path()/L"data/maps/cachedLighting/Subvein-City-PVP-LOW-1791017040.lighting";
            job=std::async(std::launch::async,CityLight::load,file);
        }else if(job.valid()&&job.wait_for(std::chrono::seconds(0))==std::future_status::ready)lights=job.get();
    }catch(...){/* Unsupported caches retain the unlit material averages. */}
}
inline Color modulate(Color surface,Color light){
    if(!surface.valid()||!light.valid())return surface;
    auto channel=[](unsigned c,unsigned l){return uint8_t(std::min(255u,(c*l+64)/128));};
    return {channel(surface.r,light.r),channel(surface.g,light.g),channel(surface.b,light.b)};
}
// The four wall lists are ordered north, south, west, east. Their entries are
// four bytes each (atlas column, row, span and height). Only read the middle
// band of an exposed face. Never retain heap addresses between drawing passes.
struct WallReader {
    uintptr_t lo=0,hi=0;
    int queries=12;
    bool sample(const unsigned char* tile,int face,Color& result){
        uintptr_t a=0,b=0,end=0;
        auto slot=tile+16+24*face;
        std::memcpy(&a,slot,8);std::memcpy(&b,slot+8,8);std::memcpy(&end,slot+16,8);
        if(!a||a%4||b<=a||end<b||end-a>256||(b-a)%4)return true;
        uintptr_t ptr=a+4*((b-a)/8);
        if(ptr<lo||ptr+4>hi){
            if(!queries)return false;
            --queries;
            MEMORY_BASIC_INFORMATION m{};
            if(!VirtualQuery(reinterpret_cast<const void*>(ptr),&m,sizeof m)||m.State!=MEM_COMMIT||
               m.Type!=MEM_PRIVATE||(m.Protect&PAGE_GUARD)||!(m.Protect&(PAGE_READONLY|PAGE_READWRITE)))return true;
            lo=reinterpret_cast<uintptr_t>(m.BaseAddress);hi=lo+m.RegionSize;
            if(ptr<lo||ptr+4>hi)return true;
        }
        const auto* uv=reinterpret_cast<const unsigned char*>(ptr);
        if(uv[2]&&uv[3])result=palette.get(uv[0],uv[1]);
        return true;
    }
};
struct Patch {
    int x=-1,y=-1,z=0;
    uint32_t until=0;
    Color top{},illumination{},side[4]{};
    unsigned sampled=0;
    void surface(const Grid& g,int step,bool lit){
        unsigned lr=0,lg=0,lb=0;
        unsigned r=0,green=0,b=0,n=0;
        for(int j:{0,step/2,step-1})for(int i:{0,step/2,step-1}){
            int u=std::min(x+i,g.w-1),v=std::min(y+j,g.h-1);
            if(std::abs(g.cell_top(u,v)-z)>24)continue;
            auto cell=reinterpret_cast<const unsigned char*>(g.data+uintptr_t(v*g.w+u)*0xb0);
            auto color=palette.get(cell[8],cell[9]);
            if(color.valid()){r+=color.r;green+=color.g;b+=color.b;++n;
                if(lit){auto light=lights.samples[v*g.w+u];lr+=light.r;lg+=light.g;lb+=light.b;}
            }
        }
        if(n){
            if(lit)illumination={uint8_t(lr/n),uint8_t(lg/n),uint8_t(lb/n)};
            top=modulate({uint8_t(r/n),uint8_t(green/n),uint8_t(b/n)},illumination);
        }
    }
    Color wall(const Grid& g,int step,int face,WallReader& reader){
        auto bit=1u<<face;
        if(!(sampled&bit)&&palette.ready){
            // Search inwards from the visible side, as a coarse patch can
            // contain both a road and the building set back from it.
            const int sign=face%2?1:-1;
            const int dx=face>=2?sign:0,dy=face<2?sign:0;
            int u=std::min(x+(dx?(dx>0?step-1:0):step/2),g.w-1);
            int v=std::min(y+(dy?(dy>0?step-1:0):step/2),g.h-1);
            sampled|=bit;
            for(int i=0;i<step&&u>=x&&v>=y&&u<g.w&&v<g.h;++i,u-=dx,v-=dy){
                if(std::abs(g.cell_top(u,v)-z)>24)continue;
                if(u+dx>=0&&u+dx<g.w&&v+dy>=0&&v+dy<g.h&&g.cell_top(u+dx,v+dy)>z-32)break;
                auto tile=reinterpret_cast<const unsigned char*>(g.data+uintptr_t(v*g.w+u)*0xb0);
                if(!reader.sample(tile,face,side[face]))sampled&=~bit;
                else side[face]=modulate(side[face],illumination);
                break;
            }
        }
        return side[face].valid()?side[face]:top;
    }
};
struct Tiles {
    Grid grid{};
    uintptr_t world=0;
    uint32_t frame=0;
    bool colored=false,lit=false;
    Patch cache[2][128][128]{};
    void begin(Grid g){
        bool active=lights.matches(g);
        if(lit!=active||colored!=palette.ready||world!=state.world||g.data!=grid.data||g.w!=grid.w||g.h!=grid.h||frame>=0xffffff00u){
            for(auto& level:cache)for(auto& row:level)for(auto& p:row)p.until=0;
            lit=active;colored=palette.ready;grid=g;world=state.world;frame=0;
        }
        ++frame;
    }
    Patch& lookup(int x,int y,int step){
        auto& p=cache[step==8][y/step%128][x/step%128];
        if(p.x!=x||p.y!=y||p.until<=frame){
            p={x,y,grid.height(x,y,step),frame+90+unsigned((x*17+y*31)%79)};
            if(colored)p.surface(grid,step,lit);
        }
        return p;
    }
};
inline Tiles tiles;
// World-aligned patches keep their silhouettes fixed while the camera turns.
// Visit each side of the eye from back to front so the layer needs no depth writes.
template<class F> inline void sweep(int lo,int hi,int center,F draw){
    for(int i=lo;i<center&&i<=hi;++i)draw(i);
    for(int i=hi;i>=center&&i>=lo;--i)draw(i);
}
inline int paint(const Camera& eye,const float* p,const Grid& g,double time){
    const auto& gl=ssc_render::dispatch;
    const float join=p[14]/(p[10]+1);
    constexpr float farEnd=8960.f;
    if(!std::isfinite(join)||join<512||join>farEnd-512||!gl.context||
       gl.context!=wglGetCurrentContext()||!gl.use||!gl.active)return 0;
    GLint program=0,unit=0,depth=0;
    glGetIntegerv(GL_DEPTH_BITS,&depth);if(!depth)return 0;
    glGetIntegerv(0x8b8d,&program);glGetIntegerv(0x84e0,&unit);
    tiles.begin(g);budget.tick(time);
    glPushAttrib(GL_ALL_ATTRIB_BITS);gl.use(0);
    // SSC can enter this pass with red writes disabled during spawn.
    // Only write RGB here. The native alpha channel and mask belong to SSC.
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);
    glDisable(GL_COLOR_LOGIC_OP);
    for(int i=0;i<gl.texture_units;++i){
        gl.active(0x84c0+i);glDisable(GL_TEXTURE_2D);glDisable(GL_TEXTURE_1D);
        glDisable(0x806f);glDisable(0x8513);
    }
    glDisable(GL_BLEND);glDisable(GL_LIGHTING);glDisable(GL_FOG);glDisable(GL_CULL_FACE);
    glDisable(GL_ALPHA_TEST);glDisable(GL_STENCIL_TEST);glDisable(GL_POLYGON_OFFSET_FILL);
    glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(GL_FALSE);glDepthRange(1,1);
    const float nearEnd=join-96;
    float proj[16];std::copy_n(p,16,proj);
    proj[10]=-(farEnd+nearEnd)/(farEnd-nearEnd);
    proj[14]=-2*farEnd*nearEnd/(farEnd-nearEnd);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadMatrixf(proj);glMatrixMode(GL_MODELVIEW);
    const auto e=eye.eye;
    const int cx=int(std::floor(e.x/256)),cy=int(std::floor(e.y/256));
    const float spread=1/std::abs(p[0]);
    const int radius=std::min(64,1+int(std::ceil(farEnd*std::hypot(1.f,spread)/256)));
    WallReader reader;
    int drawn=0;
    glBegin(GL_QUADS);
    auto patch=[&](int x,int y,int step){
        if(x>=g.w||y>=g.h)return;
        float l=x*32.f,r=std::min(x+step,g.w)*32.f,t=y*32.f,b=std::min(y+step,g.h)*32.f;
        const Vec3 offset{(l+r)*.5f-e.x,(t+b)*.5f-e.y,-e.z};
        const float forward=-dot(offset,eye.back),margin=step*23.f;
        const float zMargin=std::abs(eye.back.z)*2048;
        if(forward+margin+zMargin<nearEnd||forward-margin-zMargin>farEnd||
           std::abs(dot(offset,eye.right))>(forward+margin+zMargin)*spread+margin)return;
        // Match the native far plane in view space, including wide FOVs.
        // Keep the near transition at full saturation. Haze only builds
        // toward the outer skyline, independent of the geometry budget.
        float dist=std::clamp((forward-join)/(farEnd-join),0.f,1.f);
        if(dist>=1)return;
        const float fade=1.f-dist*dist*(3.f-2.f*dist);
        auto& tile=tiles.lookup(x,y,step);
        const float z=float(tile.z);
        ++drawn;
        auto tint=[&](Color color,float shade){
            if(!color.valid())color={109,124,145};
            auto channel=[&](float value,float sky){
                return GLubyte(std::min(255.f,sky+(value*shade-sky)*fade));
            };
            if(tile.illumination.valid()){
                // Retain warm light and neon accents against the cool city ambience.
                float mid=(color.r+2.f*color.g+color.b)*.25f;
                auto accent=[&](float c){return std::max(0.f,c+.30f*(c-mid));};
                glColor3ub(channel(accent(color.r)*.78f,17),channel(accent(color.g),17),channel(accent(color.b)*1.22f,27));
            }
            else glColor3ub(channel(color.r*.84f,17),channel(color.g*.86f,17),channel(color.b,27));
        };
        float a=e.x<l?l:r,c=e.y<t?t:b;
        if(e.x<l||e.x>r){
            tint(tile.wall(g,step,e.x<l?2:3,reader),.66f);glVertex3f(a,t,-1100);glVertex3f(a,b,-1100);glVertex3f(a,b,z);glVertex3f(a,t,z);
        }
        if(e.y<t||e.y>b){
            tint(tile.wall(g,step,e.y<t?0:1,reader),.82f);glVertex3f(l,c,-1100);glVertex3f(r,c,-1100);glVertex3f(r,c,z);glVertex3f(l,c,z);
        }
        tint(tile.top,1.f);glVertex3f(l,t,z);glVertex3f(r,t,z);glVertex3f(r,b,z);glVertex3f(l,b,z);
    };
    sweep(std::max(0,cy-radius),std::min((g.h-1)/8,cy+radius),cy,[&](int y){
        sweep(std::max(0,cx-radius),std::min((g.w-1)/8,cx+radius),cx,[&](int x){
            float dx=x*256+128-e.x,dy=y*256+128-e.y;
            float detail=join+(budget.coarse?512.f:1900.f);
            if(dx*dx+dy*dy>detail*detail){patch(x*8,y*8,8);return;}
            sweep(y*2,y*2+1,int(std::floor(e.y/128)),[&](int j){
                sweep(x*2,x*2+1,int(std::floor(e.x/128)),[&](int i){patch(i*4,j*4,4);});
            });
        });
    });
    glEnd();
    glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);
    glPopAttrib();gl.active(unit);gl.use(program);
    return drawn;
}
inline void draw(const Camera& eye,const float* p){
    Grid g;
    if(ssc_fp::settings.horizon&&g.load()){prepare();prepare_light(g);paint(eye,p,g,ssc_perf::clock_ms());}
}
}
