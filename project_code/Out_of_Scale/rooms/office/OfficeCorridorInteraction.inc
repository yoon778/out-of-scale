inline bool OfficeCorridor::lampAimed(glm::vec3 eye,glm::vec3 direction) const {
    if(holdingMoon()) return false;
    if(floorLamp_) {
        const auto hit=perspective::rayBoxDistance(eye,direction,*floorLamp_,{.25f,.22f,.25f});
        if(!hit || *hit>2.6f) return false;
        for(float d=.15f;d<*hit;d+=.15f) {
            const auto at=eye+direction*d;
            if(!clear({at.x,eye.y,at.z})) return false;
        }
        return true;
    }
    if(direction.y<=0.f) return false;
    const auto distance=perspective::rayBoxDistance(eye,direction,ceilingLamp(eye),{.25f,.18f,.17f});
    return distance && *distance<=2.6f;
}
inline std::optional<glm::vec3> OfficeCorridor::lampPlacement(glm::vec3 eye,glm::vec3 direction) const {
    if(!holdingLamp_ || direction.y>-.55f) return {};
    for(float d=.1f;d<=2.65f;d+=.08f) {
        const auto ray=eye+direction*d;
        glm::vec3 at{ray.x,eye.y,ray.z};
        if(!clear(at)) return {};
        float support=floorAt(at);
        if(!officeOverlook::contains(at.x,at.z) && !inOfficePassage(at) && !inSideRoom(at)) {
            const float s=station(at);
            const int flight=int(std::floor(s/edgeLength));
            const float along=s-flight*edgeLength;
            if(along>=10.f && along<30.f) {
                const int step=int((along-10.f)/tread);
                support=-flight*flightDrop-(step+1)*riser;
                if(ray.y>support+.13f) continue;
                // Centre the lamp on one tread so its base clears the riser.
                at+=forward((flight%3+3)%3)*(10.f+(step+.5f)*tread-along);
                if(!clear(at)) return {};
            }
        }
        if(ray.y<=support+.13f) return glm::vec3(at.x,support+.13f,at.z);
    }
    return {};
}
inline const wchar_t* OfficeCorridor::label(glm::vec3 eye,glm::vec3 direction) const {
    if(busy()) return L"";
    if(carAimed(eye,direction)) return guardGate_>=1.f?L"E · 차에 타고 퇴근하기":L"먼저 경비실 CCTV를 확인하세요";
    if(exitAimed(eye,direction)) {
        if(exitRequested_) return exitAngle_>=88.f?L"열린 출구로 걸어가세요":L"출구가 열리는 중";
        if(exitReveal_>=1.f) return L"E · 출구 열기";
        if(holdingLamp_) return L"문이 드러날 때까지 스탠드 빛을 비추세요";
    }
    if(lampAimed(eye,direction)) {
        if(floorLamp_) return L"E · 스탠드 다시 들기";
        return holdingLamp_?L"E · 천장에 스탠드 걸기":L"E · 천장 스탠드 떼기";
    }
    if(lampPlacement(eye,direction)) return L"E · 스탠드 내려놓기";
    if(exitAngle_>75.f && eye.z<panelZ && officeOverlook::contains(eye.x,eye.z)) {
        if(officeOverlook::inGuardRoom(eye))
            return guardViewed_?L"CCTV 확인 완료 · 발코니 출구로":L"펜로즈 CCTV를 바라보면 발코니 출구가 열립니다";
        if(eye.z>officeOverlook::passageEnd)
            return L"통로 끝의 경비실로 들어가세요";
        return L"발코니를 따라 승차장으로 이동하세요";
    }
    if(holdingLamp_) {
        if((moonState_==MoonState::Sky && skyAimed(eye,direction)) || catchAimed(eye,direction))
            return L"바닥을 보고 E로 스탠드를 내려놓으면 달을 잡을 수 있어요";
        return L"스탠드로 비상구 표지 비추기 · 바닥을 보고 E로 내려놓기";
    }
    if(holdingMoon())
        return canRoll(eye,direction)?L"E · 바라보는 방향으로 달 굴리기":L"달을 들고 계단 바닥을 바라보세요";
    if(moonState_==MoonState::Sky && skyAimed(eye,direction)) return L"E · 하늘의 달 잡기";
    if(catchAimed(eye,direction)) return L"E · 달 잡기";
    if(door_<.999f && aimed(eye,direction,doorHandle(eye),2.6f)) {
        if(!roomUnlocked()) return L"시설관리실 · 문이 잠겨 있다";
        return doorRequested_?L"시설관리실 문이 열리는 중":L"E · 시설관리실 문 열기";
    }
    if(inSideRoom(eye)) return L"창밖의 달을 잡아 어두운 계단을 따라 굴려 보세요";
    if(!floorLamp_ && moonState_==MoonState::Rolling && glm::distance(eye,ceilingLamp(eye))<3.f)
        return L"계단 중간의 천장에 작업 스탠드가 달려 있다.";
    if(moonState_==MoonState::Rolling && glm::length(moonVelocity_)<.08f)
        return L"달이 멈췄다. 다시 집어 굴릴 수 있다.";
    if(moonReturns_>0) return L"아래로 굴린 달이 위에서 돌아왔다. 세 계단이 한 바퀴로 이어져 있다.";
    if(moonState_==MoonState::Rolling) return L"굴러가는 달빛이 다음 계단의 방향을 보여 준다.";
    if(roomUnlocked() && !doorRequested_) return L"중간 참의 시설관리실 잠금이 풀렸다.";
    return L"계단을 따라 아래층으로 내려가세요";
}
inline void OfficeCorridor::interact(glm::vec3 eye,glm::vec3 direction) {
    if(busy()) { if(roads_.started)roads_.interact();else if(trafficActive()) traffic_.interact(carTime_);return; }
    if(carAimed(eye,direction)) {
        if(guardGate_<1.f) return;
        carTime_=0;carClock_=0;carBoardEye_=eye;carBoardDirection_=direction;return;
    }
    if(exitAimed(eye,direction) && (holdingLamp_ || exitReveal_>=1.f)) {
        if(exitReveal_>=1.f) exitRequested_=true;
        return;
    }
    if(lampAimed(eye,direction)) {
        floorLamp_.reset();
        holdingLamp_=!holdingLamp_;
        return;
    }
    if(const auto placement=lampPlacement(eye,direction)) {
        floorLamp_=placement;
        holdingLamp_=false;
        return;
    }
    if(interactMoon(eye,direction)) return;
    if(roomUnlocked() && !doorRequested_ && aimed(eye,direction,doorHandle(eye),2.6f)) doorRequested_=true;
}
inline void OfficeCorridor::update(float dt,glm::vec3 eye,glm::vec3 direction) {
    dt=std::max(0.f,dt);
    if(busy()) {
        carClock_=std::min(double(OfficeTrafficPuzzle::stopAt),carClock_+dt);
        carTime_=float(carClock_);
        if(traffic_.finished()) {
            if(!roads_.started) {
                const auto forward=traffic_.direction(carTime_);roads_.begin();
                roads_.lookYaw=std::atan2(forward.x,-forward.z);roads_.lookPitch=std::asin(forward.y);
            }
            roads_.update(dt,drive_,strafe_);
        }
        else traffic_.update(dt,carTime_,drive_,strafe_);
        escaped_=roads_.finished();return;
    }
    if(doorRequested_) {
        doorTime_=std::min(1.1f,doorTime_+dt);
        door_=glm::smoothstep(0.f,1.1f,doorTime_);
    }
    updateExit(dt,eye,direction);
    if(exitAngle_>75.f) {
        guardClock_+=dt;
        if(!guardViewed_) {
            guardWatch_=officeGuard::watching(eye,direction,floorAt(eye))?guardWatch_+dt:0.f;
            guardViewed_=guardWatch_>=officeGuard::watchSeconds;
        }
        if(guardViewed_) guardGate_=std::min(1.f,guardGate_+dt*2.1f);
    }
    updateMoon(dt,eye);
}

inline void OfficeCorridor::drawWorkLamp(const BoxRenderer& renderer,const glm::mat4& vp,
                                        const glm::mat4& model) {
    renderer.begin(vp*model);
    renderer.drawBox({0,0,0},{.4f,.26f,.19f},{.55f,.35f,.09f});
    renderer.drawBox({0,0,-.096f},{.36f,.22f,.026f},{.19f,.22f,.21f});
    renderer.drawBox({0,0,-.113f},{.295f,.156f,.016f},{1.f,.94f,.67f});
    for(float y:{-.073f,-.039f,-.005f,.029f})
        renderer.drawBox({0,y,.098f},{.23f,.014f,.02f},{.32f,.24f,.13f});
    renderer.drawBox({.139f,.052f,.101f},{.041f,.057f,.02f},{.23f,.28f,.23f});
    for(float x:{-.124f,.124f})
        renderer.drawBox({x,.158f,.01f},{.036f,.09f,.048f},{.18f,.21f,.2f});
    renderer.drawBox({0,.204f,.01f},{.28f,.039f,.05f},{.18f,.21f,.2f});
}

inline void OfficeCorridor::drawCarriedLamp(const glm::mat4& vp,const BoxRenderer& renderer,
                                           glm::vec3 eye,glm::vec3 direction) const {
    if(!holdingLamp_) return;
    const glm::vec3 up{0,1,0};
    const auto lateral=glm::cross(direction,up);
    const auto side=glm::length(lateral)>.001f?glm::normalize(lateral):glm::vec3(1,0,0);
    const float balcony=glm::smoothstep(-officeStairSpace::galleryJoinZ,-officeStairSpace::observationZ,-eye.z);
    auto center=eye+direction*.88f+side*.29f-up*(.3f+.62f*balcony);
    // Pull the lamp toward the player when the forward hold position touches a wall.
    for(float depth=.88f;depth>.33f && !clear({center.x,eye.y,center.z});depth-=.11f)
        center-=direction*.11f;
    const float floor=floorAt(eye);
    center.y=glm::clamp(center.y,floor+.27f,floor+2.95f);
    const auto toWorld=officeStairSpace::stair;
    const auto position=toWorld(center);
    const auto beamTarget=toWorld(eye+direction*2.4f);
    const auto worldForward=glm::normalize(beamTarget-position);
    const auto cameraUp=glm::normalize(glm::cross(side,direction));
    const auto worldUp=glm::normalize(toWorld(center+cameraUp*.1f)-position);
    const float scale=glm::distance(position,toWorld(center+side*.1f))/.1f;
    const auto model=glm::inverse(glm::lookAt(position,beamTarget,worldUp));
    drawWorkLamp(renderer,vp,glm::scale(model,glm::vec3(scale)));
    if(!portableLight_) portableLight_=std::make_shared<OfficePortableLight>();
    portableLight_->draw(vp,toWorld(eye),position+worldForward*(.125f*scale),.085f*scale,
                         .78f,{.62f,.48f,.25f},8.f*scale,worldForward);
}
