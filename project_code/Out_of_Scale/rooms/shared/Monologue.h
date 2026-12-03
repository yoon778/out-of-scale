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
    enum class Beat { None, Classroom, Projector, Steps, Corridor, RearDoor, BeyondDoor, Cupboard, Stairwell, Landing, Lobby,
                      Barracks, TV, Night, Shadow, Gate, Work, Stairs, Car, Mirror,
                      Drive, Bridge, Poster, Parked, Desk, Bedroom, Hall, Summit, Outside };
    Beat beat_ = Beat::None;
    std::set<std::wstring_view> spoken_; // All entries refer to script literals.
    std::wstring line_;
    std::wstring_view candidate_, activeThought_;
    float steady_=0;
    float age_=0, duration_=0, quiet_=0, here_=0, still_=0, gaze_=0;
    int progress_=-1;
    bool recognizedModel_=false;
    std::wstring_view route_, routeLine_;
    float routeTime_=0;
    home_finale::Room::Memory memory_=home_finale::Room::Memory::None;

    static bool facing(glm::vec3 eye,glm::vec3 dir,glm::vec3 target,float cosine=.94f) {
        const auto ray=target-eye;
        return glm::dot(ray,dir)>glm::length(ray)*cosine;
    }
    void advance(Beat next,float dt,int progress=0) {
        if (beat_!=next) {
            if(!routeLine_.empty() && !line_.empty()) {
                if(age_<.85f) spoken_.erase(routeLine_);
                line_.clear();
                quiet_=.25f;
            }
            route_={}; routeLine_={}; routeTime_=0;
            beat_=next;
            here_=still_=gaze_=0;
            if(next==Beat::Outside || next==Beat::Summit || next==Beat::Lobby || next==Beat::Gate ||
               next==Beat::RearDoor || next==Beat::BeyondDoor || next==Beat::Stairwell) {
                activeThought_={}; routeLine_={};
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
        routeLine_={};
        spoken_.insert(text);
        line_.assign(text);
        age_=0;
        duration_=std::clamp(1.55f+.085f*float(text.size()),2.35f,4.f);
        return true;
    }
    // Re-evaluate the next goal every frame. Don't finish giving directions to
    // an object the player has already used, or read a backlog after a shortcut.
    void nextStep(const wchar_t* text,float dt,float delay=3.f) {
        const std::wstring_view next=text?text:L"";
        if(route_!=next) {
            route_=next;
            routeTime_=0;
            if(!routeLine_.empty() && !line_.empty()) {
                if(age_<.85f) spoken_.erase(routeLine_);
                line_.clear();
                quiet_=.25f;
            }
            routeLine_={};
        }
        routeTime_+=dt;
        if(!next.empty() && routeTime_>=delay && say(next,0)) routeLine_=next;
    }
    void hint(std::wstring_view text) {
        if(still_>=55.f) say(text);
    }
public:
    void changeRoom(bool toBarracks,bool toOffice) {
        // A short line can finish across a continuous doorway, even at full walking speed.
        const bool crossing=(beat_==Beat::Lobby && toBarracks) || (beat_==Beat::Gate && toOffice);
        route_={}; routeLine_={}; routeTime_=0;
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
            nextStep(L"발판 건너서 계단을 내려가면 현관이야.",dt,4.f);
        } else if(room.stairsReady()) {
            const auto& corridor=room.corridor();
            if(room.corridorDoorForming()) {
                advance(Beat::Stairwell,dt);
                if(!room.corridorDoorReady()) say(L"아까 본 문이 진짜로 열리잖아.",.4f);
                else if(eye.x<20.65f) nextStep(L"저 문을 지나면 계단실이야.",dt,1.f);
                else if(camera.feet.y<1.f) nextStep(L"옆에 짧은 계단이 있네. 위로 다시 올라가자.",dt,.4f);
                else {
                    nextStep(L"바닥이 끊겼네. 아래쪽 줄무늬가 발판처럼 생겼는데…",dt,.7f);
                    if(routeTime_>10.f) say(L"난간 사이에 서서 아래를 내려다보면 하나로 겹칠 것 같아.");
                }
            } else if(corridor.rearUnlocked()) {
                const bool outside=eye.x>9.75f && eye.z>-11.55f;
                if(room.cupboardOpen()) {
                    advance(Beat::Cupboard,dt);
                    nextStep(L"문 안쪽에도 그림이 있어. 옆 교실 입구까지 물러나 볼까?",dt,.8f);
                    if(room.cupboardAngle()>1.56f && room.corridorAlignment(camera)>=.88f) say(L"여기서 보니까 문틀이 딱 맞잖아.");
                    else if(here_>10.f) say(L"2-2 앞에서 계단실 쪽을 다시 봐야겠어.");
                } else if(outside || eye.x>13.f) {
                    advance(Beat::BeyondDoor,dt);
                    say(L"아까 그 벽 뒤네. 복도가 더 이어져 있어.",.15f);
                    nextStep(L"계단실 쪽에 청소도구함이 있네. 한번 열어 볼까?",dt,1.5f);
                    if(here_>15.f) say(L"2-2 앞을 지나서 복도 끝 녹색 문을 살펴보자.");
                } else {
                    advance(Beat::RearDoor,dt);
                    say(L"됐다. 이 뒷문으로 나가 보자.",0);
                    if(here_>9.f) say(L"열어 둔 뒷문을 지나면 막힌 복도 뒤로 갈 수 있겠어.");
                }
            } else {
                advance(Beat::Corridor,dt);
                if(eye.z>-8.3f) {
                    say(L"어? 이게 진짜 되네?");
                    nextStep(L"계단 위 자료실 뒤로 복도가 이어져 있어.",dt,4.f);
                } else if(corridor.holdingClassroomKey()) {
                    if(eye.z>-11.5f) nextStep(L"2-1 앞문으로 들어가서 뒷문에 이 열쇠를 써 볼까?",dt,.6f);
                    else nextStep(L"교실 뒤쪽 문에 자물쇠가 있네.",dt,3.f);
                } else if(corridor.looseClassroomKey()) {
                    nextStep(L"내려놓으니까 크기가 달라졌어. 다시 집어 보자.",dt,1.5f);
                } else if(eye.z<-11.5f) {
                    nextStep(L"뒷문이 잠겼네. 복도 끝에 뭔가 반짝였는데…",dt,1.2f);
                } else {
                    if(eye.x>8.7f && dir.x>.65f) say(L"아, 뭐야. 그림이었어?",0);
                    nextStep(eye.x<7.f?L"복도 끝까지 가 보면 출구가 있겠지.":
                             L"그림인데… 문손잡이 쪽에 열쇠가 걸려 있어.",dt,1.2f);
                }
            }
        } else {
            advance(room.projectorAligned()?Beat::Steps:room.boardsReady()?Beat::Projector:Beat::Classroom,dt,
                    int(room.holdingNotebook())+2*int(room.adjustingMirror())+4*int(room.adjustingProjector()));
            if(room.holdingNotebook()) say(L"이 별… 내가 그린 건데.",0);
            if(beat_==Beat::Classroom && here_<5.f) say(L"아… 나 잠들었었나?",.85f);
            if(beat_==Beat::Classroom && here_<13.f) say(L"뭐야, 다들 벌써 갔어?",5.f);
            if(here_>2.f && facing(eye,dir,{3.05f,3.f,-4.95f},.965f)) say(L"아니, 문이 왜 저기 있어?");
            if(beat_==Beat::Classroom) {
                if(room.readNotebook()) {
                    nextStep(L"공책에 있던 순서대로 칠판 위 숫자를 맞춰 보자.",dt,1.f);
                    if(routeTime_>15.f) say(L"왼쪽부터 2, 6, 3, 7이었지. 틀린 칠판만 밀어 보자.");
                }
                else if(room.holdingNotebook()) nextStep(L"건너편 준비물장 위에 멀리 놓으면 글씨도 커지겠지?",dt,2.f);
                else if(room.adjustingMirror() && room.notebookLargeEnough())
                    nextStep(L"거울에 공책이 다 보이면 손을 떼고 읽어 보자.",dt,2.f);
                else if(room.adjustingProjector())
                    nextStep(L"칠판에 숫자가 있네. 일단 프로젝터를 옆으로 돌려 놓자.",dt,2.f);
                else if(room.notebookLargeEnough()) nextStep(L"글씨가 거꾸로네. 창가 거울에 비춰 봐야겠다.",dt,1.f);
                else if(glm::distance(room.notebookCenter(),school::SchoolRoom::notebookStart)>.3f)
                    nextStep(L"글씨가 너무 작아. 창가에서 반대편 준비물장까지 멀리 놔 보자.",dt,2.f);
                else nextStep(L"왼쪽 창가에 빨간 공책이 있네. 뭐라고 적어 놨더라?",dt,9.f);
            } else if(beat_==Beat::Projector)
                nextStep(L"교실 뒤쪽 프로젝터를 돌려서 바닥 종이를 비춰야겠다.",dt,9.f);
            else if(beat_==Beat::Steps && !room.materializing() && !room.adjustingProjector())
                nextStep(L"교탁 오른쪽 통로에서 칠판 쪽을 다시 봐야겠어.",dt,9.f);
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
        nextStep(room.nextThought(eye),dt,eye.y<0?1.f:room.isCarrying()?2.f:5.f);
    }

    void observe(const OfficeRoom& room,glm::vec3 eye,glm::vec3 dir,float dt) {
        using Phase=OfficeRoom::Phase;
        if(room.phase()!=Phase::Corridor) {
            advance(Beat::Work,dt,room.actionCount());
            if(room.roomArrived()) {
                say(L"됐다. 퇴근하자.");
                if(room.phase()==Phase::Connected)
                    nextStep(eye.z < -room.twinDistance()?L"저쪽 뒷벽에 EXIT가 있어. 저 문으로 나가자.":
                             L"창문 사이에 길이 생겼네. 맞은편 사무실로 건너가 보자.",dt,1.5f);
                return;
            }
            if(room.nightAmount()>.94f) say(L"언제 이렇게 어두워졌지.");
            if(room.actionCount()>=4 && !room.arriving && !room.inspectingWindow() &&
               facing(eye,dir,room.twinPoint({0,1.65f,3.f}),.88f))
                say(L"저 건물… 원래 저렇게 가까웠나?");
            if(room.phase()==Phase::Working || room.actionCount()==1) say(L"이것만 끝내고 가자.");
            if(room.actionCount()==0 && here_<10.f) {
                if(room.arriving && here_<3.f) say(L"…아.",.6f);
                else say(L"벌써 출근이야?",.85f);
            }
            if(!room.arriving && !room.inspectingWindow())
                nextStep(room.unfinishedTask(),dt,room.actionCount()==0?6.f:8.f);
            else nextStep(nullptr,dt);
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
            const wchar_t* goal=nullptr;
            if(c.exitAngle()>75.f)
                goal=c.guardViewed()?L"셔터가 열렸어. 발코니를 따라 차로 가자.":
                                   L"통로 끝 경비실에서 정면 CCTV 화면을 살펴보자.";
            else if(c.exitReveal()>=1.f) goal=L"손잡이가 보인다. 이제 열 수 있겠어.";
            else if(c.holdingLamp()) goal=L"첫 계단 끝 왼쪽 벽… EXIT 아래를 계속 비춰 보자.";
            else if(c.lampOnFloor()) goal=L"내려놓은 스탠드가 필요해. 다시 가지러 가자.";
            else if(c.holdingMoon()) goal=L"관리실 밖으로 나가서 계단 아래로 굴려 볼까?";
            else if(c.moonState()==OfficeCorridor::MoonState::Rolling)
                goal=L"첫 번째 계단 중간에 불이 있던데. 천장을 올려다보자.";
            else if(c.doorAmount()>.9f) goal=L"시설관리실 창밖에 달이 보여. 손이 닿을까?";
            else if(c.roomUnlocked()) goal=L"다시 3층이면… 아까 잠겼던 시설관리실부터 가 보자.";
            else goal=L"불이 다 꺼졌네. 난간을 따라 한 층씩 내려가 보자.";
            nextStep(goal,dt,4.f);
            return;
        }
        const auto& road=c.roadPuzzles();
        const auto& traffic=c.traffic();
        if(!road.started) {
            using Stage=OfficeTrafficPuzzle::Stage;
            if(traffic.stage==Stage::Stopped && !traffic.connected) {
                advance(Beat::Mirror,dt,int(traffic.holdingMirror));
                say(L"오늘따라 되는 일이 없네.",.6f);
                if(!traffic.holdingMirror) nextStep(L"앞은 막혔고… 룸미러로 뒤쪽을 살펴보자.",dt,5.f);
                else if(traffic.recognition<traffic.recognitionTime)
                    nextStep(L"거울을 돌려서 양쪽 연석이 이어지는 각도를 찾아보자.",dt,1.5f);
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
            if(!road.onFoot) nextStep(L"다리가 끊겼어. 일단 내려서 살펴보자.",dt,1.f);
            else if(road.foot.x<-27.5f) nextStep(L"오른쪽에 좁은 길이 있네. 저쪽에서 다리를 봐야겠다.",dt,1.5f);
            else if(!road.bridgeAligned()) nextStep(L"난간 끝까지 가면서 다리 조각이 겹치는 곳을 찾아보자.",dt,1.f);
            else nextStep(L"여기선 난간까지 한 줄로 이어져!",dt,.5f);
        } else if(road.stage==Stage::Bridge) {
            advance(Beat::Bridge,dt);
            nextStep(road.onFoot?L"다리가 이어졌어. 차를 가지러 가자.":L"이제 다리를 건너자.",dt,1.f);
        } else if(road.stage==Stage::Billboard) {
            advance(Beat::Poster,dt);
            const auto center=glm::vec3(road.boardModel()*glm::vec4(0,0,0,1));
            if(!road.billboardOpen && facing(road.eye(),road.direction(),center,.85f))
                say(L"저런 데나 한번 가 봤으면 좋겠다.");
            if(road.billboardOpen) nextStep(road.onFoot?L"차로 돌아가자. 그림 속으로 들어갈 수 있겠어.":
                                                     L"저 길을 따라 그대로 달려 보자.",dt,1.f);
            else if(!road.onFoot) nextStep(L"도로가 여기서 끝이네. 내려서 광고판을 좀 볼까?",dt,2.f);
            else if(road.heldControl==OfficeRoadPuzzles::Control::None)
                nextStep(L"광고판 오른쪽 기둥에 손잡이가 달려 있네.",dt,1.5f);
            else nextStep(L"그림 속 차선을 내 앞의 차선에 맞춰 보자.",dt,.9f);
        } else if(road.stage==Stage::Desk && !road.onFoot) {
            advance(Beat::Parked,dt);
            nextStep(L"차가 멈췄네. 여기서 내려 보자.",dt,1.5f);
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
            if(road.homeOpening) nextStep(L"문이 열렸어. 안으로 들어가자.",dt,.7f);
            else if(!recognizedModel_ && here_<14.f) nextStep(L"잠깐, 내가 어디서 나온 거지? 뒤를 좀 보자.",dt,5.f);
            else nextStep(L"저 책갈피가 우리 집 현관까지 이어져 있어.",dt,2.f);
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
            nextStep(room.nextThought(),dt,room.usingComputer()?2.f:room.isCarrying()?1.5f:5.f);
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
        if(room.isCarrying()) nextStep(L"멀리 놓으면 커지지. 밟고 올라갈 만큼만 키워 보자.",dt,3.f);
        else if(eye.y<rests.front().center.y+1.65f)
            nextStep(L"저 위에 문이 있어. 책상하고 의자를 쌓아서 올라가 볼까?",dt,5.f);
        else if(eye.y<exitHeight+1.6f)
            nextStep(L"벽에서 튀어나온 발판까지 올라가면 거기서 또 쌓을 수 있겠어.",dt,12.f);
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
