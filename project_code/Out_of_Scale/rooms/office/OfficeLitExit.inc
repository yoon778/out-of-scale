inline glm::mat4 OfficeCorridor::exitModel(float base,float angle) const {
    const auto hinge=glm::translate(glm::mat4(1),{exitHinge,base,panelZ});
    return glm::rotate(hinge,-glm::radians(angle),glm::vec3(0,1,0));
}

inline bool OfficeCorridor::exitContact(glm::vec3 p,float radius,float angle) const {
    const auto local=glm::vec3(glm::inverse(exitModel(0,angle))*glm::vec4(p.x,0,p.z,1));
    const float x=local.x-glm::clamp(local.x,-panelWidth,0.f);
    return glm::length(glm::vec2(x,local.z))<radius+.025f;
}

inline bool OfficeCorridor::exitAimed(glm::vec3 eye,glm::vec3 direction) const {
    if(eye.z<=panelZ || direction.z>=-.01f || !aimed(eye,direction,exitTarget(eye),3.f))
        return false;
    const auto hit=eye+direction*((panelZ-eye.z)/direction.z);
    const float height=hit.y-(levelBase(eye)-flightDrop);
    return std::abs(hit.x-officeStairSpace::exitX)<panelWidth*.5f && height>.15f && height<panelHeight+.28f;
}

inline void OfficeCorridor::updateExit(float dt,glm::vec3 eye,glm::vec3 direction) {
    if(exitReveal_<1.f) {
        const bool lit=holdingLamp_ && exitAimed(eye,direction);
        const float rate=lit?1.f/1.5f:-.85f;
        exitReveal_=glm::clamp(exitReveal_+dt*rate,0.f,1.f);
    }
    if(!exitRequested_ || exitAngle_>=88.f || dt<=0) return;
    const float advance=std::min(88.f-exitAngle_,dt*100.f);
    const int steps=std::max(1,int(std::ceil(advance)));
    for(int step=0;step<steps;++step) {
        const float angle=exitAngle_+advance/steps;
        if(exitContact(eye,.29f,angle)) break;
        exitAngle_=angle;
    }
}

inline void OfficeCorridor::drawExit(const glm::mat4& vp,glm::vec3 eye,const BoxRenderer& renderer,
                                     school::Renderer& hud,int level) const {
    const float base=-level*loopDrop-flightDrop;
    const float reveal=glm::smoothstep(0.f,1.f,exitReveal_);
    const glm::vec3 wallColor{.64f,.67f,.63f}, bandColor{.26f,.36f,.36f};
    const auto model=exitModel(base,exitAngle_);
    hud.begin(vp,eye);
    auto wall=[&](float left,float right) {
        const float half=(right-left)*.5f,center=(left+right)*.5f;
        hud.quad({center,base+.45f,panelZ+.024f},{half,0,0},{0,.45f,0},bandColor);
        hud.quad({center,base+2.2f,panelZ+.024f},{half,0,0},{0,1.3f,0},wallColor);
    };
    wall(-2.4f,exitHinge-panelWidth);
    wall(exitHinge,2.76f);
    hud.quad({officeStairSpace::exitX,base+(3.5f+panelHeight)*.5f,panelZ+.024f},
             {panelWidth*.5f,0,0},{0,(3.5f-panelHeight)*.5f,0},wallColor);
    hud.flush();

    renderer.begin(vp*model);
    const glm::vec3 doorColor{.28f,.38f,.34f};
    renderer.drawBox({-panelWidth*.5f,panelHeight*.5f,0},{panelWidth,panelHeight,.048f},
                     glm::mix(wallColor,doorColor,reveal));
    renderer.drawBox({-panelWidth*.5f,.45f,.003f},{panelWidth,.9f,.049f},
                     glm::mix(bandColor,doorColor,reveal));
    const auto trim=glm::mix(wallColor*.88f,glm::vec3(.85f,.74f,.42f),reveal);
    for(float x:{-.025f,-panelWidth+.025f})
        renderer.drawBox({x,panelHeight*.5f,.026f},{.028f,panelHeight,.005f},trim);
    renderer.drawBox({-panelWidth*.5f,panelHeight-.025f,.026f},{panelWidth,.029f,.005f},trim);
    if(reveal>.04f)
        renderer.drawBox({-panelWidth+.18f,1.09f,.029f+reveal*.025f},{.18f,.046f,.046f*reveal},
                         glm::mix(doorColor,trim,reveal));
    hud.begin(vp,eye);
    const auto sign=glm::mix(wallColor*.94f,glm::vec3(.18f,.37f,.27f),reveal);
    hud.quad({officeStairSpace::exitX,base+2.36f,panelZ+.029f},{.34f,0,0},{0,.12f,0},sign);
    hud.flush();
    hud.label(L"EXIT",{officeStairSpace::exitX,base+2.36f,panelZ+.035f},{.24f,0,0},{0,.074f,0},
              glm::mix(wallColor*.85f,glm::vec3(.95f,.97f,.78f),reveal));
    if(reveal>=.99f) {
        // The same door frame identifies this threshold from either camera side.
        for(float facing:{-1.f,1.f}) {
            const float z=panelZ+facing*.039f;
            for(float x:{exitHinge+.047f,exitHinge-panelWidth-.047f}) {
                hud.quad({x,base+panelHeight*.5f,z},{.047f,0,0},{0,panelHeight*.5f,0},{.15f,.18f,.16f});
                for(int stripe=0;stripe<13;++stripe) {
                    const float y=base+.04f+stripe*.16f;
                    const glm::vec3 a{x-.047f,y,z+facing*.003f},b{x+.047f,y+.06f,z+facing*.003f};
                    const glm::vec3 up{0,.071f,0},amber{.90f,.66f,.29f};
                    hud.triangle(a,b,b+up,amber);hud.triangle(a,b+up,a+up,amber);
                }
            }
        }
        hud.quad({officeStairSpace::exitX,base+2.36f,panelZ-.02f},{-.34f,0,0},{0,.12f,0},sign);
        hud.flush();
        hud.label(L"EXIT",{officeStairSpace::exitX,base+2.36f,panelZ-.025f},{-.24f,0,0},{0,.074f,0},{.95f,.97f,.78f});
    }

    if(std::abs(base-(levelBase(eye)-flightDrop))<.1f)
        officeOverlook::draw(vp,eye,base,hud,guardGate_);
    officeStorage::draw(vp,base,renderer);
}
