#pragma once
#include "compatibility.h"
#include <GL/gl.h>
#include <atomic>
namespace ssc_creator {
inline std::atomic<bool> hide_crosshair{false};
inline std::atomic<bool> freecam_hide{false};
inline bool attached=false;
using AimDraw=void(*)(uintptr_t,unsigned char,uintptr_t,unsigned char);
inline AimDraw original=nullptr;
// Retain native aim/collision calculations and balanced matrix operations.
// Only this world-space aim pass is masked; UI cursors and input are untouched.
struct WriteMask {
 using StencilSeparate=void(APIENTRY*)(GLenum,GLuint);
 GLboolean color[4]{},depth{};GLint stencil=0,back=0;StencilSeparate separate=nullptr;
 WriteMask(){auto proc=wglGetProcAddress("glStencilMaskSeparate");auto address=reinterpret_cast<uintptr_t>(proc);if(address>3&&address!=~uintptr_t(0))separate=reinterpret_cast<StencilSeparate>(proc);glGetBooleanv(GL_COLOR_WRITEMASK,color);glGetBooleanv(GL_DEPTH_WRITEMASK,&depth);glGetIntegerv(GL_STENCIL_WRITEMASK,&stencil);if(separate)glGetIntegerv(0x8ca5,&back);glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);glDepthMask(GL_FALSE);glStencilMask(0);}
 ~WriteMask(){glColorMask(color[0],color[1],color[2],color[3]);glDepthMask(depth);if(separate){separate(GL_FRONT,GLuint(stencil));separate(GL_BACK,GLuint(back));}else glStencilMask(GLuint(stencil));}
};
inline void draw(uintptr_t actor,unsigned char mode,uintptr_t native_arg,unsigned char world_pass){
 if(!original)return;
 if(hide_crosshair.load(std::memory_order_relaxed)||freecam_hide.load(std::memory_order_relaxed)){WriteMask mask;original(actor,mode,native_arg,world_pass);}
 else original(actor,mode,native_arg,world_pass);
}
inline uint64_t hash(const unsigned char* bytes,size_t count){uint64_t h=14695981039346656037ULL;for(size_t i=0;i<count;++i)h=(h^bytes[i])*1099511628211ULL;return h;}
inline bool matches(const unsigned char* base,size_t size){
 // Build 26816945 adds a world-pass flag in R9B. Keep the guard on both
 // the draw function and its caller, which sets that flag before dispatch.
 if(size<0x84e948||hash(base+0x84ac70,0x3cd8)!=0x4ad22b806e6dea9dULL||hash(base+0x3bad00,0x80)!=0x16ad5166d858e8aaULL)return false;
 int32_t relative=0;std::memcpy(&relative,base+0x3bad5a,4);
 return base[0x3bad59]==0xe8&&int64_t(0x3bad5e)+relative==0x84ac70;
}
inline bool attach(){
 auto base=reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr));
 auto dos=reinterpret_cast<IMAGE_DOS_HEADER*>(base);
 if(!base||dos->e_magic!=IMAGE_DOS_SIGNATURE)return false;
 auto nt=reinterpret_cast<IMAGE_NT_HEADERS*>(base+dos->e_lfanew);
 if(nt->Signature!=IMAGE_NT_SIGNATURE||!matches(base,nt->OptionalHeader.SizeOfImage))return false;
 unsigned char* bridge=nullptr;auto origin=reinterpret_cast<uintptr_t>(base);
 for(uintptr_t d=0x10000;d<0x60000000&&!bridge;d+=0x10000)bridge=static_cast<unsigned char*>(VirtualAlloc(reinterpret_cast<void*>((origin+d)&~uintptr_t(0xffff)),4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
 if(!bridge)return false;
 const unsigned char jump[]={0xff,0x25,0,0,0,0};auto target=reinterpret_cast<uintptr_t>(draw);
 std::memcpy(bridge,jump,6);std::memcpy(bridge+6,&target,8);DWORD old=0;
 if(!VirtualProtect(bridge,4096,PAGE_EXECUTE_READ,&old)){VirtualFree(bridge,0,MEM_RELEASE);return false;}
 FlushInstructionCache(GetCurrentProcess(),bridge,14);auto site=base+0x3bad59;
 if(!VirtualProtect(site,5,PAGE_EXECUTE_READWRITE,&old)){VirtualFree(bridge,0,MEM_RELEASE);return false;}
 original=reinterpret_cast<AimDraw>(base+0x84ac70);
 auto displacement=int32_t(bridge-(site+5));std::memcpy(site+1,&displacement,4);
 FlushInstructionCache(GetCurrentProcess(),site,5);DWORD ignored=0;VirtualProtect(site,5,old,&ignored);return true;
}
}
