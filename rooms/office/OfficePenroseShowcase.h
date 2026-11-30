#pragma once
#include "OfficeStairBuilding.h"
#include <array>
#include <vector>

// A staged exterior, not a copy or projection of the walkable repeating maze.
// Three independently supported flights meet only in the first seat's image.
namespace officeShowcase {
inline const glm::vec3 observation{-15,-40,-50};
inline const glm::vec3 focus=observation+glm::vec3(0,7.5f,32);
inline constexpr float ground=-41.65f;
inline constexpr std::array<float,3> depths{{30,48,66}};
inline constexpr std::array<glm::vec2,3> outline{{{-.28f,-.17f},{0,.32f},{.28f,-.17f}}};
inline float depthAt(int arm,int vertex) {
    if(vertex==1) return arm==0?12.f:25.6f;
    if(arm==2 && vertex==0) return 89.1f;
    return depths[arm];
}
inline float routeScale(int arm,int vertex) { return depthAt(arm,vertex)/30.f; }
inline glm::vec3 corner(int arm,int vertex) {
    const auto forward=glm::normalize(focus-observation);
    const auto right=glm::normalize(glm::cross(forward,glm::vec3(0,1,0)));
    const auto up=glm::cross(right,forward);
    const auto uv=outline[vertex%3];
    return observation+(forward+right*uv.x+up*uv.y)*depthAt(arm,vertex);
}
// The playable maze has three long straight flights, forty treads per side.
inline constexpr int stepsPerFlight=40;
inline constexpr float flightWidth=4.8f;
inline glm::vec3 seamNormal(int vertex) {
    const auto d=corner(0,vertex)-observation;
    return glm::normalize(glm::vec3(d.z,0,-d.x));
}
inline float seamSide(int arm,int vertex) { return arm==(vertex==2?1:0)?1.f:-1.f; }
inline glm::vec3 routeAnchor(int arm,int vertex) {
    return corner(arm,vertex)+seamNormal(vertex)*(seamSide(arm,vertex)*4.f*routeScale(arm,vertex));
}
// Clip one solid landing into two complementary pieces. The vertical cut plane
// contains the initial eye, so its thickness is edge-on until the car moves.
inline std::vector<glm::vec3> landingHalf(int arm,int vertex) {
    const auto at=corner(arm,vertex),normal=seamNormal(vertex)*seamSide(arm,vertex);
    const float r=2.4f*routeScale(arm,vertex);
    const std::array<glm::vec3,4> square{{at+glm::vec3(-r,0,-r),at+glm::vec3(-r,0,r),
                                       at+glm::vec3(r,0,r),at+glm::vec3(r,0,-r)}};
    std::vector<glm::vec3> out;
    for(int i=0;i<4;++i) {
        const auto a=square[i],b=square[(i+1)%4];
        const float da=glm::dot(a-at,normal),db=glm::dot(b-at,normal);
        if(da>=0) out.push_back(a);
        if((da>=0)!=(db>=0)) out.push_back(glm::mix(a,b,da/(da-db)));
    }
    return out;
}
inline std::array<glm::vec3,2> seamEdge(int arm,int vertex) {
    const auto at=corner(arm,vertex),n=seamNormal(vertex);
    const glm::vec3 along{-n.z,0,n.x};
    const float t=2.4f*routeScale(arm,vertex)/std::max(std::abs(along.x),std::abs(along.z));
    return {{at-along*t,at+along*t}};
}
inline std::array<glm::vec3,4> straightFlight(int arm) {
    const auto a=routeAnchor(arm,arm),b=routeAnchor(arm,(arm+1)%3);
    auto first=glm::mix(a,b,.12f),last=glm::mix(a,b,.88f);
    first.y=a.y;last.y=b.y;
    return {{a,first,last,b}};
}
inline void draw(const glm::mat4& vp,glm::vec3 eye,const BoxRenderer& boxes,school::Renderer& hud) {
    boxes.begin(vp);
    const glm::vec3 concrete{.38f,.43f,.41f},wall{.49f,.54f,.51f},green{.24f,.36f,.33f},steel{.23f,.29f,.28f};
    const glm::vec3 routeFloor{.53f,.55f,.5f};
    auto box=[&](glm::vec3 p,glm::vec3 size,glm::vec3 color){boxes.drawBox(p,size,color);};
    // A roofed office stair hall, seen through its glazed entrance facade.
    // Side cores and floor slabs bound the maze instead of surrounding a monument.
    box({-15,ground-.4f,16.5f},{58,.8f,85},{.37f,.4f,.38f});
    box({-15,ground-.25f,-35},{68,.3f,20},{.34f,.38f,.36f});
    box({-43,ground+17,18},{2,34,86},wall*.83f);
    box({13,ground+17,18},{2,34,86},wall*.9f);
    box({-15,ground+17,60},{58,34,2},wall*.82f);
    box({-15,ground+34.2f,17.5f},{58,.6f,87},{.42f,.48f,.46f});
    // Solid office wings flank the central glazed stairwell.
    box({-49,ground+18,19},{11,36,88},{.39f,.45f,.46f});
    box({19,ground+18,19},{11,36,88},{.41f,.47f,.46f});
    for(float y=ground+3;y<ground+34;y+=4.6f) for(float x:{-52.f,-48.f,-44.f,14.f,18.f,22.f})
        box({x,y,-25.1f},{2.2f,1.8f,.12f},{.56f,.64f,.61f});
    // Full-height cores make the vertical circulation feel part of the building.
    box({-36,ground+16,26},{8,32,9},{.44f,.51f,.48f});
    box({10,ground+16,26},{4,32,9},{.44f,.51f,.48f});
    hud.begin(vp,eye);
    auto beam=[&](glm::vec3 a,glm::vec3 b,float w,float h,glm::vec3 c) {
        officeStairBuilding::beam(hud,a,b,w,h,c);
    };
    auto rail=[&](glm::vec3 a,glm::vec3 b) {
        const auto up=glm::vec3(0,1.05f,0);
        beam(a+up,b+up,.055f,.065f,steel);
        beam(a+up*.48f,b+up*.48f,.045f,.045f,steel);
        const int count=std::max(1,int(std::ceil(glm::distance(a,b)/1.5f)));
        for(int n=0;n<=count;++n) {
            const auto at=glm::mix(a,b,float(n)/count);
            beam(at,at+up,.045f,.045f,steel);
        }
    };
    auto door=[&](glm::vec3 at,const wchar_t* label) {
        hud.box(at+glm::vec3(0,1.18f,0),{1.5f,2.36f,.12f},green);
        for(float side:{-.82f,.82f}) hud.box(at+glm::vec3(side,1.2f,-.06f),{.08f,2.4f,.14f},steel);
        hud.box(at+glm::vec3(0,2.4f,-.06f),{1.72f,.1f,.14f},steel);
        hud.box(at+glm::vec3(-.55f,1,-.12f),{.1f,.28f,.1f},{.68f,.7f,.64f});
        hud.label(label,at+glm::vec3(0,2.85f,-.1f),{-.55f,0,0},{0,.23f,0});
    };
    // Repeated office galleries, actual doors and ceiling lights form a dense
    // interior. Gallery edges stop around a central void rather than filling it.
    for(int floor=0;floor<7;++floor) {
        const float y=ground+floor*4.6f;
        for(float x:{-38.5f,10.5f}) {
            const float galleryWidth=x< -15?5.f:3.f;
            hud.box({x,y-.18f,3},{galleryWidth,.36f,53},concrete);
            const float inner=x< -15?x+galleryWidth*.5f:x-galleryWidth*.5f;
            rail({inner,y,-23},{inner,y,29});
            for(float z:{-15.f,0.f,16.f}) {
                hud.box({x,y+3.85f,z},{2.7f,.12f,.45f},{.88f,.86f,.72f});
                hud.box({x,y+.55f,z},{.2f,1.1f,2},{.25f,.36f,.33f});
            }
            door({x,y+.03f,21.4f},floor%2?L"3F":L"사무실");
        }
        hud.box({-15,y-.18f,28},{49,.36f,5},concrete);
        rail({-32,y,25.5f},{2.5f,y,25.5f});
        hud.box({-15,y+.5f,30.9f},{48,1,.1f},green);
        for(float x:{-26.f,-15.f,-4.f}) {
            door({x,y+.03f,30.7f},L"시설관리");
            hud.box({x+2,y+1.6f,30.55f},{1.1f,1,.08f},{.63f,.61f,.46f});
        }
    }
    // Match the walked stairs: broad straight treads, green lower wall,
    // off-white upper wall and a two-bar green inner railing.
    for(int arm=0;arm<3;++arm) {
        const auto points=straightFlight(arm);
        const float startScale=routeScale(arm,arm),endScale=routeScale(arm,(arm+1)%3);
        const auto delta=points[2]-points[1];
        const auto along=glm::normalize(glm::vec3(delta.x,0,delta.z));
        auto side=glm::cross(along,glm::vec3(0,1,0));
        if(glm::dot(side,(points[1]+points[2])*.5f-observation)<0) side=-side;
        const float yaw=std::atan2(along.x,along.z);
        const float run=glm::length(glm::vec2(delta.x,delta.z));
        auto scaleAt=[&](float t){return glm::mix(startScale,endScale,t);};
        for(int step=0;step<stepsPerFlight;++step) {
            const float t=(step+.5f)/stepsPerFlight,scale=scaleAt(.12f+.76f*t);
            const auto at=glm::mix(points[1],points[2],t);
            hud.box(at-glm::vec3(0,.13f*scale,0),{flightWidth*scale,.26f*scale,run/stepsPerFlight+.015f},{.53f,.55f,.5f},yaw);
            hud.box(at+glm::vec3(0,.006f*scale,0),{flightWidth*scale,.012f*scale,.07f*scale},{.65f,.66f,.6f},yaw);
        }
        for(int end=0;end<2;++end) {
            const float scale=end?endScale:startScale;
            beam(points[end?2:0]-glm::vec3(0,.16f*scale,0),points[end?3:1]-glm::vec3(0,.16f*scale,0),flightWidth*scale,.32f*scale,{.49f,.51f,.47f});
        }
        auto wallFace=[&](glm::vec3 a,glm::vec3 b,float sa,float sb,float low,float high,glm::vec3 color) {
            const auto aa=a+glm::vec3(0,low*sa,0),bb=b+glm::vec3(0,low*sb,0);
            const auto cc=b+glm::vec3(0,high*sb,0),dd=a+glm::vec3(0,high*sa,0);
            hud.triangle(aa,bb,cc,color);hud.triangle(aa,cc,dd,color);
        };
        const float sa=scaleAt(.12f),sb=scaleAt(.88f);
        const auto backA=points[1]+side*(flightWidth*.5f*sa),backB=points[2]+side*(flightWidth*.5f*sb);
        wallFace(backA,backB,sa,sb,0,.9f,{.26f,.36f,.36f});
        wallFace(backA,backB,sa,sb,.9f,3.5f,{.64f,.67f,.63f});
        for(float h:{.55f,1.15f})
            beam(points[1]-side*(2.28f*sa)+glm::vec3(0,h*sa,0),points[2]-side*(2.28f*sb)+glm::vec3(0,h*sb,0),.1f,.1f,{.19f,.3f,.3f});
        for(int n=0;n<=10;++n) {
            const float t=n/10.f,scale=scaleAt(.12f+.76f*t);
            const auto at=glm::mix(points[1],points[2],t)-side*(2.28f*scale);
            beam(at,at+glm::vec3(0,1.14f*scale,0),.09f*scale,.09f*scale,{.17f,.27f,.28f});
        }
        for(float t:{.2f,.5f,.8f}) {
            const float scale=scaleAt(.12f+.76f*t);
            const auto at=glm::mix(backA,backB,t)+glm::vec3(0,3.2f*scale,0)-side*.06f;
            hud.box(at,{.8f*scale,.12f*scale,1.4f*scale},{.85f,.85f,.73f},yaw);
        }
        const auto signAt=glm::mix(backA,backB,.13f)+glm::vec3(0,2.25f*sa,0)-side*.08f;
        hud.label(L"3F",signAt,-along*(.55f*sa),{0,.38f*sa,0});
        for(int end=0;end<2;++end) {
            const int vertex=(arm+end)%3;
            const auto at=corner(arm,vertex);
            const float scale=routeScale(arm,vertex),width=flightWidth*scale;
            const auto polygon=landingHalf(arm,vertex);
            const auto down=glm::vec3(0,.32f*scale,0);
            for(size_t i=1;i+1<polygon.size();++i) {
                hud.triangle(polygon[0],polygon[i],polygon[i+1],routeFloor);
                hud.triangle(polygon[0]-down,polygon[i+1]-down,polygon[i]-down,routeFloor);
            }
            for(size_t i=0;i<polygon.size();++i) {
                const auto u=polygon[i],v=polygon[(i+1)%polygon.size()];
                hud.triangle(u,v-down,v,routeFloor);hud.triangle(u,u-down,v-down,routeFloor);
            }
            // A solid neck joins the owned half to the flight. It stays on its
            // side of the cut, so no rail, trim or connector hides the reveal.
            const auto n=seamNormal(vertex)*seamSide(arm,vertex);
            beam(at+n*(1.2f*scale)-down*.5f,routeAnchor(arm,vertex)-down*.5f,width,.32f*scale,routeFloor);
        }
    }
    // Keep the escape door beside, rather than in front of, the lower seam.
    // Its covered path turns toward the pickup bay at the far end.
    hud.box({-1,ground+1.8f,-25.6f},{8,3.6f,.35f},wall);
    hud.box({-1,ground+.5f,-25.82f},{8,1,.1f},green);
    door({-1,ground+.02f,-25.86f},L"EXIT · 계단실");
    hud.box({-1,ground+.04f,-35},{4,.08f,20},{.57f,.6f,.56f});
    hud.box({-8,ground+.04f,-45},{14,.08f,3},{.57f,.6f,.56f});
    hud.box({-1,ground+3.7f,-33},{5,.22f,16},wall);
    for(float z:{-26.f,-40.f}) for(float x:{-3.2f,1.2f})
        hud.box({x,ground+1.8f,z},{.12f,3.6f,.12f},green);
    rail({1.1f,ground,-26},{1.1f,ground,-44});
    // Facade edges and restrained mullions read as an enclosed building; the
    // transparent centre keeps the stair network visible through the glazing.
    for(float x:{-41.f,-29.f,-1.f,11.f})
        hud.box({x,ground+17,-25.5f},{.18f,34,.3f},green);
    for(float y:{ground+.4f,ground+13.8f,ground+27.6f,ground+34})
        hud.box({-15,y,-25.5f},{56,.16f,.3f},green);
    hud.label(L"업무동 · 중앙 계단실",{-15,ground+31.7f,-25.7f},{-4,0,0},{0,.5f,0});
    hud.flush();
    hud.opacity(.045f);
    hud.quad({-15,ground+17,-25.48f},{28,0,0},{0,17,0},{.25f,.4f,.43f});
    hud.flush();hud.opacity(1);
}
}
