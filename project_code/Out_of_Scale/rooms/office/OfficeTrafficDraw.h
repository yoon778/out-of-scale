#pragma once
#include "OfficeTrafficPuzzle.h"
namespace officeTrafficDraw {
inline constexpr glm::vec2 mirrorHalfSize{.36f,.16f};
inline void scenery(const glm::mat4& vp,glm::vec3 eye,const OfficeTrafficPuzzle& state,
                    const BoxRenderer& boxes,school::Renderer& hud,bool reflection=false) {
    boxes.begin(vp);
    const float ground=officeCity::ground;
    auto box=[&](glm::vec3 p,glm::vec3 size,glm::vec3 color){p.y+=ground;boxes.drawBox(p,size,color);};
    const glm::vec3 road(.18f,.22f,.24f),wall(.48f,.51f,.47f),dark(.12f,.18f,.2f);
    // Service lane joins the existing cross street. Two city buildings are set back.
    box({-17,-.04f,-136},{7,.08f,52},road);
    box({-25,-.03f,-158},{21,.06f,10},road);
    for(float z=-116;z>-153;z-=5) box({-17,.015f,z},{.1f,.025f,2.f},{.78f,.73f,.51f});
    box({-23,2.2f,-117.4f},{.7f,4.4f,1.f},wall);
    box({-23,2.2f,-106.6f},{.7f,4.4f,1.f},wall);
    box({-23,4.5f,-112},{.7f,.6f,11.8f},dark);
    const float opening=reflection?1.f:glm::smoothstep(0.f,1.f,state.formation);
    const float bottom=4.f*opening, top=4.3f;
    box({-23,(top+bottom)*.5f,-112},{.22f,top-bottom,9.8f},{.37f,.43f,.43f});
    for(float h=bottom+.12f;h<top;h+=.25f)
        box({-23.13f,h,-112},{.025f,.035f,9.7f},dark);
    const auto joint=state.gate();
    const auto start=joint-glm::vec3(0,0,2);
    const auto stripeStart=glm::mix(state.nearStripe(start),start,state.formation);
    const auto stripeEnd=glm::mix(state.nearStripe(joint),joint,state.formation);
    const auto marker=(stripeStart+stripeEnd)*.5f;
    const glm::vec3 stripe(1.f,.82f,.28f);
    if(state.formation<1.f) {
        boxes.drawBox({marker.x+.09f,(marker.y+ground)*.5f,marker.z},{.06f,marker.y-ground,.06f},dark);
    }
    hud.begin(vp,eye);
    hud.line(stripeStart,stripeEnd,.085f,stripe);
    if(reflection || opening>0)
        hud.line(joint,joint+glm::vec3(0,0,2),.25f,stripe);
    hud.flush();
    boxes.begin(vp);
    if(state.formation>0) {
        const float length=12.f*glm::smoothstep(0.f,1.f,state.formation);
        box({-28.f+length*.5f,.012f,-112},{length,.024f,4.2f},road);
        for(float z:{-113.9f,-110.1f})
            box({-28.f+length*.5f,.036f,z},{length,.025f,.10f},stripe);
    }
    box({-15,3.5f,-112},{.5f,.08f,1.6f},{.95f,.85f,.56f});
    box({-12,2.4f,-112},{.3f,4.8f,10.5f},{.29f,.44f,.41f});
    box({-12.18f,3.6f,-112},{.03f,.12f,7.5f},{.98f,.85f,.51f});
    box({-12,1.6f,-131},{.3f,3.2f,20},wall);
    box({-22,1.6f,-135},{.3f,3.2f,22},wall);
    hud.begin(vp,eye);
    hud.sign(L"우회 ↶",{-12.2f,ground+1.7f,-112},{0,0,2.5f},{0,.6f,0});
    hud.line({-20,ground+.03f,-112},{-16,ground+.03f,-112},.14f,{.9f,.78f,.41f});
    hud.line({-16,ground+.03f,-112},{-16,ground+.03f,-119},.14f,{.9f,.78f,.41f});
    hud.sign(L"서비스 출입",{-23.4f,ground+4.47f,-112},{0,0,1.6f},{0,.19f,0});hud.flush();
    // Different bodies, wheelbases, colours, spacing and lane offsets.
    struct Vehicle {float x,z,length,height;glm::vec3 color;};
    const Vehicle cars[]{
        {-31,-123,4.1f,1.4f,{.44f,.18f,.16f}},
        {-31.3f,-130,5.3f,2.45f,{.72f,.7f,.59f}},
        {-30.9f,-139,7.3f,2.7f,{.2f,.4f,.4f}},
        {-36.7f,-119,4.5f,1.45f,{.5f,.55f,.57f}},
        {-36.4f,-126.5f,4.f,1.35f,{.21f,.27f,.34f}},
        {-36.8f,-133.5f,5.2f,2.35f,{.53f,.44f,.31f}},
        {-36.5f,-143,4.4f,1.5f,{.52f,.55f,.47f}}};
    boxes.begin(vp);
    for(const auto& c:cars) {
        box({c.x,.65f,c.z},{1.9f,.75f,c.length},c.color);
        box({c.x,(c.height+.8f)*.5f,c.z+.12f},{1.72f,c.height-.8f,c.length*.6f},c.color);
        box({c.x,c.height-.23f,c.z+c.length*.305f},{1.48f,.45f,.025f},{.13f,.23f,.27f});
        for(float x:{-.97f,.97f}) for(float z:{-.32f,.32f})
            box({c.x+x,.36f,c.z+c.length*z},{.2f,.7f,.7f},dark);
        for(float x:{-.7f,.7f}) box({c.x+x,.8f,c.z+c.length*.5f+.02f},{.26f,.16f,.04f},{.9f,.15f,.075f});
    }
    for(float x=-39;x< -28;x+=2) {
        box({x,.8f,-150},{1.8f,.35f,.3f},{.78f,.62f,.28f});
        box({x,.37f,-150},{.13f,.74f,.3f},dark);
    }
    hud.begin(vp,eye);hud.sign(L"도로 공사",{-34,ground+2.6f,-150},{2.1f,0,0},{0,.36f,0});hud.flush();
}
inline void draw(const glm::mat4& projection,float time,const OfficeTrafficPuzzle& state,
                 const BoxRenderer& boxes,school::Renderer& hud,int width,int height) {
    const bool showUI=width>0;
    GLint viewport[4],framebuffer=0;glGetIntegerv(GL_VIEWPORT,viewport);glGetIntegerv(GL_FRAMEBUFFER_BINDING,&framebuffer);
    if(width<=0) width=viewport[2];
    if(height<=0) height=viewport[3];
    const auto eye=state.eye(time),direction=state.direction(time);
    const auto driverProjection=officeCar::driverProjection(projection);
    const auto vp=driverProjection*glm::lookAt(eye,eye+direction,glm::vec3(0,1,0));
    const auto center=state.mirrorCenter(time),normal=state.mirrorNormal(time);
    const auto right=glm::normalize(glm::cross(glm::vec3(0,1,0),normal)),up=glm::normalize(glm::cross(normal,right));
    const auto reflectedEye=school::Renderer::reflectPoint(eye,center,normal);
    const auto reflectedDirection=direction-2.f*glm::dot(direction,normal)*normal;
    const auto reflectedUp=glm::vec3(0,1,0)-2.f*glm::dot(glm::vec3(0,1,0),normal)*normal;
    const auto reflectionVP=driverProjection*glm::lookAt(reflectedEye,reflectedEye+reflectedDirection,reflectedUp);
    hud.beginReflection();
    officeCar::drawRoad(reflectionVP,reflectedEye,boxes,hud,time,true);
    scenery(reflectionVP,reflectedEye,state,boxes,hud,true);
    hud.endReflection(width,height);
    glBindFramebuffer(GL_FRAMEBUFFER,framebuffer);
    glClearColor(.43f,.5f,.53f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    officeCar::drawRoad(vp,eye,boxes,hud,time,true);
    scenery(vp,eye,state,boxes,hud);
    const auto model=state.model(time);officeCar::drawCar(vp,eye,time,boxes,hud,&model,0,1);
    hud.begin(vp,eye);
    auto mount=center-state.heading(time)*.23f;
    mount.y=model[3].y+officeCar::roofHeight-.04f;
    hud.line(center,mount,.035f,{.12f,.16f,.17f});
    hud.quad(center,right*mirrorHalfSize.x,up*mirrorHalfSize.y,{.09f,.13f,.14f});hud.flush();
    hud.mirror(center+normal*.008f,right*.33f,up*.128f,reflectionVP);
    const auto prompt=state.prompt(time);
    if(showUI && prompt[0]) {hud.overlay(width,height);const float size=std::max(16.f,height*.026f);
        hud.text(prompt,(width-hud.textWidth(prompt,size))*.5f,height*.9f,size);hud.flush();glEnable(GL_DEPTH_TEST);}
}
}
