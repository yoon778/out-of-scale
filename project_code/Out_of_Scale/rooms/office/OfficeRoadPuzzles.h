#pragma once
#include "OfficeTrafficPuzzle.h"

class OfficeRoadPuzzles {
public:
    enum class Stage { Bridge, BridgeDrive, Billboard, BillboardDrive, Complete };
    static constexpr float openDoorAngle=.7f;
    static constexpr glm::vec3 boardCenter{-22.6f,officeCity::ground+3,-234};
    static constexpr glm::vec3 bridgeWinch{-28.2f,-40.5f,-186},posterCrank{-25.9f,-40.5f,-221};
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
    bool started=false,onFoot=false,bridgeLocked=false,bridgeCrossing=false,billboardOpen=false;
    enum class Control { None, Bridge, Billboard };
    Control heldControl=Control::None;
    float pontoonAngle=glm::radians(82.f),roadForm=0,returnYaw=0,returnPitch=0;
    static constexpr float leftEye=-35.6f,rightEye=-31.f;
    float boardAngle=-.42f;
    static constexpr float parkingOffset=-1.2f;
    float travel=0,lookYaw=0,lookPitch=0,boarding=0,driveTime=0;
    glm::vec3 boardingFrom{0},boardingTo{0};
    glm::vec3 foot{-28.5f,-40,-174};
    bool finished() const { return started && stage==Stage::Complete; }
    bool parked() const { return stage==Stage::Bridge || stage==Stage::Billboard; }
    bool alignedControl() const {
        return stage==Stage::Bridge?std::abs(pontoonAngle)<.045f:std::abs(boardAngle)<.045f;
    }
    float inkReach() const { return glm::smoothstep(0.f,1.f,roadForm); }
    glm::mat4 boardModel() const {
        return glm::rotate(glm::translate(glm::mat4(1),boardCenter),-std::atan(coastSlope)+boardAngle,glm::vec3(0,1,0));
    }
    static float bridgeX(float metres) {
        // Keep the wheels on the pontoon until both axles clear the far abutment.
        return glm::mix(leftEye,rightEye,glm::smoothstep(25.5f,33.8f,metres));
    }
    static const std::array<float,513>& bridgeDistances() {
        static const auto distances=[] {
            std::array<float,513> samples{};
            const float step=33.8f/(samples.size()-1);
            for(size_t i=1;i<samples.size();++i)
                samples[i]=samples[i-1]+std::hypot(step,bridgeX(i*step)-bridgeX((i-1)*step));
            return samples;
        }();
        return distances;
    }
    void begin() { if(!started) {*this=OfficeRoadPuzzles{};started=true;} }
    glm::vec3 carEye() const {
        if(stage==Stage::Bridge) return {leftEye,-40,-180};
        if(stage==Stage::BridgeDrive) return {bridgeX(travel),-40,-180-travel};
        if(stage==Stage::Billboard) return {-31,-40,-215-parkingOffset};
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
        if(stage==Stage::BridgeDrive) return std::atan2(bridgeX(travel+.05f)-bridgeX(travel-.05f),.1f);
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
        return stage==Stage::Bridge?bridgeWinch:posterCrank;
    }
    glm::vec3 workView() const {
        return stage==Stage::Bridge?glm::vec3(leftEye,officeCity::ground,-195.5f):boardCenter;
    }
    bool crankInReach() const {
        return parked() && onFoot && !(stage==Stage::Bridge?bridgeLocked:billboardOpen) &&
            glm::distance(foot,control())<2.35f && (aims(control()) || aims(workView(),21.f));
    }
    void turnHandle(float angle) {
        if(heldControl==Control::Bridge) pontoonAngle=glm::clamp(pontoonAngle-angle,-.42f,glm::half_pi<float>());
        if(heldControl==Control::Billboard) boardAngle=glm::clamp(boardAngle+angle,-.65f,.65f);
    }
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
        if(glm::distance(glm::vec2(p.x,p.z),glm::vec2(control().x,control().z))<.42f) return false;
        return true;
    }
    void interact() {
        if(!parked() || boarding>0) return;
        if(heldControl!=Control::None) {
            if(alignedControl()) {
                if(heldControl==Control::Bridge) {pontoonAngle=0;bridgeLocked=true;}
                else {boardAngle=0;billboardOpen=true;}
            }
            heldControl=Control::None;
            return;
        }
        if(!onFoot) {
            boardingFrom=eye();onFoot=true;foot=carEye()+glm::vec3(2.5f,0,-.42f);boardingTo=foot;boarding=.65f;return;
        }
        if(aims(door(),3.f)){
            boardingFrom=foot;boardingTo=carEye();onFoot=false;boarding=.65f;
            returnYaw=std::remainder(lookYaw,glm::two_pi<float>());returnPitch=lookPitch;return;
        }
        if(crankInReach()) heldControl=stage==Stage::Bridge?Control::Bridge:Control::Billboard;
    }
    void look(float dx,float dy) {
        if(boarding>0) return;
        if(heldControl!=Control::None) turnHandle(dx*.0025f);
        else {lookYaw=std::remainder(lookYaw+dx*.0025f,glm::two_pi<float>());lookPitch=glm::clamp(lookPitch-dy*.0025f,-1.2f,1.2f);}
    }
    void update(float dt,float forward,float side) {
        if(!started || dt<=0) return;
        dt=std::min(dt,.1f);
        if(billboardOpen) roadForm=std::min(1.f,roadForm+dt/1.1f);
        if(boarding>0){
            boarding=std::max(0.f,boarding-dt);
            if(!onFoot) {
                const float remaining=glm::smoothstep(0.f,.65f,boarding);
                lookYaw=returnYaw*remaining;lookPitch=returnPitch*remaining;
            }
            return;
        }
        if(onFoot) {
            if(heldControl!=Control::None) {
                const auto target=glm::normalize(workView()-foot);
                const float blend=1.f-std::exp(-8.f*dt);
                lookYaw+=std::remainder(std::atan2(target.x,-target.z)-lookYaw,glm::two_pi<float>())*blend;
                lookPitch=glm::mix(lookPitch,std::asin(target.y),blend);
                turnHandle(side*.65f*dt);
                return;
            }
            auto move=glm::vec3(std::sin(lookYaw)*forward+std::cos(lookYaw)*side,0,-std::cos(lookYaw)*forward+std::sin(lookYaw)*side);
            if(glm::length(move)>1)move=glm::normalize(move);
            move*=3.2f*dt;
            for(int axis:{0,2}){auto next=foot;next[axis]+=move[axis];if(footClear(next))foot=next;}
            return;
        }
        if(stage==Stage::Bridge) {
            if(bridgeLocked && forward>.5f) {
                bridgeCrossing=true;stage=Stage::BridgeDrive;driveTime=travel=0;
            }
        } else if(stage==Stage::BridgeDrive) {
            constexpr float ramp=.8f;
            const auto& lengths=bridgeDistances();
            const float total=lengths.back()/5.f+ramp;
            driveTime=std::min(total,driveTime+dt);
            const float distance=driveTime<ramp?2.5f*driveTime*driveTime/ramp:
                (driveTime>total-ramp?lengths.back()-2.5f*(total-driveTime)*(total-driveTime)/ramp:5.f*(driveTime-ramp*.5f));
            const size_t i=std::lower_bound(lengths.begin()+1,lengths.end(),distance)-lengths.begin();
            travel=33.8f/(lengths.size()-1)*(float(i-1)+(distance-lengths[i-1])/(lengths[i]-lengths[i-1]));
            if(driveTime>=total)travel=33.8f;
            if(travel>=33.8f){stage=Stage::Billboard;travel=0;}
        } else if(stage==Stage::Billboard) {
            if(billboardOpen && roadForm>=1.f && forward>.5f) {
                stage=Stage::BillboardDrive;travel=parkingOffset;driveTime=0;
            }
        } else if(stage==Stage::BillboardDrive) {
            const auto distance=[](float t){return t<.8f?2.5f*t*t:4.f*(t-.4f);};
            travel=std::min(48.f,travel+distance(driveTime+dt)-distance(driveTime));
            driveTime+=dt;
            if(travel>=48)stage=Stage::Complete;
        }
    }
    const wchar_t* prompt() const {
        if(boarding>0) return L"";
        if(heldControl!=Control::None) {
            if(alignedControl()) return stage==Stage::Bridge?L"E · 양쪽 교대에 부교 고정":L"E · 그림 속 도로 실물화";
            return stage==Stage::Bridge?L"A/D 또는 마우스 좌우 · 부교 돌리기     E · 놓기":L"A/D 또는 마우스 좌우 · 광고판 돌리기     E · 놓기";
        }
        if(!parked()) return L"";
        const bool ready=stage==Stage::Bridge?bridgeLocked:billboardOpen;
        if(!onFoot) return ready?L"W · 출발     E · 하차":L"E · 하차";
        if(aims(door(),3.f)) return L"E · 탑승";
        if(crankInReach()) return stage==Stage::Bridge?L"E · 부교 윈치 잡기":L"E · 광고판 크랭크 잡기";
        if(ready) return L"차로 돌아가세요";
        return stage==Stage::Bridge?L"수로 옆 윈치로 부교를 양쪽 교대에 맞추세요":L"보도 끝의 크랭크로 광고의 길을 맞추세요";
    }
};
