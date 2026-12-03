#pragma once

#include "InteractionHud.h"
#include "../school/SchoolRoom.h"
#include "../school/SchoolRenderer.h"
#include "../military/MilitaryRoom.h"
#include "../office/OfficeRoom.h"
#include "../home/HomeRoom.h"
#include <algorithm>
#include <cmath>
#include <set>
#include <string>
#include <string_view>

// One instance per playthrough. Only the currently visible scene proposes lines;
// a missed observation never waits in a queue to play in a different room.
class Monologue {
    enum class Beat { None, Classroom, Projector, Steps, Corridor, Cupboard, Landing, Lobby,
                      Barracks, TV, Night, Shadow, Gate, Work, Stairs, Car, Mirror,
                      Drive, Bridge, Poster, Desk, Bedroom, Hall, Summit, Outside };
    Beat beat_ = Beat::None;
    std::set<std::wstring_view> spoken_; // All entries refer to script literals.
    std::wstring line_;
    std::wstring_view candidate_, activeThought_;
    float steady_=0;
    float age_=0, duration_=0, quiet_=0, here_=0, still_=0, gaze_=0;
    int progress_=-1;
    bool recognizedModel_=false;
    home_finale::Room::Memory memory_=home_finale::Room::Memory::None;

    static bool facing(glm::vec3 eye,glm::vec3 dir,glm::vec3 target,float cosine=.94f) {
        const auto ray=target-eye;
        return glm::dot(ray,dir)>glm::length(ray)*cosine;
    }
    void advance(Beat next,float dt,int progress=0) {
        if (beat_!=next) {
            beat_=next;
            here_=still_=gaze_=0;
            if(next==Beat::Outside || next==Beat::Summit || next==Beat::Lobby || next==Beat::Gate) {
                line_.clear(); quiet_=0;
            }
        }
        if(progress_!=progress) { progress_=progress; still_=0; }
        here_+=dt;
        still_+=dt;
        if(!line_.empty()) {
            age_+=dt;
            if(age_>=duration_) { line_.clear(); quiet_=1.1f; }
        } else quiet_=std::max(0.f,quiet_-dt);
    }
    bool said(std::wstring_view text) const { return spoken_.contains(text); }
    bool say(std::wstring_view text,float delay=.25f) {
        if(!line_.empty() || quiet_>0 || here_<delay || said(text)) return false;
        activeThought_={};
        spoken_.insert(text);
        line_.assign(text);
        age_=0;
        duration_=std::clamp(1.55f+.085f*float(text.size()),2.35f,4.f);
        return true;
    }
    void hint(std::wstring_view text) {
        if(still_>=55.f) say(text);
    }
public:
    void changeRoom(bool toBarracks,bool toOffice) {
        // A short line can finish across a continuous doorway, even at full walking speed.
        const bool crossing=(beat_==Beat::Lobby && toBarracks) || (beat_==Beat::Gate && toOffice);
        candidate_={};
        activeThought_={};
        steady_=0;
        if(crossing) return;
        beat_=Beat::None;
        line_.clear();
        quiet_=.55f;
    }
    // A momentary sweep across an object is not an observation. Use the same
    // frame's target as the prompt, never a delayed queue of obsolete advice.
    void guide(const wchar_t* label,float dt) {
        const auto next=interactionHud::thought(label);
        if(candidate_!=next) { candidate_=next; steady_=0; }
        steady_+=dt;
        if(!activeThought_.empty() && activeThought_!=next && (steady_>=.12f || !next.empty())) {
            if(age_<.85f) spoken_.erase(activeThought_);
            if(!line_.empty()) { line_.clear(); quiet_=.18f; }
            activeThought_={};
        }
        if(next.empty() || steady_<.42f || said(next)) return;
        if(say(next,0)) activeThought_=next;
    }
    void draw(school::Renderer& r,int w,int h) const {
        if(line_.empty() || w<=0 || h<=0) return;
        const float alpha=glm::smoothstep(0.f,.18f,age_)*glm::smoothstep(0.f,.30f,duration_-age_);
        const float height=std::min(std::max(18.f,std::min(w/1280.f,h/800.f)*30.f),
                                    w*.88f/r.textWidth(line_,1.f));
        const float x=(w-r.textWidth(line_,height))*.5f;
        const float y=h*.83f-height*.5f, offset=std::max(1.f,height*.065f);
        r.overlay(w,h);
        r.opacity(alpha);
        r.text(line_,x+offset,y+offset,height,{.025f,.025f,.035f});
        r.text(line_,x,y,height,{1.f,.99f,.94f});
        r.opacity(1.f);
        r.flush();
        glEnable(GL_DEPTH_TEST);
    }

    void classroom(const school::SchoolRoom& room,const school::Camera& camera,float dt) {
        const auto eye=camera.eye(), dir=camera.direction();
        if(room.lobbyOpening()>0) {
            advance(Beat::Lobby,dt);
            if(dir.z<-.6f) say(L"…잠깐만.",0);
        } else if(room.corridorBridgeReady()) {
            advance(Beat::Landing,dt);
            say(L"드디어 집에 간다.");
        } else if(room.stairsReady()) {
            advance(room.cupboardOpen() && !room.corridorDoorForming()?Beat::Cupboard:Beat::Corridor,dt,
                    int(room.corridorDoorForming()));
            if(eye.x<5.f && eye.z>-8.3f && here_<6.f) say(L"어? 이게 진짜 되네?");
            if(eye.x>8.7f && eye.x<9.6f && eye.z<-8.3f && eye.z>-11.5f && dir.x>.65f)
                say(L"아, 뭐야. 그림이었어?",0);
            if(beat_==Beat::Cupboard) hint(L"아까 저쪽에서 봤을 땐 모양이 좀 달랐는데…");
        } else {
            advance(room.projectorAligned()?Beat::Steps:room.boardsReady()?Beat::Projector:Beat::Classroom,dt,
                    int(room.holdingNotebook())+2*int(room.adjustingMirror())+4*int(room.adjustingProjector()));
            if(room.holdingNotebook()) say(L"이 별… 내가 그린 건데.",0);
            if(beat_==Beat::Classroom && here_<5.f) say(L"아… 나 잠들었었나?",.85f);
            if(beat_==Beat::Classroom && here_<13.f) say(L"뭐야, 다들 벌써 갔어?",5.f);
            if(here_>2.f && facing(eye,dir,{3.05f,3.f,-4.95f},.965f)) say(L"아니, 문이 왜 저기 있어?");
            if(beat_==Beat::Steps && !room.materializing()) hint(L"보는 위치에 따라 선이 좀 달라지는데…");
        }
    }

    void observe(const MilitaryRoom& room,glm::vec3 eye,glm::vec3 dir,float dt) {
        using State=MilitaryRoom::ExitState;
        if(room.gateProgress()>0) {
            advance(Beat::Gate,dt);
            say(L"이제 진짜 끝이다.");
        } else if(room.exitState()==State::Locked) {
            advance(Beat::Barracks,dt,int(room.isCarrying()));
            say(L"여긴… 우리 생활관이잖아.",.8f);
            if(room.isCarrying() || (here_>6 && dir.y<-.22f)) say(L"또 내 것만 남았네.");
            if(!room.isCarrying()) hint(L"다른 애들은 어떻게 정리했더라.");
        } else if(room.exitState()==State::Open) {
            advance(Beat::TV,dt);
            say(L"저기… 어디서 많이 봤는데.");
        } else {
            advance(room.handlingMoon()?Beat::Shadow:Beat::Night,dt);
            if(room.shadowReachesBank() && eye.z<7.8f) say(L"한번 밟아 볼까?");
            if(beat_==Beat::Night) {
                if(room.seesMoon(eye,dir)) say(L"집에서도 저 달이 보이겠지.",0);
                if(here_<6.f && !said(L"집에서도 저 달이 보이겠지.")) say(L"하필 또 야간이냐…",.65f);
            }
        }
    }

    void observe(const OfficeRoom& room,glm::vec3 eye,glm::vec3 dir,float dt) {
        using Phase=OfficeRoom::Phase;
        if(room.phase()!=Phase::Corridor) {
            advance(Beat::Work,dt,room.actionCount());
            if(room.roomArrived()) { say(L"됐다. 퇴근하자."); return; }
            if(room.nightAmount()>.94f) say(L"언제 이렇게 어두워졌지.");
            if(room.actionCount()>=4 && !room.arriving && !room.inspectingWindow() &&
               facing(eye,dir,room.twinPoint({0,1.65f,3.f}),.88f))
                say(L"저 건물… 원래 저렇게 가까웠나?");
            if(room.phase()==Phase::Working || room.actionCount()==1) say(L"이것만 끝내고 가자.");
            if(room.actionCount()==0 && here_<10.f) {
                if(room.arriving && here_<3.f) say(L"…아.",.6f);
                else say(L"벌써 출근이야?",.85f);
            }
            return;
        }
        const auto& c=room.corridor();
        if(!c.busy()) {
            advance(Beat::Stairs,dt,c.loops()+10*int(c.moonState()));
            if(c.exitAngle()<=0 && c.loops()>0) {
                if(c.loops()==1) say(L"잠깐. 아까도 3층이었는데?",0);
                else if(c.descendedSteps()>c.ascendedSteps()) say(L"분명 계속 내려왔잖아.",0);
                else say(L"분명 계속 올라왔잖아.",0);
                if(c.moonState()==OfficeCorridor::MoonState::Sky) hint(L"내가 지금 같은 곳을 돌고 있는 건가?");
            }
            return;
        }
        const auto& road=c.roadPuzzles();
        const auto& traffic=c.traffic();
        if(!road.started) {
            using Stage=OfficeTrafficPuzzle::Stage;
            if(traffic.stage==Stage::Stopped && !traffic.connected) {
                advance(Beat::Mirror,dt,int(traffic.holdingMirror));
                say(L"오늘따라 되는 일이 없네.",.6f);
                if(!traffic.holdingMirror) hint(L"뒤쪽은 어떻지?");
                else if(traffic.recognition<traffic.recognitionTime)
                    say(L"거울을 돌리니까 저 선들이 이어지는데?",1.5f);
            } else if(traffic.stage==Stage::Approach) {
                advance(Beat::Car,dt);
                say(L"하… 집에 좀 가자.",1.f);
            } else {
                advance(Beat::Drive,dt);
                if(traffic.stage==Stage::Stopped && traffic.formation>=1.f) say(L"저 골목으로 차를 빼면 되겠다.");
            }
            return;
        }
        using Stage=OfficeRoadPuzzles::Stage;
        if(road.stage==Stage::Bridge && !road.bridgeLocked) {
            advance(Beat::Bridge,dt,int(road.onFoot));
            if(road.onFoot && road.direction().z<-.45f) hint(L"옆에서 보니까 다리 끝이 겹쳐 보이네.");
        } else if(road.stage==Stage::Billboard) {
            advance(Beat::Poster,dt);
            const auto center=glm::vec3(road.boardModel()*glm::vec4(0,0,0,1));
            if(facing(road.eye(),road.direction(),center,.85f)) say(L"저런 데나 한번 가 봤으면 좋겠다.");
        } else if(road.stage==Stage::Desk && road.onFoot && road.boarding<=0) {
            advance(Beat::Desk,dt);
            const auto tower=road.boardCenter+glm::vec3(14.2f,2.2f,-5.7f);
            const bool lookingBack=road.direction().z>.4f && facing(road.eye(),road.direction(),tower,.78f);
            gaze_=lookingBack?gaze_+dt:0.f;
            constexpr auto reveal=L"…저게 내가 다니던 회사라고?";
            if(gaze_>.35f) recognizedModel_=true;
            if(recognizedModel_ && !said(reveal)) {
                if(line_.empty()) quiet_=0;
                say(reveal);
            }
            if(said(reveal)) say(L"이거… 내 책상이잖아.");
            else if(!lookingBack && here_<5.f) say(L"여기가 어디야…",.7f);
        } else advance(Beat::Drive,dt);
    }

    void observe(const HomeRoom& room,glm::vec3 eye,glm::vec3 dir,float dt) {
        using namespace home_finale;
        if(room.exitState()==HomeRoom::ExitState::Escaped) {
            advance(Beat::Outside,dt);
            say(L"……다녀오겠습니다.",0);
            return;
        }
        if(eye.z<frontZ) {
            advance(Beat::Bedroom,dt);
            if(!room.usingComputer()) {
                if(here_<6.f) say(L"드디어 집이다.",.85f);
                if(here_>12.f) say(L"근데… 왜 또 나가고 싶지?");
            }
            return;
        }
        const bool summit=eye.y>=exitHeight+1.6f && eye.z>exitLanding.center.z-2.f &&
                          std::abs(eye.x-hallCenterX)<exitLanding.size.x*.5f;
        if(summit) {
            advance(Beat::Summit,dt);
            if(room.repriseActive() || facing(eye,dir,{hallCenterX,exitHeight+1.35f,backZ},.87f)) {
                say(L"나가도 되나요?",0);
            } else if(!said(L"나가도 되나요?")) say(L"참 멀리도 돌아왔네.",.5f);
            return;
        }
        advance(Beat::Hall,dt);
        if(here_<5.f) say(L"여기 다 있었네.",.6f);
        // Let the player build at their own pace. Each rest carries one thought.
        if(eye.y>=rests.front().center.y+1.65f) {
            if(!said(L"학교에선 졸업만 하면…")) say(L"학교에선 졸업만 하면…");
            else if(eye.y>=rests[1].center.y+1.65f && !said(L"군대에선 전역만 하면…"))
                say(L"군대에선 전역만 하면…");
            else if(eye.y>=rests[2].center.y+1.65f) {
                if(!said(L"회사에선 퇴근만 하면…")) say(L"회사에선 퇴근만 하면…");
                else say(L"그럼 좀 괜찮아질 줄 알았는데.");
            }
            return;
        }
        const auto current=room.memoryHall().memoryInView(eye,dir);
        gaze_=current==memory_?gaze_+dt:0;
        memory_=current;
        if(gaze_<.45f) return;
        using Memory=home_finale::Room::Memory;
        switch(current) {
        case Memory::Notebook: say(L"이 공책, 아직도 가지고 있었구나."); break;
        case Memory::Letter: say(L"그땐 하루가 그렇게 길었는데."); break;
        case Memory::Badge: say(L"이걸 목에 걸고 얼마나 다녔더라."); break;
        case Memory::Together: say(L"여기다 다 끼워 뒀었네."); break;
        default: break;
        }
    }
};
