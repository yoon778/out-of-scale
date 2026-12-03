#pragma once
#include "OfficeDeskScene.h"
#include "../shared/QuadMesh.h"

namespace officeRoadDraw {
inline constexpr float ground=officeCity::ground;
inline void quad(school::Renderer& hud,glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 d,glm::vec3 color) {
    quadmesh::face(hud,a,b,c,d,color);
}
// Weatherproof worm gearbox with an offset crank and a cylindrical grip facing the operator.
inline void crank(school::Renderer& hud,glm::vec3 hub,float angle) {
    const glm::vec3 iron{.18f,.25f,.26f},enamel{.70f,.48f,.20f},rubber{.11f,.15f,.15f};
    auto pin=[&](glm::vec3 base,float radius,float length,glm::vec3 color) {
        const glm::vec3 cap=base+glm::vec3(0,0,length);
        for(int i=0;i<16;++i) {
            const float a=i*glm::two_pi<float>()/16,b=(i+1)*glm::two_pi<float>()/16;
            const glm::vec3 r{radius*std::cos(a),radius*std::sin(a),0},t{radius*std::cos(b),radius*std::sin(b),0};
            quad(hud,base+r,base+t,cap+t,cap+r,color);
            hud.triangle(cap,cap+r,cap+t,color);
        }
    };
    hud.box(hub+glm::vec3(0,0,-.22f),{.49f,.42f,.34f},enamel);
    pin(hub-glm::vec3(0,0,.08f),.105f,.19f,iron);
    for(float x:{-.19f,.19f}) for(float y:{-.15f,.15f}) pin(hub+glm::vec3(x,y,-.055f),.019f,.015f,iron);
    const auto pivot=hub+glm::vec3(0,0,.12f);
    const auto end=pivot+glm::vec3(.29f*std::cos(angle),.29f*std::sin(angle),0);
    hud.line(pivot,end,.07f,enamel);
    hud.line(end,end+glm::vec3(0,0,.08f),.055f,iron);
    pin(end+glm::vec3(0,0,.08f),.055f,.16f,rubber);
}
inline void streetCar(const glm::mat4& vp,glm::vec3 eye,const BoxRenderer& boxes,school::Renderer& hud,
                      glm::vec2 at,float yaw,float length,float height,glm::vec3 color) {
    const auto car=glm::rotate(glm::translate(glm::mat4(1),{at.x,officeCity::ground,at.y}),yaw,glm::vec3(0,1,0));
    boxes.begin(vp*car);
    auto body=[&](glm::vec3 at,glm::vec3 size,glm::vec3 tint){boxes.drawBox(at,size,tint);};
    body({0,.65f,0},{1.9f,.75f,length},color);
    for(float x:{-.7f,.7f}) {
        body({x,.8f,length*.5f+.02f},{.29f,.16f,.04f},{1.f,.12f,.045f});
        body({x,.78f,-length*.5f-.02f},{.30f,.15f,.04f},{.98f,.89f,.65f});
    }
    hud.begin(vp*car,glm::vec3(glm::inverse(car)*glm::vec4(eye,1)));
    const float front=-length*.28f,back=length*.33f;
    const glm::vec3 glass{.16f,.24f,.26f};
    for(float side:{-1.f,1.f}) {
        const float base=side*.88f,roof=side*.74f;
        quadmesh::face(hud,{base,1.f,front},{base,1.f,back},{roof,height,back-.48f},{roof,height,front+.44f},glass);
        hud.line({base,1.f,.12f},{roof,height,.12f},.08f,color);
        hud.line({base,1.f,back},{roof,height,back-.48f},.09f,color);
        for(float axle:{-.32f,.32f}) officeCar::tire(hud,{side*.92f,.34f,length*axle},side);
    }
    quadmesh::face(hud,{-.88f,1.f,back},{.88f,1.f,back},{.74f,height,back-.48f},{-.74f,height,back-.48f},glass);
    quadmesh::face(hud,{.88f,1.f,front},{-.88f,1.f,front},{-.74f,height,front+.44f},{.74f,height,front+.44f},glass);
    quadmesh::face(hud,{-.74f,height,front+.44f},{-.74f,height,back-.48f},
                  {.74f,height,back-.48f},{.74f,height,front+.44f},color);
    hud.flush();
}
// Vans leave landward loading yards, pass in the opposite lane and park at the next dock.
inline glm::vec2 deliveryPosition(int index,float t) {
    const float from=officeCity::farBankZ-102.f-index*14.f,to=officeCity::farBankZ-24.f-index*9.f;
    const float radius=5.f,arc=radius*glm::half_pi<float>(),straight=to-from-2*radius;
    const float length=20.f+2*arc+straight;
    const float speed=4.8f,duration=length/speed+1.f;
    const float seconds=glm::clamp(t-index*8.f,0.f,duration);
    const float d=seconds<1.f?.5f*speed*seconds*seconds:
        (seconds>duration-1.f?length-.5f*speed*(duration-seconds)*(duration-seconds):speed*(seconds-.5f));
    float z=from,side=-18.2f+d;
    if(d>=10.f && d<10.f+arc) {
        const float a=(d-10.f)/radius;
        side=-8.2f+radius*std::sin(a);z+=radius*(1-std::cos(a));
    } else if(d>=10.f+arc && d<10.f+arc+straight) {
        side=-3.2f;z=from+radius+d-10.f-arc;
    } else if(d>=10.f+arc+straight) {
        const float exit=d-10.f-arc-straight,a=std::min(exit/radius,glm::half_pi<float>());
        side=-3.2f-radius*(1-std::cos(a))-std::max(0.f,exit-arc);
        z=to-radius+radius*std::sin(a);
    }
    return {officeCity::roadX+officeCity::quayOffset(z)+side,z};
}
inline void deliveries(const glm::mat4& vp,glm::vec3 eye,const BoxRenderer& boxes,school::Renderer& hud,float time) {
    const std::array<glm::vec3,3> paint{{{.64f,.42f,.25f},{.32f,.51f,.53f},{.75f,.72f,.62f}}};
    for(int i=0;i<3;++i) {
        const auto at=deliveryPosition(i,time);
        auto dir=deliveryPosition(i,time+.12f)-deliveryPosition(i,time-.12f);
        if(glm::length(dir)<.0001f) dir={time<=i*8.f?1.f:-1.f,0};
        streetCar(vp,eye,boxes,hud,at,std::atan2(-dir.x,-dir.y),i==1?4.25f:4.9f,i==1?1.45f:1.93f,paint[i]);
    }
}
// Follow the wharf around the sheds. Car, carriageway, shoreline and markings use one bend.
inline void quay(const glm::mat4& vp,glm::vec3 eye,const BoxRenderer& boxes,school::Renderer& hud) {
    const float start=officeCity::farBankZ,end=officeCity::terminusZ;
    auto point=[](float z,float side,float h) {
        return glm::vec3(officeCity::roadX+officeCity::quayOffset(z)+side,ground+h,z);
    };
    hud.begin(vp,eye);
    for(float z=start;z>end;z-=2.f) {
        const float next=std::max(end,z-2.f);
        // Taper the quay to the width and centre of the road printed at the gate.
        auto landing=[&](float at,float side,float gateSide,float h) {
            const float t=1.f-glm::smoothstep(end,end+22.f,at);
            return point(at,glm::mix(side,OfficeRoadPuzzles::boardCenter.x-officeCity::roadX+gateSide,t),h);
        };
        auto strip=[&](float left,float right,float y,glm::vec3 color,float gateLeft,float gateRight) {
            quad(hud,landing(z,left,gateLeft,y),landing(z,right,gateRight,y),
                 landing(next,right,gateRight,y),landing(next,left,gateLeft,y),color);
        };
        strip(-6.5f,6.5f,0,{.17f,.21f,.23f},-3.5f,3.5f);
        strip(6.5f,9.4f,.10f,{.48f,.49f,.45f},3.5f,6.4f);
        bool driveway=false;
        for(int i=0;i<3;++i) for(float gate:{start-102.f-i*14.f,start-24.f-i*9.f})
            if(std::abs((z+next)*.5f-gate)<4.f) driveway=true;
        if(z>end+10.f && !driveway) strip(-8.4f,-6.5f,.10f,{.46f,.47f,.44f},-5.4f,-3.5f);
        const auto& marks=OfficeRoadPuzzles::laneMarks;
        strip(-5.93f,-5.83f,.012f,{.84f,.84f,.71f},marks.front()-.05f,marks.front()+.05f);
        strip(6.39f,6.49f,.012f,{.84f,.84f,.71f},marks.back()-.05f,marks.back()+.05f);
        if(next==end || (z<start-3.f && int((start-z)/2)%3==0))
            strip(-.08f,.08f,.018f,{.87f,.73f,.42f},-.06f,.06f);
        if(z> end+18.f) {
            quad(hud,point(z,10.1f,.16f),point(z,10.55f,.16f),point(next,10.55f,.16f),point(next,10.1f,.16f),{.61f,.60f,.51f});
            quad(hud,point(z,10.55f,-.20f),{155,ground-.20f,z},{155,ground-.20f,next},point(next,10.55f,-.20f),{.26f,.42f,.44f});
        }
    }
    // Paved loading aprons join both ends of every delivery route to the waterfront road.
    for(int i=0;i<3;++i) for(float z:{start-102.f-i*14.f,start-24.f-i*9.f})
        quad(hud,point(z+3,-22,.006f),point(z+3,-5.9f,.006f),point(z-3,-5.9f,.006f),point(z-3,-22,.006f),{.33f,.34f,.32f});
    hud.flush();boxes.begin(vp);
    for(float z=start-8.f;z>end+13.f;z-=14.f) {
        auto foot=point(z,9.9f,0);
        boxes.drawBox(foot+glm::vec3(0,.57f,0),{.14f,1.14f,.14f},{.32f,.37f,.36f});
        const auto next=point(z-14.f,9.9f,.79f);
        if(z-14.f>end+13.f) {
            hud.begin(vp,eye);hud.line(foot+glm::vec3(0,.79f,0),next,.06f,{.44f,.45f,.40f});
            hud.flush();boxes.begin(vp);
        }
    }
    // A freight shed screens the distant billboard until the driver rounds the waterfront.
    for(const auto dock:{glm::vec3(-39,8,start-69),glm::vec3(-62,6,start-102)}) {
        const float x=dock.x,h=dock.y,z=dock.z;
        const glm::vec3 brick{.55f,.40f,.31f},steel{.28f,.35f,.36f};
        boxes.drawBox({x,ground+h*.5f,z},{19,h,26},brick);
        boxes.drawBox({x,ground+h+.13f,z},{19.4f,.26f,26.5f},steel);
        for(float bay:{-8.f,0.f,8.f}) {
            boxes.drawBox({x+9.54f,ground+2.15f,z+bay},{.12f,4.3f,4.9f},steel);
            boxes.drawBox({x+9.56f,ground+h-.9f,z+bay},{.14f,.8f,5.5f},{.49f,.60f,.59f});
        }
        const float front=z+13.06f;
        for(float dx:{-7.4f,-3.7f,0.f,3.7f,7.4f}) {
            boxes.drawBox({x+dx,ground+h*.5f,front},{.32f,h,.26f},brick*.81f);
            boxes.drawBox({x+dx,ground+h-1.37f,front+.02f},{2.98f,1.16f,.14f},{.34f,.46f,.47f});
            boxes.drawBox({x+dx,ground+h-1.37f,front+.11f},{.11f,1.17f,.10f},steel);
        }
        boxes.drawBox({x,ground+3.8f,front+.55f},{11,.19f,1.38f},steel);
        boxes.drawBox({x,ground+2.f,front},{6.8f,3.65f,.19f},{.37f,.41f,.39f});
        for(int row=0;row<7;++row)
            boxes.drawBox({x,ground+.42f+.47f*row,front+.12f},{6.65f,.07f,.08f},steel);
        hud.begin(vp,eye);
        hud.quad({x,ground+h-2.83f,front+.17f},{3.65f,0,0},{0,.53f,0},{.17f,.30f,.30f});
        hud.label(dock.y>7?L"부두 양곡창고":L"수산물 집하장",{x,ground+h-2.83f,front+.19f},
                  {3.20f,0,0},{0,.39f,0},{.90f,.84f,.66f});
        hud.flush();boxes.begin(vp);
    }
    // Paired grain silos identify the export shed from across the bend.
    hud.begin(vp,eye);
    for(float x:{-44.f,-51.f}) {
        const glm::vec3 base{x,ground,start-52.f};
        for(int i=0;i<16;++i) {
            const float a=glm::two_pi<float>()*i/16,b=glm::two_pi<float>()*(i+1)/16;
            const auto left=base+glm::vec3(3.f*std::cos(a),0,3.f*std::sin(a));
            const auto right=base+glm::vec3(3.f*std::cos(b),0,3.f*std::sin(b));
            const glm::vec3 rise{0,12,0},steel{.59f,.63f,.58f};
            quad(hud,left,right,right+rise,left+rise,steel*(.84f+.12f*std::cos(a)));
            hud.triangle(left+rise,right+rise,base+glm::vec3(0,13.5f,0),{.38f,.48f,.48f});
        }
    }
    hud.flush();boxes.begin(vp);
    for(float z:{start-49.f,start-79.f,start-141.f}) {
        const auto lamp=point(z,-8.25f,0);
        boxes.drawBox(lamp+glm::vec3(0,2.65f,0),{.14f,5.3f,.14f},{.28f,.33f,.32f});
        boxes.drawBox(lamp+glm::vec3(.7f,5.27f,0),{1.54f,.12f,.12f},{.32f,.39f,.38f});
        boxes.drawBox(lamp+glm::vec3(1.32f,5.15f,0),{.63f,.15f,.36f},{.83f,.78f,.60f});
        // Mooring piles in the water and low landing stages give the bend a shoreline.
        auto pier=point(z,17.f,-.04f);
        boxes.drawBox(pier,{12,.25f,2.2f},{.44f,.38f,.29f});
        for(float side:{-1.f,1.f}) boxes.drawBox(pier+glm::vec3(5,.45f,side),{.29f,1.5f,.29f},{.34f,.32f,.26f});
    }
}
inline void bridge(const glm::mat4& vp,glm::vec3 eye,const OfficeRoadPuzzles& p,const BoxRenderer& boxes,school::Renderer& hud) {
    boxes.begin(vp);
    const glm::vec3 iron{.18f,.29f,.30f}, yellow{.88f,.65f,.25f}, concrete{.53f,.53f,.49f};
    for(float z:{officeCity::farBankZ-.18f,p.bankZ+.18f}) {
        boxes.drawBox({-34.f,ground-1.18f,z},{145,2.14f,.36f},{.38f,.40f,.36f});
        for(float side:{-1.f,1.f}) {
            const glm::vec3 edge{p.leftEye+side*2.32f,ground+.16f,z};
            boxes.drawBox(edge,{.34f,.34f,.54f},iron);
            boxes.drawBox(edge+glm::vec3(0,.19f,0),{.34f,.045f,.54f},yellow);
        }
    }
    // The inspection deck breaks beyond the observation point. Nothing spans the
    // water here, including the yellow handrail, even when the road is restored.
    hud.begin(vp,eye);
    for(bool nearBank:{true,false}) {
        const float bank=nearBank?p.bankZ+.10f:officeCity::farBankZ-.10f;
        auto end=[&](float x) {
            const float offset=p.catwalkEnd(x)-p.bankZ;
            return nearBank?p.bankZ+offset:officeCity::farBankZ+2.05f-(offset+6.f)*.67f;
        };
        for(size_t i=1;i<p.catwalkBreak.size();++i) {
            const float l=p.catwalkBreak[i-1].x,r=p.catwalkBreak[i].x;
            const glm::vec3 a{l,ground+.10f,bank},b{r,a.y,bank},c{r,a.y,end(r)},d{l,a.y,end(l)};
            const glm::vec3 down{0,-.42f,0};
            const auto slab=glm::vec3(.46f,.47f,.44f);
            if(nearBank) quad(hud,a,b,c,d,slab);
            else quad(hud,d,c,b,a,slab);
            quad(hud,c,d,d+down,c+down,{.46f,.45f,.40f});
            if(i==1)quad(hud,a,d,d+down,a+down,concrete);
            if(i+1==p.catwalkBreak.size())quad(hud,c,b,b+down,c+down,concrete);
        }
        constexpr float railX=-25.46f;
        const float sign=nearBank?-1.f:1.f,railEnd=end(railX)-sign*.28f;
        const int posts=nearBank?3:2;
        for(int i=0;i<posts;++i) {
            const float z=glm::mix(bank,railEnd,float(i)/(posts-1));
            hud.line({railX,ground+.10f,z},{railX,ground+1.12f,z},.09f,iron);
        }
        hud.line({railX,ground+1.12f,bank},{railX,ground+1.12f,railEnd},.09f,yellow);
        hud.line({railX,ground+1.12f,railEnd},{railX+.03f,ground+.98f,railEnd+sign*.42f},.085f,yellow);
    }
    for(int i=0;i<12;++i) {
        const float x=-32.f+(i%4)*3.1f+1.2f*std::sin(i*2.3f);
        const float z=p.bankZ-7.3f-(i/4)*2.05f+.67f*std::cos(i*1.7f);
        hud.line({x,ground-2.085f,z},{x+.48f+.28f*(i%3),ground-2.085f,z+.06f},.023f,{.31f,.47f,.47f});
    }
    hud.flush();
    // Each piece is supported at a different depth in the channel. From the catwalk
    // its two broken ends coincide with the neighbouring piece and the original banks.
    const float form=glm::smoothstep(0.f,1.f,p.bridgeForm);
    for(int i=0;i<3;++i) {
        const float z=p.bankZ-2.5f-5.f*i;
        const glm::vec3 center{p.leftEye,ground,z};
        const auto at=p.spanPoint(i,center,form);
        const float scale=glm::mix(p.spanScales[i],1.f,form);
        const auto model=glm::scale(glm::translate(glm::mat4(1),at),glm::vec3(scale));
        // Cut the asphalt, fascias and rails along the same two radial seams.
        hud.begin(vp*model,glm::vec3(glm::inverse(model)*glm::vec4(eye,1)));
        auto course=[&](float l,float r,float low,float high,glm::vec3 color) {
            auto v=[&](float x,float h,int cut){return glm::vec3(x,h,p.seamZ(cut,p.leftEye+x)-z);};
            const auto a=v(l,high,i),b=v(r,high,i),c=v(r,high,i+1),d=v(l,high,i+1);
            const glm::vec3 down{0,low-high,0};
            quad(hud,a,b,c,d,color);
            quad(hud,a+down,b+down,b,a,color);
            quad(hud,d,c,c+down,d+down,color);
            quad(hud,a,d,d+down,a+down,color);
            quad(hud,b+down,c+down,c,b,color);
        };
        course(-2.32f,2.32f,-.48f,-.04f,concrete);
        course(-2.29f,2.29f,-.04f,0,{.20f,.24f,.25f});
        for(float side:{-1.f,1.f}) {
            course(side*1.96f-.07f,side*1.96f+.07f,.006f,.025f,yellow);
            course(side*2.12f-.05f,side*2.12f+.05f,.76f,.90f,iron);
            course(side*2.12f-.032f,side*2.12f+.032f,.46f,.54f,iron);
        }
        hud.flush();
        boxes.begin(vp*model);
        boxes.drawBox({0,.014f,0},{.11f,.023f,2.7f},{.90f,.84f,.67f});
        for(float side:{-1.f,1.f}) {
            const float x=side*2.12f;
            for(float t:{.18f,.82f}) {
                const float post=glm::mix(p.seamZ(i,p.leftEye+x),p.seamZ(i+1,p.leftEye+x),t)-z;
                boxes.drawBox({x,.43f,post},{.12f,.86f,.12f},concrete);
            }
        }
        boxes.begin(vp);
        const float bottom=ground-2.26f,top=at.y-.42f*scale;
        boxes.drawBox({at.x,(top+bottom)*.5f,at.z},{.91f*scale,top-bottom,1.12f*scale},concrete*.77f);
    }
}
// The printed road, its depth transition and the driven road share one threshold.
inline glm::mat4 coastModel() {
    return glm::translate(glm::mat4(1),{0,0,OfficeRoadPuzzles::roadEndZ+227.f});
}
inline void beyond(const glm::mat4& vp,glm::vec3 eye,const OfficeRoadPuzzles& p,const BoxRenderer& boxes,school::Renderer& hud,bool paint) {
    const auto coast=coastModel(),board=p.boardModel();
    const auto coastVP=vp*coast;
    const auto coastEye=glm::vec3(glm::inverse(coast)*glm::vec4(eye,1));
    if(paint) hud.begin(vp*board,glm::vec3(glm::inverse(board)*glm::vec4(eye,1)));
    else hud.begin(coastVP,coastEye);
    const auto origin=glm::vec3(glm::inverse(coast)*glm::vec4(-31,-40,p.billboardStopZ,1));
    auto printed=[&](glm::vec3 point) {
        const auto ray=point-origin;
        const auto local=origin+ray*((-227.f-origin.z)/ray.z)-glm::vec3(-31,ground+3,-227);
        return glm::vec3(local.x,local.y,.018f);
    };
    GLboolean depthWrites;glGetBooleanv(GL_DEPTH_WRITEMASK,&depthWrites);
    if(paint)glDepthMask(GL_FALSE);
    auto face=[&](glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 d,glm::vec3 color){
        auto vertex=[&](glm::vec3 v) {
            if(paint) return printed(v);
            if(p.roadForm>=1.f) return v;
            return glm::mix(glm::vec3(-31,ground+3,-227)+printed(v),v,p.inkReach());
        };
        quad(hud,vertex(a),vertex(b),vertex(c),vertex(d),color);
    };
    // The printed headland has a paper edge. It narrows beneath the last trees
    // until the model road and the desk share the same surface at the car stop.
    for(int i=0;i<16;++i) for(float side:{-1.f,1.f}) {
        auto verge=[&](int row,bool outer) {
            const float t=row/16.f;
            const float width=4.9f+2.9f*glm::smoothstep(0.f,.22f,t)-4.3f*glm::smoothstep(.42f,1.f,t);
            const float ripple=.55f*std::sin(row*.84f+side)*(1.f-t);
            const auto at=p.coastEye(7.f+22.f*t);
            return glm::vec3(at.x+side*(outer?width+ripple:3.5f),ground-.012f,-227.f-22.f*t);
        };
        const auto a=verge(i,false),b=verge(i,true),c=verge(i+1,true),d=verge(i+1,false);
        face(a,b,c,d,{.61f,.61f,.43f});
        face(b,b-glm::vec3(0,.08f,0),c-glm::vec3(0,.08f,0),c,{.76f,.69f,.51f});
    }
    // Road paint follows the same bend and vertical profile as the tyres.
    auto lane=[&](float d,float x,float y) {
        auto at=p.coastEye(7.f+d);
        return glm::vec3(at.x+x,ground+(at.y+40.f)+y+.014f,-227.f-d);
    };
    for(int i=0;i<72;++i) {
        const float d=i*.5f;
        auto strip=[&](float l,float r,float h,glm::vec3 tint) {
            face(lane(d,l,h),lane(d,r,h),lane(d+.5f,r,h),lane(d+.5f,l,h),tint);
        };
        strip(-3.5f,3.5f,0,{.19f,.25f,.27f});
        for(float edge:{p.laneMarks.front(),p.laneMarks.back()})
            strip(edge-.05f,edge+.05f,.012f,{.84f,.84f,.71f});
        if(i%12<6) strip(-.06f,.06f,.018f,{.87f,.73f,.42f});
        if(d>=22.f) for(float edge:{-3.5f,3.5f}) {
            auto a=lane(d,edge,0),b=lane(d+.5f,edge,0),c=b,e=a;
            c.y=e.y=ground-p.deskDrop;
            face(a,b,c,e,{.73f,.57f,.36f});
        }
    }
    for(float z:{-233.f,-241.f,-247.f})for(float side:{-1.f,1.f}) {
        const float x=-31+side*4.2f;
        face({x-.1f,ground,z},{x+.1f,ground,z},{x+.1f,ground+2.6f,z},{x-.1f,ground+2.6f,z},{.34f,.3f,.23f});
        // The same faceted cypresses make up the print and the drive-through avenue.
        const std::array<glm::vec3,4> ring{{{-.7f,0,0},{0,0,-.58f},{.7f,0,0},{0,0,.58f}}};
        const glm::vec3 crown{x,ground+2.1f,z},tip{x+.09f,ground+4.6f,z};
        for(int i=0;i<4;++i) {
            const auto a=ring[i],b=ring[(i+1)%4];
            const auto low=crown-glm::vec3(0,.72f,0);
            const glm::vec3 foliage=i%2?glm::vec3(.14f,.37f,.31f):glm::vec3(.21f,.45f,.36f);
            face(low+a*.48f,low+b*.48f,crown+b,crown+a,foliage);
            face(crown+a,crown+b,tip,tip,foliage);
        }
    }
    hud.flush();glDepthMask(depthWrites);
    if(!paint) {
        boxes.begin(coastVP);
        for(float z:{-233.f,-241.f,-247.f})for(float side:{-1.f,1.f}) {
            const float x=-31+side*4.2f;
            boxes.drawBox({x,ground+1.3f,z-.08f},{.2f,2.6f,.2f},{.34f,.3f,.23f});
        }
        const auto desk=officeDesk::origin();
        const auto localEye=glm::vec3(glm::inverse(desk)*glm::vec4(eye,1));
        officeDesk::furniture(vp*desk,localEye,boxes,hud);
        officeDesk::city(vp*desk,localEye,boxes,hud);
        boxes.begin(coastVP);
        const float doorZ=-227.f+p.gateZ-p.roadEndZ;
        const float doorX=p.homeThreshold.x;
        const glm::vec3 plaster{.78f,.72f,.60f},timber{.42f,.30f,.21f};
        auto roomPart=[&](float x,float y,float z,glm::vec3 size,glm::vec3 color) {
            boxes.drawBox({doorX+x,ground+y,doorZ+z},size,color);
        };
        for(float side:{-1.f,1.f}) {
            roomPart(side*(p.homeHalfDoor+1.55f),.40f,-.15f,{3.10f,.80f,.30f},plaster);
            roomPart(side*(p.homeHalfDoor+1.55f),3.5f,-.15f,{3.10f,1.20f,.30f},plaster);
            roomPart(side*3.98f,1.83f,-.15f,{.34f,2.26f,.30f},plaster);
            roomPart(side*1.36f,1.83f,-.15f,{.62f,2.26f,.30f},plaster);
            roomPart(side*2.74f,.80f,.07f,{2.24f,.12f,.27f},timber);
            roomPart(side*2.74f,2.90f,.07f,{2.24f,.12f,.27f},timber);
            roomPart(side*(p.homeHalfDoor+.07f),p.homeDoorHeight*.5f,.035f,{.14f,p.homeDoorHeight,.18f},timber);
            roomPart(side*4.07f,2.05f,-2.65f,{.24f,4.1f,5.3f},plaster*.88f);
            roomPart(side*2.62f,.17f,.026f,{3.08f,.32f,.07f},timber);
        }
        roomPart(0,(4.1f+p.homeDoorHeight)*.5f,-.15f,{2.12f,4.1f-p.homeDoorHeight,.30f},plaster);
        roomPart(0,p.homeDoorHeight+.08f,.04f,{2.38f,.16f,.18f},timber);
        roomPart(0,4.17f,-2.63f,{8.65f,.18f,5.68f},timber);
        roomPart(-1.44f,2.11f,.09f,{.17f,.36f,.19f},{.94f,.79f,.51f});
        // Open into the recessed porch, keeping the bookmark clear.
        const auto pivot=glm::translate(glm::mat4(1),{doorX+p.homeHalfDoor,ground,doorZ+.07f});
        boxes.begin(coastVP*glm::rotate(pivot,-p.homeDoorAngle(),glm::vec3(0,1,0)));
        boxes.drawBox({-p.homeHalfDoor,1.31f,0},{p.homeHalfDoor*2,2.62f,.10f},timber);
        for(float h:{.68f,1.90f})
            boxes.drawBox({-p.homeHalfDoor,h,.058f},{1.74f,.92f,.025f},timber*1.14f);
        boxes.drawBox({-1.89f,1.03f,.115f},{.20f,.065f,.13f},{.76f,.62f,.36f});
        boxes.begin(coastVP);
        roomPart(0,.018f,.40f,{2.28f,.036f,.82f},{.65f,.53f,.39f});
        hud.begin(coastVP,coastEye);
        for(int i=0;i<48;++i) {
            const float a=i*glm::two_pi<float>()/48,b=(i+1)*glm::two_pi<float>()/48;
            auto at=[&](float r,float h,float t){return glm::vec3(-21+r*std::cos(t),ground-p.deskDrop+h,-266+r*std::sin(t));};
            quad(hud,at(6,0,a),at(6,0,b),at(6,13,b),at(6,13,a),{.69f,.74f,.71f});
            quad(hud,at(5.5f,12.5f,a),at(5.5f,12.5f,b),at(5.5f,2,b),at(5.5f,2,a),{.4f,.46f,.44f});
            quad(hud,at(6,13,a),at(6,13,b),at(5.5f,12.5f,b),at(5.5f,12.5f,a),{.81f,.83f,.76f});
        }
        for(int i=0;i<24;++i){const float a=i*glm::two_pi<float>()/24,b=(i+1)*glm::two_pi<float>()/24;
            hud.line({-27+std::cos(a)*3.55f,ground+5.7f+std::sin(a)*4.5f,-266},{-27+std::cos(b)*3.55f,ground+5.7f+std::sin(b)*4.5f,-266},.8f,{.68f,.73f,.71f});}
        hud.flush();
    }
}
inline void coastArtwork(school::Renderer& hud,float spread) {
    const float scale=1.f+spread;
    hud.printImage(L"sunset-coast.png",{0,0,-.06f},{5.72f*scale,0,0},{0,3.04f*scale,0});
    hud.flush();
}
// Screen-printed seaside campaign. The artwork sits just behind the projected
// road; the metal frame and printed masthead stay in place as the car enters.
inline void coastFrame(school::Renderer& hud) {
    const glm::vec3 ink{.035f,.19f,.23f},paper{1.f,.94f,.76f};
    const glm::vec3 steel{.19f,.24f,.24f};
    for(float x:{-5.78f,5.78f}) hud.box({x,.01f,-.05f},{.14f,6.24f,.23f},steel);
    for(float y:{-3.05f,3.08f}) hud.box({0,y,-.05f},{11.68f,.13f,.23f},steel);
    for(float x:{-3.85f,0.f,3.85f}) {
        hud.line({x,3.06f,-.10f},{x,3.32f,.38f},.065f,steel);
        hud.box({x,3.30f,.40f},{.78f,.12f,.22f},steel);
        hud.quad({x,3.24f,.41f},{.31f,0,0},{0,0,.08f},paper);
    }
    hud.quad({0,2.17f,.01f},{5.72f,0,0},{0,.86f,0},ink);
    hud.quad({0,1.32f,.02f},{5.72f,0,0},{0,.035f,0},paper);
    hud.quad({3.64f,2.15f,.025f},{1.87f,0,0},{0,.59f,0},paper);
    hud.label(L"오늘은, 바다로.",{-1.97f,2.13f,.04f},{3.20f,0,0},{0,.72f,0},paper);
    hud.label(L"SUNSET COAST",{3.64f,2.39f,.045f},{1.57f,0,0},{0,.22f,0},ink);
    hud.label(L"노을해안 관광청",{3.64f,1.95f,.045f},{1.09f,0,0},{0,.23f,0},ink);
    hud.flush();
}
// Mark only visible aperture pixels, then clear their depth for the scene behind it.
template<class Aperture>
inline void maskOpening(Aperture aperture) {
    glEnable(GL_STENCIL_TEST);glStencilMask(0xff);glClearStencil(0);glClear(GL_STENCIL_BUFFER_BIT);
    glStencilFunc(GL_ALWAYS,1,0xff);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);
    glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);glDepthMask(GL_FALSE);
    aperture();
    glStencilFunc(GL_EQUAL,1,0xff);glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);
    glDepthMask(GL_TRUE);glDepthFunc(GL_ALWAYS);glDepthRange(1,1);
    aperture();
    glDepthRange(0,1);glDepthFunc(GL_LESS);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
}
inline void billboard(const glm::mat4& vp,glm::vec3 eye,const OfficeRoadPuzzles& p,const BoxRenderer& boxes,school::Renderer& hud) {
    const auto model=p.boardModel();
    hud.begin(vp*model,glm::vec3(glm::inverse(model)*glm::vec4(eye,1)));
    if(!p.inModel()) coastFrame(hud);
    else {
        const auto back=glm::rotate(model,glm::pi<float>(),glm::vec3(0,1,0));
        hud.begin(vp*back,glm::vec3(glm::inverse(back)*glm::vec4(eye,1)));
        coastFrame(hud);
        coastArtwork(hud,0.f);
    }
    hud.begin(vp,eye);
    crank(hud,p.posterCrank,p.boardAngle*9.f);
    const glm::vec3 steel{.22f,.29f,.29f},enamel{.79f,.47f,.20f};
    const glm::vec3 foot{p.hinge.x,ground,p.hinge.z};
    hud.box(foot,{.76f,.24f,.76f},steel);
    hud.box(foot+glm::vec3(0,2.95f,.18f),{.29f,5.9f,.32f},enamel);
    hud.box(p.posterCrank-glm::vec3(0,0,.36f),{.38f,.32f,.38f},steel);
    for(float h:{.58f,5.58f}) {
        hud.line(foot+glm::vec3(0,h-.18f,0),foot+glm::vec3(0,h+.18f,0),.21f,steel);
        hud.line(foot+glm::vec3(0,h,0),glm::vec3(model*glm::vec4(5.65f,h-3,0,1)),.14f,steel);
    }
    hud.flush();
    const auto localEye=glm::vec3(glm::inverse(model)*glm::vec4(eye,1));
    hud.begin(vp*model,localEye);
    const bool throughFrame=p.billboardOpen && localEye.z>.10f;
    if(throughFrame) {
        // Only the visible paper can reveal the coast. Preserve foreground rails,
        // the masthead and the original landscape outside its silhouette.
        auto aperture=[&] {
            hud.quad({0,-.86f,0},{5.72f,0,0},{0,2.17f,0},{1,1,1});hud.flush();
        };
        maskOpening(aperture);
    }
    if(p.billboardOpen) {
        const auto entry=p.stage==OfficeRoadPuzzles::Stage::Billboard?eye:glm::vec3(p.boardCenter.x,-40,p.billboardStopZ);
        const float depth=glm::mix(1.f,11.f,p.inkReach());
        const auto backdrop=glm::translate(glm::mat4(1),entry)*glm::scale(glm::mat4(1),glm::vec3(depth))*
            glm::translate(glm::mat4(1),-entry)*model;
        hud.begin(vp*backdrop,glm::vec3(glm::inverse(backdrop)*glm::vec4(eye,1)));
    }
    if(p.inModel()) {
        // The sunset resolves into a framed postcard against the far end of the desk.
        const float t=glm::smoothstep(7.f,38.f,p.travel);
        const auto center=glm::mix(glm::vec3(-31,ground+16.5f,p.roadEndZ-82.f),
                                   glm::vec3(-12,ground+6.f,p.roadEndZ-82.f),t);
        const auto card=glm::scale(glm::translate(glm::mat4(1),center),glm::vec3(glm::mix(11.f,2.25f,t)));
        hud.begin(vp*card,glm::vec3(glm::inverse(card)*glm::vec4(eye,1)));
        hud.box({0,0,-.18f},{11.7f,6.36f,.16f},{.26f,.24f,.19f});
        hud.flush();
    }
    coastArtwork(hud,0.f);
    beyond(vp,eye,p,boxes,hud,!p.billboardOpen);
    if(throughFrame) glDisable(GL_STENCIL_TEST);
}
inline void terminus(school::Renderer& hud) {
    constexpr float end=officeCity::terminusZ;
    const glm::vec3 metal{.25f,.32f,.31f},cream{.91f,.85f,.69f};
    hud.quad({-30,ground-.9f,end-100.f},{170,0,0},{0,0,-81},{.28f,.47f,.51f});
    // Headlands beyond the old ferry terminus give the sign a real coastline to advertise.
    for(int layer=0;layer<2;++layer) {
        const float z=end-123.f+layer*31.f;
        auto ridge=[&](float x) {
            const float h=(1.f+std::sin(x*.034f+layer*2.3f))*(5.f+2.f*std::cos(x*.083f));
            return glm::vec3(x,ground+h*(1.f-.34f*layer),z);
        };
        for(float x=-178.f;x<135.f;x+=7.f)
            quad(hud,{x,ground-1,z},{x+7,ground-1,z},ridge(x+7),ridge(x),
                 layer?glm::vec3(.31f,.43f,.43f):glm::vec3(.43f,.52f,.52f));
    }
    hud.box({-42.3f,ground-.03f,end-1.5f},{6.6f,.38f,2.8f},{.49f,.50f,.45f});
    for(float x:{-44.8f,-39.8f}) {
        hud.box({x,ground+1.25f,end-.8f},{.12f,2.6f,.12f},metal);
        hud.box({x,ground+.92f,end-2.2f},{.12f,1.9f,.12f},metal);
    }
    hud.box({-42.3f,ground+2.58f,end-1.45f},{5.45f,.18f,2.05f},{.27f,.43f,.43f});
    hud.box({-42.3f,ground+.62f,end-1.6f},{3.9f,.16f,.52f},cream);
    hud.box({-42.3f,ground+1.04f,end-1.85f},{3.9f,.68f,.12f},{.37f,.48f,.44f});
    for(float x:{-43.8f,-40.8f}) hud.box({x,ground+.21f,end-1.6f},{.18f,.70f,.36f},metal);
    const glm::vec3 stop{-40.0f,ground+1.90f,end-3.35f};
    hud.box(stop-glm::vec3(0,1.04f,0),{.10f,2.15f,.10f},metal);
    hud.box(stop,{2.4f,.63f,.10f},{.14f,.30f,.31f});
    hud.label(L"해안선  ·  종점",stop+glm::vec3(0,0,.057f),{1.04f,0,0},{0,.235f,0},cream);
    // Low salt grass in the meadow behind the ferry landing.
    for(int i=0;i<88;++i) {
        const float x=-46.f+float((i*43)%97)*.35f,z=end-1.4f-float((i*37)%83)*.16f;
        if(std::abs(x-OfficeRoadPuzzles::boardCenter.x)<4.2f) continue;
        const glm::vec3 root{x,ground-.22f,z};
        for(int blade=0;blade<3;++blade) {
            const float dx=(blade-1)*.13f,h=.16f+.07f*((i+blade)%4);
            hud.triangle(root+glm::vec3(dx-.055f,0,0),root+glm::vec3(dx+.055f,0,0),
                         root+glm::vec3(dx*1.8f,h,-.03f),{.34f,.40f,.23f});
        }
    }
    hud.flush();
}
// Draw the actual next room through the model door. Translate the viewpoint into
// bedroom coordinates and clip at the threshold, so its rear wall cannot hide the interior.
template<class Room>
inline void homePreview(const glm::mat4& projection,const OfficeRoadPuzzles& p,school::Renderer& hud,const Room& room) {
    const auto eye=p.eye(),dir=p.direction();
    const auto view=glm::lookAt(eye,eye+dir,glm::vec3(0,1,0));
    const float framing=1.f-glm::smoothstep(.35f,1.4f,glm::distance(eye,p.carEye()));
    auto proj=officeCar::driverProjection(projection,framing);
    if(!p.inModel()) return;
    {
        const auto bedroom=glm::scale(glm::translate(officeDesk::origin(),{0,-22.f,-38.f}),glm::vec3(16.f));
        const auto outsideEye=glm::vec3(glm::inverse(bedroom)*glm::vec4(eye,1));
        room.draw(proj*view*bedroom,outsideEye,dir);
    }
    hud.begin(proj*view,eye);
    const glm::vec3 origin=p.homeThreshold;
    const auto nextEye=Room::spawnEye+(eye-origin);
    const auto nextView=glm::lookAt(nextEye,nextEye+dir,glm::vec3(0,1,0));
    const auto plane=glm::transpose(glm::inverse(nextView))*glm::vec4(0,0,-1,Room::spawnEye.z);
    const auto corner=glm::inverse(proj)*glm::vec4(plane.x<0?-1:1,plane.y<0?-1:1,1,1);
    const float divisor=glm::dot(plane,corner);
    if(divisor<=.0001f) return;
    const auto clip=plane*(2.f/divisor);
    hud.begin(proj*view,eye);
    maskOpening([&] {
        if(p.homeDoorAngle()>0.f)
            hud.quad({origin.x,ground+p.homeDoorHeight*.5f,origin.z},{p.homeHalfDoor,0,0},{0,p.homeDoorHeight*.5f,0},{1,1,1});
        if(eye.z>p.gateZ) for(float side:{-1.f,1.f})
            hud.quad({origin.x+side*2.74f,ground+1.85f,p.gateZ},{1.07f,0,0},{0,1.05f,0},{1,1,1});
        hud.flush();
    });
    for(int i=0;i<4;++i) proj[i][2]=clip[i]-proj[i][3];
    room.draw(proj*nextView,nextEye,dir);
    glDisable(GL_STENCIL_TEST);
}
// The doorway remains visible from the bedroom during the first steps inside.
inline void lookBack(const glm::mat4& vp,glm::vec3 eye,glm::vec3 spawn,const OfficeRoadPuzzles& p,
                     const BoxRenderer& boxes,school::Renderer& hud) {
    const auto delta=p.homeThreshold-spawn;
    const auto outside=glm::translate(vp,-delta);
    const auto outsideEye=eye+delta;
    hud.begin(vp,eye);
    const glm::vec3 trim{.38f,.27f,.18f};
    for(float x:{-1.13f,1.13f}) hud.box({x,1.34f,spawn.z+1.19f},{.16f,2.68f,.14f},trim);
    hud.box({0,2.72f,spawn.z+1.19f},{2.42f,.16f,.14f},trim);
    hud.flush();
    maskOpening([&] {
        hud.quad({spawn.x,1.32f,spawn.z+1.20f},{-p.homeHalfDoor,0,0},{0,1.32f,0},{1,1,1});
        hud.flush();
    });
    beyond(outside,outsideEye,p,boxes,hud,false);
    const auto car=p.model();
    officeCar::drawCar(outside,outsideEye,47,boxes,hud,&car,p.doorAngle());
    glDisable(GL_STENCIL_TEST);
}
inline void draw(const glm::mat4& projection,const OfficeRoadPuzzles& p,const BoxRenderer& boxes,school::Renderer& hud,int width,int height) {
    const auto eye=p.eye();
    const float framing=1.f-glm::smoothstep(.35f,1.4f,glm::distance(eye,p.carEye()));
    const auto vp=officeCar::driverProjection(projection,framing)*glm::lookAt(eye,eye+p.direction(),glm::vec3(0,1,0));
    glClearColor(.43f,.5f,.53f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);
    if(!p.inModel()) {
        officeCity::draw(vp,eye,boxes,47,true);
        quay(vp,eye,boxes,hud);
        bridge(vp,eye,p,boxes,hud);
        if(eye.z>p.roadEndZ) deliveries(vp,eye,boxes,hud,p.deliveryTime);
        hud.begin(vp,eye);
        if(!p.billboardOpen || eye.z>p.boardCenter.z) terminus(hud);
        // Railings bound safe foot areas without placing props on their walking lane.
        for(auto range:std::array<glm::vec2,2>{{{p.bridgeStopZ+10.f,p.bankZ+1.f},{p.roadEndZ+11.f,p.roadEndZ+2.f}}}) {
            for(float x:{-39.2f,-25.35f}) {
                hud.line({x,ground+1,range.x},{x,ground+1,range.y},.07f,{.72f,.61f,.34f});
                for(float z=range.x;z>=range.y;z-=3)hud.line({x,ground,z},{x,ground+1.15f,z},.07f,{.29f,.34f,.34f});
            }
            hud.line({-28.f,ground+1,range.x+.4f},{-25.35f,ground+1,range.x+.4f},.07f,{.72f,.61f,.34f});
        }
        hud.flush();
    }
    billboard(vp,eye,p,boxes,hud);
    const auto model=p.model();
    auto onLane=[&](float d) {
        return p.stage==OfficeRoadPuzzles::Stage::BridgeDrive?glm::vec3(p.bridgeX(d),0,p.bridgeStopZ-d):
               p.coastEye(d);
    };
    const float wheel=p.parked()?0.f:officeCar::steeringWheel(onLane(p.travel-.5f),onLane(p.travel),onLane(p.travel+.5f));
    officeCar::drawCar(vp,eye,47,boxes,hud,&model,p.doorAngle(),framing,wheel);
    officeDesk::reach(vp,p,hud);
    if(width>0 && height>0) {
        hud.overlay(width,height);
        if(p.parked())hud.panel(width*.5f-1.5f,height*.5f-1.5f,3,3,{.9f,.88f,.75f});
        const auto prompt=p.prompt();const float size=std::max(16.f,height*.026f);
        if(prompt[0])hud.text(prompt,(width-hud.textWidth(prompt,size))*.5f,height*.9f,size);
        hud.flush();glEnable(GL_DEPTH_TEST);
    }
}
}
