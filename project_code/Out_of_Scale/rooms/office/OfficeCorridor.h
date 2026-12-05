#pragma once
#include "../shared/BoxRenderer.h"
#include "OfficePortableLight.h"
#include "OfficeStairPassage.h"
#include <memory>
#include <optional>
#include "../shared/PerspectiveCarry.h"
#include "../school/SchoolRenderer.h"
#include <GL/glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <array>
#include <cmath>

#include "OfficeStorage.h"
#include "OfficeOverlook.h"
#include "OfficeGuardStation.h"
#include "OfficeCarEscape.h"
#include "OfficeTrafficPuzzle.h"
#include "OfficeRoadPuzzles.h"

// Three real descending flights around a triangular void. The next storey repeats
// the same 3F landing; Player position and view are never teleported or rotated.
class OfficeCorridor {
public:
    static constexpr float edgeLength=36.f,routeLength=108.f,period=108.f,halfWidth=2.4f,eyeHeight=1.65f;
    static constexpr float tread=.5f,riser=.18f,flightDrop=7.2f,loopDrop=21.6f;
    static glm::vec3 vertex(int i) {
        const glm::vec3 v[]{{0,0,0},{0,0,-36},{31.1769145f,0,-18}};
        return v[(i%3+3)%3];
    }
    static glm::vec3 forward(int i) { return glm::normalize(vertex(i+1)-vertex(i)); }
    static glm::vec3 right(int i) { return glm::cross(forward(i),glm::vec3(0,1,0)); }
    static float localStation(float s) { return s-std::floor(s/routeLength)*routeLength; }
    static float groundAt(float s) {
        const float flight=std::floor(s/edgeLength),t=s-flight*edgeLength;
        // A continuous support ramp under discrete treads keeps the camera steady.
        return -flight*flightDrop-glm::clamp(t-10.f,0.f,20.f)*(riser/tread);
    }
    static glm::vec3 point(float s,float lateral=0) {
        const float wrapped=localStation(s);
        const int i=std::min(2,int(wrapped/edgeLength));
        auto p=vertex(i)+forward(i)*(wrapped-i*edgeLength)+right(i)*lateral;
        p.y=groundAt(s)+eyeHeight;return p;
    }
    static float phase(glm::vec3 p) {
        float nearest=1e9f,result=0;
        for(int i=0;i<3;++i) {
            const float t=glm::clamp(glm::dot(p-vertex(i),forward(i)),0.f,edgeLength);
            auto d=p-(vertex(i)+forward(i)*t);d.y=0;
            if(glm::length(d)<nearest) { nearest=glm::length(d);result=i*edgeLength+t; }
        }
        return localStation(result);
    }
    static float station(glm::vec3 p) {
        const float s=phase(p);
        return s+std::round((groundAt(s)-(p.y-eyeHeight))/loopDrop)*routeLength;
    }
    static float floorAt(glm::vec3 p) {
        if(officeOverlook::contains(p.x,p.z))
            return std::round((p.y-eyeHeight+flightDrop)/loopDrop)*loopDrop-flightDrop;
        return groundAt(station(p));
    }
    static float levelBase(glm::vec3 p) {
        if(officeOverlook::contains(p.x,p.z)) return floorAt(p)+flightDrop;
        return -std::floor(station(p)/routeLength)*loopDrop;
    }
    glm::vec3 enter() { *this=OfficeCorridor{};return point(6); }
    void startCityDrive() { carClock_=carTime_=officeCar::sceneAt; }
    // Development shortcut: skip the drive to a stop. 0 rear-view mirror, 1 bridge, 2 billboard, 3 desk.
    void skipDrive(int stop) {
        startCityDrive();
        carClock_=carTime_=OfficeTrafficPuzzle::stopAt;
        if(stop<=0) return;
        traffic_.stage=OfficeTrafficPuzzle::Stage::Done;
        traffic_.connected=true;traffic_.formation=traffic_.roadPreview=1;
        traffic_.reverseDistance=OfficeTrafficPuzzle::reverseLength;traffic_.departure=OfficeTrafficPuzzle::departureSeconds;
        roads_.begin();
        if(stop>=2) {
            roads_.bridgeLocked=roads_.bridgeCrossing=true;roads_.bridgeForm=1;
            roads_.stage=OfficeRoadPuzzles::Stage::Billboard;
        }
        if(stop>=3) {
            roads_.billboardOpen=true;roads_.roadForm=1;roads_.boardAngle=0;
            roads_.travel=OfficeRoadPuzzles::deskStop;roads_.stage=OfficeRoadPuzzles::Stage::Desk;
        }
    }
    void openOfficeEntrance() { officeEntrance_=true; }
    bool inOfficePassage(glm::vec3 p) const {
        return officeEntrance_ && std::abs(p.y-eyeHeight)<3.f && officePassage::contains(p.x,p.z);
    }
    bool trafficActive() const { return busy() && traffic_.active(carTime_); }
    const OfficeRoadPuzzles& roadPuzzles() const {return roads_;}
    const OfficeTrafficPuzzle& traffic() const { return traffic_; }
    void trafficLook(float dx,float dy) { if(roads_.started)roads_.look(dx,dy);else if(trafficActive()) traffic_.look(dx,dy); }
    void roadJump() { if(roads_.started) roads_.jump(); }
    void trafficDrive(float input,float side=0) { drive_=glm::clamp(input,-1.f,1.f);strafe_=glm::clamp(side,-1.f,1.f); }
    bool busy() const { return carTime_>=0; }
    bool guardViewed() const { return guardViewed_; }
    float carTime() const { return carTime_; }
    glm::vec3 carHandle(glm::vec3 eye) const { return officeCar::handle(floorAt(eye)); }
    bool carAimed(glm::vec3 eye,glm::vec3 direction) const {
        return !busy() && exitAngle_>75 && officeOverlook::contains(eye.x,eye.z) &&
            (eye.x<officeStairSpace::passageLeft || eye.z<=officeStairSpace::galleryJoinZ) &&
            aimed(eye,direction,carHandle(eye),2.1f);
    }
    glm::vec3 carEye() const {
        if(roads_.started)return roads_.eye();
        if(trafficActive()) return traffic_.eye(carTime_);
        return glm::mix(officeStairSpace::galleryPoint(carBoardEye_),officeCar::seat(),
                        glm::smoothstep(0.f,officeCar::boardSeconds,carTime_));
    }
    glm::vec3 carDirection() const {
        if(roads_.started)return roads_.direction();
        if(trafficActive()) return traffic_.direction(carTime_);
        const auto target=officeCar::parkedHeading;
        const float t=glm::smoothstep(0.f,officeCar::boardSeconds,carTime_);
        const float start=std::atan2(carBoardDirection_.x,carBoardDirection_.z);
        const float yaw=start+std::remainder(std::atan2(target.x,target.z)-start,glm::two_pi<float>())*t;
        const float pitch=glm::mix(std::asin(glm::clamp(carBoardDirection_.y,-1.f,1.f)),std::asin(target.y),t);
        return {std::sin(yaw)*std::cos(pitch),std::sin(pitch),std::cos(yaw)*std::cos(pitch)};
    }
    bool finished() const { return escaped_; }
    float exitReveal() const { return exitReveal_; }
    float exitAngle() const { return exitAngle_; }
    static glm::vec3 exitTarget(glm::vec3 eye) {
        return {officeStairSpace::exitX,levelBase(eye)-flightDrop+1.35f,officeStairSpace::exitZ};
    }
    int loops() const { return loops_; }
    int descendedSteps() const { return downSteps_; }
    int ascendedSteps() const { return upSteps_; }
    bool lampOnFloor() const { return floorLamp_.has_value(); }
    bool holdingLamp() const { return holdingLamp_; }
    bool holdingMoon() const { return moonState_==MoonState::Held; }
    enum class MoonState { Sky, Held, Rolling };
    MoonState moonState() const { return moonState_; }
    int moonReturns() const { return moonReturns_; }
    float moonRoute() const { return moonS_; }
    glm::vec3 moonPosition() const { return moonPosition_; }
    glm::vec3 moonVelocity() const { return moonVelocity_; }
    static glm::vec3 skyMoon(glm::vec3 eye) { return {-75,levelBase(eye)+20,-6}; }
    static constexpr float lampStation=24.f;
    static glm::vec3 ceilingLamp(glm::vec3 eye) {
        return {-.45f,levelBase(eye)+groundAt(lampStation)+3.24f,-lampStation};
    }
    bool roomUnlocked() const { return loops_>0; }
    float doorAmount() const { return door_; }
    static glm::vec3 doorHandle(glm::vec3 eye) { return {-2.17f,levelBase(eye)+1.1f,-6.7f}; }
    static bool inSideRoom(glm::vec3 eye) {
        return eye.x< -2.4f && eye.x>=-8.4f && eye.z< -2.5f && eye.z> -9.5f;
    }
    const wchar_t* label(glm::vec3 eye,glm::vec3 direction) const;
    void interact(glm::vec3 eye,glm::vec3 direction);
    void update(float dt,glm::vec3 eye,glm::vec3 direction={});
    glm::vec3 resolve(glm::vec3 previous,glm::vec3 desired,bool* grounded) {
        if(busy()) { *grounded=true;return carBoardEye_; }
        const auto movement=desired-previous;
        const int count=std::max(1,int(std::ceil(glm::length(glm::vec2(movement.x,movement.z))/.08f)));
        const auto delta=movement/float(count);
        auto p=previous;
        bool blockedX=false,blockedZ=false;
        for(int step=0;step<count;++step) {
            for(int axis:{0,2}) {
                auto next=p;next[axis]+=delta[axis];
                if(clear(next)) p=next;
                else if(axis==0) blockedX=true;
                else blockedZ=true;
            }
        }
        if(!blockedX) p.x=desired.x;
        if(!blockedZ) p.z=desired.z;
        const float oldFloor=floorAt(previous),floor=floorAt(p);
        const bool standing=std::abs(previous.y-eyeHeight-oldFloor)<.03f;
        p.y=(standing && movement.y<=0)?floor+eyeHeight:std::max(desired.y,floor+eyeHeight);
        p.y=std::min(p.y,floor+3.12f);
        if(inOfficePassage(p)) p.y=std::min(p.y,officePassage::height-.13f);
        if(std::abs(p.x-officeStairSpace::exitX)<panelWidth*.5f+.25f && std::abs(p.z-panelZ)<.34f) p.y=std::min(p.y,floor+panelHeight-.13f);
        *grounded=std::abs(p.y-eyeHeight-floor)<.002f;
        const float current=station(p);
        const int before=stepIndex(travel_),after=stepIndex(current);
        if(!officeOverlook::contains(p.x,p.z) && !officeOverlook::contains(previous.x,previous.z)) {
            if(*grounded) { downSteps_+=std::max(0,after-before);upSteps_+=std::max(0,before-after); }
            travel_=current;
            loops_=std::max(loops_,int(std::floor((std::abs(travel_-6.f)+.02f)/routeLength)));
        }
        return p;
    }
    void draw(const glm::mat4&,glm::vec3,glm::vec3,const BoxRenderer&,school::Renderer&,float,int,int) const;
    static constexpr float stairDarkness=.90f;
    float stairAmbientBoost() const {
        constexpr float cap=moonLapLimit*moonLapLightStep;
        const float headroom=1.f-moonLapLight_/cap;
        return moonLapLight_+.05f*moonMotionLight_*headroom;
    }
    float stairSightScale() const {
        constexpr float fullLight=moonLapLimit*moonLapLightStep;
        return glm::mix(.71f,1.195f,moonLapLight_/fullLight);
    }
    static void shadeAmbient(school::Renderer& hud,float darkness);
    bool limitSight(const glm::mat4& vp,glm::vec3 eye,float amount) const;
    void drawMoonAndLight(const glm::mat4& vp,school::Renderer& hud,glm::vec3 eye,glm::vec3 direction,
                          bool drawSurface=true,bool reuseDepth=false) const;
    void drawCarriedLamp(const glm::mat4&,const BoxRenderer&,glm::vec3,glm::vec3) const;
private:
    void drawScene(const glm::mat4&,glm::vec3,glm::vec3,const BoxRenderer&,school::Renderer&,int,int,int,bool=false) const;
    void drawGuardFeed(int index,float floor,bool showMoon,const BoxRenderer&,school::Renderer&) const;
    mutable std::shared_ptr<officeGuard::MonitorFeeds> guardFeeds_;
    mutable std::shared_ptr<OfficePortableLight> guardLight_;
    mutable float guardFeedFloor_=0.f;
    float guardClock_=0.f;
    float guardWatch_=0.f;
    bool guardViewed_=false;
    float guardGate_=0.f;
    bool officeEntrance_=false;
    OfficeTrafficPuzzle traffic_;
    OfficeRoadPuzzles roads_;
    float drive_=0,strafe_=0;
    float carTime_=-1;
    double carClock_=0;
    glm::vec3 carBoardEye_{0},carBoardDirection_{0,0,1};
    bool holdingLamp_=false;
    mutable std::shared_ptr<OfficePortableLight> portableLight_;
    std::optional<glm::vec3> floorLamp_;
    std::optional<glm::vec3> lampPlacement(glm::vec3 eye,glm::vec3 direction) const;
    bool lampAimed(glm::vec3 eye,glm::vec3 direction) const;
    static void drawWorkLamp(const BoxRenderer& renderer,const glm::mat4& vp,const glm::mat4& model);
    static constexpr float panelZ=officeStairSpace::exitZ,panelWidth=1.72f,panelHeight=2.2f;
    static constexpr float exitHinge=officeStairSpace::exitX+panelWidth*.5f;
    bool exitRequested_=false,escaped_=false;
    float exitAngle_=0,exitReveal_=0;
    bool exitAimed(glm::vec3 eye,glm::vec3 direction) const;
    glm::mat4 exitModel(float base,float angle) const;
    bool exitContact(glm::vec3 p,float radius,float angle) const;
    void updateExit(float dt,glm::vec3 eye,glm::vec3 direction);
    void drawExit(const glm::mat4&,glm::vec3,const BoxRenderer&,school::Renderer&,int) const;
    int loops_=0,downSteps_=0,upSteps_=0;
    float door_=0,doorTime_=0,travel_=6;
    bool doorRequested_=false;
    MoonState moonState_=MoonState::Sky;
    static constexpr int moonLapLimit=3;
    static constexpr float moonLapLightStep=.10f;
    int moonLitLaps_=0;
    float moonMotionLight_=0.f,moonLapLight_=0.f;
    float moonTripDistance_=0.f,nextMoonLap_=routeLength;
    float moonRatio_=.14f,moonRadius_=.31f,moonS_=0,returnAt_=0;
    glm::vec3 moonPosition_{0},moonVelocity_{0};
    double moonAccumulator_=0;
    int moonReturns_=0;
    int moonTurnCorner_=-1;
    bool moonTurning_=false,moonCornerExit_=false;
    float moonTurnOffset_=0;
    glm::mat4 moonRotation_{1};
    bool skyAimed(glm::vec3 eye,glm::vec3 direction) const;
    bool canRoll(glm::vec3 eye,glm::vec3 direction) const;
    bool catchAimed(glm::vec3 eye,glm::vec3 direction) const;
    bool interactMoon(glm::vec3 eye,glm::vec3 direction);
    void updateMoon(float dt,glm::vec3 eye);
    perspective::Pose carriedMoon(glm::vec3 eye,glm::vec3 direction) const;
    void drawMoon(school::Renderer& hud,glm::vec3 eye,glm::vec3 direction,float brightness=1.f) const;
    float moonSupport(float station) const;
    void collideMoon(glm::vec3& position,glm::vec3& velocity);
    bool moonVisible(glm::vec3 eye) const;
    void stepMoon(float dt,glm::vec3 eye);
    void steerMoonCorner(glm::vec3& horizontal,float dt,bool nearGround);
    bool inMoonCover() const {
        return moonPosition_.x>.6f && moonPosition_.x<2.2f && moonPosition_.z< -3.7f && moonPosition_.z> -9.3f;
    }
    static int stepIndex(float s) {
        const float f=std::floor(s/edgeLength);
        return int(f)*40+int(std::floor(glm::clamp(s-f*edgeLength-10.f,0.f,20.f)/tread+.0001f));
    }
    static bool aimed(glm::vec3 eye,glm::vec3 direction,glm::vec3 target,float reach) {
        const auto delta=target-eye;
        return glm::length(delta)<reach && glm::length(delta)>.001f && glm::dot(glm::normalize(delta),direction)>.9f;
    }
    static bool inside(float x,float z) {
        if(officeOverlook::contains(x,z)) return true;
        if(x>=-8.4f && x<=-2.4f && z>=-9.5f && z<=-2.5f) return true;
        const glm::vec3 p{x,0,z};
        bool inner=true;
        for(int i=0;i<3;++i) {
            const float d=glm::dot(p-vertex(i),right(i));
            if(d< -halfWidth) return false;
            if(d<=halfWidth) inner=false;
        }
        return !inner;
    }
    bool clear(glm::vec3 p) const {
        if(officeOverlook::contains(p.x,p.z) && officeCar::blocks(p)) return false;
        if(officeOverlook::guardDeskBlocks(p)) return false;
        for(float x:{-.25f,.25f}) for(float z:{-.25f,.25f})
            if(!inside(p.x+x,p.z+z) && !inOfficePassage(p+glm::vec3(x,0,z))) return false;
        if(exitContact(p,.27f,exitAngle_)) return false;
        if(p.x> -2.65f && p.x<3.01f && std::abs(p.z-panelZ)<.27f &&
           std::abs(p.x-officeStairSpace::exitX)>panelWidth*.5f-.25f) return false;
        if(officeStorage::blocksPlayer(p,floorAt(p))) return false;
        if(officeOverlook::blocksRoute(p,guardGate_>=1.f)) return false;
        const float t=-p.z;
        // Fixed service casing on the main landing.
        if(p.x>.32f && p.x<2.48f && t>3.45f && t<9.55f) return false;
        if(t>2.2f && t<9.8f && std::abs(p.x+2.4f)<.34f && (t<5.15f || t>6.85f || door_<.99f)) return false;
        if(p.x< -2.05f && p.x> -4.95f && t>4.4f && t<7.5f) {
            const auto q=glm::vec3(glm::rotate(glm::mat4(1),-door_*glm::half_pi<float>(),glm::vec3(0,1,0))*
                                  glm::vec4(p.x+2.4f,0,4.9f-t,0));
            if(std::abs(q.x)<.32f && q.z> -2.45f && q.z<.25f) return false;
        }
        if(inSideRoom(p)) {
            if(p.x< -6.15f && t>4.15f && t<7.85f) return false;
            if(p.x< -4.f && p.x> -6.8f && t>8.05f) return false;
        }
        return true;
    }
    static glm::mat4 frame(int i) {
        glm::mat4 m(1);m[0]=glm::vec4(right(i),0);m[2]=glm::vec4(-forward(i),0);m[3]=glm::vec4(vertex(i),1);return m;
    }
};
#include "OfficeLitExit.inc"
#include "OfficeMoonPhysics.inc"
#include "OfficeCorridorMoon.inc"
#include "OfficeCorridorInteraction.inc"
#include "OfficeCorridorDraw.inc"
