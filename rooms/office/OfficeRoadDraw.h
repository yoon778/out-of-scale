#pragma once
#include "OfficeRoadPuzzles.h"

namespace officeRoadDraw {
inline constexpr float ground=officeCity::ground;
inline void quad(school::Renderer& hud,glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 d,glm::vec3 color) {
    hud.triangle(a,b,c,color);hud.triangle(a,c,d,color);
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
inline void bridge(const glm::mat4& vp,glm::vec3 eye,const OfficeRoadPuzzles& p,const BoxRenderer& boxes,school::Renderer& hud) {
    const float half=1.7f-std::abs(p.panelSide),offset=p.panelHeight*.6f;
    boxes.begin(vp);
    for(float side:{-1.f,1.f}) {
        // Suspended facade panels border a negative road shape at different depths.
        for(int n=0;n<2;++n) {
            const float x=-31+side*(half+1.6f),z=-191.5f-n*7.f;
            boxes.drawBox({x,ground+1.8f+offset,z},{3.2f,3.6f,5.5f},{.48f,.53f,.52f});
            for(int k=0;k<3;++k)boxes.drawBox({x,ground+.6f+k*1.05f+offset,z+2.76f},{2.95f,.035f,.02f},{.29f,.36f,.37f});
        }
        boxes.drawBox({-31+side*5.6f,ground+3,-195.5f},{.25f,6,17.5f},{.29f,.34f,.33f});
    }
    boxes.drawBox({-31,ground+6.1f,-195.5f},{11.6f,.3f,.35f},{.78f,.58f,.27f});
    // Preview becomes a solid slab only when both clearance and elevation fit.
    if(p.bridgeBuilt || p.bridgeFits()) {
        boxes.drawBox({-31,ground-.16f,-195.5f},{half*2,.32f,15.1f},{.34f,.43f,.44f});
        for(float side:{-1.f,1.f})boxes.drawBox({-31+side*(half-.15f),ground+.02f,-195.5f},{.08f,.025f,15},{.92f,.83f,.56f});
        for(float z=-190;z> -203;z-=3)boxes.drawBox({-31,ground+.025f,z},{.1f,.03f,1.6f},{.82f,.82f,.72f});
    }
    hud.begin(vp,eye);
    for(float side:{-1.f,1.f}) {
        const float x=-31+side*half;
        hud.line({x,ground+offset,-188},{x,ground+offset,-203},.075f,{.85f,.83f,.64f});
        for(float z:{-191.5f,-198.5f})hud.line({x+side*1.6f,ground+3.6f+offset,z},{x+side*1.6f,ground+6.1f,z},.035f,{.17f,.22f,.23f});
    }
    for(int i=1;i<=2;++i) {
        auto c=p.control(i);wheel(hud,c,(i==1?p.panelSide:p.panelHeight)*4);
        hud.line(c+glm::vec3(.1f,-.4f,0),{-25.3f,ground+6.1f,c.z},.035f,{.2f,.26f,.26f});
        hud.line({-25.3f,ground+6.1f,c.z},{-25.3f,ground+6.1f,-195.5f},.035f,{.2f,.26f,.26f});
        hud.sign(i==1?L"↔":L"↕",c+glm::vec3(-.03f,.53f,0),{0,0,.25f},{0,.19f,0});
    }
    hud.flush();
}
inline glm::vec3 boardPoint(glm::vec3 point,float angle) {
    const glm::vec3 center(-31,ground+3,-227);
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
    int layer=0;
    auto face=[&](glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 d,glm::vec3 color){
        if(paint){
            const auto bias=glm::vec3(glm::rotate(glm::mat4(1),p.boardAngle,glm::vec3(0,1,0))*glm::vec4(0,0,.001f*++layer,0));
            a=painted(a,p.boardAngle)+bias;b=painted(b,p.boardAngle)+bias;c=painted(c,p.boardAngle)+bias;d=painted(d,p.boardAngle)+bias;
        }
        quad(hud,a,b,c,d,color);
    };
    face({-34.5f,ground,-227},{-27.5f,ground,-227},{-27.5f,ground,-290},{-34.5f,ground,-290},{.19f,.25f,.27f});
    for(float x:{-34.15f,-27.85f})face({x,ground+.012f,-227},{x+.1f,ground+.012f,-227},{x+.1f,ground+.012f,-290},{x,ground+.012f,-290},{.84f,.84f,.71f});
    for(float z=-229;z> -289;z-=6)face({-31.06f,ground+.018f,z},{-30.94f,ground+.018f,z},{-30.94f,ground+.018f,z-3},{-31.06f,ground+.018f,z-3},{.87f,.73f,.42f});
    for(float z:{-233.f,-241.f,-250.f,-262.f,-278.f})for(float side:{-1.f,1.f}) {
        const float x=-31+side*4.2f;
        face({x-.1f,ground,z},{x+.1f,ground,z},{x+.1f,ground+2.6f,z},{x-.1f,ground+2.6f,z},{.34f,.3f,.23f});
        face({x-1,ground+1.9f,z},{x+1,ground+1.9f,z},{x+.65f,ground+4.6f,z},{x-.65f,ground+4.6f,z},{.22f,.4f,.33f});
    }
    // The same closed doorway is part of the painting. Its panels slide apart
    // on the real road, before the vehicle reaches the original handoff point.
    constexpr float exitZ = OfficeRoadPuzzles::billboardStartZ - OfficeRoadPuzzles::exitTravel;
    constexpr float doorZ = exitZ + 1.0f;
    const float opening = paint ? 0.f : glm::smoothstep(OfficeRoadPuzzles::exitTravel - 11.f,
                                                        OfficeRoadPuzzles::exitTravel - 5.f, p.travel);
    auto panel = [&](float left, float right, float bottom, float top, float z, glm::vec3 color) {
        face({-31.f + left,ground + bottom,z}, {-31.f + right,ground + bottom,z},
             {-31.f + right,ground + top,z}, {-31.f + left,ground + top,z}, color);
    };
    panel(-2.8f,2.8f,0,4.1f,exitZ-.3f,{1.9f,1.87f,1.82f});
    for (float side : {-1.f, 1.f}) {
        const float center = side * (1.4f + 2.8f * opening);
        panel(center-1.4f, center+1.4f, 0, 4.1f, doorZ, {.29f,.34f,.35f});
        const float handle = center - side * .93f;
        panel(handle-.04f, handle+.04f, 1.1f, 2.0f, doorZ+.025f, {.85f,.79f,.63f});
        const float pocket = side * 4.3f;
        panel(pocket-1.5f, pocket+1.5f, 0, 4.15f, doorZ+.08f, {.22f,.26f,.27f});
    }
    panel(-5.8f,5.8f,4.1f,4.45f,doorZ+.1f,{.27f,.32f,.33f});
    hud.flush();
    if(!paint) {
        boxes.begin(vp);
        for(float z:{-233.f,-241.f,-250.f,-262.f,-278.f})for(float side:{-1.f,1.f}) {
            const float x=-31+side*4.2f;
            boxes.drawBox({x,ground+1.3f,z-.08f},{.2f,2.6f,.2f},{.34f,.3f,.23f});
            boxes.drawBox({x,ground+3.1f,z-.4f},{1.9f,2.4f,.8f},{.22f,.4f,.33f});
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
inline void billboard(const glm::mat4& vp,glm::vec3 eye,const OfficeRoadPuzzles& p,const BoxRenderer& boxes,school::Renderer& hud) {
    const glm::vec3 center(-31,ground+3,-227),right=boardPoint(center+glm::vec3(1,0,0),p.boardAngle)-center;
    hud.begin(vp,eye);
    for(float side:{-1.f,1.f}) hud.line(center+right*(side*4.3f)-glm::vec3(0,3.15f,0),center+right*(side*4.3f)+glm::vec3(0,3.2f,0),.22f,{.25f,.3f,.31f});
    for(float y:{-3.1f,3.15f})hud.line(center-right*4.4f+glm::vec3(0,y,0),center+right*4.4f+glm::vec3(0,y,0),.2f,{.25f,.3f,.31f});
    hud.sign(L"도시 너머, 새로운 일상",center+glm::vec3(0,2.65f,.04f),right*3.4f,{0,.24f,0});
    wheel(hud,p.control(3),p.boardAngle*8);
    hud.line(p.control(3)+glm::vec3(.12f,-.5f,0),{-25.08f,ground+.1f,-227},.07f,{.31f,.36f,.35f});
    hud.line({-25.08f,ground+.1f,-227},center-glm::vec3(0,2.9f,0),.07f,{.31f,.36f,.35f});
    if(!p.billboardOpen)hud.quad(center,right*4.2f,{0,3.05f,0},{.45f,.59f,.64f});
    hud.flush();
    beyond(vp,eye,p,boxes,hud,!p.billboardOpen);
}
inline void draw(const glm::mat4& projection,const OfficeRoadPuzzles& p,const BoxRenderer& boxes,school::Renderer& hud,int width,int height) {
    const auto eye=p.eye();
    const auto vp=projection*glm::lookAt(eye,eye+p.direction(),glm::vec3(0,1,0));
    glClearColor(.43f,.5f,.53f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);
    officeCity::draw(vp,eye,boxes,47,true);
    bridge(vp,eye,p,boxes,hud);
    billboard(vp,eye,p,boxes,hud);
    hud.begin(vp,eye);
    // Railings bound safe foot areas without placing props on their walking lane.
    for(auto range:std::array<glm::vec2,2>{{{-170,-187},{-211,-225}}}) {
        for(float x:{-33.15f,-25.35f}) {
            hud.line({x,ground+1,range.x},{x,ground+1,range.y},.07f,{.72f,.61f,.34f});
            for(float z=range.x;z>=range.y;z-=3)hud.line({x,ground,z},{x,ground+1.15f,z},.07f,{.29f,.34f,.34f});
        }
        hud.line({-28.f,ground+1,range.x+.4f},{-25.35f,ground+1,range.x+.4f},.07f,{.72f,.61f,.34f});
    }
    // The edge rail leaves the eventual vehicle corridor clear.
    for(float x:{-36.f,-26.f})hud.line({x,ground+1,-187.5f},{x+(x< -31?2.5f:0.f),ground+1,-187.5f},.1f,{.8f,.62f,.29f});
    hud.flush();
    const auto model=p.model();officeCar::drawCar(vp,eye,47,boxes,hud,&model,OfficeRoadPuzzles::openDoorAngle*(p.onFoot?1.f:p.boarding/.65f));
    if(p.heldControl) {
        const auto target=p.control(p.heldControl)-glm::vec3(.2f,0,0);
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
