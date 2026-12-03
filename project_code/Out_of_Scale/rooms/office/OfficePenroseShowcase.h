#pragma once
#include "OfficeStairBuilding.h"
#include "OfficeStairSpace.h"
#include <array>
#include <vector>

// A staged exterior, not a copy or projection of the walkable repeating maze.
// Three independently supported flights align from the fixed observation point.
namespace officeShowcase {
inline const glm::vec3 observation=officeStairSpace::observation;
inline const glm::vec3 focus=observation+glm::vec3(0,7.5f,32);
inline constexpr float ground=-41.65f;
struct BalconyView {
    float facilityDoor;
    bool lampCarried;
    float moonLight;
};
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
inline quadmesh::Mesh flightMesh(int arm) {
    const auto p=straightFlight(arm);
    const float a=routeScale(arm,arm),b=routeScale(arm,(arm+1)%3);
    return quadmesh::stairs(p[1],p[2],flightWidth*glm::mix(a,b,.12f),flightWidth*glm::mix(a,b,.88f),
                            .32f*glm::mix(a,b,.12f),.32f*glm::mix(a,b,.88f),stepsPerFlight);
}
inline quadmesh::Mesh landingMesh(int arm,int end) {
    const int vertex=(arm+end)%3;const float scale=routeScale(arm,vertex);
    const auto p=straightFlight(arm);const auto anchor=routeAnchor(arm,vertex);
    const auto normal=seamNormal(vertex)*seamSide(arm,vertex);
    const glm::vec3 across{-normal.z,0,normal.x};
    auto footprint=landingHalf(arm,vertex);
    for(float sign:{-1.f,1.f})footprint.push_back(anchor+across*(sign*flightWidth*.5f*scale));
    const auto along=glm::normalize(glm::vec3(p[2].x-p[1].x,0,p[2].z-p[1].z));
    const auto side=glm::cross(along,glm::vec3(0,1,0));
    const float width=flightWidth*glm::mix(routeScale(arm,arm),routeScale(arm,(arm+1)%3),end?.88f:.12f);
    for(float sign:{-1.f,1.f})footprint.push_back(p[end?2:1]+side*(sign*width*.5f));
    // One footprint replaces the overlapping pad, neck and flat approach.
    return quadmesh::prism(quadmesh::hullXZ(footprint),{0,-.32f*scale,0});
}
inline const auto& flightMeshes() {
    static const std::array<quadmesh::Mesh,3> meshes{{flightMesh(0),flightMesh(1),flightMesh(2)}};
    return meshes;
}
inline const auto& landingMeshes() {
    static const std::array<quadmesh::Mesh,6> meshes{{
        landingMesh(0,0),landingMesh(0,1),landingMesh(1,0),landingMesh(1,1),landingMesh(2,0),landingMesh(2,1)
    }};
    return meshes;
}
// CCTV maquette. Each end uses the same sight rays as the next start, but sits
// at a different depth. The staircase is still one fixed 3D model for all cameras.
inline constexpr std::array<glm::vec2,3> comparisonOutline{{
    {-.79f,-.08f},{.56f,.58f},{.43f,-.59f}
}};
inline constexpr float comparisonNear=13.f,comparisonFar=25.f;
inline glm::vec3 comparisonPoint(glm::vec2 ray,float depth) {
    return {ray.x*depth,ray.y*depth,-depth};
}
inline glm::vec3 comparisonCorner(int arm,int vertex) {
    return comparisonPoint(comparisonOutline[vertex],arm==vertex?comparisonNear:comparisonFar);
}
struct ComparisonFace {std::array<glm::vec3,4> vertices;glm::vec3 color;};
inline const std::vector<ComparisonFace>& comparisonFaces() {
    static const auto faces=[] {
        std::vector<ComparisonFace> result;
        constexpr int steps=16;
        result.reserve(3*(steps*2+4)*3+6);
        const glm::vec3 tread{.91f,.84f,.69f},riser{.38f,.33f,.26f};
        const glm::vec3 fascia{.33f,.32f,.28f},edge{.86f,.62f,.29f};
        const auto center=(comparisonOutline[0]+comparisonOutline[1]+comparisonOutline[2])/3.f;
        const auto add=[&](glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 d,glm::vec3 color) {
            result.push_back({{a,b,c,d},color});
        };
        const auto underside=[](glm::vec3 p) { return p+glm::vec3(0,p.z*.075f,0); };
        for(int arm=0;arm<3;++arm) {
            const auto start=comparisonOutline[arm],end=comparisonOutline[(arm+1)%3];
            const auto direction=glm::normalize(end-start);
            const auto stepLip=direction*.011f+glm::vec2(-direction.y,direction.x)*.026f;
            const auto point=[&](float t,float scale,glm::vec2 offset) {
                const auto ray=center+(glm::mix(start,end,t)-center)*scale+offset;
                return comparisonPoint(ray,glm::mix(comparisonNear,comparisonFar,t));
            };
            const auto segment=[&](float from,float to,glm::vec2 fromOffset,glm::vec2 toOffset,glm::vec3 color) {
                const auto a=point(from,1.13f,fromOffset),b=point(from,.73f,fromOffset);
                const auto c=point(to,.73f,toOffset),d=point(to,1.13f,toOffset);
                add(a,b,c,d,color);
                add(a,d,underside(d),underside(a),fascia);
                add(b,c,underside(c),underside(b),fascia*.85f);
            };
            segment(0.f,.024f,{},{},edge);
            segment(.024f,.09f,{},{},tread);
            for(int step=0;step<steps;++step) {
                const float t0=.09f+.82f*step/steps,t1=.09f+.82f*(step+1)/steps;
                segment(t0,t1,{},-stepLip,tread);
                segment(t1,t1,-stepLip,{},riser);
            }
            segment(.91f,.976f,{},{},tread);
            segment(.976f,1.f,{},{},edge);
            for(float t:{0.f,1.f}) {
                const auto a=point(t,1.13f,{}),b=point(t,.73f,{});
                add(a,b,underside(b),underside(a),fascia);
            }
        }
        return result;
    }();
    return faces;
}
struct ComparisonCamera {glm::vec3 eye;glm::mat4 vp;};
inline ComparisonCamera comparisonCamera(int index,float aspect) {
    constexpr std::array<glm::vec3,4> eyes{{
        {0.f,4.5f,1.f},{0.f,0.f,0.f},{-6.4f,3.4f,1.f},{6.5f,-1.5f,2.f}
    }};
    const auto eye=eyes[index];
    const auto view=glm::lookAt(eye,glm::vec3(0,0,-19.f),glm::vec3(0,1,0));
    glm::vec2 low(1e9f),high(-1e9f);
    for(const auto& face:comparisonFaces()) for(const auto& vertex:face.vertices) {
        const auto p=view*glm::vec4(vertex,1);
        const auto uv=glm::vec2(p)/-p.z;
        low=glm::min(low,uv);high=glm::max(high,uv);
    }
    const auto center=(low+high)*.5f;
    const auto span=(high-low)*.57f;
    const float halfY=std::max(span.y,span.x/aspect),halfX=halfY*aspect;
    constexpr float near=.1f;
    return {eye,glm::frustum((center.x-halfX)*near,(center.x+halfX)*near,
                            (center.y-halfY)*near,(center.y+halfY)*near,near,180.f)*view};
}
inline void drawComparison(int index,float aspect,school::Renderer& hud) {
    const auto camera=comparisonCamera(index,aspect);
    glClearColor(.035f,.055f,.075f,1.f);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    hud.begin(camera.vp,camera.eye);
    for(const auto& face:comparisonFaces()) {
        const auto& p=face.vertices;
        quadmesh::face(hud,p[0],p[1],p[2],p[3],face.color);
    }
    hud.flush();
}
inline void drawFacilityLanding(school::Renderer& hud,const BalconyView& balcony) {
    const glm::vec3 entry{-27.3f,ground+4.6f,-18.4f};
    const glm::vec3 band{.26f,.36f,.36f},plaster{.64f,.67f,.63f},frame{.16f,.29f,.27f};
    auto box=[&](glm::vec3 p,glm::vec3 size,glm::vec3 color,float yaw=0.f){hud.box(entry+p,size,color,yaw);};
    box({-5.9f,-.22f,-1.3f},{14.6f,.44f,3.8f},{.37f,.42f,.4f});
    box({-5.9f,.56f,-3.08f},{14.6f,1.12f,.15f},band);
    box({-5.9f,1.14f,-3.08f},{14.6f,.09f,.18f},frame);
    for(float x:{-2.8f,2.1f}) {
        box({x,.46f,0},{2.7f,.92f,.26f},band);
        box({x,2.19f,0},{2.7f,2.54f,.26f},plaster);
    }
    box({-.34f,3.06f,0},{2.22f,.8f,.26f},plaster);
    box({-.34f,-.11f,1.07f},{2.25f,.22f,2.79f},{.37f,.42f,.4f});
    box({-.34f,1.3f,2.35f},{2.2f,2.6f,.12f},{.11f,.17f,.21f});
    for(float x:{-1.46f,.77f}) box({x,1.31f,-.16f},{.1f,2.62f,.15f},frame);
    box({-.34f,2.64f,-.16f},{2.34f,.11f,.15f},frame);
    const float angle=balcony.facilityDoor*glm::half_pi<float>();
    const glm::vec3 hinge{.71f,0,-.07f},along{-std::cos(angle),0,std::sin(angle)};
    box(hinge+along*1.08f+glm::vec3(0,1.3f,0),{2.16f,2.6f,.11f},{.27f,.4f,.37f},angle);
    box(hinge+along*1.91f+glm::vec3(-.074f*std::sin(angle),1.12f,-.074f*std::cos(angle)),
        {.13f,.28f,.09f},{.68f,.67f,.55f},angle);
    box({1.91f,2.13f,-.16f},{1.45f,1.18f,.08f},frame);
    box({1.91f,2.13f,-.215f},{1.25f,.98f,.04f},glm::mix(glm::vec3(.12f,.2f,.27f),glm::vec3(.32f,.51f,.64f),balcony.moonLight));
    box({-.34f,2.93f,-.18f},{1.92f,.42f,.08f},frame);
    box({-2.66f,2.33f,-.17f},{1.45f,.92f,.06f},frame);
    box({-.34f,3.48f,.08f},{2.9f,.17f,2.6f},{.47f,.49f,.44f});
    box({-.34f,3.36f,-.76f},{1.2f,.09f,.33f},{.99f,.87f,.59f});
    hud.label(L"시설관리실",entry+glm::vec3(-.34f,2.93f,-.227f),{.89f,0,0},{0,.15f,0},{.93f,.94f,.84f});
    hud.label(L"3F",entry+glm::vec3(-2.66f,2.33f,-.208f),{.52f,0,0},{0,.34f,0},{.9f,.95f,.87f});
    hud.softShadow(entry+glm::vec3(-.34f,.009f,-1.18f),{1.9f,0,0},{0,0,1.8f},{.94f,.73f,.42f});
}
inline void drawExteriorShell(const glm::mat4& vp,const BoxRenderer& boxes,bool fromBalcony) {
    boxes.begin(vp);
    const glm::vec3 wall=fromBalcony?glm::vec3(.39f,.49f,.51f):glm::vec3(.49f,.54f,.51f);
    auto box=[&](glm::vec3 p,glm::vec3 size,glm::vec3 color){boxes.drawBox(p,size,color);};
    // A roofed office stair hall, seen through its glazed entrance facade.
    // Side cores and floor slabs bound the maze instead of surrounding a monument.
    box({-15,ground-.4f,16.5f},{58,.8f,85},{.37f,.4f,.38f});
    box({-15,ground-.25f,-35},{68,.3f,20},{.34f,.38f,.36f});
    if(fromBalcony) box({-15,ground-.9f,-48},{68,.4f,10},{.34f,.38f,.36f});
    box({-43,ground+17,18},{2,34,86},wall*.83f);
    box({13,ground+17,18},{2,34,86},wall*.9f);
    box({-15,ground+17,60},{58,34,2},wall*.82f);
    box({-15,ground+34.2f,17.5f},{58,.6f,87},fromBalcony?glm::vec3(.32f,.44f,.48f):glm::vec3(.42f,.48f,.46f));
    // Solid office wings flank the central glazed stairwell.
    box({-49,ground+18,19},{11,36,88},{.39f,.45f,.46f});
    box({19,ground+18,19},{11,36,88},{.41f,.47f,.46f});
    for(float y=ground+3;y<ground+34;y+=4.6f) for(float x:{-52.f,-48.f,-44.f,14.f,18.f,22.f})
        box({x,y,-25.1f},{2.2f,1.8f,.12f},{.56f,.64f,.61f});
    // Full-height cores make the vertical circulation feel part of the building.
    box({-36,ground+16,26},{8,32,9},{.44f,.51f,.48f});
    box({10,ground+16,26},{4,32,9},{.44f,.51f,.48f});
}
inline void draw(const glm::mat4& vp,glm::vec3 eye,const BoxRenderer& boxes,school::Renderer& hud,const BalconyView* balcony=nullptr) {
    const bool fromBalcony=balcony!=nullptr;
    drawExteriorShell(vp,boxes,fromBalcony);
    const glm::vec3 concrete=fromBalcony?glm::vec3(.31f,.39f,.4f):glm::vec3(.38f,.43f,.41f);
    const glm::vec3 wall=fromBalcony?glm::vec3(.39f,.49f,.51f):glm::vec3(.49f,.54f,.51f);
    const glm::vec3 green{.24f,.36f,.33f},steel{.23f,.29f,.28f};
    const glm::vec3 routeFloor=fromBalcony?glm::vec3(.78f,.73f,.62f):glm::vec3(.53f,.55f,.5f);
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
        hud.label(label,at+glm::vec3(0,2.85f,-.1f),{fromBalcony?.55f:-.55f,0,0},{0,.23f,0});
    };
    // Repeated office galleries, actual doors and ceiling lights form a dense
    // interior. Gallery edges stop around a central void rather than filling it.
    for(int floor=0;floor<7;++floor) {
        const float y=ground+floor*4.6f;
        const float ceilingLight=fromBalcony?(floor==1 || floor==4?1.f:.57f):1.f;
        for(float x:{-38.5f,10.5f}) {
            const float galleryWidth=x< -15?5.f:3.f;
            hud.box({x,y-.18f,3},{galleryWidth,.36f,53},concrete);
            const float inner=x< -15?x+galleryWidth*.5f:x-galleryWidth*.5f;
            rail({inner,y,-23},{inner,y,29});
            for(float z:{-15.f,0.f,16.f}) {
                hud.box({x,y+3.85f,z},{2.7f,.12f,.45f},glm::vec3(.88f,.86f,.72f)*ceilingLight);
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
        auto scaleAt=[&](float t){return glm::mix(startScale,endScale,t);};
        flightMeshes()[arm].draw(hud,routeFloor);
        const float run=glm::length(glm::vec2(delta.x,delta.z));
        for(int step=0;step<stepsPerFlight;++step) {
            const float t=(step+.5f)/stepsPerFlight,scale=scaleAt(.12f+.76f*t);
            auto at=glm::mix(points[1],points[2],t);
            at.y=glm::mix(points[1].y,points[2].y,float(step)/(stepsPerFlight-1))+.003f*scale;
            // Restrained existing concrete nosing, kept as a single decal quad.
            at+=along*((points[2].y<points[1].y?1.f:-1.f)*(run/stepsPerFlight*.5f-.035f*scale));
            hud.quad(at,side*(flightWidth*.5f*scale),along*(.035f*scale),{.65f,.66f,.6f});
        }
        auto wallFace=[&](glm::vec3 a,glm::vec3 b,float sa,float sb,float low,float high,glm::vec3 color) {
            const auto aa=a+glm::vec3(0,low*sa,0),bb=b+glm::vec3(0,low*sb,0);
            const auto cc=b+glm::vec3(0,high*sb,0),dd=a+glm::vec3(0,high*sa,0);
            quadmesh::face(hud,aa,bb,cc,dd,color);
        };
        const float sa=scaleAt(.12f),sb=scaleAt(.88f);
        const auto backA=points[1]+side*(flightWidth*.5f*sa),backB=points[2]+side*(flightWidth*.5f*sb);
        wallFace(backA,backB,sa,sb,0,.9f,{.26f,.36f,.36f});
        wallFace(backA,backB,sa,sb,.9f,3.5f,{.64f,.67f,.63f});
        if(balcony && arm==0) {
            // The same first-flight bracket is empty after the player takes its lamp.
            const float t=.3f,scale=scaleAt(.12f+.76f*t);
            const auto work=glm::mix(points[1],points[2],t)-side*(2.26f*scale)+glm::vec3(0,2.98f*scale,0);
            const auto wallMount=glm::mix(backA,backB,t)+glm::vec3(0,3.14f*scale,0);
            beam(wallMount,work,.17f*scale,.17f*scale,{.23f,.29f,.26f});
            hud.box(work,{.47f*scale,.13f*scale,.33f*scale},{.23f,.29f,.26f},yaw);
            hud.box(work-glm::vec3(0,.1f*scale,0),{.19f*scale,.16f*scale,.16f*scale},{.32f,.4f,.37f},yaw);
            if(!balcony->lampCarried)
                hud.box(work-glm::vec3(0,.26f*scale,0),{.44f*scale,.25f*scale,.28f*scale},{.71f,.47f,.15f},yaw);
        }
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
        hud.label(L"3F",signAt,along*((fromBalcony?.55f:-.55f)*sa),{0,.38f*sa,0});
        for(int end=0;end<2;++end) landingMeshes()[arm*2+end].draw(hud,routeFloor);

    }
    if(fromBalcony) {
        drawFacilityLanding(hud,*balcony);
        hud.flush();
        return;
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
