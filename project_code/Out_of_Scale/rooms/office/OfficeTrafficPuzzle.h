#pragma once
#include <algorithm>
#include "OfficeCarEscape.h"

// P1 owns its input and progress. The cinematic clock cannot solve the puzzle.
class OfficeTrafficPuzzle {
public:
    enum class Stage { Approach, Stopped, Reversing, Departing, Done };
    static constexpr float ramp=2.f, cruiseSeconds=12.f,
        brakeAt=officeCar::sceneAt+ramp+cruiseSeconds,stopAt=brakeAt+ramp,
        turnRadius=5.5f,alleyRadius=4.5f,reverseLength=1.5f+turnRadius*glm::half_pi<float>()+6.5f+
            alleyRadius*glm::half_pi<float>()+1.f,departureSeconds=29.f;
    Stage stage=Stage::Approach;
    static constexpr float recognitionTime=.25f;
    float mirrorYaw=-.10f,mirrorPitch=.060f,recognition=0,formation=0,mirrorFocus=0;
    float roadPreview=0;
    float reverseDistance=0,reverseSpeed=0,departure=0,throttle=0,lookYaw=0,lookPitch=0;
    float crossTrafficTime=0;
    float crossStreetX() const {
        constexpr float duration=18.f,speed=7.f;
        const float t=glm::clamp(crossTrafficTime,0.f,duration);
        if(t<1.f) return -91.f+.5f*speed*t*t;
        if(t>duration-1.f) return 28.f-.5f*speed*(duration-t)*(duration-t);
        return -91.f+speed*(t-.5f);
    }
    bool connected=false, holdingMirror=false,returnView=false;
    static glm::vec3 stopEye() { return {-31,-40,-119}; }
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
        if(t<.20f) return officeCar::bezier(reverseAt(1),{-14.5f,-40,-112},{-17,-40,-118},{-17,-40,-122},t/.20f);
        if(t<.60f) return glm::mix(glm::vec3(-17,-40,-122),glm::vec3(-17,-40,-160.5f),(t-.20f)/.40f);
        constexpr float radius=7.5f;
        if(t<.75f) {
            const float a=glm::half_pi<float>()*((t-.60f)/.15f);
            return {-24.5f+radius*std::cos(a),-40,-160.5f-radius*std::sin(a)};
        }
        if(t<.80f) return glm::mix(glm::vec3(-24.5f,-40,-168),glm::vec3(-28.1f,-40,-168),(t-.75f)/.05f);
        if(t<.95f) {
            const float a=glm::half_pi<float>()*((t-.80f)/.15f);
            return {-28.1f-radius*std::sin(a),-40,-175.5f+radius*std::cos(a)};
        }
        return {-35.6f,-40,glm::mix(-175.5f,officeCity::bridgeStopZ,(t-.95f)/.05f)};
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
    static constexpr float entryRadius=10.5f,entryArc=entryRadius*glm::half_pi<float>(),approachLength=entryArc+60.f;
    static float approachDistance(float time) {
        const float elapsed=glm::clamp(time-officeCar::sceneAt,0.f,stopAt-officeCar::sceneAt);
        const float start=std::min(elapsed,ramp),end=glm::clamp(time-brakeAt,0.f,ramp);
        const float seconds=start*start/(2*ramp)+glm::clamp(elapsed-ramp,0.f,cruiseSeconds)+end-end*end/(2*ramp);
        return seconds*(approachLength/(ramp+cruiseSeconds));
    }
    static glm::vec3 approachAt(float metres) {
        if(metres<0) return officeCar::cityApproachEye-glm::vec3(metres,0,0);
        if(metres>=entryArc) return {-31,-40,-59-(metres-entryArc)};
        const float a=metres/entryRadius;
        return officeCar::cityApproachEye-glm::vec3(entryRadius*std::sin(a),0,entryRadius*(1.f-std::cos(a)));
    }
    static glm::vec3 approachHeading(float metres) {
        const float a=glm::clamp(metres/entryRadius,0.f,glm::half_pi<float>());
        return {-std::cos(a),0,-std::sin(a)};
    }
    glm::vec3 seatEye(float time) const {
        if(time<officeCar::sceneAt) return officeCar::seat();
        if(stage==Stage::Approach) return approachAt(approachDistance(time));
        if(stage==Stage::Stopped) return stopEye();
        if(stage==Stage::Reversing) return reverseAt(reverseDistance/reverseLength);
        return departAt(glm::clamp(departure/departureSeconds,0.f,1.f));
    }
    glm::vec3 eye(float time) const {
        return seatEye(time);
    }
    glm::vec3 heading(float time) const {
        if(time<officeCar::sceneAt) return officeCar::parkedHeading;
        if(stage==Stage::Approach) return approachHeading(approachDistance(time));
        if(stage==Stage::Stopped) return {0,0,-1};
        if(stage==Stage::Reversing) {
            const float t=reverseDistance/reverseLength;
            return -glm::normalize(reverseAt(std::min(1.f,t+.001f))-reverseAt(std::max(0.f,t-.001f)));
        }
        const float t=glm::clamp(departure/departureSeconds,0.f,1.f);
        return glm::normalize(departAt(std::min(1.f,t+.012f))-departAt(std::max(0.f,t-.012f)));
    }
    float wheelTurn(float time) const {
        if(stage==Stage::Approach) {
            const float d=approachDistance(time);
            return officeCar::steeringWheel(approachAt(d-.5f),approachAt(d),approachAt(d+.5f));
        }
        if(stage==Stage::Reversing) {
            const float t=reverseDistance/reverseLength;
            return officeCar::steeringWheel(reverseAt(t-.025f),reverseAt(t),reverseAt(t+.025f),true);
        }
        if(stage==Stage::Departing) {
            const float t=departure/departureSeconds;
            return officeCar::steeringWheel(departAt(t-.012f),departAt(t),departAt(t+.012f));
        }
        return 0;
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
    static constexpr float wallX=-23.18f;
    // Two real objects carry the straight and curved halves of the same lane.
    static constexpr float apronToeX=-27.67f,apronGrade=.18f,apronSurface=.035f;
    static constexpr float apronFromZ=-117.40f,apronToZ=-109.46f,railCornerZ=-116.92f;
    static float apronRise(float x,float depth) { return (x-apronToeX)*apronGrade*(1.f-depth); }
    static glm::vec3 plinthPoint(glm::vec3 point,glm::vec3 eye,float depth=0.f) {
        if(depth>=1.f) return point;
        // Intersect the design ray with the sloping concrete, including the height of the paint.
        const auto ray=point-eye;
        const float slope=apronGrade*(1.f-depth);
        const float paintY=officeCity::ground+apronSurface+.002f+.25f*(point.y-officeCity::ground-.055f);
        const float y=glm::mix(paintY,point.y,depth);
        const float t=(y+apronRise(eye.x,depth)-eye.y)/(ray.y-slope*ray.x);
        return eye+ray*t;
    }
    static glm::vec3 wallPoint(glm::vec3 point,glm::vec3 eye,float depth) {
        if(depth>=1.f) return point;
        const auto ray=point-eye;
        const float distance=wallX-.14f-eye.x;
        // A thin relief separates paint layers. Inverse depth preserves straight edges.
        return eye+ray*(distance/glm::mix(ray.x,distance,.022f+.978f*depth));
    }
    static glm::vec3 wallBacking(glm::vec3 point,glm::vec3 eye,float depth) {
        // Only the masonry behind the opening recedes. Keep its outline fixed in the mirror.
        const auto ray=point-eye;
        return eye+ray*glm::mix(1.f,(-9.8f-eye.x)/ray.x,depth);
    }
    // Metres along the two continuous edge lines of the final courtyard road.
    static constexpr std::array<float,7> threadCuts{{-6.f,0.f,1.77f,3.98f,5.97f,7.0685835f,10.7185835f}};
    enum class Carrier { Ramp, NearRelief, MiddleRelief, Wall };
    static constexpr float nearReliefX=-27.48f,middleReliefX=-25.61f;
    static Carrier carrier(int section,float side) {
        constexpr Carrier outer[]={Carrier::Ramp,Carrier::Wall,Carrier::NearRelief,Carrier::MiddleRelief,Carrier::Wall,Carrier::Wall};
        constexpr Carrier inner[]={Carrier::Ramp,Carrier::NearRelief,Carrier::Wall,Carrier::NearRelief,Carrier::Wall,Carrier::Wall};
        return (side<0?outer:inner)[section];
    }
    static glm::vec3 threadTarget(float metres,float side) {
        const float angle=glm::clamp(metres/alleyRadius,0.f,glm::half_pi<float>());
        const float radius=alleyRadius-side;
        return {-19.f+std::min(metres,0.f)+radius*std::sin(angle),officeCity::ground+.078f,
                -107.5f-radius*std::cos(angle)+std::max(0.f,metres-threadCuts[5])};
    }
    static glm::vec3 threadPoint(Carrier support,glm::vec3 target,glm::vec3 designEye,float depth) {
        if(support==Carrier::Wall) return wallPoint(target,designEye,depth);
        if(support==Carrier::Ramp) return plinthPoint(target,designEye,depth);
        const float x=(support==Carrier::NearRelief?nearReliefX:middleReliefX)-.018f;
        const auto ray=target-designEye;
        return glm::mix(designEye+ray*((x-designEye.x)/ray.x),target,depth);
    }
    static float edgeError(glm::vec3 observer,glm::vec3 designEye,float side) {
        float worst=0.f;
        for(int joint=1;joint<int(threadCuts.size())-1;++joint) {
            const auto mark=threadTarget(threadCuts[joint],side);
            const auto a=threadPoint(carrier(joint-1,side),mark,designEye,0);
            const auto b=threadPoint(carrier(joint,side),mark,designEye,0);
            worst=std::max(worst,glm::distance(glm::normalize(a-observer),glm::normalize(b-observer)));
        }
        return worst;
    }
    static constexpr float joinedError=.0045f;
    static float curbAmount(float error) {
        // Give the turn several degrees of mirror travel over which to acquire relief.
        return 1.f-glm::smoothstep(joinedError,.028f,error);
    }
    bool aligned() const {
        const auto eye=virtualEye(mirrorYaw,mirrorPitch),designEye=virtualEye(0,0);
        for(float side:{-1.97f,1.97f}) if(edgeError(eye,designEye,side)>joinedError) return false;
        const auto center=mirrorCenter(stopAt),normal=glassNormal(mirrorYaw,mirrorPitch);
        const auto right=glm::normalize(glm::cross(glm::vec3(0,1,0),normal)),up=glm::cross(normal,right);
        for(float offset:{-1.97f,1.97f}) {
            const glm::vec3 seam(-19,officeCity::ground+.078f,-112+offset);
            const auto back=glm::normalize(wallPoint(seam,designEye,0)-eye);
            const float incidence=glm::dot(back,normal);
            if(incidence<=0.f) return false;
            const auto hit=eye+back*(glm::dot(center-eye,normal)/incidence)-center;
            if(std::abs(glm::dot(hit,right))>.32f || std::abs(glm::dot(hit,up))>.12f) return false;
        }
        return true;
    }
    bool aimed(float time) const {
        return glm::dot(direction(time),glm::normalize(mirrorCenter(time)-eye(time)))>.978f;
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
        }
        if(stage==Stage::Stopped) {
            const bool joined=connected || aligned();
            const float step=joined?dt/.85f:-dt/.35f;
            roadPreview=glm::clamp(roadPreview+step,0.f,1.f);
            recognition=holdingMirror && aimed(time) && joined?std::min(recognitionTime,recognition+dt):0.f;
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
            crossTrafficTime=std::min(18.f,crossTrafficTime+dt);
            departure=std::min(departureSeconds,departure+dt*throttle);
            if(departure>=departureSeconds) stage=Stage::Done;
        }
    }
    const wchar_t* prompt(float time) const {
        if(holdingMirror) return recognition>=recognitionTime?L"E · 이어진 길 실물화":L"마우스 / WASD · 흩어진 실선을 한 굽이로 잇기     E · 놓기";
        if(stage==Stage::Stopped && !connected) return aimed(time)?L"E · 룸미러 잡기":L"전방 통제 중 · 룸미러로 뒤쪽을 확인하세요";
        if(stage==Stage::Stopped && formation>=1.f) return L"S · 열린 골목으로 후진";
        if(stage==Stage::Reversing) return reverseDistance>=reverseLength?L"W · 전진 기어로 출발":L"S · 후진     키를 놓으면 정지";
        if(stage==Stage::Departing) return L"W · 우회로 주행";
        return L"";
    }
};
