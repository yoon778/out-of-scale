#pragma once
#include <array>
#include <cmath>
#include "../shared/BoxRenderer.h"
#include "../school/SchoolRenderer.h"
#include "OfficeStairSpace.h"

// A walkable service balcony outside the actual staircase, repeated at each
// cupboard landing. No miniature, camera teleport or viewpoint-driven mesh swap.
namespace officeOverlook {
struct Rect { float left,right,back,front; };
inline constexpr std::array<Rect,3> floors{{
    {-1.3f,1.3f,-40.2f,-37.1f}, {-10.f,-1.3f,-43.5f,-39.2f},
    {-10.f,-1.3f,-39.2f,-37.21f}
}};
inline const std::array<glm::vec2,8> outline{{
    {-1.3f,-37.1f},{1.3f,-37.1f},{1.3f,-40.2f},{-1.3f,-40.2f},
    {-1.3f,-43.5f},{-10,-43.5f},{-10,-37.21f},{-1.3f,-37.21f}
}};
inline bool contains(float x,float z) {
    for(const auto& r:floors) if(x>=r.left && x<=r.right && z>=r.back && z<=r.front) return true;
    return false;
}
inline void draw(const glm::mat4& vp,glm::vec3 eye,float base,const BoxRenderer&,school::Renderer& hud) {
    hud.begin(vp,eye);
    auto point=[&](glm::vec3 p) {return officeStairSpace::passage(p+glm::vec3(0,base,0),base);};
    auto quad=[&](glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 d,glm::vec3 color) {
        hud.triangle(point(a),point(b),point(c),color);hud.triangle(point(a),point(c),point(d),color);
    };
    auto slab=[&](float x0,float x1,float z0,float z1,float low,float high,glm::vec3 color) {
        const int slices=std::max(1,int(std::ceil(std::abs(z1-z0)/.5f)));
        for(int i=0;i<slices;++i) {
            const float a=glm::mix(z0,z1,float(i)/slices),b=glm::mix(z0,z1,float(i+1)/slices);
            quad({x0,high,a},{x0,high,b},{x1,high,b},{x1,high,a},color);
            quad({x0,low,b},{x0,low,a},{x1,low,a},{x1,low,b},color*.8f);
            quad({x0,low,a},{x0,low,b},{x0,high,b},{x0,high,a},color*.9f);
            quad({x1,low,b},{x1,low,a},{x1,high,a},{x1,high,b},color*.9f);
            if(i==0) quad({x0,low,a},{x0,high,a},{x1,high,a},{x1,low,a},color*.8f);
            if(i==slices-1) quad({x0,high,b},{x0,low,b},{x1,low,b},{x1,high,b},color*.8f);
        }
    };
    for(const auto& r:floors) slab(r.left,r.right,r.back,r.front,-.4f,0,{.46f,.5f,.48f});
    // The passage leaves the actual cabinet and opens onto the narrow adjacent inspection landing.
    slab(-1.4f,-1.3f,-39.2f,-37.2f,0,2.8f,{.26f,.36f,.36f});
    slab(1.3f,1.4f,-40.2f,-37.2f,0,2.8f,{.26f,.36f,.36f});
    slab(-1.3f,1.3f,-40.2f,-37.2f,2.8f,2.9f,{.6f,.64f,.6f});
    // Short vestibule opens into the company vehicle bay.
    slab(-1.3f,1.3f,-40.3f,-40.2f,0,2.8f,{.26f,.36f,.36f});
    for(size_t i=1;i+1<outline.size();++i) {
        if(i==5) continue; // Open west portal for the departing vehicle.
        const auto a=outline[i],b=outline[i+1];
        const float length=glm::length(b-a);
        for(float h:{.12f,1.08f})
            hud.line(point({a.x,h,a.y}),point({b.x,h,b.y}),.07f,{.18f,.29f,.28f});
        for(int post=0;post<=int(std::ceil(length/1.5f));++post) {
            const auto q=glm::mix(a,b,post/std::ceil(length/1.5f));
            hud.line(point({q.x,0,q.y}),point({q.x,1.1f,q.y}),.08f,{.21f,.31f,.3f});
        }
    }
    // Tread nosings on the descending service passage follow its actual support surface.
    for(float z=-38;z> -39.1f;z-=.5f)
        hud.line(point({-1.2f,.008f,z}),point({1.2f,.008f,z}),.025f,{.7f,.61f,.32f});

    hud.flush();
    hud.label(L"P · 차량 출구",point({-1.32f,2.3f,-39.3f}),{0,0,-.7f},{0,.16f,0});
}
}
