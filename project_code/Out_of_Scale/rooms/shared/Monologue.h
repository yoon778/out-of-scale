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
            nextStep(L"저 아래가 현관이구나. 집까지 얼마 안 남았네.",dt,4.f);
        } else if(room.stairsReady()) {
            const auto& corridor=room.corridor();
            if(room.corridorDoorForming()) {
                advance(Beat::Stairwell,dt);
                if(!room.corridorDoorReady()) say(L"아까 본 문이 진짜로 열리잖아.",.4f);
                else if(eye.x<20.65f) nextStep(L"저 문 너머가 계단실이었지.",dt,1.f);
                else if(camera.feet.y<1.f) nextStep(L"여기서 보니 계단이 몇 칸 더 있네.",dt,.4f);
                else {
                    nextStep(L"바닥이 끊겼네. 아래쪽 줄무늬가 발판처럼 생겼는데…",dt,.7f);
                    if(routeTime_>10.f) say(L"난간 사이로 보이는 저 줄들… 꼭 어디서 본 모양인데.");
                }
            } else if(corridor.rearUnlocked()) {
                const bool outside=eye.x>9.75f && eye.z>-11.55f;
                if(room.cupboardOpen()) {
                    advance(Beat::Cupboard,dt);
                    nextStep(L"어라. 문 안쪽에도 저 벽이랑 똑같은 선이 있네.",dt,.8f);
                    if(room.cupboardAngle()>1.56f && room.corridorAlignment(camera)>=.88f) say(L"여기서 보니까 문틀이 딱 맞잖아.");
                    else if(here_>10.f) say(L"2-2 앞에선 저 선들이 이렇게 벌어져 보이진 않았는데.");
                } else if(outside || eye.x>13.f) {
                    advance(Beat::BeyondDoor,dt);
                    say(L"아까 그 벽 뒤네. 복도가 더 이어져 있어.",.15f);
                    nextStep(L"계단실이라면서… 웬 청소도구함이지?",dt,1.5f);
                    if(here_>15.f) say(L"복도 끝에 저 녹색 문만 색이 좀 다르네.");
                } else {
                    advance(Beat::RearDoor,dt);
                    say(L"됐다… 뒷문 너머에도 복도가 있었네.",0);
                    if(here_>9.f) say(L"이상하다. 방금 저쪽은 벽으로 막혀 있었는데.");
                }
            } else {
                advance(Beat::Corridor,dt);
                if(eye.z>-8.3f) {
                    say(L"어? 이게 진짜 되네?");
                    nextStep(L"계단 위 자료실 뒤로 복도가 이어져 있어.",dt,4.f);
                } else if(corridor.holdingClassroomKey()) {
                    if(eye.z>-11.5f) nextStep(L"2-1 뒷문에 달린 게 자물쇠였나?",dt,.6f);
                    else nextStep(L"교실 뒤쪽 문에 자물쇠가 있네.",dt,3.f);
                } else if(corridor.looseClassroomKey()) {
                    nextStep(L"분명 손에 들고 있을 땐 이만했는데…",dt,1.5f);
                } else if(eye.z<-11.5f) {
                    nextStep(L"뒷문이 잠겼네. 복도 끝에 뭔가 반짝였는데…",dt,1.2f);
                } else {
                    if(eye.x>8.7f && dir.x>.65f) say(L"아, 뭐야. 그림이었어?",0);
                    nextStep(eye.x<7.f?L"저 끝에 문이 하나 보이긴 하는데…":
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
                    nextStep(L"공책에 적힌 숫자들… 칠판 위에서 본 것 같은데.",dt,1.f);
                    if(routeTime_>15.f) say(L"칠판은 네 장에 숫자도 네 개라…");
                }
                else if(room.holdingNotebook()) nextStep(L"멀리 있는 준비물장도 내 손 안에 다 들어오네.",dt,2.f);
                else if(room.adjustingMirror() && room.notebookLargeEnough())
                    nextStep(L"거울에선 저 글씨가 어떻게 보이려나…",dt,2.f);
                else if(room.adjustingProjector())
                    nextStep(L"칠판 위에 숫자가 있었네. 저 빛 때문에 몰랐어.",dt,2.f);
                else if(room.notebookLargeEnough()) nextStep(L"내가 글씨를 왜 거꾸로 썼지? 창가에 거울도 있던데…",dt,1.f);
                else if(glm::distance(room.notebookCenter(),school::SchoolRoom::notebookStart)>.3f)
                    nextStep(L"아무리 눈을 찡그려도 글씨가 깨알만 하네.",dt,2.f);
                else nextStep(L"왼쪽 창가에 빨간 공책이 있네. 뭐라고 적어 놨더라?",dt,9.f);
            } else if(beat_==Beat::Projector)
                nextStep(L"바닥에 웬 종이지? 뒤에선 프로젝터가 돌아가고…",dt,9.f);
            else if(beat_==Beat::Steps && !room.materializing() && !room.adjustingProjector())
                nextStep(L"교탁 옆을 지나갈 때 잠깐 계단처럼 보였는데…",dt,9.f);
        }
    }

    void observe(const MilitaryRoom& room,glm::vec3 eye,glm::vec3 dir,float dt) {
        using State=MilitaryRoom::ExitState;
        if(room.gateProgress()>0) {
            advance(Beat::Gate,dt);
            say(L"이제 진짜 끝이다.");
        } else if(room.exitState()==State::Locked) {
            advance(Beat::Barracks,dt,int(room.isCarrying()));
            say(L"…우리 생활관이네. 내 짐이 왜 다 나와 있지?",.8f);
            if(room.isCarrying() || (here_>6 && dir.y<-.22f)) say(L"다들 각까지 잡아 놨는데… 나만 또 한소리 듣겠네.");
            if(!room.isCarrying()) hint(L"다른 애들은 어떻게 정리했더라.");
        } else if(room.exitState()==State::Open) {
            advance(Beat::TV,dt);
            say(L"저기… 어디서 많이 봤는데.");
        } else {
            advance(room.handlingMoon()?Beat::Shadow:Beat::Night,dt);
            if(room.shadowReachesBank() && eye.z<7.8f) say(L"그림자가 꼭 바닥처럼 생겼어. 발에 닿을 것 같아.");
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
                    nextStep(eye.z < -room.twinDistance()?L"저쪽 벽에 비상구 표시가 보인다.":
                             L"잠깐, 저 건물까지 바닥이 이어져 있잖아?",dt,1.5f);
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
                goal=c.guardViewed()?L"셔터 너머로 내 차가 보인다.":
                                   L"경비실은 아직 불이 켜져 있네. 누가 남아 있나?";
            else if(c.exitReveal()>=1.f) goal=L"손잡이가 보인다. 이제 열 수 있겠어.";
            else if(c.holdingLamp()) goal=L"비상구 표시 밑에 뭐가 희미하게 보이는데…";
            else if(c.lampOnFloor()) goal=L"아까 내려놓은 스탠드, 꽤 밝았는데.";
            else if(c.holdingMoon()) goal=L"이 계단이 정말 이어져 있으면… 이게 다시 돌아오려나?";
            else if(c.moonState()==OfficeCorridor::MoonState::Rolling)
                goal=L"내려오던 길에 천장등 하나만 켜져 있었지.";
            else if(c.doorAmount()>.9f) goal=L"시설관리실 창밖에 달이 보여. 손이 닿을까?";
            else if(c.roomUnlocked()) goal=L"아까 잠겼던 시설관리실 쪽에서 소리가 났는데…";
            else goal=L"불이 다 꺼졌네. 그나마 난간은 보인다.";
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
                if(!traffic.holdingMirror) nextStep(L"앞은 막혔고… 룸미러에 비친 저건 뭐지?",dt,5.f);
                else if(traffic.recognition<traffic.recognitionTime)
                    nextStep(L"거울에선 저 선들이 꼭 길가 연석 같아.",dt,1.5f);
            } else if(traffic.stage==Stage::Approach) {
                advance(Beat::Car,dt);
                say(L"하… 집에 좀 가자.",1.f);
            } else {
                advance(Beat::Drive,dt);
                if(traffic.stage==Stage::Stopped && traffic.formation>=1.f) say(L"분명 벽이었는데… 차 한 대는 거뜬히 지나가겠어.");
            }
            return;
        }
        using Stage=OfficeRoadPuzzles::Stage;
        if(road.stage==Stage::Bridge && !road.bridgeLocked) {
            advance(Beat::Bridge,dt,int(road.onFoot));
            if(!road.onFoot) nextStep(L"다리가 끊겼잖아. 운전석에선 저 끝이 안 보이는데…",dt,1.f);
            else if(road.foot.x<-27.5f) nextStep(L"오른쪽에 사람 하나 지나갈 만한 길이 남아 있네.",dt,1.5f);
            else if(!road.bridgeAligned()) nextStep(L"여기선 다리 사이가 아까보다 좁아 보이는데…",dt,1.f);
            else nextStep(L"여기선 난간까지 한 줄로 이어져!",dt,.5f);
        } else if(road.stage==Stage::Bridge) {
            advance(Beat::Bridge,dt);
            nextStep(road.onFoot?L"저 정도 폭이면 내 차도 충분하겠는데.":L"끊겼던 자리가 어디였더라…",dt,1.f);
        } else if(road.stage==Stage::Billboard) {
            advance(Beat::Poster,dt);
            const auto center=glm::vec3(road.boardModel()*glm::vec4(0,0,0,1));
            if(!road.billboardOpen && facing(road.eye(),road.direction(),center,.85f))
                say(L"저런 데나 한번 가 봤으면 좋겠다.");
            if(road.billboardOpen) nextStep(road.onFoot?L"저 안쪽까지 차선이 쭉 이어져 있잖아.":
                                                     L"앞유리로 보니까 그냥 도로 같네.",dt,1.f);
            else if(!road.onFoot) nextStep(L"길은 여기서 끝인데… 광고 속 도로는 한참 더 가네.",dt,2.f);
            else if(road.heldControl==OfficeRoadPuzzles::Control::None)
                nextStep(L"광고판 오른쪽 기둥에 손잡이가 달려 있네.",dt,1.5f);
            else nextStep(L"그림 속 차선도 이 도로랑 폭이 같네.",dt,.9f);
        } else if(road.stage==Stage::Desk && !road.onFoot) {
            advance(Beat::Parked,dt);
            nextStep(L"차가 왜 여기서… 밖이 너무 조용한데.",dt,1.5f);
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
            if(road.homeOpening) nextStep(L"문 너머가 어쩐지 낯이 익어.",dt,.7f);
            else if(!recognizedModel_ && here_<14.f) nextStep(L"잠깐, 내가 방금 어디서 빠져나온 거야?",dt,5.f);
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
        if(room.isCarrying()) nextStep(L"이것도 멀어지면 내 키만큼 커질까?",dt,3.f);
        else if(eye.y<rests.front().center.y+1.65f)
            nextStep(L"저렇게 높은 데 문이… 예전엔 의자 위에 서면 다 닿았는데.",dt,5.f);
        else if(eye.y<exitHeight+1.6f)
            nextStep(L"저 벽에 튀어나온 데가 딱 책상 하나 놓일 만하네.",dt,12.f);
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
