#pragma once
#include "OfficeStairSpace.h"
#include "../shared/BoxRenderer.h"
#include "../school/SchoolRenderer.h"
#include <array>

// Building fabric around the existing stairs. Landing bearings are supplied by
// OfficeCorridor; this module never builds a second staircase or changes its lens.
namespace officeStairBuilding {
using Landings=std::array<std::array<glm::vec3,3>,3>;
inline void beam(school::Renderer& hud,glm::vec3 a,glm::vec3 b,float width,float depth,glm::vec3 color) {
    const auto along=glm::normalize(b-a);
    auto side=glm::cross(along,glm::vec3(0,1,0));
    if(glm::length(side)<.01f) side={1,0,0};else side=glm::normalize(side);
    const auto up=glm::normalize(glm::cross(side,along));
    const auto r=side*width*.5f,u=up*depth*.5f;
    const std::array<glm::vec3,8> p{{a-r-u,a+r-u,a+r+u,a-r+u,b-r-u,b+r-u,b+r+u,b-r+u}};
    for(const auto& f:std::array<std::array<int,4>,6>{{{{0,3,2,1}},{{4,5,6,7}},{{0,1,5,4}},{{3,7,6,2}},{{0,4,7,3}},{{1,2,6,5}}}}) {
        hud.triangle(p[f[0]],p[f[1]],p[f[2]],color);
        hud.triangle(p[f[0]],p[f[2]],p[f[3]],color);
    }
}
inline void draw(const glm::mat4& vp,glm::vec3 eye,float,const Landings& anchors,
                 const BoxRenderer& boxes,school::Renderer& hud) {
    const glm::vec3 concrete{.46f,.5f,.47f},plaster{.64f,.67f,.63f},steel{.22f,.32f,.3f};
    hud.begin(vp,eye);
    auto quad=[&](glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 d,glm::vec3 color) {
        hud.triangle(a,b,c,color);hud.triangle(a,c,d,color);
    };
    // Continuous masonry between the SAME landing edges replaces isolated tall
    // columns. At the reference position these walls share the stair silhouette;
    // parallax reveals their depth together with the actual flights.
    for(int corner=0;corner<3;++corner) {
        const int next=(corner+1)%3;
        for(int level=0;level<2;++level) {
            const auto a=anchors[level][corner],b=anchors[level][next];
            const auto c=anchors[level+1][next],d=anchors[level+1][corner];
            quad(a,b,c,d,plaster*(corner==1?.88f:1.f));
            beam(hud,a,b,.18f,.28f,steel);
        }
    }
    hud.flush();
    boxes.begin(vp);
    // A narrow, two-storey office shaft around the actual transformed flights.
    boxes.drawBox({-15.5f,-40,-33.f},{11,9,.3f},plaster);
    boxes.drawBox({-9.85f,-40,-42.5f},{.3f,9,19},plaster*.9f);
    boxes.drawBox({-21.15f,-40,-39.4f},{.3f,9,12.8f},plaster*.88f);
    boxes.drawBox({-15.5f,-35.65f,-42.5f},{11,.25f,19},plaster*.94f);
    boxes.drawBox({-15.5f,-44.5f,-42.5f},{11,.7f,19},concrete);
    for(float y:{-43.f,-39.5f,-36.f}) {
        boxes.drawBox({-15.5f,y,-33.2f},{11,.12f,.1f},steel);
        boxes.drawBox({-15.5f,y+.5f,-33.2f},{11,.8f,.1f},{.26f,.36f,.36f});
        boxes.drawBox({-10.05f,y+.5f,-42.5f},{.1f,.8f,19},{.26f,.36f,.36f});
    }
    // Rear landing masonry and returns terminate at the same shaft floor.
    const auto a=anchors[2][2],b=anchors[2][0];
    hud.begin(vp,eye);
    quad({a.x,-44.15f,a.z},{b.x,-44.15f,b.z},b,a,plaster*.83f);
    hud.flush();
    boxes.begin(vp);
    // Human-sized inspection landing: solid plinth, low ceiling behind the
    // viewing edge and the same green dado as the cupboard landing.
    boxes.drawBox({-16.5f,-43.1f,-50.1f},{12,2.9f,3.2f},concrete);
    boxes.drawBox({-16.5f,-40,-54.2f},{12,3.3f,.3f},plaster);
    boxes.drawBox({-16.5f,-41.15f,-54.02f},{12,1,.06f},{.26f,.36f,.36f});
    boxes.drawBox({-16.5f,-38.8f,-53.7f},{12,.18f,1.2f},plaster);
    boxes.drawBox({-16,-38.92f,-53.7f},{1.2f,.08f,.25f},steel);
    boxes.drawBox({-16,-38.97f,-53.7f},{1.05f,.025f,.19f},{.94f,.91f,.76f});
}
}
