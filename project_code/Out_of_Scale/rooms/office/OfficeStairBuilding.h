#pragma once
#include "OfficeStairSpace.h"
#include "../shared/BoxRenderer.h"
#include "../school/SchoolRenderer.h"
#include <array>
#include "../shared/QuadMesh.h"

// Exterior shell around the playable stairs and beam geometry for the cinematic set.
namespace officeStairBuilding {
inline void drawStairwell(const glm::mat4& vp,glm::vec3 eye,float base,float storeyHeight,school::Renderer& hud,
                          bool balconyOpen,float balconyFloor) {
    constexpr float west=-14.f,east=40.f,south=16.f,north=-49.f;
    constexpr float courtStart=-12.f,courtEnd=1.f;
    constexpr float openingLeft=-13.7f,openingRight=10.5f;
    const float openingBottom=balconyFloor-.45f,openingTop=balconyFloor+6.95f;
    const float bottom=base-3*storeyHeight,top=base+3*storeyHeight;
    const glm::vec3 concrete{.43f,.46f,.43f},joint{.31f,.36f,.34f};
    const glm::vec2 perimeter[]{{west,north},{east,north},{east,south},{west,south}};
    hud.begin(vp,eye);
    auto face=[&](glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 d,glm::vec3 color) {
        quadmesh::face(hud,a,b,c,d,color);
    };
    auto wall=[&](glm::vec2 a,glm::vec2 b,float lo,float hi,glm::vec3 color) {
        face({a.x,lo,a.y},{b.x,lo,b.y},{b.x,hi,b.y},{a.x,hi,a.y},color);
    };
    for(int level=-3;level<3;++level) {
        const float lo=base+level*storeyHeight,hi=base+(level+1)*storeyHeight;
        for(int side=0;side<4;++side) {
            const auto a=perimeter[side],b=perimeter[(side+1)%4];
            const auto tint=concrete*(side==0?.91f:1.f);
            wall(a,b,lo,lo+.32f,joint);
            if(side==0 && balconyOpen && openingBottom<hi && openingTop>lo+.32f) {
                wall(a,{openingLeft,north},lo+.32f,hi,tint);
                wall({openingRight,north},b,lo+.32f,hi,tint);
                if(openingBottom>lo+.32f) wall({openingLeft,north},{openingRight,north},lo+.32f,openingBottom,tint);
                if(openingTop<hi) wall({openingLeft,north},{openingRight,north},openingTop,hi,tint);
                continue;
            }
            if(side!=3) {
                wall(a,b,lo+.32f,hi,tint);
                continue;
            }
            // The west wall backs onto the open court beside each facility window.
            wall(a,{west,courtEnd},lo+.32f,hi,tint);
            wall({west,courtStart},b,lo+.32f,hi,tint);
            wall({west,courtEnd},{west,courtStart},lo+.32f,lo+1.f,tint);
            wall({west,courtEnd},{west,courtStart},lo+7.f,hi,tint);
        }
    }
    for(float x:{-5.f,5.f,15.f,25.f,35.f}) {
        auto column=[&](float lo,float hi) {
            if(hi>lo) hud.box({x,(hi+lo)*.5f,north+.33f},{.48f,hi-lo,.66f},joint);
        };
        if(balconyOpen && x>openingLeft && x<openingRight) {
            column(bottom,openingBottom);column(openingTop,top);
        } else column(bottom,top);
        hud.box({x,(top+bottom)*.5f,south-.33f},{.48f,top-bottom,.66f},joint);
    }
    for(float z:{-41.f,-29.f,-17.f,-5.f,7.f})
        hud.box({east-.33f,(top+bottom)*.5f,z},{.66f,top-bottom,.48f},joint);
    face({west,bottom,south},{east,bottom,south},{east,bottom,north},{west,bottom,north},concrete*.82f);
    face({west,top,north},{east,top,north},{east,top,south},{west,top,south},concrete*.91f);
    // The stars sit in front of a continuous night backdrop beyond the open court.
    hud.quad({-99.5f,base+5.f,-6.f},{0,0,-150.f},{0,120.f,0},{.015f,.035f,.12f});
    hud.flush();
}
inline void beam(school::Renderer& hud,glm::vec3 a,glm::vec3 b,float width,float depth,glm::vec3 color) {
    quadmesh::beam(a,b,width,depth).draw(hud,color);
}
}
