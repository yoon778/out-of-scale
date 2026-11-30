#pragma once
#include <algorithm>
#include "OfficeCarEscape.h"

// P1 owns its input and progress. The cinematic clock cannot solve the puzzle.
class OfficeTrafficPuzzle {
public:
    enum class Stage { Approach, Stopped, Reversing, Departing, Done };
    static constexpr float brakeAt=45.f,stopAt=47.f,reverseLength=18.f,departureSeconds=18.f;
    Stage stage=Stage::Approach;
    float mirrorAngle=-.34f,reverseDistance=0,departure=0,lookYaw=0,lookPitch=0;
    bool adjusting=false,connected=false;
    static glm::vec3 stopEye() { return officeCar::seat(brakeAt)+glm::vec3(0,0,-6); }
    static glm::vec3 gate() { return {-23,-40.3f,-112}; }
    bool active(float time) const { return time>=brakeAt; }
    bool aligned() const { return std::abs(mirrorAngle)<.085f; }
    bool finished() const { return stage==Stage::Done; }
    static glm::vec3 reverseAt(float t) {
        return officeCar::bezier(stopEye(),stopEye()+glm::vec3(0,0,7),{-25,-40,-112},{-16,-40,-112},t);
    }
    static glm::vec3 departurePath(float t) {
        if(t<.3f) return officeCar::bezier({-16,-40,-112},{-20,-40,-112},{-17,-40,-118},{-17,-40,-122},t/.3f);
        if(t<.7f) return glm::mix(glm::vec3(-17,-40,-122),glm::vec3(-17,-40,-145),(t-.3f)/.4f);
        return officeCar::bezier({-17,-40,-145},{-17,-40,-158},{-31,-40,-158},{-31,-40,-174},(t-.7f)/.3f);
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
    glm::vec3 eye(float time) const {
        if(time<brakeAt) return officeCar::seat(time);
        if(stage==Stage::Approach) {
            const float t=glm::clamp(time-brakeAt,0.f,2.f);
            return officeCar::seat(brakeAt)+glm::vec3(0,0,-(6*t-1.5f*t*t));
        }
        if(stage==Stage::Stopped) return stopEye();
        if(stage==Stage::Reversing) return reverseAt(reverseDistance/reverseLength);
        return departAt(glm::clamp(departure/departureSeconds,0.f,1.f));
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
        m[3]=glm::vec4(eye(time)+r*.35f-glm::vec3(0,1.65f,0),1);return m;
    }
    glm::vec3 mirrorCenter(float time) const {
        const auto f=heading(time),r=glm::cross(f,glm::vec3(0,1,0));
        return eye(time)+f*1.04f+r*.27f+glm::vec3(0,.455f,0);
    }
    glm::vec3 direction(float time) const {
        if(adjusting) return glm::normalize(mirrorCenter(time)-eye(time));
        const auto f=heading(time),r=glm::cross(f,glm::vec3(0,1,0));
        return glm::normalize((f*std::cos(lookYaw)+r*std::sin(lookYaw))*std::cos(lookPitch)+glm::vec3(0,std::sin(lookPitch),0));
    }
    glm::vec3 mirrorNormal(float time) const {
        const auto base=glm::normalize(glm::normalize(stopEye()-mirrorCenter(stopAt))+glm::normalize(gate()-mirrorCenter(stopAt)));
        const auto rotation=glm::rotate(glm::mat4(1),mirrorAngle,glm::vec3(0,1,0));
        // Rotate with the vehicle after the selected connection is latched.
        const auto f=heading(time);const float yaw=std::atan2(-f.x,-f.z);
        return glm::vec3(glm::rotate(glm::mat4(1),yaw,glm::vec3(0,1,0))*rotation*glm::vec4(base,0));
    }
    bool aimed(float time) const {
        return glm::dot(direction(time),glm::normalize(mirrorCenter(time)-eye(time)))>.978f;
    }
    void interact(float time) {
        if(stage!=Stage::Stopped) return;
        if(adjusting) { adjusting=false;return; }
        if(aimed(time)) adjusting=true;
    }
    void look(float dx,float dy) {
        if(adjusting) mirrorAngle=glm::clamp(mirrorAngle+dx*.0025f,-.65f,.65f);
        else {lookYaw=std::remainder(lookYaw+dx*.0025f,glm::two_pi<float>());lookPitch=glm::clamp(lookPitch-dy*.0025f,-1.15f,1.15f);}
    }
    void update(float dt,float time,float drive) {
        dt=std::clamp(dt,0.f,.1f);
        if(stage==Stage::Approach && time>=stopAt) stage=Stage::Stopped;
        if(dt<=0) return;
        if(stage==Stage::Stopped && !adjusting && aligned() && drive<-.5f) {connected=true;stage=Stage::Reversing;}
        if(stage==Stage::Reversing) {
            reverseDistance=glm::clamp(reverseDistance-drive*2.5f*dt,0.f,reverseLength);
            if(reverseDistance>=reverseLength) {stage=Stage::Departing;departure=0;}
        } else if(stage==Stage::Departing) {
            departure=std::min(departureSeconds,departure+dt);
            if(departure>=departureSeconds) stage=Stage::Done;
        }
    }
    const wchar_t* prompt(float time) const {
        if(adjusting) return L"마우스 좌우 · 룸미러 조절     E · 놓기";
        if(stage==Stage::Stopped && aimed(time)) return L"E · 룸미러 조절";
        if(stage==Stage::Stopped && aligned()) return L"S · 거울 속 골목으로 후진";
        if(stage==Stage::Reversing) return L"S · 후진     W · 앞으로     놓으면 정지";
        return L"";
    }
};
