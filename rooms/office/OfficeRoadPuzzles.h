#pragma once
#include "OfficeTrafficPuzzle.h"

class OfficeRoadPuzzles {
public:
    enum class Stage { Bridge, BridgeDrive, Billboard, BillboardDrive, Complete };
    static constexpr float openDoorAngle=.7f;
    Stage stage=Stage::Bridge;
    bool started=false,onFoot=false,bridgeBuilt=false,billboardOpen=false;
    int heldControl=0;
    float panelSide=1.15f,panelHeight=.85f,boardAngle=-.28f,slide=-1.2f;
    float travel=0,lookYaw=0,lookPitch=0,boarding=0,driveTime=0;
    glm::vec3 boardingFrom{0},boardingTo{0};
    glm::vec3 foot{-28.5f,-40,-174};
    bool finished() const { return started && stage==Stage::Complete; }
    bool parked() const { return stage==Stage::Bridge || stage==Stage::Billboard; }
    bool bridgeFits() const { return 3.4f-std::abs(panelSide)*2.f>=3.f && std::abs(panelHeight*.6f)<=.12f; }
    bool pictureFits() const { return std::abs(boardAngle)<.075f && std::abs(slide)<.32f; }
    void begin() { if(!started) {*this=OfficeRoadPuzzles{};started=true;} }
    glm::vec3 carEye() const {
        if(stage==Stage::Bridge) return {-31,-40,-174};
        if(stage==Stage::BridgeDrive) return {-31,-40,-174-travel};
        if(stage==Stage::Billboard) return {-31,-40,-215-slide};
        return {-31,-40,-215-travel};
    }
    glm::vec3 eye() const {
        if(boarding>0) {const float u=glm::smoothstep(0.f,1.f,1.f-boarding/.65f);return glm::mix(boardingFrom,boardingTo,u);}
        return onFoot?foot:carEye();
    }
    float doorAngle() const {
        if(boarding<=0) return onFoot?openDoorAngle:0.f;
        const float t=1.f-boarding/.65f;
        return openDoorAngle*(onFoot?glm::smoothstep(0.f,.55f,t):1.f-glm::smoothstep(.45f,1.f,t));
    }
    glm::vec3 direction() const { return {std::sin(lookYaw)*std::cos(lookPitch),std::sin(lookPitch),-std::cos(lookYaw)*std::cos(lookPitch)}; }
    glm::mat4 model() const {auto m=glm::mat4(1);m[2]=glm::vec4(0,0,-1,0);m[3]=glm::vec4(carEye()+glm::vec3(.35f,-1.65f,0),1);return m;}
    glm::vec3 control(int id) const {
        if(id==1) return {-25.2f,-40.5f,-179};
        if(id==2) return {-25.2f,-40.5f,-182};
        return {-25.2f,-40.5f,-221};
    }
    glm::vec3 door() const {
        auto local=glm::vec3(.963f,1.37f,.42f);
        if(onFoot)local=glm::vec3(.9f,0,1.2f)+glm::vec3(glm::rotate(glm::mat4(1),-openDoorAngle,glm::vec3(0,1,0))*glm::vec4(.07f,1.37f,-.78f,0));
        return glm::vec3(model()*glm::vec4(local,1));
    }
    bool aims(glm::vec3 at,float reach=2.6f) const {auto d=at-eye();return glm::length(d)<reach && glm::dot(glm::normalize(d),direction())>.94f;}
    bool footClear(glm::vec3 p) const {
        const float front=stage==Stage::Bridge?-187.f:-225.f,back=stage==Stage::Bridge?-170.f:-211.f;
        if(p.x< -32.8f || p.x> -25.7f || p.z<front || p.z>back) return false;
        const auto c=carEye();if(std::abs(p.x-(c.x+.35f))<1.28f && std::abs(p.z-c.z)<2.5f) return false;
        if(onFoot) {
            const glm::vec2 a(c.x+1.25f,c.z-1.2f),b=a+glm::vec2(std::sin(openDoorAngle)*2.6f,std::cos(openDoorAngle)*2.6f),at(p.x,p.z);
            const float t=glm::clamp(glm::dot(at-a,b-a)/glm::dot(b-a,b-a),0.f,1.f);
            if(glm::distance(at,a+(b-a)*t)<.23f)return false;
        }
        for(int i=1;i<=3;++i) if(glm::distance(glm::vec2(p.x,p.z),glm::vec2(control(i).x,control(i).z))<.45f) return false;
        return true;
    }
    void interact() {
        if(!parked() || boarding>0) return;
        if(heldControl) {heldControl=0;return;}
        if(!onFoot) {if(aims(door(),2.f)){boardingFrom=eye();onFoot=true;foot=carEye()+glm::vec3(2.5f,0,-.42f);boardingTo=foot;boarding=.65f;}return;}
        if(aims(door(),3.f)){boardingFrom=eye();onFoot=false;boardingTo=carEye();boarding=.65f;return;}
        for(int i=1;i<=3;++i) if(((stage==Stage::Bridge && i<3)||(stage==Stage::Billboard && i==3)) && aims(control(i))) {heldControl=i;return;}
    }
    void look(float dx,float dy) {
        if(heldControl==1) panelSide=glm::clamp(panelSide+dx*.006f,-1.5f,1.5f);
        else if(heldControl==2) panelHeight=glm::clamp(panelHeight+dx*.006f,-1.5f,1.5f);
        else if(heldControl==3) boardAngle=glm::clamp(boardAngle+dx*.0025f,-.5f,.5f);
        else {lookYaw=std::remainder(lookYaw+dx*.0025f,glm::two_pi<float>());lookPitch=glm::clamp(lookPitch-dy*.0025f,-1.2f,1.2f);}
    }
    void update(float dt,float forward,float side) {
        if(!started || dt<=0) return;
        dt=std::min(dt,.1f);
        if(boarding>0){boarding=std::max(0.f,boarding-dt);return;}
        if(onFoot) {
            if(heldControl) return;
            auto move=glm::vec3(std::sin(lookYaw)*forward+std::cos(lookYaw)*side,0,-std::cos(lookYaw)*forward+std::sin(lookYaw)*side);
            if(glm::length(move)>1)move=glm::normalize(move);
            move*=3.2f*dt;
            for(int axis:{0,2}){auto next=foot;next[axis]+=move[axis];if(footClear(next))foot=next;}
            return;
        }
        if(stage==Stage::Bridge) {
            if(bridgeFits() && forward>.5f && glm::dot(direction(),glm::vec3(0,0,-1))>.9f){bridgeBuilt=true;stage=Stage::BridgeDrive;travel=0;driveTime=0;}
        } else if(stage==Stage::BridgeDrive) {
            constexpr float ramp=.8f,total=39.8f/5.f+ramp;
            driveTime=std::min(total,driveTime+dt);
            travel=driveTime<ramp?2.5f*driveTime*driveTime/ramp:
                (driveTime>total-ramp?39.8f-2.5f*(total-driveTime)*(total-driveTime)/ramp:5.f*(driveTime-ramp*.5f));
            if(driveTime>=total)travel=39.8f;
            if(travel>=39.8f){stage=Stage::Billboard;travel=0;}
        } else if(stage==Stage::Billboard) {
            slide=glm::clamp(slide+forward*1.4f*dt,-2.f,2.f);
            if(pictureFits() && forward>.5f && glm::dot(direction(),glm::vec3(0,0,-1))>.94f){billboardOpen=true;stage=Stage::BillboardDrive;travel=slide;driveTime=0;}
        } else if(stage==Stage::BillboardDrive) {
            const auto distance=[](float t){return t<.8f?2.5f*t*t:4.f*(t-.4f);};
            travel=std::min(48.f,travel+distance(driveTime+dt)-distance(driveTime));
            driveTime+=dt;
            if(travel>=48)stage=Stage::Complete;
        }
    }
    const wchar_t* prompt() const {
        if(boarding>0) return L"";
        if(heldControl) return L"마우스 좌우 · 조절     E · 놓기";
        if(parked() && aims(door(),onFoot?3.f:2.f)) return onFoot?L"E · 탑승":L"E · 하차";
        if(onFoot)for(int i=1;i<=3;++i)if(((stage==Stage::Bridge && i<3)||(stage==Stage::Billboard && i==3)) && aims(control(i))) return i==1?L"E · 좌우 권양기":i==2?L"E · 높이 권양기":L"E · 광고판 회전";
        if(!onFoot && stage==Stage::Bridge && bridgeFits())return L"W · 이어진 길로 출발";
        if(!onFoot && stage==Stage::Billboard)return L"W / S · 관찰 위치 조절";
        return L"";
    }
};
