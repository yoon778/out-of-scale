#pragma once
#include "OfficeTrafficPuzzle.h"

class OfficeRoadPuzzles {
public:
    enum class Stage { Bridge, BridgeDrive, Billboard, BillboardDrive, Complete };
    static constexpr float openDoorAngle=.7f;
    static constexpr glm::vec3 boardCenter{-22.6f,officeCity::ground+3,-234};
    static constexpr float roadEndZ=officeCity::terminusZ;
    static constexpr float coastSlope=(boardCenter.x+31.f)/(-215.f-boardCenter.z);
    // Cubic from the last metre of asphalt to the poster, tangent to both roads.
    static float coastX(float z) {
        const float span=roadEndZ-boardCenter.z;
        if(z<=boardCenter.z) return boardCenter.x+coastSlope*(boardCenter.z-z);
        const float t=glm::clamp((roadEndZ-z)/span,0.f,1.f);
        return glm::mix(-31.f,boardCenter.x,t*t*(3.f-2.f*t))+span*coastSlope*t*t*(t-1.f);
    }
    Stage stage=Stage::Bridge;
    bool started=false,onFoot=false,bridgeCrossing=false,billboardOpen=false;
    int heldControl=0;
    static constexpr float leftEye=-35.6f,rightEye=-31.f;
    float laneX=leftEye,approach=0;
    float boardAngle=-.28f,slide=-1.2f;
    float travel=0,lookYaw=0,lookPitch=0,boarding=0,driveTime=0;
    glm::vec3 boardingFrom{0},boardingTo{0};
    glm::vec3 foot{-28.5f,-40,-174};
    bool finished() const { return started && stage==Stage::Complete; }
    bool parked() const { return stage==Stage::Bridge || stage==Stage::Billboard; }
    bool safeLane() const { return std::abs(laneX-rightEye)<.35f; }
    bool pictureFits() const { return std::abs(boardAngle)<.075f && std::abs(slide)<.32f; }
    float inkReach() const {
        const float angleFit=1.f-glm::smoothstep(.075f,.28f,std::abs(boardAngle));
        const float distanceFit=1.f-.14f*glm::smoothstep(.32f,1.2f,std::abs(slide));
        return billboardOpen?1.f:angleFit*distanceFit;
    }
    glm::mat4 boardModel() const {
        const float remaining=std::copysign(std::max(0.f,std::abs(boardAngle)-.075f),boardAngle);
        return glm::rotate(glm::translate(glm::mat4(1),boardCenter+glm::vec3(0,(1.f-inkReach())*.95f,0)),
                           -std::atan(coastSlope)+remaining*3.0f,glm::vec3(0,1,0));
    }
    void begin() { if(!started) {*this=OfficeRoadPuzzles{};started=true;} }
    glm::vec3 carEye() const {
        if(stage==Stage::Bridge) return {laneX,-40,-180-approach};
        if(stage==Stage::BridgeDrive) return {glm::mix(laneX,rightEye,glm::smoothstep(0.f,8.f,travel)),-40,-180-travel};
        if(stage==Stage::Billboard) return {-31,-40,-215-slide};
        const float z=-215-travel;
        return {coastX(z),-40,z};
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
    float coastHeading() const {
        if(stage!=Stage::BillboardDrive && stage!=Stage::Complete) return 0;
        const float z=-215-travel;
        return std::atan2(coastX(z-.05f)-coastX(z+.05f),.1f);
    }
    glm::vec3 direction() const {const float yaw=lookYaw+coastHeading();return {std::sin(yaw)*std::cos(lookPitch),std::sin(lookPitch),-std::cos(yaw)*std::cos(lookPitch)}; }
    glm::mat4 model() const {
        const auto turn=glm::rotate(glm::mat4(1),-coastHeading(),glm::vec3(0,1,0));
        auto m=glm::translate(glm::mat4(1),carEye())*turn*glm::translate(glm::mat4(1),{.35f,-1.65f,0});
        m[2]=-m[2];return m;
    }
    glm::vec3 control() const {
        return {-25.2f,-40.5f,-221};
    }
    bool crankInReach() const {
        return stage==Stage::Billboard && onFoot && glm::distance(foot,control())<2.6f &&
            (aims(control()) || aims(boardCenter,20.f));
    }
    void rotateBoard(float delta) { boardAngle=glm::clamp(boardAngle+delta,-.5f,.5f); }
    glm::vec3 door() const {
        auto local=glm::vec3(.963f,1.37f,.42f);
        if(onFoot)local=glm::vec3(.9f,0,1.2f)+glm::vec3(glm::rotate(glm::mat4(1),-openDoorAngle,glm::vec3(0,1,0))*glm::vec4(.07f,1.37f,-.78f,0));
        return glm::vec3(model()*glm::vec4(local,1));
    }
    bool aims(glm::vec3 at,float reach=2.6f) const {auto d=at-eye();return glm::length(d)<reach && glm::dot(glm::normalize(d),direction())>.94f;}
    bool footClear(glm::vec3 p) const {
        const float front=stage==Stage::Bridge?-201.f:-225.f,back=stage==Stage::Bridge?-170.f:-211.f;
        if(p.x< (stage==Stage::Bridge?-38.f:-32.8f) || p.x> -25.7f || p.z<front || p.z>back) return false;
        const auto c=carEye();if(std::abs(p.x-(c.x+.35f))<1.28f && std::abs(p.z-c.z)<2.5f) return false;
        if(onFoot) {
            const glm::vec2 a(c.x+1.25f,c.z-1.2f),b=a+glm::vec2(std::sin(openDoorAngle)*2.6f,std::cos(openDoorAngle)*2.6f),at(p.x,p.z);
            const float t=glm::clamp(glm::dot(at-a,b-a)/glm::dot(b-a,b-a),0.f,1.f);
            if(glm::distance(at,a+(b-a)*t)<.23f)return false;
        }
        if(stage==Stage::Bridge && p.z< -187.5f && p.x< -27.2f) return false;
        if(stage==Stage::Billboard && p.z<roadEndZ+.25f && p.x< -27.6f) return false;
        if(stage==Stage::Billboard && glm::distance(glm::vec2(p.x,p.z),glm::vec2(control().x,control().z))<.45f) return false;
        return true;
    }
    void interact() {
        if(!parked() || boarding>0) return;
        if(heldControl) {heldControl=0;return;}
        if(!onFoot) {if(aims(door(),2.f)){boardingFrom=eye();onFoot=true;foot=carEye()+glm::vec3(2.5f,0,-.42f);boardingTo=foot;boarding=.65f;}return;}
        if(aims(door(),3.f)){boardingFrom=eye();onFoot=false;boardingTo=carEye();boarding=.65f;return;}
        if(crankInReach()) heldControl=3;
    }
    void look(float dx,float dy) {
        if(heldControl) rotateBoard(dx*.0025f);
        else {lookYaw=std::remainder(lookYaw+dx*.0025f,glm::two_pi<float>());lookPitch=glm::clamp(lookPitch-dy*.0025f,-1.2f,1.2f);}
    }
    void update(float dt,float forward,float side) {
        if(!started || dt<=0) return;
        dt=std::min(dt,.1f);
        if(boarding>0){boarding=std::max(0.f,boarding-dt);return;}
        if(onFoot) {
            if(heldControl) {
                const auto target=glm::normalize(boardCenter-foot);
                const float blend=1.f-std::exp(-8.f*dt);
                lookYaw+=std::remainder(std::atan2(target.x,-target.z)-lookYaw,glm::two_pi<float>())*blend;
                lookPitch=glm::mix(lookPitch,std::asin(target.y),blend);
                rotateBoard(side*.48f*dt);
                return;
            }
            auto move=glm::vec3(std::sin(lookYaw)*forward+std::cos(lookYaw)*side,0,-std::cos(lookYaw)*forward+std::sin(lookYaw)*side);
            if(glm::length(move)>1)move=glm::normalize(move);
            move*=3.2f*dt;
            for(int axis:{0,2}){auto next=foot;next[axis]+=move[axis];if(footClear(next))foot=next;}
            return;
        }
        if(stage==Stage::Bridge) {
            if(approach<=0.f)
                laneX=glm::clamp(laneX+side*3.f*dt,leftEye,rightEye);
            if(safeLane() && forward>.5f && approach<=0.f) {
                bridgeCrossing=true;
                stage=Stage::BridgeDrive;
                driveTime=travel=0;
            } else {
                approach=glm::clamp(approach+forward*3.f*dt,0.f,4.5f);
            }
        } else if(stage==Stage::BridgeDrive) {
            constexpr float ramp=.8f,total=33.8f/5.f+ramp;
            driveTime=std::min(total,driveTime+dt);
            travel=driveTime<ramp?2.5f*driveTime*driveTime/ramp:
                (driveTime>total-ramp?33.8f-2.5f*(total-driveTime)*(total-driveTime)/ramp:5.f*(driveTime-ramp*.5f));
            if(driveTime>=total)travel=33.8f;
            if(travel>=33.8f){stage=Stage::Billboard;travel=0;}
        } else if(stage==Stage::Billboard) {
            rotateBoard(side*.48f*dt);
            slide=glm::clamp(slide+forward*1.4f*dt,-2.f,2.f);
            if(pictureFits() && forward>.5f && glm::dot(direction(),glm::normalize(boardCenter-carEye()))>.84f){billboardOpen=true;stage=Stage::BillboardDrive;travel=slide;driveTime=0;}
        } else if(stage==Stage::BillboardDrive) {
            const auto distance=[](float t){return t<.8f?2.5f*t*t:4.f*(t-.4f);};
            travel=std::min(48.f,travel+distance(driveTime+dt)-distance(driveTime));
            driveTime+=dt;
            if(travel>=48)stage=Stage::Complete;
        }
    }
    const wchar_t* prompt() const {
        if(boarding>0) return L"";
        if(heldControl) return std::abs(boardAngle)<.075f?L"각도 맞음     E · 손잡이 놓기":L"A / D 또는 마우스 좌우 · 광고판 회전     E · 놓기";
        if(parked() && aims(door(),onFoot?3.f:2.f)) return onFoot?L"E · 탑승":L"E · 하차";
        if(crankInReach()) return L"E · 손잡이 잡기";
        if(!onFoot && stage==Stage::Bridge)
            return approach>0?L"S · 선택 위치로 후진":L"A / D · 차선 이동     W · 출발";
        if(!onFoot && stage==Stage::Billboard) {
            if(pictureFits()) return L"전방을 보며 W · 광고 속으로 진입";
            if(std::abs(boardAngle)<.075f) return slide>0?L"각도 맞음     S · 조금 후진":L"각도 맞음     W · 천천히 전진";
            return L"A / D · 옆 광고의 길을 도로 끝에 잇기     W / S · 차 위치";
        }
        return L"";
    }
};
