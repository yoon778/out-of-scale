#pragma once
#include <algorithm>
#include "OfficeCarEscape.h"

// P1 owns its input and progress. The cinematic clock cannot solve the puzzle.
class OfficeTrafficPuzzle {
public:
    enum class Stage { Approach, Stopped, Reversing, Departing, Done };
    static constexpr float brakeAt=45.f,stopAt=47.f,reverseLength=18.f,departureSeconds=18.f;
    Stage stage=Stage::Approach;
    static constexpr float targetLean=.24f, recognitionTime=.25f;
    float lean=0, recognition=0, formation=0;
    float reverseDistance=0,departure=0,lookYaw=0,lookPitch=0;
    bool connected=false;
    static glm::vec3 stopEye() { return officeCar::seat(brakeAt)+glm::vec3(0,0,-6); }
    static glm::vec3 curbCenter() { return {-19,officeCity::ground+.16f,-112}; }
    bool active(float time) const { return time>=brakeAt; }
    bool finished() const { return stage==Stage::Done; }
    static glm::vec3 reverseAt(float t) {
        return officeCar::bezier(stopEye(),stopEye()+glm::vec3(0,0,7),{-25,-40,-112},{-16,-40,-112},t);
    }
    static glm::vec3 departurePath(float t) {
        if(t<.3f) return officeCar::bezier({-16,-40,-112},{-20,-40,-112},{-17,-40,-118},{-17,-40,-122},t/.3f);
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
        if(time<brakeAt) return officeCar::seat(time);
        if(stage==Stage::Approach) {
            const float t=glm::clamp(time-brakeAt,0.f,2.f);
            return officeCar::seat(brakeAt)+glm::vec3(0,0,-(6*t-1.5f*t*t));
        }
        if(stage==Stage::Stopped) return stopEye();
        if(stage==Stage::Reversing) return reverseAt(reverseDistance/reverseLength);
        return departAt(glm::clamp(departure/departureSeconds,0.f,1.f));
    }
    glm::vec3 eye(float time) const {
        return seatEye(time)+glm::vec3(lean,0,0);
    }
    glm::vec3 heading(float time) const {
        if(time<brakeAt) return officeCar::heading(time);
        if(stage==Stage::Approach || stage==Stage::Stopped) return {0,0,-1};
        if(stage==Stage::Reversing) {
            const float t=reverseDistance/reverseLength;
            return -glm::normalize(reverseAt(std::min(1.f,t+.001f))-reverseAt(std::max(0.f,t-.001f)));
        }
        const float t=glm::clamp(departure/departureSeconds,0.f,1.f);
        return glm::normalize(departAt(std::min(1.f,t+.001f))-departAt(std::max(0.f,t-.001f)));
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
    glm::vec3 mirrorNormal(float time) const {
        const auto center=stopEye()+glm::vec3(.27f,.455f,-1.04f);
        const auto base=glm::normalize(glm::normalize(stopEye()+glm::vec3(targetLean,0,0)-center)+glm::normalize(curbCenter()-center));
        const auto f=heading(time);
        return glm::vec3(glm::rotate(glm::mat4(1),std::atan2(-f.x,-f.z),glm::vec3(0,1,0))*glm::vec4(base,0));
    }
    glm::vec3 virtualEye(float shift) const {
        const auto center=stopEye()+glm::vec3(.27f,.455f,-1.04f);
        const auto normal=glm::normalize(glm::normalize(stopEye()+glm::vec3(targetLean,0,0)-center)+glm::normalize(curbCenter()-center));
        const auto point=stopEye()+glm::vec3(shift,0,0);
        return point-2.f*glm::dot(point-center,normal)*normal;
    }
    static constexpr float nearGateX=-27.35f, shutterX=-23.16f;
    static glm::vec3 onGate(glm::vec3 eye,glm::vec3 point,float x) {
        return eye+(point-eye)*((x-eye.x)/(point.x-eye.x));
    }
    float gateTop() const {
        return onGate(virtualEye(targetLean),{-19,officeCity::ground+.16f,-112},nearGateX).y;
    }
    bool aligned() const {
        const auto eye=virtualEye(lean), authorEye=virtualEye(targetLean);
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
    void interact(float time) {
        if(stage==Stage::Stopped && !connected && aimed(time) && aligned() && recognition>=recognitionTime)
            connected=true;
    }
    void look(float dx,float dy) {
        lookYaw=std::remainder(lookYaw+dx*.0025f,glm::two_pi<float>());
        lookPitch=glm::clamp(lookPitch-dy*.0025f,-1.15f,1.15f);
    }
    void update(float dt,float time,float drive,float side=0) {
        dt=std::clamp(dt,0.f,.1f);
        if(stage==Stage::Approach && time>=stopAt) stage=Stage::Stopped;
        if(dt<=0) return;
        if(stage==Stage::Stopped && !connected) {
            lean=glm::clamp(lean+side*.44f*dt,-.36f,.36f);
            recognition=aimed(time) && aligned()?std::min(recognitionTime,recognition+dt):0.f;
        }
        if(connected) {
            formation=std::min(1.f,formation+dt/.65f);
            if(stage==Stage::Reversing || stage==Stage::Departing)
                lean*=std::max(0.f,1.f-6.f*dt);
            if(stage==Stage::Stopped && formation>=1.f && drive<-.5f) stage=Stage::Reversing;
        }
        if(stage==Stage::Reversing) {
            reverseDistance=glm::clamp(reverseDistance-drive*2.5f*dt,0.f,reverseLength);
            if(reverseDistance>=reverseLength) {stage=Stage::Departing;departure=0;}
        } else if(stage==Stage::Departing) {
            departure=std::min(departureSeconds,departure+dt);
            if(departure>=departureSeconds) stage=Stage::Done;
        }
    }
    const wchar_t* prompt(float time) const {
        if(stage==Stage::Stopped && !connected)
            return recognition>=recognitionTime?L"E · 골목 실물화":L"A / D · 몸 옮기기     룸미러를 살펴보세요";
        if(stage==Stage::Stopped && formation>=1.f) return L"S · 골목으로 후진";
        if(stage==Stage::Reversing) return L"S · 후진     W · 앞으로     놓으면 정지";
        return L"";
    }
};
