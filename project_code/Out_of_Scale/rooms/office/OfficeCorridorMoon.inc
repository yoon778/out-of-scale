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
inline bool OfficeCorridor::interactMoon(glm::vec3 eye,glm::vec3 direction) {
    if(holdingLamp_) return false;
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
            moonTripDistance_=0.f;
            nextMoonLap_=routeLength;
            returnAt_=std::floor(moonS_/routeLength)*routeLength+102.5f;
            if(returnAt_<=moonS_) returnAt_+=routeLength;
        }
        return true;
    }
    if(moonState_==MoonState::Sky && skyAimed(eye,direction)) {
        moonRatio_=perspective::grabRatio(eye,direction,skyMoon(eye),10.5f,2.f);
        moonState_=MoonState::Held;return true;
    }
    if(catchAimed(eye,direction)) {
        moonRatio_=moonRadius_/2.2f;moonState_=MoonState::Held;moonAccumulator_=0;return true;
    }
    return false;
}
inline void OfficeCorridor::updateMoon(float dt,glm::vec3 eye) {
    float moving=0.f;
    if(moonState_==MoonState::Rolling) {
        moonAccumulator_+=dt;
        constexpr double tick=1.0/120.0;
        while(moonAccumulator_+1e-9>=tick) {
            moonAccumulator_-=tick;
            stepMoon(float(tick),eye);
        }
        moving=glm::smoothstep(.12f,1.35f,glm::length(glm::vec2(moonVelocity_.x,moonVelocity_.z)));
    }
    moonMotionLight_=glm::mix(moonMotionLight_,moving,1.f-std::exp(-4.5f*dt));
    const float target=moonLitLaps_*moonLapLightStep;
    moonLapLight_=glm::mix(moonLapLight_,target,1.f-std::exp(-3.4f*dt));
}
inline void OfficeCorridor::drawMoonAndLight(const glm::mat4& vp,school::Renderer& hud,glm::vec3 eye,
                                            glm::vec3 direction,bool drawSurface,bool reuseDepth) const {
    if(drawSurface) {
        hud.begin(vp,officeStairSpace::stair(eye));
        drawMoon(hud,eye,direction);
    }
    if(moonState_==MoonState::Sky || (moonState_==MoonState::Rolling && inMoonCover())) return;
    if(!portableLight_) portableLight_=std::make_shared<OfficePortableLight>();
    const auto moonPose=moonState_==MoonState::Held?carriedMoon(eye,direction):perspective::Pose{moonPosition(),moonRadius_};
    const auto center=officeStairSpace::stair(moonPose.center);
    const float radius=glm::distance(center,officeStairSpace::stair(moonPose.center+glm::vec3(moonPose.scale,0,0)));
    const bool rolling=moonState_==MoonState::Rolling;
    const float reach=(rolling?5.5f:6.5f)*(radius/moonPose.scale);
    portableLight_->draw(vp,officeStairSpace::stair(eye),center,radius,rolling?.94f:.68f,
                         {.38f,.54f,.73f},reach,{},rolling,reuseDepth);
}
inline void OfficeCorridor::drawMoon(school::Renderer& hud,glm::vec3 eye,glm::vec3 direction,float brightness) const {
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
        const glm::vec3 color=glm::vec3(1.f,.97f,.80f)*(shade*brightness);
        auto world=[&](glm::vec3 p) { return officeStairSpace::stair(center+glm::vec3(rotation*glm::vec4(p*radius,0))); };
        hud.triangle(world(a),world(b),world(c),color);
    };
    for(int row=0;row<16;++row) for(int col=0;col<28;++col) {
        const auto a=unit(row,col),b=unit(row,col+1),c=unit(row+1,col+1),d=unit(row+1,col);
        triangle(a,b,c);triangle(a,c,d);
    }
    hud.flush();
}
