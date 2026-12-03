#pragma once
#include "../school/SchoolRenderer.h"
#include "FirstPerson.h"
#include "../office/OfficeRoom.h"
#include <GL/glm/gtc/matrix_transform.hpp>

namespace passage {
constexpr glm::vec3 schoolExit{23.55f,2.25f,-21.25f};
constexpr glm::vec3 gate{10.5f,1.65f,15.34f};
constexpr glm::vec3 walkway{0,1.65f,12.f};
inline glm::vec3 barracksVector(glm::vec3 d) { return {-d.z,d.y,d.x}; }
inline glm::vec3 officeVector(glm::vec3 d) { return {-d.x,d.y,-d.z}; }
inline glm::mat4 view(glm::vec3 eye,glm::vec3 dir,int w,int h,float farZ=600.f) {
    return glm::perspective(glm::radians(firstPerson::fov),float(w)/h,.05f,farZ)*
           glm::lookAt(eye,eye+dir,glm::vec3(0,1,0));
}
// Cut away the destination's back wall along the doorway, even at a grazing angle.
inline glm::mat4 cut(glm::mat4 vp,glm::vec4 plane) {
    const auto c=glm::transpose(glm::inverse(vp))*plane;
    const float scale=2.f/(std::abs(c.x)+std::abs(c.y)+c.z+c.w);
    if(!(scale>0.f) || !std::isfinite(scale)) return vp;
    for(int i=0;i<4;++i) vp[i][2]=plane[i]*scale-vp[i][3];
    return vp;
}

template<class Draw>
void opening(school::Renderer& r,const glm::mat4& vp,glm::vec3 eye,glm::vec3 center,float halfW,float halfH,Draw draw) {
    if(halfW<.001f || halfH<.001f) return;
    glEnable(GL_DEPTH_TEST);
    auto aperture=[&] {
        r.begin(vp,eye);
        r.quad(center,{halfW,0,0},{0,halfH,0},{.63f,.74f,.76f});
        r.flush();
    };
    const bool nested=glIsEnabled(GL_STENCIL_TEST);
    if(!nested) {
        glEnable(GL_STENCIL_TEST);
        glStencilMask(0xff);
        glClearStencil(0);
        glClear(GL_STENCIL_BUFFER_BIT);
    }
    glStencilFunc(GL_EQUAL,nested?1:0,0xff);
    glStencilOp(GL_KEEP,GL_KEEP,GL_INCR);
    glDepthMask(GL_FALSE);
    glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
    aperture();
    glStencilFunc(GL_EQUAL,nested?2:1,0xff);
    glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);
    glDepthMask(GL_TRUE);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    glDepthFunc(GL_ALWAYS);
    glDepthRange(1,1);
    aperture();
    glDepthRange(0,1);
    glDepthFunc(GL_LESS);
    draw();
    if(nested) glStencilFunc(GL_EQUAL,1,0xff);
    else glDisable(GL_STENCIL_TEST);
}

// An enclosed pedestrian bridge looks down on the morning commute.
inline void commute(school::Renderer& r, const OfficeRoom& office, glm::vec3 eye,glm::vec3 dir,int w,int h) {
    const auto vp=view(eye,dir,w,h);
    glEnable(GL_DEPTH_TEST);
    r.begin(vp,eye);
    r.box({0,-.115f,9.5f},{3,.22f,7.2f},{.53f,.55f,.52f});
    r.box({0,3.12f,9.5f},{3,.22f,7.2f},{.61f,.62f,.57f});
    if(eye.z<12.75f) r.box({0,1.5f,12.84f},{3,3,.14f},{.24f,.32f,.33f});
    for(int i=0;i<=6;++i) {
        r.box({0,.001f,6.f+i},{3,.008f,.018f},{.29f,.34f,.33f});
        if(i%2==0) r.box({0,2.99f,6.4f+i},{1.62f,.03f,.14f},{1,.96f,.78f});
    }
    for(float s:{-1.f,1.f}) {
        for(int i=0;i<=4;++i)
            r.box({s*1.43f,1.5f,6.f+1.65f*i},{.10f,3,.105f},{.16f,.26f,.26f});
        for(float y:{.13f,1.f,2.88f}) r.box({s*1.42f,y,9.5f},{.12f,.09f,7.f},{.21f,.30f,.30f});
        r.box({s*1.42f,.51f,9.5f},{.035f,.94f,7.f},{.38f,.51f,.52f});
        for(int i=0;i<9;++i) {
            const float x=s*(14.f+float((i*7)%5)),z=-14.f+6.f*i,top=3.f+float((i*13)%11);
            r.box({x,top-13,z},{6,26,5.8f},i%2?glm::vec3(.59f,.51f,.42f):glm::vec3(.41f,.52f,.56f));
            for(int floor=0;floor<7;++floor)
                r.box({x-s*3.02f,top-1.2f-2.7f*floor,z},{.04f,1.3f,4.7f},{.24f,.34f,.39f});
        }
    }
    r.box({0,2.8f,6.02f},{3,.44f,.18f},{.11f,.24f,.24f});
    r.label(L"업무동    /    OFFICE",{0,2.78f,6.12f},{.69f,0,0},{0,.12f,0},{1,.96f,.79f});
    r.flush();
    if (eye.z>6.06f) {
        opening(r,vp,eye,{0,1.30f,6.03f},1.42f,1.30f,[&] {
            office.draw(cut(vp,{0,0,-1,6.f}),eye,dir,0,0);
        });
    } else office.draw(vp,eye,dir,0,0);
}
}
