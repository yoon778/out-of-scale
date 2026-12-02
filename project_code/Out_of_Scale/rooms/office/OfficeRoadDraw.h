#pragma once
#include "OfficeRoadPuzzles.h"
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
    hud.box(hub+glm::vec3(0,-1.f,-.17f),{.64f,.18f,.66f},iron);
    hud.box(hub+glm::vec3(0,-.58f,-.17f),{.22f,.87f,.26f},iron);
    hud.box(hub+glm::vec3(0,0,-.22f),{.49f,.42f,.34f},enamel);
    pin(hub-glm::vec3(0,0,.08f),.105f,.19f,iron);
    for(float x:{-.19f,.19f}) for(float y:{-.15f,.15f}) pin(hub+glm::vec3(x,y,-.055f),.019f,.015f,iron);
    const auto pivot=hub+glm::vec3(0,0,.12f);
    const auto end=pivot+glm::vec3(.29f*std::cos(angle),.29f*std::sin(angle),0);
    hud.line(pivot,end,.07f,enamel);
    hud.line(end,end+glm::vec3(0,0,.08f),.055f,iron);
    pin(end+glm::vec3(0,0,.08f),.055f,.16f,rubber);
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
        auto strip=[&](float left,float right,float y,glm::vec3 color) {
            quad(hud,point(z,left,y),point(z,right,y),point(next,right,y),point(next,left,y),color);
        };
        strip(-6.5f,6.5f,0,{.17f,.21f,.23f});
        strip(6.5f,9.4f,.10f,{.48f,.49f,.45f});
        if(z>end+10.f) strip(-8.4f,-6.5f,.10f,{.46f,.47f,.44f});
        for(float x:{-5.93f,6.39f}) strip(x,x+.10f,.015f,{.80f,.80f,.68f});
        if(z<start-3.f && int((start-z)/2)%3==0) strip(-.08f,.08f,.02f,{.88f,.73f,.40f});
        if(z> end+18.f) {
            strip(10.1f,10.55f,.16f,{.61f,.60f,.51f});
            quad(hud,point(z,10.55f,-.20f),{155,ground-.20f,z},{155,ground-.20f,next},point(next,10.55f,-.20f),{.26f,.42f,.44f});
        }
    }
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
    for(const auto dock:{glm::vec3(-39,8,start-69),glm::vec3(-46,6,start-102)}) {
        const float x=dock.x,h=dock.y,z=dock.z;
        const glm::vec3 brick{.55f,.40f,.31f},steel{.28f,.35f,.36f};
        boxes.drawBox({x,ground+h*.5f,z},{19,h,26},brick);
        boxes.drawBox({x,ground+h+.13f,z},{19.4f,.26f,26.5f},steel);
        for(float bay:{-8.f,0.f,8.f}) {
            boxes.drawBox({x+9.54f,ground+2.15f,z+bay},{.12f,4.3f,4.9f},steel);
            boxes.drawBox({x+9.56f,ground+h-.9f,z+bay},{.14f,.8f,5.5f},{.49f,.60f,.59f});
        }
    }
    for(float z:{start-34.f,start-79.f,start-117.f}) {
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
// The coast starts at the mouth of the off-road print and runs away from the
// driver's observation point. The desk and the pictured avenue share this space.
inline glm::mat4 coastModel() {
    const auto center=OfficeRoadPuzzles::boardCenter;
    const auto rotation=glm::rotate(glm::mat4(1),-std::atan(OfficeRoadPuzzles::coastSlope),glm::vec3(0,1,0));
    return glm::translate(glm::mat4(1),{center.x,0,center.z})*rotation*
           glm::translate(glm::mat4(1),{31.f,0,227.f});
}
inline void beyond(const glm::mat4& vp,glm::vec3 eye,const OfficeRoadPuzzles& p,const BoxRenderer& boxes,school::Renderer& hud,bool paint) {
    const auto coast=coastModel(),board=p.boardModel();
    const auto coastVP=vp*coast;
    const auto coastEye=glm::vec3(glm::inverse(coast)*glm::vec4(eye,1));
    if(paint) hud.begin(vp*board,glm::vec3(glm::inverse(board)*glm::vec4(eye,1)));
    else hud.begin(coastVP,coastEye);
    const auto origin=glm::vec3(glm::inverse(coast)*glm::vec4(-31,-40,p.posterOriginZ,1));
    auto printed=[&](glm::vec3 point) {
        const auto ray=point-origin;
        const auto local=origin+ray*((-227.f-origin.z)/ray.z)-glm::vec3(-31,ground+3,-227);
        return glm::vec3(local.x,local.y,.018f);
    };
    GLboolean depthWrites;glGetBooleanv(GL_DEPTH_WRITEMASK,&depthWrites);
    if(paint)glDepthMask(GL_FALSE);
    auto face=[&](glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 d,glm::vec3 color){
        if(paint){
            a=printed(a);b=printed(b);c=printed(c);d=printed(d);
        }
        quad(hud,a,b,c,d,color);
    };
    face({-34.5f,ground,-227},{-27.5f,ground,-227},{-27.5f,ground,-290},{-34.5f,ground,-290},{.19f,.25f,.27f});
    for(float x:{-34.15f,-27.85f})face({x,ground+.012f,-227},{x+.1f,ground+.012f,-227},{x+.1f,ground+.012f,-290},{x,ground+.012f,-290},{.84f,.84f,.71f});
    for(float z=-229;z> -289;z-=6)face({-31.06f,ground+.018f,z},{-30.94f,ground+.018f,z},{-30.94f,ground+.018f,z-3},{-31.06f,ground+.018f,z-3},{.87f,.73f,.42f});
    for(float z:{-233.f,-241.f,-250.f,-262.f,-278.f})for(float side:{-1.f,1.f}) {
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
        for(float z:{-233.f,-241.f,-250.f,-262.f,-278.f})for(float side:{-1.f,1.f}) {
            const float x=-31+side*4.2f;
            boxes.drawBox({x,ground+1.3f,z-.08f},{.2f,2.6f,.2f},{.34f,.3f,.23f});
        }
        boxes.drawBox({-31,ground-.35f,-264},{80,.65f,58},{.55f,.4f,.27f});
        // Grain and a large open mug make the model scale readable after the frame.
        for(int i=0;i<22;++i)boxes.drawBox({-31,ground-.017f,-236-i*2.4f},{80,.012f,.045f},{.43f,.31f,.22f});
        hud.begin(coastVP,coastEye);
        for(int i=0;i<48;++i) {
            const float a=i*glm::two_pi<float>()/48,b=(i+1)*glm::two_pi<float>()/48;
            auto at=[&](float r,float h,float t){return glm::vec3(-19+r*std::cos(t),ground+h,-264+r*std::sin(t));};
            face(at(6,0,a),at(6,0,b),at(6,13,b),at(6,13,a),{.69f,.74f,.71f});
            face(at(5.5f,12.5f,a),at(5.5f,12.5f,b),at(5.5f,2,b),at(5.5f,2,a),{.4f,.46f,.44f});
            face(at(6,13,a),at(6,13,b),at(5.5f,12.5f,b),at(5.5f,12.5f,a),{.81f,.83f,.76f});
        }
        for(int i=0;i<24;++i){const float a=i*glm::two_pi<float>()/24,b=(i+1)*glm::two_pi<float>()/24;
            hud.line({-12+std::cos(a)*4,ground+7+std::sin(a)*4.5f,-264},{-12+std::cos(b)*4,ground+7+std::sin(b)*4.5f,-264},.8f,{.68f,.73f,.71f});}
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
inline void billboard(const glm::mat4& vp,glm::vec3 eye,const OfficeRoadPuzzles& p,const BoxRenderer& boxes,school::Renderer& hud) {
    const auto center=OfficeRoadPuzzles::boardCenter;
    const auto model=p.boardModel();
    hud.begin(vp*model,glm::vec3(glm::inverse(model)*glm::vec4(eye,1)));
    coastFrame(hud);
    hud.begin(vp,eye);
    crank(hud,p.posterCrank,p.boardAngle*9.f);
    // Fixed overhead bearing carries the rotating print. Both columns stand clear of the artwork and lane.
    const glm::vec3 axis=glm::normalize(glm::vec3(1,0,p.coastSlope)),steel{.22f,.29f,.29f};
    const auto crown=center+glm::vec3(0,3.68f,0);
    for(float side:{-1.f,1.f}) {
        const auto top=crown+axis*(side*6.45f);
        const glm::vec3 foot{top.x,ground,top.z};
        hud.box(foot,{.80f,.28f,.80f},{.48f,.48f,.43f});
        hud.line(foot,top,.19f,steel);
        hud.line(top-glm::vec3(0,.75f,0),top-axis*side*.75f,.12f,steel);
    }
    hud.line(crown-axis*6.5f,crown+axis*6.5f,.19f,steel);
    hud.line(crown,center+glm::vec3(0,3.06f,0),.21f,steel);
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
        glEnable(GL_STENCIL_TEST);glStencilMask(0xff);glClearStencil(0);glClear(GL_STENCIL_BUFFER_BIT);
        glStencilFunc(GL_ALWAYS,1,0xff);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);
        glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);glDepthMask(GL_FALSE);
        aperture();
        glStencilFunc(GL_EQUAL,1,0xff);glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);
        glDepthMask(GL_TRUE);glDepthFunc(GL_ALWAYS);glDepthRange(1,1);
        aperture();
        glDepthRange(0,1);glDepthFunc(GL_LESS);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    }
    if(p.billboardOpen) {
        const auto entry=p.stage==OfficeRoadPuzzles::Stage::Billboard?eye:glm::vec3(-31,-40,p.billboardStopZ);
        const float depth=2.f+5.f*glm::smoothstep(13.f,38.f,p.travel);
        const auto backdrop=glm::translate(glm::mat4(1),entry)*glm::scale(glm::mat4(1),glm::vec3(depth))*
            glm::translate(glm::mat4(1),-entry)*model;
        hud.begin(vp*backdrop,glm::vec3(glm::inverse(backdrop)*glm::vec4(eye,1)));
    }
    coastArtwork(hud,p.billboardOpen?4.2f*glm::smoothstep(0.f,26.f,p.travel):0.f);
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
    const glm::vec3 stop{-34.7f,ground+1.90f,end-3.35f};
    hud.box(stop-glm::vec3(0,1.04f,0),{.10f,2.15f,.10f},metal);
    hud.box(stop,{2.4f,.63f,.10f},{.14f,.30f,.31f});
    hud.label(L"해안선  ·  종점",stop+glm::vec3(0,0,.057f),{1.04f,0,0},{0,.235f,0},cream);
    // The meadow continues underneath the emerging road.
    for(int i=0;i<88;++i) {
        const float x=-46.f+float((i*43)%97)*.35f,z=end-1.4f-float((i*37)%83)*.16f;
        if(std::abs(x-OfficeRoadPuzzles::coastX(z))<4.2f) continue;
        const glm::vec3 root{x,ground-.22f,z};
        for(int blade=0;blade<3;++blade) {
            const float dx=(blade-1)*.13f,h=.16f+.07f*((i+blade)%4);
            hud.triangle(root+glm::vec3(dx-.055f,0,0),root+glm::vec3(dx+.055f,0,0),
                         root+glm::vec3(dx*1.8f,h,-.03f),{.34f,.40f,.23f});
        }
    }
    hud.flush();
}
inline void emergingRoad(const OfficeRoadPuzzles& p,school::Renderer& hud) {
    const float reach=p.inkReach();
    if(reach<=0.f) return;
    const float mouth=p.boardCenter.z,end=glm::mix(mouth,p.roadEndZ,reach);
    const auto sheetRight=glm::vec3(p.boardModel()[0]);
    auto point=[&](float z,float offset,float height) {
        const float slope=(p.coastX(z-.05f)-p.coastX(z+.05f))/.1f;
        const auto tangentRight=glm::normalize(glm::vec3(1,0,slope));
        const auto right=glm::normalize(glm::mix(sheetRight,tangentRight,glm::smoothstep(0.f,3.f,z-mouth)));
        // The leading edge curls down onto the verge as the picture unrolls.
        const float curl=(1.f-reach)*.55f*glm::smoothstep(end-1.3f,end,z)*glm::smoothstep(0.f,1.f,z-mouth);
        return glm::vec3(p.coastX(z),ground+height+curl,z)+right*offset;
    };
    for(float z=mouth;z<end;z+=.35f) {
        const float next=std::min(end,z+.35f);
        auto strip=[&](float l,float r,float y,glm::vec3 color) {
            quad(hud,point(z,l,y),point(next,l,y),point(next,r,y),point(z,r,y),color);
        };
        strip(-3.5f,3.5f,.003f,{.19f,.25f,.27f});
        for(float x:{-3.15f,3.15f}) strip(x,x+.10f,.018f,{.84f,.84f,.71f});
        if(std::fmod(z-mouth+2.f,6.f)<3.f) strip(-.06f,.06f,.025f,{.87f,.73f,.42f});
    }
    hud.flush();
}
inline void draw(const glm::mat4& projection,const OfficeRoadPuzzles& p,const BoxRenderer& boxes,school::Renderer& hud,int width,int height) {
    const auto eye=p.eye();
    const float framing=1.f-glm::smoothstep(.35f,1.4f,glm::distance(eye,p.carEye()));
    const auto vp=officeCar::driverProjection(projection,framing)*glm::lookAt(eye,eye+p.direction(),glm::vec3(0,1,0));
    glClearColor(.43f,.5f,.53f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);
    officeCity::draw(vp,eye,boxes,47,true);
    quay(vp,eye,boxes,hud);
    bridge(vp,eye,p,boxes,hud);
    hud.begin(vp,eye);
    if(!p.billboardOpen || eye.z>p.boardCenter.z) terminus(hud);
    emergingRoad(p,hud);
    // Railings bound safe foot areas without placing props on their walking lane.
    for(auto range:std::array<glm::vec2,2>{{{p.bridgeStopZ+10.f,p.bankZ+1.f},{p.roadEndZ+11.f,p.roadEndZ+2.f}}}) {
        for(float x:{-39.2f,-25.35f}) {
            hud.line({x,ground+1,range.x},{x,ground+1,range.y},.07f,{.72f,.61f,.34f});
            for(float z=range.x;z>=range.y;z-=3)hud.line({x,ground,z},{x,ground+1.15f,z},.07f,{.29f,.34f,.34f});
        }
        hud.line({-28.f,ground+1,range.x+.4f},{-25.35f,ground+1,range.x+.4f},.07f,{.72f,.61f,.34f});
    }
    hud.flush();
    billboard(vp,eye,p,boxes,hud);
    const auto model=p.model();
    auto onLane=[&](float d) {
        return p.stage==OfficeRoadPuzzles::Stage::BridgeDrive?glm::vec3(p.bridgeX(d),0,p.bridgeStopZ-d):
               glm::vec3(p.coastX(p.posterOriginZ-d),0,p.posterOriginZ-d);
    };
    const float wheel=p.parked()?0.f:officeCar::steeringWheel(onLane(p.travel-.5f),onLane(p.travel),onLane(p.travel+.5f));
    officeCar::drawCar(vp,eye,47,boxes,hud,&model,p.doorAngle(),framing,wheel);
    if(width>0 && height>0) {
        hud.overlay(width,height);
        if(p.parked())hud.panel(width*.5f-1.5f,height*.5f-1.5f,3,3,{.9f,.88f,.75f});
        const auto prompt=p.prompt();const float size=std::max(16.f,height*.026f);
        if(prompt[0])hud.text(prompt,(width-hud.textWidth(prompt,size))*.5f,height*.9f,size);
        hud.flush();glEnable(GL_DEPTH_TEST);
    }
}
}
