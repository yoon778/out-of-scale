#pragma once
#include "OfficeTrafficPuzzle.h"

class OfficeRoadPuzzles {
public:
    enum class Stage { Bridge, BridgeDrive, Billboard, BillboardDrive, Desk, Complete };
    static constexpr float openDoorAngle=.7f;
    static constexpr float roadEndZ=officeCity::terminusZ,posterOriginZ=roadEndZ+7.f;
    static constexpr float bridgeStopZ=officeCity::bridgeStopZ,bankZ=officeCity::nearBankZ;
    static constexpr glm::vec3 boardCenter{-31.f,officeCity::ground+3,roadEndZ};
    static constexpr float walkLeft=-27.5f,walkRight=-25.3f,footMargin=.32f;
    static constexpr std::array<glm::vec2,6> catwalkBreak{{
        {walkLeft,-6.42f},{-26.92f,-6.26f},{-26.79f,-5.96f},
        {-26.21f,-6.04f},{-25.97f,-5.87f},{walkRight,-5.80f}
    }};
    static float catwalkEnd(float x) {
        for(size_t i=1;i<catwalkBreak.size();++i) {
            const auto a=catwalkBreak[i-1],b=catwalkBreak[i];
            if(x<=b.x) return bankZ+glm::mix(a.y,b.y,glm::clamp((x-a.x)/(b.x-a.x),0.f,1.f));
        }
        return bankZ+catwalkBreak.back().y;
    }
    static constexpr glm::vec3 bridgeView{-26.45f,-40.f,bankZ-4.f};
    static constexpr float hingeOffset=5.92f,stowedAngle=-1.49f;
    static constexpr glm::vec3 hinge{boardCenter.x+hingeOffset,boardCenter.y,roadEndZ};
    static constexpr glm::vec3 posterCrank{hinge.x,officeCity::ground+1.15f,roadEndZ+.64f};
    static constexpr std::array<float,3> laneMarks{{-3.10f,0.f,3.20f}};
    static constexpr float deskStop=48.f;
    // At the final stop the open bedroom model is a short walk from the passenger door.
    static constexpr glm::vec3 homeThreshold{-28.5f,-40.f,posterOriginZ-deskStop-7.f};
    static constexpr float homeHalfDoor=1.05f,homeDoorHeight=2.65f;
    float deliveryTime=0;
    Stage stage=Stage::Bridge;
    bool started=false,onFoot=false,bridgeLocked=false,bridgeCrossing=false,billboardOpen=false;
    enum class Control { None, Billboard };
    Control heldControl=Control::None;
    float bridgeForm=0,roadForm=0,returnYaw=0,returnPitch=0;
    static constexpr float leftEye=-35.6f,rightEye=-31.f;
    float boardAngle=stowedAngle;
    static constexpr float parkingOffset=-1.2f;
    static constexpr float billboardStopZ=posterOriginZ-parkingOffset,bridgeTravel=bridgeStopZ-billboardStopZ;
    float travel=0,lookYaw=0,lookPitch=0,boarding=0,driveTime=0;
    glm::vec3 boardingFrom{0},boardingTo{0};
    glm::vec3 foot{-28.5f,-40,bridgeStopZ+6.f};
    float homeDoorAngle() const {
        if(stage!=Stage::BillboardDrive && stage!=Stage::Desk && stage!=Stage::Complete) return 0;
        return glm::half_pi<float>()*glm::smoothstep(29.f,43.f,travel);
    }
    bool finished() const { return started && stage==Stage::Complete; }
    bool parked() const { return stage==Stage::Bridge || stage==Stage::Billboard || stage==Stage::Desk; }
    static constexpr std::array<float,3> spanScales{{.62f,1.42f,.82f}};
    static float seamZ(int cut,float x) {
        const float z=bankZ-5.f*cut;
        if(cut==0 || cut==3) return z;
        // A radial cut is edge-on from the solving eye; a square end would cover its neighbour.
        return bridgeView.z+(z-bridgeView.z)*(x-bridgeView.x)/(leftEye-bridgeView.x);
    }
    static glm::vec3 spanPoint(int span,glm::vec3 point,float depth) {
        return bridgeView+(point-bridgeView)*glm::mix(spanScales[span],1.f,depth);
    }
    bool bridgeAligned() const {
        if(stage!=Stage::Bridge || !onFoot || !aims(workView(),25.f)) return false;
        // Compare the painted edges and top rail at both breaks as seen from the player's eyes.
        for(int i=0;i<2;++i) for(float side:{-1.f,1.f}) for(float h:{.025f,.83f}) {
            const float x=leftEye+side*(h<.1f?1.96f:2.12f);
            const glm::vec3 joint{x,officeCity::ground+h,seamZ(i+1,x)};
            const auto a=glm::normalize(spanPoint(i,joint,0)-foot);
            const auto b=glm::normalize(spanPoint(i+1,joint,0)-foot);
            if(glm::distance(a,b)>.024f) return false;
        }
        return true;
    }
    float inkReach() const { return glm::smoothstep(0.f,1.f,roadForm); }
    glm::mat4 boardModel() const {
        const auto swing=glm::rotate(glm::translate(glm::mat4(1),hinge),boardAngle,glm::vec3(0,1,0));
        return glm::translate(swing,{-hingeOffset,0,0});
    }
    bool alignedControl() const {
        const auto panel=boardModel();
        for(float x:laneMarks) {
            const auto mark=glm::vec3(panel*glm::vec4(x,-3,0,1));
            if(glm::distance(mark,glm::vec3(boardCenter.x+x,officeCity::ground,roadEndZ))>.14f) return false;
        }
        return true;
    }
    static float bridgeX(float metres) {
        // Keep the wheels on the pontoon until both axles clear the far abutment.
        return glm::mix(leftEye,rightEye,glm::smoothstep(25.5f,49.f,metres))+officeCity::quayOffset(bridgeStopZ-metres);
    }
    static const std::array<float,513>& bridgeDistances() {
        static const auto distances=[] {
            std::array<float,513> samples{};
            const float step=bridgeTravel/(samples.size()-1);
            for(size_t i=1;i<samples.size();++i)
                samples[i]=samples[i-1]+std::hypot(step,bridgeX(i*step)-bridgeX((i-1)*step));
            return samples;
        }();
        return distances;
    }
    void begin() { if(!started) {*this=OfficeRoadPuzzles{};started=true;} }
    glm::vec3 carEye() const {
        if(stage==Stage::Bridge) return {leftEye,-40,bridgeStopZ};
        if(stage==Stage::BridgeDrive) return {bridgeX(travel),-40,bridgeStopZ-travel};
        if(stage==Stage::Billboard) return {-31,-40,billboardStopZ};
        const float z=posterOriginZ-travel;
        return {boardCenter.x,-40,z};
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
        return 0;
    }
    glm::vec3 direction() const {const float yaw=lookYaw+coastHeading();return {std::sin(yaw)*std::cos(lookPitch),std::sin(lookPitch),-std::cos(yaw)*std::cos(lookPitch)}; }
    glm::mat4 model() const {
        const auto turn=glm::rotate(glm::mat4(1),-coastHeading(),glm::vec3(0,1,0));
        auto m=glm::translate(glm::mat4(1),carEye())*turn*glm::translate(glm::mat4(1),{.35f,-1.65f,0});
        m[2]=-m[2];return m;
    }
    glm::vec3 control() const {
        return posterCrank;
    }
    glm::vec3 workView() const {
        return stage==Stage::Bridge?glm::vec3(leftEye,officeCity::ground,bankZ-7.5f):glm::vec3(boardModel()*glm::vec4(0,-1.7f,0,1));
    }
    bool crankInReach() const {
        return stage==Stage::Billboard && onFoot && !billboardOpen &&
            glm::distance(foot,control())<2.75f && (aims(control(),2.75f) || aims(workView(),21.f));
    }
    void turnHandle(float angle) {
        if(heldControl==Control::Billboard) boardAngle=glm::clamp(boardAngle+angle,stowedAngle,.085f);
    }
    glm::vec3 door() const {
        auto local=glm::vec3(.963f,1.37f,.42f);
        if(onFoot)local=glm::vec3(.9f,0,1.2f)+glm::vec3(glm::rotate(glm::mat4(1),-openDoorAngle,glm::vec3(0,1,0))*glm::vec4(.07f,1.37f,-.78f,0));
        return glm::vec3(model()*glm::vec4(local,1));
    }
    bool aims(glm::vec3 at,float reach=2.6f) const {auto d=at-eye();return glm::length(d)<reach && glm::dot(glm::normalize(d),direction())>.94f;}
    bool footClear(glm::vec3 p) const {
        if(stage==Stage::Desk) {
            if(p.x<boardCenter.x-4.f || p.x>homeThreshold.x+4.f || p.z>carEye().z+3.5f) return false;
            const auto offset=p-homeThreshold;
            if(offset.z<2.12f && std::abs(offset.x-homeHalfDoor)<footMargin+.06f) return false;
            if(p.z<homeThreshold.z+.32f && std::abs(p.x-homeThreshold.x)>homeHalfDoor-footMargin) return false;
        } else {
            const float front=stage==Stage::Bridge?catwalkEnd(p.x)+footMargin:roadEndZ+.90f,back=stage==Stage::Bridge?bridgeStopZ+10.f:roadEndZ+11.f;
            if(p.x< (stage==Stage::Bridge?-38.f:-32.8f) || p.x> -25.7f || p.z<front || p.z>back) return false;
        }
        const auto c=carEye();if(std::abs(p.x-(c.x+.35f))<1.28f && std::abs(p.z-c.z)<2.5f) return false;
        if(onFoot) {
            const glm::vec2 a(c.x+1.25f,c.z-1.2f),b=a+glm::vec2(std::sin(openDoorAngle)*2.6f,std::cos(openDoorAngle)*2.6f),at(p.x,p.z);
            const float t=glm::clamp(glm::dot(at-a,b-a)/glm::dot(b-a,b-a),0.f,1.f);
            if(glm::distance(at,a+(b-a)*t)<.23f)return false;
        }
        if(stage==Stage::Bridge && p.z<bankZ+.5f && p.x< -27.2f) return false;
        if(stage==Stage::Billboard && glm::distance(glm::vec2(p.x,p.z),glm::vec2(control().x,control().z))<.42f) return false;
        return true;
    }
    void interact() {
        if(!parked() || boarding>0) return;
        if(heldControl!=Control::None) {
            if(alignedControl()) {
                boardAngle=0;billboardOpen=true;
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
        if(stage==Stage::Bridge && !bridgeLocked && bridgeAligned()) bridgeLocked=true;
        if(crankInReach()) heldControl=Control::Billboard;
    }
    void look(float dx,float dy) {
        if(boarding>0) return;
        if(heldControl!=Control::None) turnHandle(dx*.0025f);
        else {lookYaw=std::remainder(lookYaw+dx*.0025f,glm::two_pi<float>());lookPitch=glm::clamp(lookPitch-dy*.0025f,-1.2f,1.2f);}
    }
    void update(float dt,float forward,float side) {
        if(!started || dt<=0) return;
        dt=std::min(dt,.1f);
        if(stage!=Stage::Bridge) deliveryTime=std::min(60.f,deliveryTime+dt);
        if(bridgeLocked) bridgeForm=std::min(1.f,bridgeForm+dt/.9f);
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
                const float rate=glm::mix(.12f,.68f,glm::smoothstep(.03f,.23f,std::abs(boardAngle)));
                turnHandle(side*rate*dt);
                return;
            }
            auto move=glm::vec3(std::sin(lookYaw)*forward+std::cos(lookYaw)*side,0,-std::cos(lookYaw)*forward+std::sin(lookYaw)*side);
            if(glm::length(move)>1)move=glm::normalize(move);
            move*=3.2f*dt;
            for(int axis:{0,2}){auto next=foot;next[axis]+=move[axis];if(footClear(next))foot=next;}
            if(stage==Stage::Desk && foot.z<=homeThreshold.z+.06f) stage=Stage::Complete;
            return;
        }
        if(stage==Stage::Bridge) {
            if(bridgeLocked && bridgeForm>=1.f && forward>.5f) {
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
            travel=bridgeTravel/(lengths.size()-1)*(float(i-1)+(distance-lengths[i-1])/(lengths[i]-lengths[i-1]));
            if(driveTime>=total)travel=bridgeTravel;
            if(travel>=bridgeTravel){stage=Stage::Billboard;travel=0;}
        } else if(stage==Stage::Billboard) {
            if(billboardOpen && roadForm>=1.f && forward>.5f) {
                stage=Stage::BillboardDrive;travel=parkingOffset;driveTime=0;
            }
        } else if(stage==Stage::BillboardDrive) {
            constexpr float speed=4.f,ramp=.8f,brake=2.2f;
            constexpr float duration=(deskStop-parkingOffset)/speed+(ramp+brake)*.5f;
            driveTime=std::min(duration,driveTime+dt);
            if(driveTime<ramp) travel=parkingOffset+.5f*speed*driveTime*driveTime/ramp;
            else if(driveTime>duration-brake) travel=deskStop-.5f*speed*(duration-driveTime)*(duration-driveTime)/brake;
            else travel=parkingOffset+speed*(driveTime-.5f*ramp);
            if(driveTime>=duration) stage=Stage::Desk;
        }
    }
    const wchar_t* prompt() const {
        if(boarding>0) return L"";
        if(heldControl!=Control::None) {
            if(alignedControl()) return L"E · 이어진 차선 고정하기";
            return L"A/D 또는 마우스 좌우 · 손잡이 돌리기     E · 놓기";
        }
        if(stage==Stage::Desk) {
            if(!onFoot) return L"E · 책상 위에 내리기";
            return aims(door(),3.f)?L"E · 탑승":L"열린 문으로 걸어 들어가세요";
        }
        if(!parked()) return L"";
        const bool ready=stage==Stage::Bridge?bridgeLocked:billboardOpen;
        if(!onFoot) return ready?L"W · 출발     E · 하차":L"E · 하차";
        if(aims(door(),3.f)) return L"E · 탑승";
        if(crankInReach()) return L"E · 광고판 크랭크 잡기";
        if(!ready && bridgeAligned()) return L"E · 이어진 다리 실물화";
        if(ready) return L"차로 돌아가세요";
        return stage==Stage::Bridge?L"수로 옆 점검로에서 끊어진 차선과 난간을 겹쳐 보세요":L"보도 끝 손잡이를 돌려 도로와 그림 속 차선을 이으세요";
    }
};
