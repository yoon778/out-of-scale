#pragma once
#include <array>
#include <cmath>
#include "../school/SchoolRenderer.h"
#include "OfficeStairSpace.h"

// The service passage opens onto the same observation deck at each exit landing.
namespace officeOverlook {
struct Rect { float left,right,back,front; };
using officeStairSpace::exitZ;
using officeStairSpace::passageLeft;
using officeStairSpace::passageRight;
using officeStairSpace::galleryJoinZ;
using officeStairSpace::balconyEdgeZ;
using officeStairSpace::observationZ;
using officeStairSpace::passageHeight;
inline constexpr float west=-10.f;
inline constexpr std::array<Rect,3> floors{{
    {passageLeft,passageRight,balconyEdgeZ,exitZ+.1f}, {west,passageLeft,balconyEdgeZ,galleryJoinZ},
    {west,passageLeft,galleryJoinZ,exitZ-.01f}
}};
inline const std::array<glm::vec2,6> outline{{
    {passageLeft,exitZ+.1f},{passageRight,exitZ+.1f},{passageRight,balconyEdgeZ},
    {west,balconyEdgeZ},{west,exitZ-.01f},{passageLeft,exitZ-.01f}
}};
inline glm::vec3 observation(float base) { return {officeStairSpace::exitX,base+1.65f,observationZ}; }
inline glm::mat4 showcaseModel(float base) {
    // Face the exit passage and bring the atrium closer for a visible reveal over four walking metres.
    const auto scale=glm::scale(glm::mat4(1),{.78f,.78f,-.78f});
    return glm::translate(glm::mat4(1),observation(base))*scale*
        glm::translate(glm::mat4(1),-officeStairSpace::observation);
}
inline bool contains(float x,float z) {
    for(const auto& r:floors) if(x>=r.left && x<=r.right && z>=r.back && z<=r.front) return true;
    return false;
}
inline void draw(const glm::mat4& vp,glm::vec3 eye,float base,school::Renderer& hud) {
    hud.begin(vp,eye);
    const auto point=[&](glm::vec3 p) {return p+glm::vec3(0,base,0);};
    auto slab=[&](float x0,float x1,float z0,float z1,float low,float high,glm::vec3 color) {
        hud.box(point({(x0+x1)*.5f,(low+high)*.5f,(z0+z1)*.5f}),{x1-x0,high-low,z1-z0},color);
    };
    for(const auto& r:floors) slab(r.left,r.right,r.back,r.front,-.4f,0,{.46f,.5f,.48f});
    // Carry the stairwell's green dado and pale plaster through the exit passage.
    const glm::vec3 stairBand{.26f,.36f,.36f},plaster{.64f,.67f,.63f};
    for(auto side:{glm::vec2(passageLeft-.1f,passageLeft),glm::vec2(passageRight,passageRight+.1f)}) {
        slab(side.x,side.y,galleryJoinZ,exitZ,0,.9f,stairBand);
        slab(side.x,side.y,galleryJoinZ,exitZ,.9f,passageHeight,plaster);
    }
    slab(passageLeft,passageRight,galleryJoinZ,exitZ,passageHeight,passageHeight+.1f,{.6f,.64f,.6f});
    const glm::vec3 concrete{.48f,.52f,.5f},baseboard{.22f,.31f,.31f};
    slab(west,passageLeft,exitZ-.12f,exitZ-.02f,0,.86f,baseboard);
    slab(west,passageLeft,exitZ-.12f,exitZ-.02f,.86f,passageHeight,concrete);
    slab(west-.1f,west,galleryJoinZ,exitZ-.02f,0,passageHeight,concrete*.9f);
    slab(west,passageLeft,galleryJoinZ,exitZ-.02f,passageHeight,passageHeight+.14f,concrete);
    for(float x:{-4.5f,-8.f}) {
        slab(x-.55f,x+.55f,-40.4f,-40.14f,passageHeight-.07f,passageHeight,{.29f,.35f,.34f});
        slab(x-.49f,x+.49f,-40.37f,-40.17f,passageHeight-.08f,passageHeight-.07f,{.84f,.85f,.73f});
    }
    // Low open rails protect the deck without crossing the staircase sightline.
    constexpr float railHeight=1.04f;
    const glm::vec3 rail{.22f,.31f,.31f};
    for(float h:{.48f,railHeight}) {
        slab(west,passageRight,balconyEdgeZ,balconyEdgeZ+.055f,h-.03f,h+.03f,rail);
        slab(west,west+.055f,balconyEdgeZ,galleryJoinZ,h-.03f,h+.03f,rail);
        slab(passageRight-.055f,passageRight,balconyEdgeZ,galleryJoinZ,h-.03f,h+.03f,rail);
    }
    for(int post=0;post<=8;++post) {
        const float x=glm::mix(west+.04f,passageRight-.04f,post/8.f);
        slab(x-.035f,x+.035f,balconyEdgeZ,balconyEdgeZ+.07f,0,railHeight,rail);
    }
    for(float x:{west+.04f,passageRight-.04f}) for(float z:{-43.05f,galleryJoinZ-.04f})
        slab(x-.035f,x+.035f,z-.035f,z+.035f,0,railHeight,rail);
    const float x=officeStairSpace::exitX,z=observationZ;
    const glm::vec3 paint{.86f,.75f,.46f};
    for(float sign:{-1.f,1.f}) {
        hud.quad(point({x+sign*.32f,.006f,z}),{.025f,0,0},{0,0,.29f},paint);
        hud.quad(point({x,.006f,z+sign*.29f}),{.345f,0,0},{0,0,.025f},paint);
    }
    hud.triangle(point({x-.11f,.008f,z-.04f}),point({x+.11f,.008f,z-.04f}),point({x,.008f,z-.2f}),paint);
    const auto sign=point({-4.45f,1.98f,exitZ-.135f});
    hud.quad(sign,{.74f,0,0},{0,.14f,0},{.16f,.23f,.22f});
    hud.flush();
    hud.label(L"차량 승차장 →",sign-glm::vec3(0,0,.006f),{-.57f,0,0},{0,.087f,0});
}
}
