#pragma once
#include "../shared/BoxRenderer.h"
#include "../school/SchoolRenderer.h"
#include "OfficeCorridor.h"
#include <GL/glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <bitset>
#include <cmath>
#include <vector>

class OfficeRoom {
public:
    enum class Phase { Day, Working, Drinking, Night, Opening, Connected, ExitOpening, ExitReady, Corridor };
    enum class Action { Work, Monitor, Lamp, Printer, Files, Coffee, Stamp, Shredder, Calendar, Board, None };
    static constexpr int approachSteps=static_cast<int>(Action::None);
    static constexpr float workDuration=4.2f,coffeeDuration=3.6f;
    struct WindowView { glm::vec3 eye, direction; };
    static constexpr float halfSize=80.f,eyeHeight=1.65f;
    static constexpr glm::vec3 spawnEye{0,eyeHeight,6};
    static constexpr float spawnYaw=0;
    OfficeRoom() { build(); }
    // Only a first arrival from the discharge gate uses the glazed entry walk.
    bool arriving=false;
    bool initialize() { return renderer_.initialize() && hudRenderer_.initialize(); }
    const char* title() const { return "Out of Scale | Office | E Interact | WASD Move | Esc Pause"; }
    bool inspectingWindow() const { return phase_==Phase::Working || phase_==Phase::Drinking || usingWorkProp() || (phase_==Phase::Corridor && corridor_.busy()); }
    const OfficeCorridor& corridor() const { return corridor_; }
    // Development shortcut: restart only the stair stage, preserving office props.
    glm::vec3 startStairTest() {
        arriving=false;phase_=Phase::Corridor;escaped_=false;timer_=0;stairOrigin_={};
        return corridor_.enter();
    }
    glm::vec3 startRoadTest() {
        const auto spawn=startStairTest();
        corridor_.startCityDrive();
        return spawn;
    }
    glm::vec3 startDriveTest(int stop) {
        const auto spawn=startStairTest();
        corridor_.skipDrive(stop);
        return spawn;
    }
    bool isCarrying() const { return phase_==Phase::Corridor && (corridor_.holdingLamp() || corridor_.holdingMoon()); }
    bool carControls() const { return phase_==Phase::Corridor && corridor_.trafficActive(); }
    void carLook(float dx,float dy) { corridor_.trafficLook(dx,dy); }
    void carDrive(float input,float side=0) { corridor_.trafficDrive(input,side); }
    void footJump() { if(phase_==Phase::Corridor) corridor_.roadJump(); }
    bool escaped() const { return escaped_; }
    int heldItem() const { return -1; }
    Phase phase() const { return phase_; }
    float nightAmount() const { return night_; }
    int actionCount() const { return static_cast<int>(completedActions_.count()); }
    const wchar_t* unfinishedTask() const {
        // Match the actual outstanding actions even if the player chose a different order.
        static constexpr const wchar_t* thoughts[]{
            L"내 자리만 의자가 쭉 빠져 있네.",
            L"모니터가 눈부셔서 그런가. 눈이 뻑뻑하네.",
            L"책상 위가 어쩐지 어둡더라. 스탠드가 꺼져 있었네.",
            L"아까 프린터에 뭐 하나 걸어 뒀는데…",
            L"서류가 언제 이렇게 쌓였지?",
            L"커피 다 식었겠다.",
            L"결재란이 비어 있네. 내 건가?",
            L"이 종이들, 그냥 버리긴 좀 찜찜한데…",
            L"일력이 아직도 어제네.",
            L"다 끝난 줄 알았는데… 보드에 카드가 남았네."
        };
        static_assert(sizeof(thoughts)/sizeof(*thoughts)==approachSteps);
        for(int i=0;i<approachSteps;++i)
            if(!completedActions_.test(i)) return thoughts[i];
        return nullptr;
    }
    bool monitorOn() const { return monitorOn_; }
    float passageOpening() const { return passage_; }
    bool lampOn() const { return lampOn_; }
    bool filesSorted() const { return filesSorted_; }
    int printCount() const { return printCount_; }
    int coffeeCount() const { return coffeeCount_; }
    float twinDistance() const {
        // Keep the original step duration and destination; settle each approach
        // instead of starting/stopping the facade at full speed.
        const double whole=std::floor(double(approach_)),part=double(approach_)-whole;
        const double eased=part*part*part*(part*(part*6.0-15.0)+10.0);
        const double progress=std::clamp((whole+eased)/approachSteps,0.0,1.0);
        // Stable interpolation avoids cancellation at the almost-stationary
        // endpoints of a long-distance approach.
        return float(std::exp(std::log(1200.0)+(std::log(1.8)-std::log(1200.0))*progress*progress));
    }
    glm::vec3 twinPoint(glm::vec3 point) const {
        return {-point.x,point.y,-twinDistance()-point.z-1.f};
    }
    bool roomArrived() const { return approach_>=float(approachSteps); }
    WindowView windowView(glm::vec3 eye,glm::vec3 direction) const {
        if(usingWorkProp()) {
            const float t=gestureTime();
            const float lean=glm::smoothstep(0.f,.28f,t)*(1.f-glm::smoothstep(.75f,1.f,t));
            return {glm::mix(actionStartEye_,workCloseEye_,lean),
                    glm::normalize(glm::mix(actionStartDirection_,workAim_,lean))};
        }
        if(phase_==Phase::Drinking) return {actionStartEye_,actionStartDirection_};
        if(phase_!=Phase::Working) return {eye,direction};
        const float amount=timer_<.9f?glm::clamp(timer_/.9f,0.f,1.f):
            (timer_>3.3f?glm::clamp((workDuration-timer_)/.9f,0.f,1.f):1.f);
        const float side=actionStartEye_.x<0?-1.05f:1.05f;
        const glm::vec3 behind{side,eyeHeight,std::max(4.2f,actionStartEye_.z)};
        const glm::vec3 beside{side,eyeHeight,3.35f};
        glm::vec3 seated;
        if(amount<.33f) seated=glm::mix(actionStartEye_,behind,glm::smoothstep(0.f,.33f,amount));
        else if(amount<.66f) seated=glm::mix(behind,beside,glm::smoothstep(.33f,.66f,amount));
        else seated=glm::mix(beside,glm::vec3(0,1.25f,3.35f),glm::smoothstep(.66f,1.f,amount));
        const auto aim=glm::mix(actionStartDirection_,glm::normalize(glm::vec3(0,-.14f,-1)),glm::smoothstep(0.f,1.f,amount));
        return {seated,glm::normalize(aim)};
    }
    struct CoffeePose { glm::vec3 center; float tilt,grip; };
    CoffeePose coffeePose() const {
        const glm::vec3 rest{4.8f,1.02f,3.5f};
        if(phase_!=Phase::Drinking) return {rest,0,0};
        const auto right=glm::normalize(glm::cross(actionStartDirection_,glm::vec3(0,1,0)));
        const auto carry=actionStartEye_+actionStartDirection_*.48f+right*.16f-glm::vec3(0,.28f,0);
        const auto mouth=actionStartEye_+actionStartDirection_*.25f+right*.09f-glm::vec3(0,.16f,0);
        if(timer_<.45f) return {rest,0,glm::smoothstep(0.f,.45f,timer_)};
        if(timer_<1.15f) {
            const float t=glm::smoothstep(.45f,1.15f,timer_);
            return {glm::mix(rest,carry,t)+glm::vec3(0,std::sin(t*glm::pi<float>())*.12f,0),0,1};
        }
        if(timer_<1.65f) {
            const float t=glm::smoothstep(1.15f,1.65f,timer_);
            return {glm::mix(carry,mouth,t),t*.55f,1};
        }
        if(timer_<2.35f) return {mouth,.55f,1};
        if(timer_<3.25f) {
            const float t=glm::smoothstep(2.35f,3.25f,timer_);
            return {glm::mix(mouth,rest,t)+glm::vec3(0,std::sin(t*glm::pi<float>())*.08f,0),.55f*(1-t),1};
        }
        return {rest,0,1-glm::smoothstep(3.25f,coffeeDuration,timer_)};
    }
    const wchar_t* interactionLabel(glm::vec3 eye,glm::vec3 direction) const {
        if(phase_==Phase::Corridor) return corridor_.label(eye-stairOrigin_,direction);
        if(phase_==Phase::Working || phase_==Phase::Drinking) return L"";
        if(phase_==Phase::Day || phase_==Phase::Night) {
            if(cooldown_>0 || actionCount()==approachSteps) return L"";
            const auto action=actionAt(eye,direction).action;
            if(actionComplete(action)) return L"이건 아까 했지. 또 뭐가 남았더라?";
            switch(action) {
                case Action::Work: return night_>.5f?L"E · 아침까지 업무 계속하기":L"E · 밤까지 업무 계속하기";
                case Action::Monitor: return monitorOn_?L"E · 모니터 끄기":L"E · 모니터 켜기";
                case Action::Lamp: return lampOn_?L"E · 스탠드 끄기":L"E · 스탠드 켜기";
                case Action::Printer: return L"E · 문서 출력하기";
                case Action::Files: return L"E · 서류 정리하기";
                case Action::Coffee: return L"E · 커피 마시기";
                case Action::Stamp: return L"E · 결재 서류에 도장 찍기";
                case Action::Shredder: return L"E · 폐문서 세단하기";
                case Action::Calendar: return L"E · 일력 한 장 넘기기";
                case Action::Board: return L"E · 업무 카드를 완료 칸으로 옮기기";
                default: break;
            }
            return L"";

        }
        if(phase_==Phase::Opening) return L"창턱이 내려가더니… 건너편이 이렇게 가까웠나?";
        if(phase_==Phase::Connected && eye.z<-twinDistance() && lookingAt(eye,direction,twinPoint(exitHandle),2.5f))
            return L"E · 맞은편 방의 출구 열기";
        if(phase_==Phase::Connected) return L"";
        if(phase_==Phase::ExitOpening) return L"드디어 문이 열리네.";
        return L"이제 계단만 내려가면 되겠지.";
    }
    void interact(glm::vec3 eye,glm::vec3 direction) {
        if(arriving || usingWorkProp()) return;
        if(phase_==Phase::Corridor) { corridor_.interact(eye-stairOrigin_,direction); return; }
        if((phase_==Phase::Day || phase_==Phase::Night) && cooldown_<=0) {
            const auto target=actionAt(eye,direction);
            const auto action=target.action;
            if(action==Action::None || actionComplete(action)) return;
            if(action==Action::Work) {
                phase_=Phase::Working; timer_=0; workStartNight_=night_;
                actionStartEye_=eye; actionStartDirection_=direction;
            } else if(action==Action::Coffee) {
                phase_=Phase::Drinking; timer_=0;
                actionStartEye_=eye; actionStartDirection_=direction;
            } else {
                if(action==Action::Monitor) monitorOn_=!monitorOn_;
                if(action==Action::Lamp) lampOn_=!lampOn_;
                if(action==Action::Printer) ++printCount_;
                if(action==Action::Files) filesSorted_=!filesSorted_;
                activeProp_=action; cooldown_=1.2f;
                if(isHandAction(action)) beginWorkGesture(target,eye,direction);
                completeAction(action);
            }
        } else if(phase_==Phase::Connected && eye.z<-twinDistance() &&
                  lookingAt(eye,direction,twinPoint(exitHandle),2.5f)) {
            phase_=Phase::ExitOpening; timer_=0;
            stairOrigin_=twinPoint({3.8f,0,8.f})-glm::vec3(officePassage::doorX,0,officePassage::doorZ);
            corridor_.openOfficeEntrance();
        }
    }
    void update(float dt,const glm::vec3& eye,const glm::vec3& direction) {
        if(phase_==Phase::Corridor || phase_==Phase::ExitReady) corridor_.update(dt,eye-stairOrigin_,direction);
        if(phase_==Phase::Corridor) return;
        dt=std::max(0.f,dt);
        timer_+=dt;
        cityTime_+=dt;
        cooldown_=std::max(0.f,cooldown_-dt);
        if(phase_==Phase::Working) {
            night_=glm::mix(workStartNight_,1.f-workStartNight_,glm::smoothstep(.9f,3.3f,timer_));
            if(timer_>=workDuration) {
                phase_=night_>.5f?Phase::Night:Phase::Day;
                completeAction(Action::Work);
                restorePending_=true;
                timer_=0;
            }
        }
        if(phase_==Phase::Drinking && timer_>=coffeeDuration) {
            phase_=night_>.5f?Phase::Night:Phase::Day;
            ++coffeeCount_;
            completeAction(Action::Coffee);
            restorePending_=true;
            timer_=0;
        }
        // The facade first reaches the 600 m view range on the fourth action.
        const float farTime=glm::clamp((4.f-approach_)*2.2f,0.f,dt);
        approach_=std::min(float(actionCount()),approach_+farTime/2.2f+(dt-farTime)/.85f);
        if((phase_==Phase::Day || phase_==Phase::Night) && roomArrived() && !usingWorkProp()) {
            phase_=Phase::Opening; timer_=0;
        } else if(phase_==Phase::Opening) {
            passage_=glm::smoothstep(0.f,1.2f,timer_);
            if(timer_>=1.2f) { passage_=1; phase_=Phase::Connected; }
        }
        if(phase_==Phase::ExitOpening && timer_>=1) phase_=Phase::ExitReady;
    }
    bool seesHomeEntrance() const {
        const auto& road=corridor_.roadPuzzles();
        return carControls() && road.inModel();
    }
    template<class Room>
    void drawHomeEntrance(int width,int height,const Room& room) const {
        const auto projection=glm::perspective(glm::radians(68.f),float(width)/height,.05f,600.f);
        officeRoadDraw::homePreview(projection,corridor_.roadPuzzles(),hudRenderer_,room);
    }
    void drawDeskFromHome(const glm::mat4& vp,glm::vec3 eye,glm::vec3 spawn,bool entranceVisible) const {
        officeDesk::keepsakes(vp,eye,renderer_,hudRenderer_);
        if(entranceVisible && eye.z<spawn.z+1.15f)
            officeRoadDraw::lookBack(vp,eye,spawn,corridor_.roadPuzzles(),renderer_,hudRenderer_);
    }
    void draw(const glm::mat4&,const glm::vec3&,const glm::vec3&,int=0,int=0) const;
    glm::vec3 resolveMovement(const glm::vec3&,const glm::vec3&,bool*);
private:
    glm::vec3 stairOrigin_{};
    struct Bounds { glm::vec3 min,max; };
    struct Box { Bounds bounds; glm::vec3 color; };
    static constexpr float radius=.25f,headClearance=.13f;
    static constexpr glm::vec3 chairPosition{0,.7f,3.4f},monitorPosition{0,1.15f,2.09f};
    static constexpr glm::vec3 windowHandle{.8f,1.1f,-.85f},exitHandle{3.2f,1.1f,7.75f};
    static constexpr glm::vec3 trim{.16f,.23f,.25f};
    static constexpr glm::vec3 stampPosition{-.88f,.88f,2.43f},shredderSlot{-5.04f,1.73f,5.62f};
    static constexpr glm::vec3 calendarPosition{-2.7f,1.85f,7.82f},boardPosition{5.83f,1.72f,.92f};
    std::vector<Box> boxes_,city_,cityLights_;
    std::vector<Bounds> solids_;
    BoxRenderer renderer_;
    mutable school::Renderer hudRenderer_;
    Phase phase_=Phase::Day;
    OfficeCorridor corridor_;
    float timer_=0,night_=0,approach_=0,passage_=0,workStartNight_=0,cooldown_=0,cityTime_=0;
    std::bitset<approachSteps> completedActions_;
    int printCount_=0,coffeeCount_=0;
    bool monitorOn_=true,lampOn_=false,filesSorted_=false,escaped_=false;
    Action activeProp_=Action::None;
    static constexpr float gestureDuration_=2.f;
    bool actionComplete(Action action) const {
        return action!=Action::None && completedActions_.test(static_cast<size_t>(action));
    }
    void completeAction(Action action) { completedActions_.set(static_cast<size_t>(action)); }
    glm::vec3 workCloseEye_{},workAim_{0,0,-1};
    static bool isHandAction(Action a) {
        return a==Action::Stamp || a==Action::Shredder || a==Action::Calendar || a==Action::Board;
    }
    bool usingWorkProp() const {
        return (phase_==Phase::Day || phase_==Phase::Night) && cooldown_>0 && isHandAction(activeProp_);
    }
    float gestureTime() const { return glm::clamp(1.f-cooldown_/gestureDuration_,0.f,1.f); }
    glm::vec3 actionStartEye_=spawnEye,actionStartDirection_{0,0,-1};
    bool restorePending_=false;
    static bool lookingAt(glm::vec3 eye,glm::vec3 direction,glm::vec3 target,float reach) {
        const auto offset=target-eye;
        const float distance=glm::length(offset);
        return distance>.001f && distance<reach && glm::dot(offset/distance,direction)>.9f;
    }
    struct Target { Action action; glm::vec3 position; };
    void beginWorkGesture(Target target,glm::vec3 eye,glm::vec3 direction);
    Target actionAt(glm::vec3 eye,glm::vec3 direction) const {
        const Target targets[]{
            {Action::Work,chairPosition},{Action::Monitor,monitorPosition},
            {Action::Lamp,{.95f,1.2f,1.9f}},{Action::Printer,{-5.05f,1.4f,1.6f}},
            {Action::Files,{-4.8f,1.3f,3.6f}},{Action::Coffee,{4.8f,1.1f,3.5f}},
            {Action::Stamp,stampPosition},{Action::Shredder,shredderSlot},
            {Action::Calendar,calendarPosition},{Action::Board,boardPosition}
        };
        Target selected{Action::None,{}};
        float best=.9f;
        for(const auto& target:targets) {
            if(target.action==Action::Work && (eye.z<3.f || std::abs(eye.y-eyeHeight)>.2f)) continue;
            const auto offset=target.position-eye;
            const float distance=glm::length(offset);
            if(distance<.001f || distance>=2.8f) continue;
            const float score=glm::dot(offset/distance,direction);
            if(score>best) { selected=target; best=score; }
        }
        return selected;
    }
    Bounds twinSolid(Bounds b) const {
        const auto a=twinPoint(b.min),c=twinPoint(b.max);
        return {glm::min(a,c),glm::max(a,c)};
    }
    bool connected() const { return passage_>=1; }
    bool exitOpenOrMoving() const { return phase_==Phase::ExitOpening || phase_==Phase::ExitReady; }
    float exitLift() const {
        if(phase_==Phase::ExitOpening) return 3.f*glm::smoothstep(0.f,1.f,timer_);
        return phase_==Phase::ExitReady?3.f:0.f;
    }
    float floorAt(glm::vec3 p) const {
        const auto local=p-stairOrigin_;
        if(exitOpenOrMoving() && officePassage::contains(local.x,local.z)) return 0;
        if(p.x>=-6 && p.x<=6 && p.z>=-1 && p.z<=8) return 0;
        if(connected() && p.x>=-6 && p.x<=6 && p.z>=-twinDistance()-9 && p.z<=-twinDistance()) return 0;
        if(connected() && std::abs(p.x)<1.3f && p.z>=-twinDistance() && p.z<=-1) return 0;
        return -100;
    }
    void add(glm::vec3 lo,glm::vec3 hi,glm::vec3 color,bool solid=true) {
        boxes_.push_back({{lo,hi},color});
        if(solid) solids_.push_back({lo,hi});
    }
    void build();
    void buildCity();
    void drawOffice(bool twin) const;
    void drawWorkProps(const glm::mat4& vp,glm::vec3 eye) const;
    void drawWorkHand(glm::vec3 contact,float light) const;
    void drawCity() const;
    void drawCoffee(const glm::mat4&,bool) const;
    void drawWorkingHands(const glm::mat4&) const;
#include "OfficeNightHelpers.inc"
};
#include "OfficeCity.inc"
#include "OfficeWorkProps.inc"
#include "OfficeNight.inc"
