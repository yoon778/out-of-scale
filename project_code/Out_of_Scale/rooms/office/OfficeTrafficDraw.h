#pragma once
#include "OfficeTrafficPuzzle.h"
#include "OfficeRoadDraw.h"
#include "../shared/QuadMesh.h"
namespace officeTrafficDraw {
inline constexpr glm::vec2 mirrorHalfSize{.36f,.16f};
// The printed surface grows along the same bend and between the same kerbs as the final road.
inline void alley(school::Renderer& hud,const OfficeTrafficPuzzle& state,float depth,bool reflection) {
    enum Layer { Yard=0, Entrance=3, Workshop=4 };
    static const struct {int layer;glm::vec3 a,b,c,d,color;} surfaces[]={
#include "OfficeAlleyMesh.inc"
    };
    const auto eye=state.virtualEye(0,0);
    for(const auto& face:surfaces) if(face.layer==Yard)
        quadmesh::face(hud,face.a,face.b,face.c,face.d,face.color);
    hud.flush();

    // Only confirming the puzzle gives the workshops depth. No facade fades up at the alignment threshold.
    if(depth>0) for(auto layer:{Entrance,Workshop}) {
        hud.masonryPaint(eye,state.wallX,layer==Workshop?1.f-depth:0.f);
        hud.opacity(depth);
        for(const auto& face:surfaces) if(face.layer==layer) {
            auto point=[&](glm::vec3 p) {
                if(layer==Workshop) return state.wallPoint(p,eye,depth);
                const glm::vec3 lip{-25.f,p.y,glm::clamp(p.z,-114.35f,-109.65f)};
                return glm::mix(state.plinthPoint(lip,eye),p,depth);
            };
            quadmesh::face(hud,point(face.a),point(face.b),point(face.c),point(face.d),face.color);
        }
    }
    hud.opacity(1);
    hud.masonryPaint(eye,state.wallX,0);
    const auto mirrorEye=state.virtualEye(state.mirrorYaw,state.mirrorPitch);
    const float left=reflection?state.curbAmount(state.edgeError(mirrorEye,eye,-1.97f)):0.f;
    const float right=reflection?state.curbAmount(state.edgeError(mirrorEye,eye,1.97f)):0.f;
    const float spread=reflection?glm::smoothstep(0.f,1.f,state.roadPreview)*std::min(left,right):0.f;
    const float reach=glm::mix(state.threadCuts.front(),state.threadCuts.back(),std::max(depth,spread));
    auto roadPoint=[&](float d,float offset,float h,bool ramp) {
        auto p=state.threadTarget(d,offset);
        p.y=officeCity::ground+h;
        return ramp?state.plinthPoint(p,eye,depth):state.wallPoint(p,eye,depth);
    };
    for(int i=0;i<int(state.threadCuts.size())-1;++i) {
        auto strip=[&](float from,float to,float halfWidth,float h,glm::vec3 color) {
            const float end=std::min(to,reach);
            if(end<=from) return;
            auto p=[&](float d,float x){return roadPoint(d,x,h,i==0);};
            quadmesh::face(hud,p(from,-halfWidth),p(end,-halfWidth),p(end,halfWidth),p(from,halfWidth),color);
        };
        for(int j=0;j<8;++j) {
            const float a=glm::mix(state.threadCuts[i],state.threadCuts[i+1],j/8.f);
            const float b=glm::mix(state.threadCuts[i],state.threadCuts[i+1],(j+1)/8.f);
            strip(a,b,glm::mix(2.04f,2.35f,depth),.055f,{.24f,.29f,.30f});
            for(float dash:{-5.6f,-3.2f,.4f,3.9f,7.4f})
                strip(std::max(a,dash),std::min(b,dash+1.15f),.065f,.069f,{.88f,.81f,.62f});
        }
    }
    for(float side:{-1.97f,1.97f}) for(int i=0;i<int(state.threadCuts.size())-1;++i) {
        const auto support=state.carrier(i,side);
        const auto pigment=glm::mix(glm::vec3(.95f,.75f,.40f),glm::vec3(.93f,.81f,.55f),depth);
        const float strength=glm::mix(side<0?left:right,1.f,depth);
        const float curb=(side<0 && i>0)?strength*(1.f-depth):strength;
        const float outward=side<0?-1.f:1.f;
        auto point=[&](float d,float offset,float lift=0.f) {
            auto p=state.threadTarget(d,side+offset);
            p.y+=lift;
            return state.threadPoint(support,p,eye,depth);
        };
        for(int j=0;j<8;++j) {
            const float a=glm::mix(state.threadCuts[i],state.threadCuts[i+1],j/8.f);
            const float b=glm::mix(state.threadCuts[i],state.threadCuts[i+1],(j+1)/8.f);
            if(curb>0) {
                // Grow the vertical lip out of the gold mark before the pavement appears between the two sides.
                const float inner=outward*glm::mix(.09f,.25f,curb);
                const float outer=inner+outward*.26f*curb;
                const float lift=.152f*curb;
                quadmesh::face(hud,point(a,inner),point(b,inner),point(b,inner,lift),point(a,inner,lift),{.34f,.35f,.31f});
                quadmesh::face(hud,point(a,inner,lift),point(b,inner,lift),point(b,outer,lift),point(a,outer,lift),{.78f,.72f,.56f});
            }
            quadmesh::face(hud,point(a,-.09f),point(b,-.09f),point(b,.09f),point(a,.09f),pigment);
        }
    }
    hud.flush();
}
inline void scenery(const glm::mat4& vp,glm::vec3 eye,float time,const OfficeTrafficPuzzle& state,
                    const BoxRenderer& boxes,school::Renderer& hud,bool reflection=false) {
    boxes.begin(vp);
    const float ground=officeCity::ground;
    auto box=[&](glm::vec3 p,glm::vec3 size,glm::vec3 color){p.y+=ground;boxes.drawBox(p,size,color);};
    const glm::vec3 road(.18f,.22f,.24f),wall(.48f,.51f,.47f),dark(.12f,.18f,.2f);
    const glm::vec3 brick{.54f,.36f,.27f},clay{.65f,.46f,.34f};
    // Old spinning mill: the sawtooth roof and banded chimney recur in the local-history painting.
    const float shedX=-24.45f;
    box({shedX,2.1f,-85.f},{4.8f,4.2f,25.f},brick);
    box({-22.3f,6.2f,-93.8f},{1.48f,12.4f,1.48f},brick);
    for(float h:{8.7f,10.8f,12.4f}) box({-22.3f,h,-93.8f},{1.61f,.22f,1.61f},clay);
    hud.begin(vp,eye);
    for(int i=0;i<5;++i) {
        const float z=-97.5f+i*5.f;
        const glm::vec3 a{shedX-2.4f,ground+4.2f,z},b{shedX+2.4f,a.y,z};
        const glm::vec3 slope{0,1.3f,5.f},drop{0,0,5.f};
        quadmesh::face(hud,a,b,b+slope,a+slope,{.32f,.45f,.47f});
        quadmesh::face(hud,a+drop,a+slope,b+slope,b+drop,{.49f,.59f,.57f});
        hud.triangle(a,a+drop,a+slope,brick);
    }
    hud.label(L"동 천 방 직",{-27.801f,ground+2.14f,-87.f},{0,0,2.15f},{0,.51f,0},{.73f,.70f,.57f});
    hud.flush();
    // Lay the bypass around the same tangent the car follows, up to the existing cross street.
    hud.begin(vp,eye);
    struct CrossSection {glm::vec3 center,right;};
    static const auto sections=[] {
        std::array<CrossSection,79> result{};
        for(int i=0;i<int(result.size());++i) {
            const float t=i*.01f;
            const auto center=OfficeTrafficPuzzle::departurePath(t);
            const auto tangent=glm::normalize(OfficeTrafficPuzzle::departurePath(t+.0001f)-
                                              OfficeTrafficPuzzle::departurePath(std::max(0.f,t-.0001f)));
            result[i]={{center.x,officeCity::ground,center.z},glm::cross(tangent,glm::vec3(0,1,0))};
        }
        return result;
    }();
    auto edge=[&](int i,float side,float h){return sections[i].center+sections[i].right*side+glm::vec3(0,h,0);};
    for(int i=0;i+1<int(sections.size());++i) {
        auto strip=[&](float l,float r,float h,glm::vec3 color) {
            quadmesh::face(hud,edge(i,l,h),edge(i+1,l,h),edge(i+1,r,h),edge(i,r,h),color);
        };
        strip(-2.62f,3.12f,.045f,road);
        if(i>=20 && i<70) {
            for(float offset:{-2.39f,2.89f}) strip(offset-.055f,offset+.055f,.059f,{.75f,.74f,.64f});
        }
    }
    // Carry the driveway through the entry bend and up to the existing one-way kerbs.
    auto driveway=[&](float d,float side,float h) {
        auto at=state.approachAt(d);at.y=ground+h;
        return at+glm::cross(state.approachHeading(d),glm::vec3(0,1,0))*side;
    };
    for(int i=-17;i<18;++i) {
        auto strip=[&](float left,float right,float h,glm::vec3 color) {
            quadmesh::face(hud,driveway(float(i),left,h),driveway(i+1.f,left,h),
                           driveway(i+1.f,right,h),driveway(float(i),right,h),color);
        };
        strip(-2.65f,3.2f,.022f,{.17f,.21f,.23f});
        for(float side:{-2.45f,2.98f}) strip(side-.06f,side+.06f,.036f,{.75f,.75f,.67f});
    }
    hud.flush();
    boxes.begin(vp);
    const float depth=glm::smoothstep(0.f,1.f,state.formation);
    const auto designEye=state.virtualEye(0,0);
    const glm::vec3 limewash{.65f,.60f,.49f},oxide{.62f,.34f,.23f},blue{.29f,.41f,.40f};
    hud.begin(vp,eye);
    hud.masonryPaint(designEye,state.wallX,1.f);
    auto wallPoint=[&](float z,float y,float inset=0.f){return glm::vec3(state.wallX-inset,ground+y,z);};
    constexpr float fixedFace=.31f;
    auto panel=[&](float from,float to,float height,bool opening) {
        auto p=[&](float z,float h) {
            const auto at=wallPoint(z,h,opening?0.f:fixedFace);
            return opening?state.wallBacking(at,designEye,depth):at;
        };
        quadmesh::face(hud,p(from,0),p(to,0),p(to,height),p(from,height),limewash);
        if(!opening) {
            const auto cap=limewash*.85f;
            quadmesh::face(hud,p(from,height),p(to,height),wallPoint(to,height),wallPoint(from,height),cap);
            for(float end:{from,to})
                quadmesh::face(hud,p(end,0),p(end,height),wallPoint(end,height),wallPoint(end,0),cap);
        }
    };
    // Keep the two ends of the factory boundary and the painted maker's mark in place.
    panel(-120.4f,-117.45f,3.42f,false);
    panel(-107.55f,-104.5f,3.42f,false);
    panel(-117.45f,-107.55f,3.42f,true);
    auto stroke=[&](glm::vec2 a,glm::vec2 b,float width,glm::vec3 color) {
        const auto n=glm::normalize(glm::vec2(a.y-b.y,b.x-a.x))*width*.5f;
        auto p=[&](glm::vec2 v){return wallPoint(v.x,v.y,fixedFace+.012f);};
        quadmesh::face(hud,p(a-n),p(b-n),p(b+n),p(a+n),color);
    };
    // A shuttle and three strands continue the mill emblem across the bare brick.
    // They belong to the moving masonry, behind the separate raised enamel tips.
    auto weave=[&](glm::vec2 a,glm::vec2 b,float width,glm::vec3 color) {
        const auto n=glm::normalize(glm::vec2(a.y-b.y,b.x-a.x))*width*.5f;
        auto p=[&](glm::vec2 v){return state.wallBacking(wallPoint(v.x,v.y,.012f),designEye,depth);};
        quadmesh::face(hud,p(a-n),p(b-n),p(b+n),p(a+n),color);
    };
    for(int strand=0;strand<3;++strand) {
        auto at=[&](float t){return glm::vec2(-117.4f+9.7f*t,2.46f+.21f*std::sin(8.f*t+strand*.74f)+strand*.11f);};
        for(int step=0;step<32;++step) weave(at(step/32.f),at((step+1)/32.f),.046f,strand==1?oxide:blue);
    }
    const glm::vec2 tip{-113.8f,2.45f},shuttleEnd{-110.8f,2.85f},upper{-112.05f,2.94f},lower{-112.58f,2.40f};
    weave(tip,upper,.085f,oxide);weave(upper,shuttleEnd,.085f,oxide);
    weave(shuttleEnd,lower,.085f,oxide);weave(lower,tip,.085f,oxide);
    // A yarn spool and loose thread, painted on the brick itself. Leave the sky bare.
    stroke({-119.65f,1.13f},{-119.64f,2.48f},.065f,oxide);
    stroke({-118.66f,1.08f},{-118.66f,2.42f},.065f,oxide);
    for(float h:{1.04f,2.52f}) stroke({-119.88f,h},{-118.45f,h-.08f},.15f,oxide);
    for(int row=0;row<8;++row) {
        const float h=1.16f+.17f*row;
        stroke({-119.67f,h},{-118.66f,h+.09f},.13f,row%3==0?oxide:blue);
    }
    stroke({-118.66f,1.23f},{-118.20f,.80f},.075f,blue);
    stroke({-118.20f,.80f},{-117.52f,.85f},.075f,blue);
    // Sawtooth roof and banded chimney repeat the mill seen on the approach.
    for(int i=0;i<3;++i) {
        const float z=-107.43f+.86f*i;
        stroke({z,1.46f},{z+.73f,1.95f},.13f,blue);
        stroke({z+.73f,1.95f},{z+.73f,1.47f},.12f,blue);
    }
    stroke({-105.03f,1.63f},{-104.95f,2.89f},.24f,oxide);
    stroke({-105.15f,2.65f},{-104.81f,2.65f},.10f,limewash);
    hud.flush();
    hud.label(L"동 천 방 직",wallPoint(-118.94f,2.95f,fixedFace+.022f),
              {0,0,1.09f},{0,.24f,0},blue);
    // A poured apron meets the street flush and climbs towards the loading bay.
    // The grooves, drain and paint all follow the same concrete plane.
    constexpr float toe=OfficeTrafficPuzzle::apronToeX,back=OfficeTrafficPuzzle::wallX;
    constexpr float z0=OfficeTrafficPuzzle::apronFromZ,z1=OfficeTrafficPuzzle::apronToZ;
    auto apron=[&](float x,float z,float h=0.f) {
        return glm::vec3(x,ground+state.apronSurface+state.apronRise(x,depth)+h,z);
    };
    hud.begin(vp,eye);
    auto paving=[&](float x0,float x1,float from,float to,float h,glm::vec3 tint) {
        quadmesh::face(hud,apron(x0,from,h),apron(x0,to,h),apron(x1,to,h),apron(x1,from,h),tint);
    };
    const glm::vec3 cement{.54f,.54f,.49f},joint{.38f,.40f,.37f};
    paving(toe,back,z0,z1,0,cement);
    for(float z:{z0,z1}) {
        auto a=apron(toe,z),b=apron(back,z);
        quadmesh::face(hud,a,b,{b.x,ground+.025f,z},{a.x,ground+.025f,z},{.41f,.43f,.39f});
    }
    for(float z=z0+2.f;z<z1;z+=2.f) paving(toe,back,z,z+.018f,.004f,joint);
    paving(toe+.13f,toe+.33f,z0+.10f,z1-.10f,.006f,{.23f,.28f,.28f});
    for(float z=z0+.14f;z<z1-.14f;z+=.14f)
        paving(toe+.14f,toe+.32f,z,z+.044f,.009f,{.47f,.49f,.45f});
    hud.flush();

    // Three treads lead up to the staff landing alongside the sloping cart entrance.
    boxes.begin(vp);
    constexpr float deckZ0=-120.27f,deckZ1=-117.43f,deckHeight=.49f;
    auto tread=[&](float from,float to,float h) {
        box({(from+to)*.5f,h*.5f,(deckZ0+deckZ1)*.5f},{to-from,h,deckZ1-deckZ0},{.48f,.49f,.45f});
        box({from+.021f,h+.004f,(deckZ0+deckZ1)*.5f},{.039f,.010f,deckZ1-deckZ0-.07f},{.64f,.62f,.52f});
    };
    tread(toe,toe+.30f,.16f);
    tread(toe+.30f,toe+.60f,.32f);
    tread(toe+.60f,back,deckHeight);
    // Put the service door in the return wall, opening onto this landing.
    const float doorX=-25.36f,doorZ=-120.24f;
    auto door=[&](float y,float forward,glm::vec3 size,glm::vec3 tint,float dx=0.f) {
        box({doorX+dx,deckHeight+y,doorZ+forward},size,tint);
    };
    door(1.10f,0,{1.18f,2.20f,.09f},{.24f,.29f,.28f});
    door(1.07f,.053f,{1.03f,2.09f,.036f},{.38f,.45f,.40f});
    door(1.58f,.078f,{.54f,.52f,.035f},{.24f,.32f,.30f});
    door(1.58f,.10f,{.45f,.43f,.015f},{.51f,.61f,.56f});
    door(.23f,.080f,{.94f,.32f,.019f},{.47f,.49f,.44f});
    door(.98f,.106f,{.15f,.035f,.066f},{.65f,.65f,.54f},.31f);
    door(2.44f,.06f,{.44f,.14f,.24f},{.32f,.36f,.33f});
    door(2.39f,.13f,{.32f,.055f,.15f},{.82f,.77f,.57f});

    // One folded steel balustrade bounds the stair and landing. Its two returns
    // sit at precisely the depths that carry the scattered chips of ochre paint.
    const float nearX=state.nearReliefX-.018f,midX=state.middleReliefX-.018f;
    const std::array<glm::vec3,5> rim{{
        {nearX,ground+1.73f,-118.87f},{nearX,ground+1.65f,state.railCornerZ},
        {midX,ground+1.56f,state.railCornerZ},{midX,ground+1.56f,-117.70f},
        {back-.06f,ground+1.53f,-117.70f}
    }};
    hud.begin(vp,eye);
    const glm::vec3 metal{.39f,.45f,.41f},cap{.56f,.58f,.53f};
    // In the stopped mirror the road is ink spread across the visible surfaces,
    // including the rail. Only that optical pass can paint over its silhouette.
    if(reflection && state.stage==OfficeTrafficPuzzle::Stage::Stopped) glDepthMask(GL_FALSE);
    for(size_t i=0;i+1<rim.size();++i) {
        const auto a=rim[i],b=rim[i+1];
        const float skirt=(i==0?.20f:i==2?.13f:.075f);
        const glm::vec3 drop{0,skirt,0},inset{.006f,0,0};
        quadmesh::face(hud,a+inset,b+inset,b+inset-drop,a+inset-drop,metal);
        hud.line(a+inset,b+inset,.046f,cap);
        if(i>0) hud.line(a+glm::vec3(.046f,-.54f,0),b+glm::vec3(.046f,-.54f,0),.031f,metal);
    }
    for(int i:{0,1,3,4}) {
        const auto top=rim[i]+glm::vec3(.046f,-.085f,0);
        // Seat the feet on the tread or on the apron alongside the landing.
        float h=(top.z<deckZ1)?(top.x<toe+.30f?.16f:top.x<toe+.60f?.32f:deckHeight):
                                state.apronSurface+state.apronRise(top.x,depth);
        auto foot=top;foot.y=ground+h;
        hud.line(foot,top,.052f,metal);
        hud.box(foot+glm::vec3(0,.014f,0),{.14f,.028f,.14f},metal);
    }
    hud.flush();
    glDepthMask(GL_TRUE);
    alley(hud,state,depth,reflection);
    boxes.begin(vp);
    box({-12,1.6f,-131},{.3f,3.2f,20},wall);
    box({-22,1.6f,-135},{.3f,3.2f,22},wall);
    // Different bodies, wheelbases, colours, spacing and lane offsets.
    struct Vehicle {float x,z,length,height;glm::vec3 color;};
    const float tailDistance=(state.stage==OfficeTrafficPuzzle::Stage::Approach?state.approachDistance(time):state.approachLength)-14.f;
    const auto tail=state.approachAt(tailDistance),tailHeading=state.approachHeading(tailDistance);
    const Vehicle cars[]{
        {-31,-125.8f,4.1f,1.4f,{.44f,.18f,.16f}},
        {-30.8f,-131.1f,4.6f,1.65f,{.53f,.58f,.58f}},
        {tail.x,tail.z,4.8f,1.85f,{.25f,.38f,.41f}}};
    for(int i=0;i<3;++i) {
        const auto& c=cars[i];
        const float yaw=i==2?std::atan2(-tailHeading.x,-tailHeading.z):0;
        const auto car=glm::rotate(glm::translate(glm::mat4(1),{c.x,ground,c.z}),yaw,glm::vec3(0,1,0));
        boxes.begin(vp*car);
        auto body=[&](glm::vec3 at,glm::vec3 size,glm::vec3 tint){boxes.drawBox(at,size,tint);};
        body({0,.65f,0},{1.9f,.75f,c.length},c.color);
        for(float x:{-.7f,.7f}) {
            body({x,.8f,c.length*.5f+.02f},{.29f,.16f,.04f},{1.f,.12f,.045f});
            body({x,.78f,-c.length*.5f-.02f},{.30f,.15f,.04f},{.98f,.89f,.65f});
        }
        hud.begin(vp*car,glm::vec3(glm::inverse(car)*glm::vec4(eye,1)));
        const float front=-c.length*.28f,back=c.length*.33f;
        const glm::vec3 glass{.16f,.24f,.26f};
        for(float side:{-1.f,1.f}) {
            const float base=side*.88f,roof=side*.74f;
            quadmesh::face(hud,{base,1.f,front},{base,1.f,back},{roof,c.height,back-.48f},{roof,c.height,front+.44f},glass);
            hud.line({base,1.f,.12f},{roof,c.height,.12f},.08f,c.color);
            hud.line({base,1.f,back},{roof,c.height,back-.48f},.09f,c.color);
            for(float axle:{-.32f,.32f}) officeCar::tire(hud,{side*.92f,.34f,c.length*axle},side);
        }
        quadmesh::face(hud,{-.88f,1.f,back},{.88f,1.f,back},{.74f,c.height,back-.48f},{-.74f,c.height,back-.48f},glass);
        quadmesh::face(hud,{.88f,1.f,front},{-.88f,1.f,front},{-.74f,c.height,front+.44f},{.74f,c.height,front+.44f},glass);
        quadmesh::face(hud,{-.74f,c.height,front+.44f},{-.74f,c.height,back-.48f},
                      {.74f,c.height,back-.48f},{.74f,c.height,front+.44f},c.color);
        hud.flush();
    }
    boxes.begin(vp);
    // The work fence spans the live lane from dock to wall. Its sign reads above the stopped cars.
    const glm::vec3 amber{.97f,.66f,.20f},cream{.97f,.93f,.80f},red{.60f,.18f,.12f};
    for(float x:{-33.2f,-28.f}) {
        box({x,2.20f,-135.8f},{.14f,4.4f,.18f},dark);
        box({x,4.52f,-135.8f},{.26f,.23f,.26f},amber);
    }
    box({-30.60f,1.0f,-135.8f},{5.55f,.64f,.22f},amber);
    box({-30.60f,3.9f,-135.8f},{5.55f,1.14f,.20f},red);
    for(int i=0;i<4;++i)
        box({-32.9f+1.45f*i,1.6f,-139},{1.3f,3.2f,.4f},{.52f,.42f,.31f});
    hud.begin(vp,eye);
    for(int i=0;i<8;++i) {
        const glm::vec3 c{-33.02f+i*.65f,ground+1.f,-135.68f};
        hud.quad(c,{.13f,0,0},{.17f,.31f,0},dark);
    }
    hud.label(L"전 방 통 제",{-30.6f,ground+4.10f,-135.68f},{1.62f,0,0},{0,.26f,0},cream);
    hud.label(L"상수도 관로 공사",{-30.6f,ground+3.59f,-135.68f},{1.24f,0,0},{0,.17f,0},cream);
    for(float z:{-69.f,-96.f,-127.4f}) {
        const glm::vec3 sign{-33.7f,ground+2.83f,z};
        hud.line(sign-glm::vec3(0,1.5f,.06f),sign-glm::vec3(0,.48f,.06f),.08f,dark);
        hud.quad(sign,{.68f,0,0},{0,.58f,0},{.13f,.29f,.43f});
        hud.label(L"↑",sign+glm::vec3(0,.20f,.014f),{.21f,0,0},{0,.27f,0},cream);
        hud.label(L"일방통행",sign+glm::vec3(0,-.30f,.014f),{.54f,0,0},{0,.14f,0},cream);
    }
    for(float z:{-66.f,-85.f,-102.f,-118.f}) {
        const glm::vec3 c{-30.8f,ground+.036f,z};
        hud.quad(c,{.13f,0,0},{0,0,-.80f},cream);
        hud.triangle(c+glm::vec3(-.47f,0,-.78f),c+glm::vec3(.47f,0,-.78f),c+glm::vec3(0,0,-1.68f),cream);
    }
    hud.flush();
}
inline void draw(const glm::mat4& projection,float time,const OfficeTrafficPuzzle& state,
                 const BoxRenderer& boxes,school::Renderer& hud,int width,int height) {
    const bool showUI=width>0;
    GLint viewport[4],framebuffer=0;glGetIntegerv(GL_VIEWPORT,viewport);glGetIntegerv(GL_FRAMEBUFFER_BINDING,&framebuffer);
    if(width<=0) width=viewport[2];
    if(height<=0) height=viewport[3];
    const auto eye=state.eye(time),direction=state.direction(time);
    auto driverProjection=officeCar::driverProjection(projection);
    const float focus=1.f+.60f*state.mirrorFocus;
    driverProjection[0][0]*=focus;driverProjection[1][1]*=focus;
    const auto vp=driverProjection*glm::lookAt(eye,eye+direction,glm::vec3(0,1,0));
    const auto center=state.mirrorCenter(time),normal=state.mirrorNormal(time);
    const auto right=glm::normalize(glm::cross(glm::vec3(0,1,0),normal)),up=glm::normalize(glm::cross(normal,right));
    const auto reflectedEye=school::Renderer::reflectPoint(eye,center,normal);
    const auto reflectedDirection=direction-2.f*glm::dot(direction,normal)*normal;
    const auto reflectedUp=glm::vec3(0,1,0)-2.f*glm::dot(glm::vec3(0,1,0),normal)*normal;
    const auto reflectionVP=driverProjection*glm::lookAt(reflectedEye,reflectedEye+reflectedDirection,reflectedUp);
    hud.beginReflection();
    officeCar::drawRoad(reflectionVP,reflectedEye,boxes,hud,time,true);
    scenery(reflectionVP,reflectedEye,time,state,boxes,hud,true);
    hud.endReflection(width,height);
    glBindFramebuffer(GL_FRAMEBUFFER,framebuffer);
    glClearColor(.43f,.5f,.53f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    officeCar::drawRoad(vp,eye,boxes,hud,time,true);
    scenery(vp,eye,time,state,boxes,hud);
    if(state.stage==OfficeTrafficPuzzle::Stage::Departing && eye.z < -153.f) {
        officeRoadDraw::quay(vp,eye,boxes,hud);
        officeRoadDraw::bridge(vp,eye,OfficeRoadPuzzles{},boxes,hud);
    }
    const auto model=state.model(time);officeCar::drawCar(vp,eye,time,boxes,hud,&model,0,1,state.wheelTurn(time));
    hud.begin(vp,eye);
    auto mount=center-state.heading(time)*.23f;
    mount.y=model[3].y+officeCar::roofHeight-.04f;
    hud.line(center+up*mirrorHalfSize.y-normal*.035f,mount,.035f,{.12f,.16f,.17f});
    hud.quad(center,right*mirrorHalfSize.x,up*mirrorHalfSize.y,{.09f,.13f,.14f});hud.flush();
    hud.mirror(center+normal*.008f,right*.33f,up*.128f,reflectionVP);
    const auto prompt=state.prompt(time);
    if(showUI && prompt[0]) {hud.overlay(width,height);const float size=std::max(16.f,height*.026f);
        hud.text(prompt,(width-hud.textWidth(prompt,size))*.5f,height*.9f,size);hud.flush();glEnable(GL_DEPTH_TEST);}
}
}
