#pragma once
#include "../shared/BoxRenderer.h"
#include <GL/glm/gtc/matrix_transform.hpp>
#include <array>
#include <vector>
#include <algorithm>
#include <cmath>
#include <limits>

// Flush wall fittings and high ceiling services only. No floor props or colliders.
namespace officeStairDecor {
struct Part { glm::vec3 center,size,color; float rotationX=0; };
inline float floor(float station) { return -std::clamp(station-10.f,0.f,20.f)*.36f; }
inline std::vector<Part> parts(int flight) {
    std::vector<Part> result;
    const glm::vec3 dark(.25f,.32f,.31f),metal(.48f,.54f,.51f),paper(.81f,.8f,.69f);
    auto box=[&](float x,float height,float station,glm::vec3 size,glm::vec3 color) {
        result.push_back({{x,floor(station)+height,-station},size,color});
    };
    // A wall cluster uses one floor datum so its parts stay level on the slope.
    auto wall=[&](float station,float height,float width,float tall,glm::vec3 color,int layer=0) {
        box(-2.399f+layer*.0015f,height,station,{.001f,tall,width},color);
    };
    auto grille=[&](float station,float height,float width,float tall,bool vertical) {
        wall(station,height,width,tall,metal);
        wall(station,height,width-.07f,tall-.07f,dark,1);
        const int count=vertical?int(width/.09f):int(tall/.09f);
        for(int n=0;n<count;++n) {
            const float offset=(n-(count-1)*.5f)*.09f;
            const float t=station+(vertical?offset:0);
            wall(t,height+(vertical?floor(station)-floor(t):offset),
                 vertical?.025f:width-.12f,vertical?tall-.12f:.025f,metal,2);
        }
    };
    auto panel=[&](float station,float height,float width,float tall) {
        wall(station,height,width,tall,dark);
        wall(station,height,width-.06f,tall-.06f,{.55f,.58f,.53f},1);
        const float handle=station-width*.32f;
        wall(handle,height+floor(station)-floor(handle),.045f,.16f,dark,2);
        for(float side:{-.4f,.4f}) for(float top:{-.4f,.4f}) {
            const float t=station+width*side;
            wall(t,height+tall*top+floor(station)-floor(t),.025f,.025f,dark,2);
        }
    };
    auto notice=[&](float station,float width,bool chart) {
        wall(station,1.92f,width,1.02f,{.29f,.36f,.33f});
        wall(station,1.92f,width-.07f,.95f,{.55f,.52f,.4f},1);
        const int pages=chart?2:3;
        for(int p=0;p<pages;++p) {
            const float t=station+(p-(pages-1)*.5f)*(chart?.47f:.37f);
            const float h=1.92f+floor(station)-floor(t)+(p%2)*.06f;
            wall(t,h,chart?.4f:.29f,.66f,p==1?glm::vec3(.72f,.72f,.58f):paper,2);
            wall(t,h+.23f,chart?.31f:.21f,.04f,dark,3);
            for(int line=0;line<5;++line)
                wall(t,h+.13f-line*.075f,chart?.3f:.19f-line*.015f,.009f,metal,3);
            if(chart) for(int column=0;column<3;++column) {
                const float c=t-.12f+column*.12f;
                wall(c,h-.03f+floor(t)-floor(c),.008f,.36f,metal,3);
            }
        }
    };
    auto clock=[&](float station) {
        wall(station,2.48f,.62f,.62f,dark);
        wall(station,2.48f,.55f,.55f,paper,1);
        for(int tick=0;tick<12;++tick) {
            const float a=tick*6.2831853f/12,t=station+std::sin(a)*.22f;
            wall(t,2.48f+std::cos(a)*.22f+floor(station)-floor(t),.026f,.026f,dark,2);
        }
        wall(station,2.56f,.019f,.18f,dark,3);
        wall(station-.065f,2.48f+floor(station)-floor(station-.065f),.15f,.024f,dark,3);
    };
    auto conduit=[&](float station,float bottom,float top) {
        wall(station,(top+bottom)*.5f,.045f,top-bottom,metal);
        for(float h=bottom+.15f;h<top;h+=.55f) wall(station,h,.095f,.035f,dark,1);
    };
    // Distinct clusters rather than the same board and vent at shifted positions.
    if(flight==0) {
        notice(8.6f,1.28f,false);
        clock(3.65f);
        grille(14.1f,2.35f,1.75f,.42f,false);
        panel(21.7f,1.76f,.68f,.94f);
        conduit(22.3f,1.4f,3.35f);
        notice(27.2f,1.12f,true);
        panel(32.6f,1.35f,.48f,.42f);
    } else if(flight==1) {
        panel(5.1f,1.8f,1.4f,1.12f);
        wall(5.1f,1.8f,.016f,1.03f,dark,2);
        grille(5.1f,2.12f,1.18f,.18f,true);
        conduit(4.18f,1.2f,3.4f);
        conduit(4.35f,1.2f,3.4f);
        panel(12.8f,1.45f,.48f,.64f);
        grille(19.3f,2.05f,.72f,1.16f,true);
        grille(20.35f,2.05f,.72f,1.16f,true);
        notice(25.8f,1.1f,true);
        clock(32.1f);
    } else {
        notice(3.9f,1.65f,false);
        grille(8.2f,2.58f,1.4f,.36f,false);
        panel(16.5f,1.85f,1.42f,1.18f);
        panel(17.8f,1.6f,.42f,.6f);
        conduit(15.55f,1.2f,3.35f);
        clock(23.1f);
        grille(28.1f,2.15f,1.55f,.56f,false);
        panel(33.8f,1.65f,.62f,.82f);
    }
    // Small wall repairs and conduit access covers, grouped with deliberate gaps.
    const std::array<float,3> repairs{11.6f+flight*.6f,23.7f-flight*.8f,31.1f};
    for(float t:repairs) {
        wall(t,.58f,.7f,.23f,{.29f,.38f,.37f});
        wall(t+.12f,.69f+floor(t)-floor(t+.12f),.34f,.07f,{.31f,.4f,.38f},1);
    }
    // Flat landing ceilings: different service assemblies, always above 3.28m.
    for(float t:{5.8f,33.1f}) {
        const float length=t<10?5.6f:3.6f;
        if(flight==0) {
            for(float x:{-1.85f,-1.65f}) box(x,3.38f,t,{.06f,.06f,length},metal);
            for(float offset:{-1.2f,1.2f}) box(-1.75f,3.43f,t+offset,{.39f,.12f,.07f},dark);
            box(-1.75f,3.38f,t+1.6f,{.36f,.15f,.32f},dark);
        } else if(flight==1) {
            box(-1.45f,3.4f,t,{.58f,.12f,length},dark);
            box(-1.45f,3.335f,t,{.48f,.008f,length-.05f},metal);
            for(float offset=-length*.5f+.3f;offset<length*.5f;offset+=.65f)
                box(-1.45f,3.325f,t+offset,{.6f,.012f,.045f},dark);
        } else {
            box(-1.55f,3.4f,t,{.86f,.16f,1.25f},metal);
            box(-1.55f,3.315f,t,{.74f,.008f,1.1f},dark);
            for(int slat=0;slat<9;++slat)
                box(-1.55f,3.305f,t-.48f+slat*.12f,{.7f,.012f,.035f},metal);
            box(1.25f,3.46f,t+1.25f,{.72f,.045f,.72f},dark);
            box(1.25f,3.43f,t+1.25f,{.65f,.012f,.65f},{.61f,.63f,.58f});
        }
        // Low-profile detector, separate from the fluorescent fixtures.
        box(.85f,3.41f,t-.6f,{.2f,.12f,.2f},{.76f,.76f,.68f});
        box(.85f,3.34f,t-.6f,{.12f,.02f,.12f},dark);
    }
    // Follow the actual ceiling angle; horizontal boxes would cut into headroom.
    auto slope=[&](float x,float station,float height,glm::vec3 size,glm::vec3 color) {
        result.push_back({{x,floor(station)+height,-station},size,color,-std::atan(.36f)});
    };
    if(flight==0) {
        for(float x:{-1.85f,-1.65f}) slope(x,20,3.36f,{.06f,.06f,18.f},metal);
        for(float t:{12.f,17.f,22.f,27.f}) slope(-1.75f,t,3.4f,{.4f,.06f,.08f},dark);
    } else if(flight==1) {
        slope(-1.45f,20,3.37f,{.55f,.045f,18.f},dark);
        for(float x:{-1.66f,-1.24f}) slope(x,20,3.34f,{.035f,.025f,18.f},metal);
        for(float t:{12.f,15.f,18.f,21.f,24.f,27.f}) slope(-1.45f,t,3.33f,{.55f,.025f,.06f},metal);
    } else {
        for(float t:{13.8f,21.f,27.f}) {
            const float x=t<20?-1.2f:1.1f;
            slope(x,t,3.38f,{.9f,.04f,1.3f},dark);
            slope(x,t,3.35f,{.81f,.012f,1.21f},{.61f,.63f,.58f});
            slope(x+.29f,t,3.34f,{.04f,.008f,.15f},dark);
        }
    }
    return result;
}
struct Layout {
    std::vector<Part> fittings;
    glm::vec3 minimum{std::numeric_limits<float>::max()};
    glm::vec3 maximum{-std::numeric_limits<float>::max()};

    explicit Layout(int flight):fittings(parts(flight)) {
        for(const auto& part:fittings) {
            const float sine=std::abs(std::sin(part.rotationX));
            const float cosine=std::abs(std::cos(part.rotationX));
            const glm::vec3 halfSize=.5f*part.size;
            const glm::vec3 extent{halfSize.x,cosine*halfSize.y+sine*halfSize.z,
                                  sine*halfSize.y+cosine*halfSize.z};
            minimum=glm::min(minimum,part.center-extent);
            maximum=glm::max(maximum,part.center+extent);
        }
    }

    bool visible(const glm::mat4& clip) const {
        // Cull only when every corner is outside the same clip plane.
        unsigned outside=0x3fu;
        for(float x:{minimum.x,maximum.x}) for(float y:{minimum.y,maximum.y}) for(float z:{minimum.z,maximum.z}) {
            const auto p=clip*glm::vec4(x,y,z,1);
            const unsigned planes=(p.x < -p.w ? 1u : 0u) | (p.x > p.w ? 2u : 0u) |
                                  (p.y < -p.w ? 4u : 0u) | (p.y > p.w ? 8u : 0u) |
                                  (p.z < -p.w ? 16u : 0u) | (p.z > p.w ? 32u : 0u);
            outside&=planes;
            if(!outside) return true;
        }
        return false;
    }
};
inline void draw(const glm::mat4& vp,const glm::mat4& frame,float base,int flight,const BoxRenderer& renderer) {
    static const std::array<Layout,3> layouts{Layout(0),Layout(1),Layout(2)};
    const auto& layout=layouts[flight];
    const auto flightVP=vp*glm::translate(frame,{0,base,0});
    if(!layout.visible(flightVP)) return;
    renderer.begin(flightVP);
    for(const auto& part:layout.fittings) {
        if(part.rotationX==0) renderer.drawBox(part.center,part.size,part.color);
        else {
            renderer.begin(glm::rotate(glm::translate(flightVP,part.center),part.rotationX,glm::vec3(1,0,0)));
            renderer.drawBox({0,0,0},part.size,part.color);
            renderer.begin(flightVP);
        }
    }
}
}
