#pragma once
#include "OfficeTrafficPuzzle.h"
#include "OfficeRoadDraw.h"
#include "../shared/QuadMesh.h"
namespace officeTrafficDraw {
inline constexpr glm::vec2 mirrorHalfSize{.36f,.16f};
// As in the school corridor, each point leaves the picture along its original sight ray.
inline glm::vec3 formingPoint(glm::vec3 point,glm::vec3 designEye,float depth) {
    constexpr float plane=-23.f; // Alley surfaces share an edge here with the fixed apron.
    if(point.x<=plane || depth>=1.f) return point;
    const auto ray=point-designEye;
    const float distance=plane-designEye.x;
    // Interpolate inverse depth so straight edges stay straight and overlapping faces keep their order.
    return designEye+ray*(distance/glm::mix(ray.x,distance,.16f+.84f*depth));
}
inline void alley(school::Renderer& hud,const OfficeTrafficPuzzle& state,float depth) {
    struct Surface {glm::vec3 a,b,c,d,color;};
    static const Surface surfaces[]={
#include "OfficeAlleyMesh.inc"
    };
    const auto eye=state.virtualEye(0,0);
    for(const auto& face:surfaces)
        quadmesh::face(hud,formingPoint(face.a,eye,depth),formingPoint(face.b,eye,depth),
                       formingPoint(face.c,eye,depth),formingPoint(face.d,eye,depth),face.color);
    hud.flush();
}
inline void scenery(const glm::mat4& vp,glm::vec3 eye,float time,const OfficeTrafficPuzzle& state,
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
    const float opening=glm::smoothstep(0.f,1.f,state.formation);
    // Through the glass, horizontal slats blend into a picture at the matched angle.
    // Only confirmation rolls up the physical shutter and moves that picture into the yard.
    const float reveal=reflection?state.reflectedOpening():0.f;
    const float bottom=4.28f*opening,top=4.3f;
    for(int i=0;i<18 && reveal<1.f;++i) {
        const float y0=glm::mix(bottom,top,i/18.f),y1=glm::mix(bottom,top,(i+1)/18.f);
        const float height=(y1-y0)*(1.f-reveal);
        const float y=(y0+y1)*.5f;
        box({-23,y,-112},{.22f,height,9.8f},{.37f,.43f,.43f});
        box({-23.13f,y+height*.40f,-112},{.025f,height*.13f,9.7f},dark);
    }
    const float height=state.gateTop()-ground;
    const float covered=1.f-std::max(opening,reveal);
    if(covered>0) {
        const float width=4.8f*covered,z=-119.6f+width*.5f-1.6f*opening;
        box({state.nearGateX+.075f,height*.5f,z},{.15f,height,width},{.34f,.39f,.38f});
        for(float post=z-width*.5f+.12f;post<z+width*.5f;post+=.30f)
            box({state.nearGateX+.007f,height*.5f,post},{.018f,height-.09f,.035f},{.28f,.34f,.34f});
    }
    hud.begin(vp,eye);
    alley(hud,state,(reflection || state.connected)?opening:1.f);
    boxes.begin(vp);
    box({-12,1.6f,-131},{.3f,3.2f,20},wall);
    box({-22,1.6f,-135},{.3f,3.2f,22},wall);
    hud.begin(vp,eye);
    hud.sign(L"서비스 출입",{-23.4f,ground+4.47f,-112},{0,0,1.6f},{0,.19f,0});hud.flush();
    // Different bodies, wheelbases, colours, spacing and lane offsets.
    struct Vehicle {float x,z,length,height;glm::vec3 color;};
    const float tailZ=(state.stage==OfficeTrafficPuzzle::Stage::Approach?state.seatEye(time).z:state.stopEye().z)+14.f;
    const Vehicle cars[]{
        {-31,-125.8f,4.1f,1.4f,{.44f,.18f,.16f}},
        {-30.8f,-131.1f,4.6f,1.65f,{.53f,.58f,.58f}},
        {-31.05f,tailZ,4.8f,1.85f,{.25f,.38f,.41f}}};
    boxes.begin(vp);
    for(const auto& c:cars) {
        box({c.x,.65f,c.z},{1.9f,.75f,c.length},c.color);
        box({c.x,(c.height+.8f)*.5f,c.z+.12f},{1.72f,c.height-.8f,c.length*.6f},c.color);
        box({c.x,c.height-.23f,c.z+c.length*.305f},{1.48f,.45f,.025f},{.13f,.23f,.27f});
        for(float x:{-.97f,.97f}) for(float z:{-.32f,.32f})
            box({c.x+x,.36f,c.z+c.length*z},{.2f,.7f,.7f},dark);
        for(float x:{-.7f,.7f}) {
            box({c.x+x,.8f,c.z+c.length*.5f+.02f},{.29f,.16f,.04f},{1.f,.12f,.045f});
            box({c.x+x,.78f,c.z-c.length*.5f-.02f},{.30f,.15f,.04f},{.98f,.89f,.65f});
        }
    }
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
    if(state.stage==OfficeTrafficPuzzle::Stage::Departing && eye.z < -153.f)
        officeRoadDraw::bridge(vp,eye,OfficeRoadPuzzles{},boxes,hud);
    const auto model=state.model(time);officeCar::drawCar(vp,eye,time,boxes,hud,&model,0,1);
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
