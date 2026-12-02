#pragma once
#include <algorithm>
#include "OfficeCarEscape.h"

// P1 owns its input and progress. The cinematic clock cannot solve the puzzle.
class OfficeTrafficPuzzle {
public:
    enum class Stage { Approach, Stopped, Reversing, Departing, Done };
    static constexpr float cruiseSpeed=4.5f, ramp=2.f, cruiseSeconds=12.f,
        brakeAt=officeCar::sceneAt+ramp+cruiseSeconds,stopAt=brakeAt+ramp,
        turnRadius=5.5f,alleyRadius=4.5f,reverseLength=1.5f+turnRadius*glm::half_pi<float>()+6.5f+
            alleyRadius*glm::half_pi<float>()+1.f,departureSeconds=18.f;
    Stage stage=Stage::Approach;
    static constexpr float recognitionTime=.25f;
    float mirrorYaw=-.24f,mirrorPitch=.10f,recognition=0,formation=0,mirrorFocus=0;
    float reverseDistance=0,reverseSpeed=0,departure=0,throttle=0,lookYaw=0,lookPitch=0;
    bool connected=false, holdingMirror=false,returnView=false;
    static glm::vec3 stopEye() { return {-31,-40,-119}; }
    static glm::vec3 curbCenter() { return {-19,officeCity::ground+.16f,-112}; }
    bool active(float time) const { return time>=officeCar::sceneAt; }
    bool finished() const { return stage==Stage::Done; }
    static glm::vec3 reverseAt(float t) {
        // Reverse straight, steer through a constant-radius turn, then straighten into the bay.
        const float distance=glm::clamp(t,0.f,1.f)*reverseLength;
        const float arc=glm::clamp(distance-1.5f,0.f,turnRadius*glm::half_pi<float>());
        const float angle=arc/turnRadius;
        const float straight=glm::clamp(distance-1.5f-arc,0.f,6.5f);
        const float inside=std::max(0.f,distance-1.5f-arc-straight);
        const float bend=std::min(inside/alleyRadius,glm::half_pi<float>());
        return stopEye()+glm::vec3(turnRadius*(1.f-std::cos(angle))+straight+alleyRadius*std::sin(bend),0,
            std::min(distance,1.5f)+turnRadius*std::sin(angle)+alleyRadius*(1.f-std::cos(bend))+
            std::max(0.f,inside-alleyRadius*glm::half_pi<float>()));
    }
    static glm::vec3 departurePath(float t) {
        if(t<.3f) return officeCar::bezier(reverseAt(1),{-14.5f,-40,-112},{-17,-40,-118},{-17,-40,-122},t/.3f);
        if(t<.7f) return glm::mix(glm::vec3(-17,-40,-122),glm::vec3(-17,-40,-145),(t-.3f)/.4f);
        return officeCar::bezier({-17,-40,-145},{-17,-40,-158},{-35.6f,-40,-158},{-35.6f,-40,-180},(t-.7f)/.3f);
    }
    static glm::vec3 departAt(float t) {
        // Parameterize the same collision-tested path by distance. Segment
        // boundaries no longer multiply speed, and arrival settles to a stop.
        static const auto distances=[] {
            std::array<float,601> values{};
            for(size_t i=1;i<values.size();++i)
                values[i]=values[i-1]+glm::distance(departurePath(float(i)/600.f),departurePath(float(i-1)/600.f));
            return values;
        }();
        t=glm::clamp(t,0.f,1.f);
        if(t<=0 || t>=1) return departurePath(t);
        constexpr float ramp=.08f;
        const float progress=t<ramp?t*t/(2*ramp*(1-ramp)):
            (t>1-ramp?1-(1-t)*(1-t)/(2*ramp*(1-ramp)):(t-ramp*.5f)/(1-ramp));
        const float distance=progress*distances.back();
        const auto next=std::lower_bound(distances.begin()+1,distances.end(),distance);
        const size_t index=size_t(next-distances.begin());
        const float local=(distance-distances[index-1])/(distances[index]-distances[index-1]);
        return departurePath((float(index-1)+local)/600.f);
    }
    glm::vec3 seatEye(float time) const {
        if(time<officeCar::sceneAt) return officeCar::seat();
        if(stage==Stage::Approach) {
            const float elapsed=glm::clamp(time-officeCar::sceneAt,0.f,stopAt-officeCar::sceneAt);
            const float start=std::min(elapsed,ramp),end=glm::clamp(time-brakeAt,0.f,ramp);
            const float metres=cruiseSpeed*(start*start/(2*ramp)+glm::clamp(elapsed-ramp,0.f,cruiseSeconds)+end-end*end/(2*ramp));
            return officeCar::cityApproachEye-glm::vec3(0,0,metres);
        }
        if(stage==Stage::Stopped) return stopEye();
        if(stage==Stage::Reversing) return reverseAt(reverseDistance/reverseLength);
        return departAt(glm::clamp(departure/departureSeconds,0.f,1.f));
    }
    glm::vec3 eye(float time) const {
        return seatEye(time);
    }
    glm::vec3 heading(float time) const {
        if(time<officeCar::sceneAt) return officeCar::parkedHeading;
        if(stage==Stage::Approach || stage==Stage::Stopped) return {0,0,-1};
        if(stage==Stage::Reversing) {
            const float t=reverseDistance/reverseLength;
            return -glm::normalize(reverseAt(std::min(1.f,t+.001f))-reverseAt(std::max(0.f,t-.001f)));
        }
        const float t=glm::clamp(departure/departureSeconds,0.f,1.f);
        return glm::normalize(departAt(std::min(1.f,t+.012f))-departAt(std::max(0.f,t-.012f)));
    }
    glm::mat4 model(float time) const {
        const auto f=heading(time),r=glm::cross(f,glm::vec3(0,1,0));
        glm::mat4 m(1);m[0]=glm::vec4(r,0);m[2]=glm::vec4(f,0);
        m[3]=glm::vec4(seatEye(time)+r*.35f-glm::vec3(0,1.65f,0),1);return m;
    }
    glm::vec3 mirrorCenter(float time) const {
        const auto f=heading(time),r=glm::cross(f,glm::vec3(0,1,0));
        return seatEye(time)+f*1.04f+r*.27f+glm::vec3(0,.455f,0);
    }
    glm::vec3 direction(float time) const {
        const auto f=heading(time),r=glm::cross(f,glm::vec3(0,1,0));
        return glm::normalize((f*std::cos(lookYaw)+r*std::sin(lookYaw))*std::cos(lookPitch)+glm::vec3(0,std::sin(lookPitch),0));
    }
    glm::vec3 glassNormal(float yaw,float pitch) const {
        const auto center=stopEye()+glm::vec3(.27f,.455f,-1.04f);
        const glm::vec3 corner(-17.3f,officeCity::ground+.86f,-110.7f);
        const auto base=glm::normalize(glm::normalize(stopEye()-center)+glm::normalize(corner-center));
        const float azimuth=std::atan2(base.x,base.z)+yaw,elevation=std::asin(base.y)+pitch;
        return {std::sin(azimuth)*std::cos(elevation),std::sin(elevation),std::cos(azimuth)*std::cos(elevation)};
    }
    glm::vec3 mirrorNormal(float time) const {
        const auto f=heading(time);
        return glassNormal(mirrorYaw+std::atan2(-f.x,-f.z),mirrorPitch);
    }
    glm::vec3 virtualEye(float yaw,float pitch) const {
        const auto normal=glassNormal(yaw,pitch);
        const auto center=stopEye()+glm::vec3(.27f,.455f,-1.04f);
        return stopEye()-2.f*glm::dot(stopEye()-center,normal)*normal;
    }
    static constexpr float nearGateX=-27.35f, shutterX=-23.16f;
    static glm::vec3 onGate(glm::vec3 eye,glm::vec3 point,float x) {
        return eye+(point-eye)*((x-eye.x)/(point.x-eye.x));
    }
    float gateTop() const {
        return onGate(virtualEye(0,0),curbCenter(),nearGateX).y;
    }
    bool aligned() const {
        if(std::abs(mirrorYaw)>.04f || std::abs(mirrorPitch)>.035f) return false;
        const auto eye=virtualEye(mirrorYaw,mirrorPitch),authorEye=virtualEye(0,0);
        for(float curbZ:{-113.85f,-110.15f}) {
            const glm::vec3 curb(-19,officeCity::ground+.16f,curbZ);
            const auto front=glm::normalize(onGate(authorEye,curb,nearGateX)-eye);
            const auto back=glm::normalize(onGate(authorEye,curb,shutterX)-eye);
            if(glm::distance(front,back)>.004f) return false;
        }
        return true;
    }
    bool aimed(float time) const {
        return glm::dot(direction(time),glm::normalize(mirrorCenter(time)-eye(time)))>.978f;
    }
    float reflectedOpening() const {
        if(connected) return 1.f;
        if(stage!=Stage::Stopped) return 0.f;
        const float error=std::max(std::abs(mirrorYaw)/.04f,std::abs(mirrorPitch)/.035f);
        return 1.f-glm::smoothstep(1.f,3.5f,error);
    }
    void interact(float time) {
        if(stage!=Stage::Stopped || connected || (!holdingMirror && !aimed(time))) return;
        if(holdingMirror && aligned() && recognition>=recognitionTime) connected=true;
        holdingMirror=!holdingMirror && !connected;
        recognition=0;
    }
    void swivel(float yaw,float pitch) {
        mirrorYaw=glm::clamp(mirrorYaw+yaw,-.56f,.56f);
        mirrorPitch=glm::clamp(mirrorPitch+pitch,-.32f,.32f);
    }
    void look(float dx,float dy) {
        if(holdingMirror) { swivel(dx*.0025f,-dy*.0025f);return; }
        if(dx || dy) returnView=false;
        lookYaw=std::remainder(lookYaw+dx*.0025f,glm::two_pi<float>());
        lookPitch=glm::clamp(lookPitch-dy*.0025f,-1.15f,1.15f);
    }
    void update(float dt,float time,float drive,float side=0) {
        dt=std::clamp(dt,0.f,.1f);
        if(stage==Stage::Approach && time>=stopAt) stage=Stage::Stopped;
        if(dt<=0) return;
        const bool inspecting=holdingMirror || (connected && stage==Stage::Stopped && aimed(time));
        mirrorFocus+=((inspecting?1.f:0.f)-mirrorFocus)*(1.f-std::exp(-7.f*dt));
        if(holdingMirror) {
            swivel(side*.42f*dt,drive*.36f*dt);
            recognition=aimed(time) && aligned()?std::min(recognitionTime,recognition+dt):0.f;
        }
        if(connected) {
            formation=std::min(1.f,formation+dt/.65f);
            if(returnView) {
                const float fade=std::exp(-4.f*dt);
                lookYaw*=fade;lookPitch*=fade;
            }
            if(stage==Stage::Stopped && formation>=1.f && drive<-.5f) {
                stage=Stage::Reversing;returnView=aimed(time);
            }
        }
        if(stage==Stage::Reversing) {
            if(reverseDistance>=reverseLength && drive>.5f) {stage=Stage::Departing;departure=0;}
            else {
                const float brakingLimit=std::sqrt(2.f*4.f*std::max(0.f,reverseLength-reverseDistance));
                const float target=std::min(-drive*2.8f,brakingLimit);
                reverseSpeed+=glm::clamp(target-reverseSpeed,-4.f*dt,4.f*dt);
                reverseDistance=glm::clamp(reverseDistance+reverseSpeed*dt,0.f,reverseLength);
                if(reverseDistance>=reverseLength || reverseDistance<=0.f) reverseSpeed=0;
            }
        } else if(stage==Stage::Departing) {
            throttle+=glm::clamp((drive>.5f?1.f:0.f)-throttle,-2.5f*dt,2.f*dt);
            departure=std::min(departureSeconds,departure+dt*throttle);
            if(departure>=departureSeconds) stage=Stage::Done;
        }
    }
    const wchar_t* prompt(float time) const {
        if(holdingMirror) return recognition>=recognitionTime?L"E · 골목 실물화":L"마우스 또는 WASD · 룸미러 상하좌우 조절     E · 놓기";
        if(stage==Stage::Stopped && !connected) return aimed(time)?L"E · 룸미러 잡기":L"전방 통제 중 · 룸미러로 뒤쪽을 확인하세요";
        if(stage==Stage::Stopped && formation>=1.f) return L"S · 열린 골목으로 후진";
        if(stage==Stage::Reversing) return reverseDistance>=reverseLength?L"W · 전진 기어로 출발":L"S · 후진     키를 놓으면 정지";
        if(stage==Stage::Departing) return L"W · 우회로 주행";
        return L"";
    }
};
