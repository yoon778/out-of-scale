#pragma once
#include "OfficeRoadPuzzles.h"

namespace officeRoadDraw {
inline constexpr float ground=officeCity::ground;
inline void quad(school::Renderer& hud,glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 d,glm::vec3 color) {
    quadmesh::face(hud,a,b,c,d,color);
}
inline void wheel(school::Renderer& hud,glm::vec3 p,float angle) {
    const glm::vec3 metal(.26f,.31f,.31f),yellow(.85f,.61f,.27f);
    hud.box(p-glm::vec3(0,.55f,0),{.45f,1.1f,.5f},metal);
    for(int i=0;i<20;++i) {
        const float a=i*glm::two_pi<float>()/20,b=(i+1)*glm::two_pi<float>()/20;
        hud.line(p+glm::vec3(0,std::cos(a)*.32f,std::sin(a)*.32f),p+glm::vec3(0,std::cos(b)*.32f,std::sin(b)*.32f),.045f,yellow);
    }
    for(int i=0;i<3;++i) {
        const float a=angle+i*glm::two_pi<float>()/3;
        hud.line(p,p+glm::vec3(0,std::cos(a)*.32f,std::sin(a)*.32f),.035f,metal);
    }
    hud.line(p,p-glm::vec3(.22f,0,0),.065f,yellow);
}
// Fixed mesh baked from the driver's arrival view. The inspection walk changes
// parallax only on the physical left bank. See design/bake_canal.py.
inline void bridge(const glm::mat4& vp,glm::vec3 eye,const BoxRenderer& boxes,school::Renderer& hud) {
    boxes.begin(vp);
    boxes.drawBox({-34.2f,ground-2.125f,-195.5f},{14.f,.24f,15.f},{.16f,.36f,.40f});
    boxes.drawBox({-34.2f,ground-1.11f,-203.19f},{14.f,1.78f,.36f},{.34f,.38f,.37f});
    boxes.drawBox({-34.2f,ground-1.11f,-187.81f},{14.f,1.78f,.36f},{.28f,.32f,.32f});
    boxes.drawBox({-31,ground-.22f,-195.5f},{4.6f,.44f,15.f},{.26f,.30f,.31f});
    boxes.drawBox({-26.4f,ground-.12f,-195.5f},{2.2f,.46f,15.2f},{.48f,.48f,.44f});
    for(float z=-188;z>=-203;z-=3.f) {
        boxes.drawBox({-25.46f,ground+.58f,z},{.09f,1.16f,.09f},{.33f,.34f,.30f});
    }
    boxes.drawBox({-25.46f,ground+1.12f,-195.5f},{.09f,.09f,15.3f},{.76f,.64f,.39f});
    struct Face { glm::vec3 a,b,c,d,color; };
    static const Face surfaces[]={
#include "OfficeCanalMesh.inc"
    };
    hud.begin(vp,eye);
    for(const auto& f:surfaces) quad(hud,f.a,f.b,f.c,f.d,f.color);
    hud.flush();
}
inline glm::vec3 boardPoint(glm::vec3 point,float angle) {
    const auto center=OfficeRoadPuzzles::boardCenter;
    return center+glm::vec3(glm::rotate(glm::mat4(1),angle,glm::vec3(0,1,0))*glm::vec4(point-center,0));
}
// Perspective painting: project the later road onto a fixed physical sheet.
// The projection remains fixed when the player moves. Once open, draw the source
// geometry itself, so objects behind the frame gain real parallax.
inline glm::vec3 painted(glm::vec3 world,float angle) {
    const glm::vec3 origin(-31,-40,-215);
    const float t=(-227-origin.z)/(world.z-origin.z);
    auto p=origin+(world-origin)*t;p.z=-226.982f;return boardPoint(p,angle);
}
inline void beyond(const glm::mat4& vp,glm::vec3 eye,const OfficeRoadPuzzles& p,const BoxRenderer& boxes,school::Renderer& hud,bool paint) {
    hud.begin(vp,eye);
    GLboolean depthWrites;glGetBooleanv(GL_DEPTH_WRITEMASK,&depthWrites);
    if(paint)glDepthMask(GL_FALSE);
    auto face=[&](glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 d,glm::vec3 color){
        if(paint){
            a=painted(a,p.boardAngle);b=painted(b,p.boardAngle);c=painted(c,p.boardAngle);d=painted(d,p.boardAngle);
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
        boxes.begin(vp);
        for(float z:{-233.f,-241.f,-250.f,-262.f,-278.f})for(float side:{-1.f,1.f}) {
            const float x=-31+side*4.2f;
            boxes.drawBox({x,ground+1.3f,z-.08f},{.2f,2.6f,.2f},{.34f,.3f,.23f});
        }
        boxes.drawBox({-31,ground-.35f,-264},{80,.65f,58},{.55f,.4f,.27f});
        // Grain and a large open mug make the model scale readable after the frame.
        for(int i=0;i<22;++i)boxes.drawBox({-31,ground-.017f,-236-i*2.4f},{80,.012f,.045f},{.43f,.31f,.22f});
        hud.begin(vp,eye);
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
    const glm::vec3 ink{.035f,.19f,.23f},paper{1.f,.94f,.76f},coral{.98f,.34f,.20f};
    hud.quad({0,0,-.08f},{5.72f+spread,0,0},{0,3.04f+spread,0},{.98f,.76f,.56f});
    const glm::vec3 sun{3.94f,.22f,-.06f};
    for(int i=0;i<48;++i) {
        const float a=glm::two_pi<float>()*i/48,b=glm::two_pi<float>()*(i+1)/48;
        hud.triangle(sun,sun+glm::vec3(std::cos(a),std::sin(a),0)*1.13f,
                         sun+glm::vec3(std::cos(b),std::sin(b),0)*1.13f,coral);
    }
    hud.quad({0,-2.f-spread*.5f,-.05f},{5.72f+spread,0,0},{0,1.02f+spread*.5f,0},{.12f,.56f,.58f});
    const glm::vec3 island{.17f,.42f,.45f};
    hud.triangle({-5.72f,-.98f,-.04f},{-5.72f,.11f,-.04f},{-2.9f,-.98f,-.04f},island);
    hud.triangle({-5.5f,-.98f,-.04f},{-3.75f,-.31f,-.04f},{-1.3f,-.98f,-.04f},island);
    for(int i=0;i<5;++i)
        hud.quad({sun.x+.12f*std::sin(float(i)*2),-1.08f-i*.15f,-.03f},{.81f-i*.13f,0,0},{0,.022f,0},paper);
    hud.triangle({-3.93f,-1.40f,-.02f},{-3.28f,-1.40f,-.02f},{-3.28f,-.49f,-.02f},paper);
    hud.triangle({-3.22f,-1.4f,-.02f},{-2.89f,-1.4f,-.02f},{-3.22f,-.78f,-.02f},coral);
    hud.triangle({-4.03f,-1.46f,-.02f},{-2.78f,-1.46f,-.02f},{-3.03f,-1.61f,-.02f},ink);
    hud.flush();
}
// Screen-printed seaside campaign. The artwork sits just behind the projected
// road; the metal frame and printed masthead stay in place as the car enters.
inline void coastFrame(school::Renderer& hud) {
    const glm::vec3 ink{.035f,.19f,.23f},paper{1.f,.94f,.76f};
    const glm::vec3 steel{.19f,.24f,.24f};
    for(float x:{-5.78f,5.78f}) hud.box({x,.01f,-.05f},{.14f,6.24f,.23f},steel);
    for(float y:{-3.05f,3.08f}) hud.box({0,y,-.05f},{11.68f,.13f,.23f},steel);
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
    const auto model=glm::rotate(glm::translate(glm::mat4(1),center),p.boardAngle,glm::vec3(0,1,0));
    hud.begin(vp*model,glm::vec3(glm::inverse(model)*glm::vec4(eye,1)));
    coastFrame(hud);
    if(p.billboardOpen) {
        // Move the print behind the trees along the rays from the entry seat.
        // Its apparent size is continuous at entry; driving now creates parallax.
        const glm::vec3 entry{-31,-40,-215-p.slide};
        const auto backdrop=glm::translate(glm::mat4(1),entry)*glm::scale(glm::mat4(1),glm::vec3(7.f))*
            glm::translate(glm::mat4(1),-entry)*model;
        hud.begin(vp*backdrop,glm::vec3(glm::inverse(backdrop)*glm::vec4(eye,1)));
    }
    coastArtwork(hud,p.billboardOpen?22.f*glm::smoothstep(10.f,15.f,p.travel):0.f);
    hud.begin(vp,eye);
    wheel(hud,p.control(),p.boardAngle*8);
    hud.line(p.control()+glm::vec3(.12f,-.5f,0),{-25.08f,ground+.1f,-227},.07f,{.31f,.36f,.35f});
    hud.line({-25.08f,ground+.1f,-227},center-glm::vec3(0,2.9f,0),.07f,{.31f,.36f,.35f});
    hud.flush();
    beyond(vp,eye,p,boxes,hud,!p.billboardOpen);
}
inline void draw(const glm::mat4& projection,const OfficeRoadPuzzles& p,const BoxRenderer& boxes,school::Renderer& hud,int width,int height) {
    const auto eye=p.eye();
    const float framing=1.f-glm::smoothstep(.35f,1.4f,glm::distance(eye,p.carEye()));
    const auto vp=officeCar::driverProjection(projection,framing)*glm::lookAt(eye,eye+p.direction(),glm::vec3(0,1,0));
    glClearColor(.43f,.5f,.53f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);
    officeCity::draw(vp,eye,boxes,47,true);
    bridge(vp,eye,boxes,hud);
    billboard(vp,eye,p,boxes,hud);
    hud.begin(vp,eye);
    // Railings bound safe foot areas without placing props on their walking lane.
    for(auto range:std::array<glm::vec2,2>{{{-170,-187},{-211,-225}}}) {
        for(float x:{range.x==-170?-39.2f:-33.15f,-25.35f}) {
            hud.line({x,ground+1,range.x},{x,ground+1,range.y},.07f,{.72f,.61f,.34f});
            for(float z=range.x;z>=range.y;z-=3)hud.line({x,ground,z},{x,ground+1.15f,z},.07f,{.29f,.34f,.34f});
        }
        hud.line({-28.f,ground+1,range.x+.4f},{-25.35f,ground+1,range.x+.4f},.07f,{.72f,.61f,.34f});
    }
    hud.flush();
    const auto model=p.model();officeCar::drawCar(vp,eye,47,boxes,hud,&model,p.doorAngle(),framing);
    if(p.heldControl) {
        const auto target=p.control()-glm::vec3(.2f,0,0);
        hud.begin(vp,eye);hud.line(eye+glm::vec3(.2f,-.55f,0),target,.07f,{.32f,.38f,.4f});hud.box(target,{.12f,.09f,.08f},{.7f,.53f,.4f});hud.flush();
    }
    if(width>0 && height>0) {
        hud.overlay(width,height);
        if(p.parked())hud.panel(width*.5f-1.5f,height*.5f-1.5f,3,3,{.9f,.88f,.75f});
        const auto prompt=p.prompt();const float size=std::max(16.f,height*.026f);
        if(prompt[0])hud.text(prompt,(width-hud.textWidth(prompt,size))*.5f,height*.9f,size);
        hud.flush();glEnable(GL_DEPTH_TEST);
    }
}
}
