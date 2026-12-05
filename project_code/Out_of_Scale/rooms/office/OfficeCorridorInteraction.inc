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
    if(carAimed(eye,direction)) return guardGate_>=1.f?L"E · 차에 타고 퇴근하기":L"경비실 화면에 뭐가 있었지?";
    if(exitAimed(eye,direction)) {
        if(exitRequested_) return exitAngle_>=88.f?L"저 너머는 좀 밝네.":L"열린다…";
        if(exitReveal_>=1.f) return L"E · 출구 열기";
        if(holdingLamp_) return L"빛이 닿는 데만 문이 보여…";
    }
    if(lampAimed(eye,direction)) {
        if(floorLamp_) return L"E · 스탠드 다시 들기";
        return holdingLamp_?L"E · 천장에 스탠드 걸기":L"E · 천장 스탠드 떼기";
    }
    if(lampPlacement(eye,direction)) return L"E · 스탠드 내려놓기";
    if(exitAngle_>75.f && eye.z<panelZ && officeOverlook::contains(eye.x,eye.z)) {
        if(officeOverlook::inGuardRoom(eye))
            return guardViewed_?L"저 소리… 발코니 쪽 문이 열렸나?":L"저 화면에 내가 내려온 계단이 보이네.";
        if(eye.z>officeOverlook::passageEnd)
            return L"통로 끝에 불 켜진 방이 있네.";
        return L"저쪽으로 가면 차가 있겠지.";
    }
    if(holdingLamp_) {
        if((moonState_==MoonState::Sky && skyAimed(eye,direction)) || catchAimed(eye,direction))
            return L"스탠드 때문에 손이 안 비네.";
        return L"비상구 표시 밑이 유난히 어두웠지.";
    }
    if(holdingMoon())
        return canRoll(eye,direction)?L"E · 바라보는 방향으로 달 굴리기":L"이걸 놓치면 계단 끝까지 굴러가겠는데…";
    if(moonState_==MoonState::Sky && skyAimed(eye,direction)) return L"E · 하늘의 달 잡기";
    if(catchAimed(eye,direction)) return L"E · 달 잡기";
    if(door_<.999f && aimed(eye,direction,doorHandle(eye),2.6f)) {
        if(!roomUnlocked()) return L"잠겼네. 안에 뭐가 있길래…";
        return doorRequested_?L"어, 아까는 잠겨 있었는데.":L"E · 시설관리실 문 열기";
    }
    if(inSideRoom(eye)) return L"";
    if(!floorLamp_ && moonState_==MoonState::Rolling && glm::distance(eye,ceilingLamp(eye))<3.f)
        return L"천장에 저거… 내 책상에 있던 스탠드잖아?";
    if(moonState_==MoonState::Rolling && glm::length(moonVelocity_)<.08f)
        return L"저기서 멈춰 버렸네.";
    if(moonReturns_>0) return L"아래로 굴렸는데 위에서 왔어. 한 바퀴 돈 건가?";
    if(moonState_==MoonState::Rolling) return L"달빛이 점점 멀어진다…";
    if(roomUnlocked() && !doorRequested_) return L"철컥… 시설관리실 쪽에서 난 소린데?";
    return L"";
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
    const auto cameraUp=glm::normalize(glm::cross(side,direction));
    // Held in view space, so the lamp keeps its place and size on screen whichever way the player looks.
    // On the balcony it hangs lower in the world, out of the way until the player looks down.
    const auto hold=direction*.88f+side*.29f-cameraUp*.3f-up*(.62f*balcony);
    // Near a wall, floor or ceiling, bring the lamp closer and shrink it by the same factor:
    // it looks exactly the same but no longer sinks into the wall.
    // The floor is checked under the lamp itself, so it also stays out of the next steps up.
    const float floor=floorAt(eye);
    float nearer=1.f;
    auto center=eye+hold;
    while(nearer>.2f && (!clear({center.x,eye.y,center.z}) || center.y<floorAt({center.x,eye.y,center.z})+.27f ||
                         center.y>floor+2.95f)) {
        nearer-=.02f;
        center=eye+hold*nearer;
    }
    // Drawn in the walking space the camera uses: the stairwell's world lens shears, which used to
    // skew the lamp differently for every view direction.
    const auto beamTarget=eye+direction*2.4f;
    auto model=glm::inverse(glm::lookAt(eye+hold,beamTarget,cameraUp));
    model[3]=glm::vec4(center,1);
    drawWorkLamp(renderer,vp*officeStairSpace::model(),glm::scale(model,glm::vec3(nearer)));
    // The light pass works in world space.
    const auto toWorld=officeStairSpace::stair;
    const auto held=toWorld(eye+hold);
    const float worldScale=glm::distance(held,toWorld(eye+hold+side*.1f))/.1f;
    const auto lens=toWorld(center+glm::normalize(beamTarget-eye-hold)*(.125f*nearer));
    if(!portableLight_) portableLight_=std::make_shared<OfficePortableLight>();
    portableLight_->draw(vp,toWorld(eye),lens,.085f*worldScale*nearer,
                         .78f,{.62f,.48f,.25f},8.f*worldScale,glm::normalize(toWorld(beamTarget)-held));
}
