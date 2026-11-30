#pragma once
#include "OfficeStairSpace.h"
#include "OfficeStairBuilding.h"
#include "OfficeCityStreet.h"
#include "OfficePenroseShowcase.h"

// Boarding transfers to a separate exterior set; gameplay stairs stay indoors.
namespace officeCar {
inline constexpr float boardSeconds=1.2f,sceneAt=.65f,departAt=10.f,revealAt=26.f,cityAt=36.f,duration=58.f;
inline constexpr float roofHeight=2.76f;
inline glm::mat4 driverProjection(glm::mat4 projection,float framing=1.f) {
    // Widen both axes equally so the windshield view keeps its proportions.
    const float scale=glm::mix(1.f,.92f,framing);
    projection[0][0]*=scale;
    projection[1][1]*=scale;
    return projection;
}
inline float fade(float time) {
    if(time<0 || time>1.5f) return 0;
    return time<sceneAt?glm::smoothstep(.15f,.55f,time):1.f-glm::smoothstep(.8f,1.5f,time);
}
inline void shadeScene(school::Renderer& hud,float alpha,int width,int height) {
    if(alpha<=0 || width<=0 || height<=0) return;
    hud.overlay(width,height);
    // panel uses an opaque shader branch. Constant-alpha blending fades the
    // entire rendered frame without changing the shared school renderer.
    GLfloat oldColor[4];glGetFloatv(GL_BLEND_COLOR,oldColor);
    GLint srcRGB,dstRGB,srcAlpha,dstAlpha;
    glGetIntegerv(GL_BLEND_SRC_RGB,&srcRGB);glGetIntegerv(GL_BLEND_DST_RGB,&dstRGB);
    glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcAlpha);glGetIntegerv(GL_BLEND_DST_ALPHA,&dstAlpha);
    const auto blending=glIsEnabled(GL_BLEND);
    glEnable(GL_BLEND);glBlendColor(0,0,0,alpha);glBlendFunc(GL_CONSTANT_ALPHA,GL_ONE_MINUS_CONSTANT_ALPHA);
    hud.panel(0,0,float(width),float(height),{0,0,0});
    glBlendColor(oldColor[0],oldColor[1],oldColor[2],oldColor[3]);
    glBlendFuncSeparate(srcRGB,dstRGB,srcAlpha,dstAlpha);
    if(!blending) glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}
inline void drawFade(school::Renderer& hud,float time,int width,int height) {
    shadeScene(hud,fade(time),width,height);
}
inline glm::vec3 handle(float floor) { return {-2.89f-officeStairSpace::parkingSetback,floor+1.37f,-39.28f}; }
inline glm::vec3 bezier(glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 d,float t) {
    return a*(1-t)*(1-t)*(1-t)+b*3.f*t*(1-t)*(1-t)+c*3.f*t*t*(1-t)+d*t*t*t;
}
inline glm::vec3 offset(float time) {
    if(time<=departAt) return {};
    if(time<revealAt) {
        const float t=glm::smoothstep(0.f,1.f,(time-departAt)/(revealAt-departAt));
        return bezier({0,0,0},{0,0,1.1f},{-10,0,1.1f},{-14,0,0},t);
    }
    if(time>=cityAt) {
        const float elapsed=glm::clamp(time-cityAt,0.f,duration-cityAt);
        // Ease into 6 m/s over three seconds, then pass the city blocks steadily.
        const float distance=elapsed<3.f?elapsed*elapsed:6.f*(elapsed-1.5f);
        return {-16,0,-14-distance};
    }
    const float t=glm::smoothstep(0.f,1.f,(time-revealAt)/(cityAt-revealAt));
    return bezier({-14,0,0},{-16,0,-2.2f},{-16,0,-8},{-16,0,-14},t);
}
inline glm::vec3 routeHeading(float time) {
    if(time<=departAt) return {0,0,1};
    if(time>=cityAt) return {0,0,-1};
    const bool reveal=time<revealAt;
    const float t=glm::smoothstep(0.f,1.f,reveal?(time-departAt)/(revealAt-departAt):(time-revealAt)/(cityAt-revealAt));
    const glm::vec3 ab=reveal?glm::vec3(0,0,1.1f):glm::vec3(-2,0,-2.2f);
    const glm::vec3 bc=reveal?glm::vec3(-10,0,0):glm::vec3(0,0,-5.8f);
    const glm::vec3 cd=reveal?glm::vec3(-4,0,-1.1f):glm::vec3(0,0,-6);
    return glm::normalize(ab*(1-t)*(1-t)+bc*2.f*t*(1-t)+cd*t*t);
}
inline glm::vec3 heading(float time) {
    // Both curves stop at the reveal point; steer across their tangent change
    // while the car is moving slowly instead of snapping the whole cabin.
    if(time>revealAt-1.5f && time<revealAt+1.5f) {
        const auto before=routeHeading(revealAt-1.5f),after=routeHeading(revealAt+1.5f);
        return glm::normalize(glm::mix(before,after,glm::smoothstep(revealAt-1.5f,revealAt+1.5f,time)));
    }
    return routeHeading(time);
}
inline glm::vec3 seat(float time) { return officeStairSpace::observation+offset(time); }
inline glm::vec3 aim(float time) {
    const auto target=officeShowcase::focus;
    const auto look=glm::normalize(target-seat(time)),front=heading(time);
    const float blend=glm::smoothstep(31.f,cityAt,time);
    const float start=std::atan2(look.x,look.z);
    float frontYaw=std::atan2(front.x,front.z);
    if(frontYaw<start) frontYaw+=glm::two_pi<float>();
    const float yaw=glm::mix(start,frontYaw,blend);
    const float pitch=std::asin(look.y)*(1-blend);
    return {std::sin(yaw)*std::cos(pitch),std::sin(pitch),std::cos(yaw)*std::cos(pitch)};
}
inline glm::mat4 carModel(float time) {
    const auto f=heading(time),r=glm::cross(f,glm::vec3(0,1,0));
    glm::mat4 m(1);m[0]=glm::vec4(r,0);m[2]=glm::vec4(f,0);
    m[3]=glm::vec4(seat(time)+r*.35f-glm::vec3(0,1.65f,0),1);
    return m;
}
inline bool blocks(glm::vec3 p) {
    if(p.z>officeStairSpace::exitZ) return false;
    const auto q=glm::vec3(glm::inverse(carModel(0))*glm::vec4(officeStairSpace::galleryPoint(p),1));
    return std::abs(q.x)<1.2f && std::abs(q.z)<2.45f && q.y<2.6f;
}
inline void drawCar(const glm::mat4& vp,glm::vec3 eye,float time,const BoxRenderer& boxes,school::Renderer& hud,const glm::mat4* overrideModel=nullptr,float doorOpen=0,float framing=0) {
    const auto m=overrideModel?*overrideModel:carModel(time);
    boxes.begin(vp*m);
    const glm::vec3 paint{.14f,.24f,.3f},trim{.08f,.11f,.13f},seatColor{.22f,.25f,.24f};
    auto box=[&](glm::vec3 p,glm::vec3 size,glm::vec3 color){boxes.drawBox(p,size,color);};
    box({0,.53f,0},{1.9f,.48f,4.2f},paint);
    box({0,.94f,1.5f},{1.82f,.4f,1.12f},paint);
    box({0,.85f,-1.65f},{1.82f,.45f,.8f},paint);
    for(float x:{-.9f,.9f}) {
        if(x<0 || doorOpen<=0)box({x,1.05f,-.1f},{.08f,.6f,2.6f},paint);
        else {
            const auto door=glm::translate(m,{x,0,1.2f})*glm::rotate(glm::mat4(1),-doorOpen,glm::vec3(0,1,0));
            boxes.begin(vp*door);box({0,1.05f,-1.3f},{.08f,.6f,2.6f},paint);box({.07f,1.37f,-.78f},{.07f,.07f,.28f},{.65f,.67f,.64f});boxes.begin(vp*m);
        }
        const auto windshieldPost=glm::translate(m,{x,glm::mix(1.83f,2.01f,framing),glm::mix(1.f,.84f,framing)})*
            glm::rotate(glm::mat4(1),-.22f*framing,glm::vec3(1,0,0));
        boxes.begin(vp*windshieldPost);
        box({0,0,0},glm::mix(glm::vec3(.065f,1.6f,.065f),glm::vec3(.042f,1.55f,.045f),framing),trim);
        boxes.begin(vp*m);
        box({x,glm::mix(1.83f,2.01f,framing),-1.25f},glm::mix(glm::vec3(.065f,1.6f,.065f),glm::vec3(.05f,1.5f,.05f),framing),trim);
        for(float z:{-1.45f,1.4f}) {
            box({x,.35f,z},{.22f,.66f,.66f},trim);
            box({x*1.015f,.35f,z},{.23f,.35f,.35f},{.52f,.55f,.54f});
        }
        if(x<0 || doorOpen<=0)box({x*1.07f,1.37f,.42f},{.07f,.07f,.28f},{.65f,.67f,.64f});
    }
    for(float x:{-.46f,.46f}) {
        box({x,.82f,-.3f},{.65f,.2f,.7f},seatColor);
        box({x,1.13f,-.64f},{.65f,.65f,.17f},seatColor);
        box({x,1.35f,-.64f},{.36f,.22f,.16f},seatColor);
    }
    box({0,glm::mix(2.6f,roofHeight,framing),glm::mix(-.12f,-.31f,framing)},
        glm::mix(glm::vec3(1.92f,.1f,2.45f),glm::vec3(1.92f,.08f,2.37f),framing),paint);
    box({0,1.13f,.83f},{1.72f,.25f,.34f},trim);
    box({-.35f,1.27f,.65f},{.34f,.12f,.04f},{.2f,.47f,.48f});
    box({0,.75f,2.12f},{1.2f,.13f,.04f},{.95f,.88f,.61f});
    box({0,.72f,-2.12f},{1.2f,.12f,.04f},{.65f,.12f,.08f});
    hud.begin(vp*m,glm::vec3(glm::inverse(m)*glm::vec4(eye,1)));
    for(int i=0;i<24;++i) {
        const float a=i*glm::two_pi<float>()/24,b=(i+1)*glm::two_pi<float>()/24;
        hud.line({-.35f+std::cos(a)*.23f,1.25f+std::sin(a)*.23f,.48f},
                 {-.35f+std::cos(b)*.23f,1.25f+std::sin(b)*.23f,.48f},.035f,trim);
    }
    hud.flush();
}
inline void drawRoad(const glm::mat4& vp,glm::vec3 eye,const BoxRenderer& boxes,school::Renderer& hud,float time=0,bool puzzles=false) {
    officeCity::draw(vp,eye,boxes,time,puzzles);
    boxes.begin(vp);
    boxes.drawBox({-23,-42,-59},{28,.7f,30},{.23f,.27f,.28f});
    boxes.drawBox({-15.5f,-41.68f,-50.6f},{10,.08f,7},{.42f,.46f,.43f});
    // A continuous curve outside the west portal; lane marks follow the ride.
    hud.begin(vp,eye);
    for(float t=departAt;t<cityAt;t+=.35f) {
        const auto a=seat(t)-glm::vec3(0,1.64f,0),b=seat(std::min(t+.35f,cityAt))-glm::vec3(0,1.64f,0);
        if(glm::distance(a,b)<.01f) continue;
        const auto right=glm::cross(glm::normalize(b-a),glm::vec3(0,1,0));
        for(float sign:{-1.f,1.f}) hud.line(a+right*(sign*2.25f),b+right*(sign*2.25f),.07f,{.82f,.73f,.43f});
    }
    hud.flush();
}
}
