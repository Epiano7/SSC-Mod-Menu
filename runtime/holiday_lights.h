#pragma once
#include "holiday.h"
#include <GL/gl.h>
#include <algorithm>

namespace ssc_holiday {
struct Light {float r,g,b;};
inline constexpr Light ruby{1.f,.14f,.21f},pine{.09f,1.f,.43f},gold{1.f,.76f,.28f};
inline constexpr Light bulbs[]={ruby,gold,pine,ruby,pine,gold};
inline void ellipse(float x,float y,float rx,float ry,Light c,float center,float edge){
    static const auto circle=[](){
        std::array<std::array<float,2>,33> a{};
        for(unsigned i=0;i<a.size();++i){
            const float t=i*(6.2831853f/32);
            a[i]={std::cos(t),std::sin(t)};
        }
        return a;
    }();
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(c.r,c.g,c.b,center);glVertex2f(x,y);
    glColor4f(c.r,c.g,c.b,edge);
    for(auto p:circle)glVertex2f(x+rx*p[0],y+ry*p[1]);
    glEnd();
}
// Filter the central neon and its reflection. The pass has no dependency on
// game light objects, camera settings, map data or the saved graphics options.
inline void wash(float x,float y,float w,float h,Light light,float amount){
    glBlendFunc(GL_DST_COLOR,GL_ONE_MINUS_SRC_ALPHA);
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(light.r*amount,light.g*amount,light.b*amount,amount);glVertex2f(x,y);
    glColor4f(0,0,0,0);
    for(int i=0;i<=40;++i){
        const float a=i*(6.2831853f/40);
        glVertex2f(x+w*std::cos(a),y+h*std::sin(a));
    }
    glEnd();
    glBlendFunc(GL_SRC_ALPHA,GL_ONE);
    ellipse(x,y,w,h,light,amount*.38f,0);
}
// The five slanted tabs span 1024 design pixels at the bottom edge.
// Their lower edge is offset to the right of the screen center.
struct NavEdge {float left,right,bottom;};
inline NavEdge nav_edge(float w,float h){
    const float scale=std::min(w/1920.f,h/1080.f);
    return {std::round(w*.5f-452.f*scale),std::round(w*.5f+571.f*scale),std::round(67.5f*scale)};
}
inline void scene_lights(int width,int height){
    if(!decorated()||width<320||height<240)return;
    const float w=float(width),h=float(height),u=std::min(w/1920.f,h/1080.f);
    glPushAttrib(GL_COLOR_BUFFER_BIT|GL_CURRENT_BIT|GL_LIGHTING_BIT|GL_ENABLE_BIT);
    glShadeModel(GL_SMOOTH);
    glEnable(GL_BLEND);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);
    wash(.40f*w,.19f*h,.15f*w,.125f*h,ruby,.15f);
    wash(.595f*w,.19f*h,.15f*w,.125f*h,pine,.17f);
    wash(.39f*w,.42f*h,.15f*w,.215f*h,ruby,.10f);
    wash(.60f*w,.42f*h,.15f*w,.215f*h,pine,.11f);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    // Low scallops below the navigation, leaving the account and sidebars clear.
    const auto edge=nav_edge(w,h);
    const auto cord=[&](float t){
        const float f=t*3-std::floor(t*3);
        return edge.bottom+4*f*(1-f)*16*u;
    };
    const auto x=[&](float t){return edge.left+(edge.right-edge.left)*t;};
    glColor4f(.03f,.15f,.13f,.95f);
    glBegin(GL_QUAD_STRIP);
    for(int i=0;i<=96;++i){
        float t=i/96.f;
        glVertex2f(x(t),cord(t));glVertex2f(x(t),cord(t)+std::max(1.25f,2*u));
    }
    glEnd();
    for(int i=0;i<24;++i){
        const float t=(i+.5f)/24,px=x(t),py=cord(t)+9*u;
        const Light c=bulbs[i%6];
        ellipse(px,py,13*u,14*u,c,.18f,0);
        ellipse(px,py-6*u,3*u,4*u,{.13f,.18f,.16f},1,1);
        ellipse(px,py,4*u,6*u,c,.81f,.67f);
        ellipse(px-u,py-u,1.35f*u,2.4f*u,{1,1,.85f},.60f,.05f);
    }
    glPopAttrib();
}
}
