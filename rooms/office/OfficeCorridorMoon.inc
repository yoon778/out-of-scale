inline bool OfficeCorridor::skyAimed(glm::vec3 eye,glm::vec3 direction) const {
    if(!inSideRoom(eye) || door_<.99f || direction.x>=-.01f) return false;
    const float t=(-8.4f-eye.x)/direction.x;
    const auto window=eye+direction*t;
    if(t<=0 || window.z< -8.1f || window.z> -3.9f || window.y<levelBase(eye)+1.35f || window.y>levelBase(eye)+3.15f) return false;
    // Same shared picking primitive used by MilitaryRoom::interactMoon.
    const auto hit=perspective::rayBoxDistance(eye,direction,skyMoon(eye),glm::vec3(10.5f));
    const auto delta=skyMoon(eye)-eye;
    return hit && *hit>t && glm::dot(glm::normalize(delta),direction)>.991f;
}
inline perspective::Pose OfficeCorridor::carriedMoon(glm::vec3 eye,glm::vec3 direction) const {
    auto side=glm::cross(direction,glm::vec3(0,1,0));
    if(glm::length(side)<.01f) side={1,0,0};else side=glm::normalize(side);
    float depth=2.2f;
    glm::vec3 center;
    for(;;) {
        center=eye+direction*depth+side*.34f-glm::vec3(0,.22f,0);
        const float radius=moonRatio_*depth;
        auto probe=center;probe.y=eye.y;
        const float floor=floorAt(probe);
        if(depth<=.55f || (clear(probe) && center.y-radius>floor+.03f && center.y+radius<floor+3.15f))
            return {center,radius};
        depth-=.15f;
    }
}
inline bool OfficeCorridor::canRoll(glm::vec3 eye,glm::vec3 direction) const {
    if(inOfficePassage(eye) || inSideRoom(eye) || std::abs(eye.y-eyeHeight-floorAt(eye))>.12f || direction.y>-.12f) return false;
    return glm::length(glm::vec2(direction.x,direction.z))>.15f;
}
inline bool OfficeCorridor::catchAimed(glm::vec3 eye,glm::vec3 direction) const {
    if(moonState_!=MoonState::Rolling || !moonVisible(eye)) return false;
    const auto target=moonPosition();
    if(std::abs(target.y-eye.y)>2.4f || glm::distance(target,eye)>3.2f) return false;
    return aimed(eye,direction,target,3.2f);
}
inline const wchar_t* OfficeCorridor::label(glm::vec3 eye,glm::vec3 direction) const {
    if(busy()) return L"";
    if(carAimed(eye,direction)) return L"E · 차에 타고 퇴근하기";
    if(moonState_==MoonState::Held)
        return canRoll(eye,direction)?L"E · 바라보는 방향으로 달 굴리기":L"달을 들고 계단 바닥을 바라보세요";
    if(panelGripAimed(eye,direction)) return panelRequested_?L"가장자리가 열리는 중":L"E · 가장자리 당기기";
    if(moonState_==MoonState::Sky && skyAimed(eye,direction)) return L"E · 하늘의 달 잡기";
    if(catchAimed(eye,direction)) return L"E · 달 잡기";
    if(door_<.999f && aimed(eye,direction,doorHandle(eye),2.6f)) {
        if(!roomUnlocked()) return L"시설관리실 · 문이 잠겨 있다";
        return doorRequested_?L"시설관리실 문이 열리는 중":L"E · 시설관리실 문 열기";
    }
    if(moonState_==MoonState::Rolling && glm::length(moonVelocity_)<.08f) return L"달이 멈췄다. 다시 집어 굴릴 수 있다.";
    if(moonReturns_>0) return L"아래로 굴린 달이 위쪽 계단에서 돌아왔다.";
    if(moonState_==MoonState::Rolling) return L"달이 계단을 굴러간다.";
    if(inSideRoom(eye)) return L"창밖의 달이 유난히 가까워 보인다.";
    if(loops_>0) return L"또 3층이다. 시설관리실의 잠금 표시가 바뀌었다.";
    return L"계단을 따라 아래층으로 내려가세요";
}
inline void OfficeCorridor::interact(glm::vec3 eye,glm::vec3 direction) {
    if(busy()) { if(roads_.started)roads_.interact();else if(trafficActive()) traffic_.interact(carTime_);return; }
    if(carAimed(eye,direction)) {
        carTime_=0;carClock_=0;carBoardEye_=eye;carBoardDirection_=direction;return;
    }
    if(moonState_==MoonState::Held) {
        if(canRoll(eye,direction)) {
            moonRadius_=glm::clamp(moonRatio_*2.2f,.24f,.38f);
            const auto heading=glm::normalize(glm::vec3(direction.x,0,direction.z));
            const auto side=glm::cross(heading,glm::vec3(0,1,0));
            moonPosition_=eye;moonVelocity_=heading*2.4f;moonState_=MoonState::Rolling;
            moonTurnCorner_=-1;moonTurning_=false;moonCornerExit_=false;
            collideMoon(moonPosition_,moonVelocity_);
            for(int step=0;step<16;++step) {
                moonPosition_+=heading*.05f+side*.0125f;
                collideMoon(moonPosition_,moonVelocity_);
            }
            moonS_=station(eye)+std::remainder(phase(moonPosition_)-phase(eye),routeLength);
            moonPosition_.y=moonSupport(moonS_)+.12f;
            moonAccumulator_=0;
            returnAt_=std::floor(moonS_/routeLength)*routeLength+102.5f;
            if(returnAt_<=moonS_) returnAt_+=routeLength;
        }
        return;
    }
    if(moonState_==MoonState::Sky && skyAimed(eye,direction)) {
        moonRatio_=perspective::grabRatio(eye,direction,skyMoon(eye),10.5f,2.f);
        moonState_=MoonState::Held;return;
    }
    if(catchAimed(eye,direction)) {
        moonRatio_=moonRadius_/2.2f;moonState_=MoonState::Held;moonAccumulator_=0;return;
    }
    if(panelGripAimed(eye,direction)) { panelRequested_=true;return; }
    if(roomUnlocked() && !doorRequested_ && aimed(eye,direction,doorHandle(eye),2.6f)) doorRequested_=true;
}
inline void OfficeCorridor::update(float dt,glm::vec3 eye) {
    dt=std::max(0.f,dt);
    if(busy()) {
        carClock_=std::min(double(OfficeTrafficPuzzle::stopAt),carClock_+dt);
        carTime_=float(carClock_);
        if(traffic_.finished()) {
            if(!roads_.started) {
                const auto direction=traffic_.direction(carTime_);roads_.begin();
                roads_.lookYaw=std::atan2(direction.x,-direction.z);roads_.lookPitch=std::asin(direction.y);
            }
            roads_.update(dt,drive_,strafe_);
        }
        else traffic_.update(dt,carTime_,drive_);
        escaped_=roads_.finished();return;
    }
    if(doorRequested_) door_=std::min(1.f,door_+dt/1.1f);
    updatePanel(dt,eye);
    if(moonState_!=MoonState::Rolling) return;
    moonAccumulator_+=dt;
    constexpr double tick=1.0/120.0;
    while(moonAccumulator_+1e-9>=tick) {
        moonAccumulator_-=tick;stepMoon(float(tick),eye);
    }
}
inline void OfficeCorridor::drawMoonAndLight(const glm::mat4& vp,school::Renderer& hud,glm::vec3 eye,glm::vec3 direction) const {
    hud.begin(vp,officeStairSpace::point(eye));
    drawMoon(hud,eye,direction);
    if(!moonLight_) moonLight_=std::make_shared<OfficeMoonLight>();
    const auto moonPose=moonState_==MoonState::Sky?perspective::Pose{skyMoon(eye),10.5f}:
        (moonState_==MoonState::Held?carriedMoon(eye,direction):perspective::Pose{moonPosition(),moonRadius_});
    const auto center=officeStairSpace::point(moonPose.center);
    const float radius=glm::distance(center,officeStairSpace::point(moonPose.center+glm::vec3(moonPose.scale,0,0)));
    moonLight_->draw(vp,officeStairSpace::point(eye),center,radius,
        moonState_==MoonState::Sky || (moonState_==MoonState::Rolling && inMoonCover())?0.f:1.25f);
}
inline void OfficeCorridor::drawMoon(school::Renderer& hud,glm::vec3 eye,glm::vec3 direction) const {
    glm::vec3 center;float radius;glm::mat4 rotation(1);
    if(moonState_==MoonState::Sky) { center=skyMoon(eye);radius=10.5f; }
    else if(moonState_==MoonState::Held) { const auto pose=carriedMoon(eye,direction);center=pose.center;radius=pose.scale;rotation=moonRotation_; }
    else { center=moonPosition();radius=moonRadius_;rotation=moonRotation_; }
    // Unit-sphere triangles with fixed crater patches; rolling visibly rotates the surface.
    auto unit=[](int row,int col) {
        const float latitude=-glm::half_pi<float>()+row*glm::pi<float>()/16,longitude=col*glm::two_pi<float>()/28;
        return glm::vec3(std::cos(latitude)*std::cos(longitude),std::sin(latitude),std::cos(latitude)*std::sin(longitude));
    };
    auto triangle=[&](glm::vec3 a,glm::vec3 b,glm::vec3 c) {
        const auto normal=glm::normalize(a+b+c);
        float shade=.96f+.04f*glm::dot(normal,glm::normalize(glm::vec3(-1,1,1)));
        for(auto crater:{glm::vec3(-.8f,.3f,.5f),glm::vec3(-.7f,-.6f,-.2f),glm::vec3(.4f,.7f,-.6f),glm::vec3(.8f,-.4f,.4f)})
            if(glm::dot(normal,glm::normalize(crater))>.93f) shade*=.86f;
        const glm::vec3 color=glm::vec3(1.f,.97f,.80f)*shade;
        auto world=[&](glm::vec3 p) { return officeStairSpace::point(center+glm::vec3(rotation*glm::vec4(p*radius,0))); };
        hud.triangle(world(a),world(b),world(c),color);
    };
    for(int row=0;row<16;++row) for(int col=0;col<28;++col) {
        const auto a=unit(row,col),b=unit(row,col+1),c=unit(row+1,col+1),d=unit(row+1,col);
        triangle(a,b,c);triangle(a,c,d);
    }
    hud.flush();
}
