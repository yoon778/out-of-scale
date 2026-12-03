inline void OfficeRoom::build() {
    add({-6,-.25f,-1},{6,0,8},{.52f,.51f,.46f},false);
    add({-6,0,7.9f},{2.7f,3.8f,8.1f},{.7f,.72f,.69f});
    add({4.9f,0,7.9f},{6,3.8f,8.1f},{.7f,.72f,.69f});
    add({2.7f,2.8f,7.9f},{4.9f,3.8f,8.1f},{.7f,.72f,.69f});
    add({-6.1f,0,-1},{-5.9f,3.8f,8},{.7f,.72f,.69f});
    add({5.9f,0,-1},{6.1f,3.8f,8},{.7f,.72f,.69f});
    add({-6,3.8f,-1},{6,4,8},{.8f,.82f,.77f});
    add({-1.3f,.76f,1.65f},{1.3f,.87f,2.85f},{.6f,.39f,.23f});
    for(float x:{-1.15f,1.15f}) for(float z:{1.8f,2.7f})
        add({x-.05f,0,z-.05f},{x+.05f,.76f,z+.05f},trim);
    add({-.48f,.93f,1.97f},{.48f,1.42f,2.05f},trim,false);
    add({-.3f,.87f,2.3f},{.3f,.9f,2.53f},trim,false);
    add({-.42f,.45f,3.0f},{.42f,.56f,3.8f},{.2f,.31f,.34f});
    add({-.42f,.56f,3.72f},{.42f,1.18f,3.84f},{.2f,.31f,.34f});
    add({-.08f,0,3.3f},{.08f,.45f,3.5f},trim);
    for(int i=0;i<3;++i) {
        const float z=1.f+i*2.f;
        add({-5.7f,0,z},{-4.5f,1.15f,z+1.2f},{.45f,.5f,.48f});
    }
    // Coffee station: keep both side aisles and the exit route clear.
    add({4.15f,0,2.85f},{5.5f,.88f,4.15f},{.43f,.33f,.24f});
    add(shredderSlot+glm::vec3(-.34f,-.58f,-.26f),shredderSlot+glm::vec3(.34f,-.02f,.26f),trim);
    buildCity();
}

inline void OfficeRoom::drawOffice(bool twin) const {
    const float light=glm::mix(1.f,.64f,night_);
    auto box=[&](glm::vec3 center,glm::vec3 size,glm::vec3 color) {
        renderer_.drawBox(twin?twinPoint(center):center,size,color*light);
    };
    for(size_t i=0;i<boxes_.size();++i) {
        if(!twin && i>=1 && i<=3) continue; // Original rear wall has no doorway.
        const auto& b=boxes_[i];
        box((b.bounds.min+b.bounds.max)*.5f,b.bounds.max-b.bounds.min,b.color);
    }
    box({0,1.175f,2.065f},{.84f,.38f,.02f},monitorOn_?glm::vec3(.4f,.78f,.9f):glm::vec3(.035f,.045f,.05f));
    // Every prop uses the same geometry and state in the opposite office.
    box({.95f,.9f,1.9f},{.32f,.06f,.32f},trim);
    box({.95f,1.13f,1.9f},{.05f,.44f,.05f},trim);
    box({.95f,1.38f,1.9f},{.42f,.14f,.3f},lampOn_?glm::vec3(1,.85f,.42f):trim);
    if(lampOn_) box({.95f,.884f,2.15f},{.55f,.012f,.42f},{.9f,.73f,.42f});
    box({-5.05f,1.34f,1.6f},{.9f,.38f,.7f},{.76f,.78f,.74f});
    box({-4.59f,1.34f,1.6f},{.025f,.055f,.46f},trim);
    box({-5.05f,1.54f,1.6f},{.7f,.025f,.48f},trim);
    if(printCount_>0) {
        const float extension=activeProp_==Action::Printer?1.f-cooldown_/1.2f:1.f;
        box({-4.57f+extension*.18f,1.3f,1.6f},{.04f+extension*.36f,.02f,.38f},{.94f,.92f,.81f});
    }
    for(int i=0;i<4;++i) {
        const float shift=filesSorted_?0.f:((i%2)? .13f:-.13f);
        box({-4.95f+shift,1.18f+float(i)*.07f,3.6f},{.65f,.055f,.5f},
            i%2?glm::vec3(.68f,.39f,.24f):glm::vec3(.25f,.44f,.56f));
    }
    box({5.15f,1.12f,3.85f},{.36f,.48f,.35f},trim);
    box({0,3.7f,-1},{12,.2f,.18f},trim);
    for(float x:{-5.95f,5.95f}) box({x,1.8f,-1},{.14f,3.6f,.18f},trim);
    for(float x:{-3.65f,3.65f}) box({x,.3f,-1},{4.7f,.6f,.2f},trim);
    box({0,.3f-passage_*.65f,-1},{2.6f,.6f,.2f},trim);
    box({.8f,.9f-passage_*1.3f,-1},{.05f,.6f,.1f},trim);
    if(passage_<1) box(windowHandle-glm::vec3(0,passage_*1.3f,0),{.25f,.08f,.12f},{.9f,.72f,.3f});
    box({0,3.74f,3.5f},{3,.06f,.45f},{.9f,.88f,.72f});
    if(!twin) {
        box({0,1.9f,8},{12,3.8f,.2f},{.7f,.72f,.69f});
    } else {
        const float lift=exitLift();
        box({3.8f,1.4f+lift,7.94f},{2.14f,2.8f,.12f},{.18f,.38f,.31f});
        box(exitHandle+glm::vec3(0,lift,0),{.12f,.25f,.1f},{.94f,.77f,.35f});
        box({3.8f,3.1f,7.77f},{1.5f,.4f,.08f},{.08f,.42f,.25f});
    }
}
inline void OfficeRoom::drawCity() const {
    const auto sky=glm::mix(glm::vec3(.55f,.72f,.82f),glm::vec3(.025f,.04f,.085f),night_);
    auto draw=[&](const Box& b,bool lit) {
        const auto center=(b.bounds.min+b.bounds.max)*.5f;
        auto color=lit?glm::mix(glm::vec3(.3f,.45f,.51f),b.color,night_):
            b.color*glm::mix(1.f,.42f,night_);
        const float haze=glm::clamp((-center.z-90.f)/450.f,0.f,.65f);
        renderer_.drawBox(center,b.bounds.max-b.bounds.min,glm::mix(color,sky,haze));
    };
    for(const auto& b:city_) draw(b,false);
    for(const auto& b:cityLights_) draw(b,true);
    // Traffic below the offices gives scale without adding stepping stones to the puzzle.
    for(int i=0;i<6;++i) {
        const float side=i%2?1.f:-1.f;
        const float travel=std::fmod(cityTime_*4.f+i*39.f,240.f);
        const float z=side>0?-12.f-travel:-252.f+travel;
        const glm::vec3 color=i%3?glm::vec3(.43f,.51f,.57f):glm::vec3(.72f,.4f,.22f);
        renderer_.drawBox({side*3.4f,-31.45f,z},{1.5f,.85f,3.2f},color);
        renderer_.drawBox({side*3.4f,-30.9f,z},{1.2f,.4f,1.5f},{.18f,.25f,.28f});
        renderer_.drawBox({side*3.4f,-31.3f,z-side*1.62f},{1.2f,.15f,.04f},{.94f,.83f,.53f});
    }
    const auto towerColor=glm::mix(glm::vec3(.3f,.37f,.4f),glm::vec3(.12f,.18f,.22f),night_);
    renderer_.drawBox({0,-16.25f,-twinDistance()-4.5f},{12,32,9},towerColor);
    renderer_.drawBox({0,-16.25f,3.5f},{12,32,9},towerColor);
    for(int row=1;row<9;++row)
        renderer_.drawBox({0,-float(row)*3.5f,-twinDistance()+.08f},{10,.7f,.04f},
                         glm::mix(glm::vec3(.28f,.43f,.51f),glm::vec3(.54f,.49f,.3f),night_));
}
inline void OfficeRoom::drawCoffee(const glm::mat4& vp,bool twin) const {
    const auto pose=coffeePose();
    const bool drinking=phase_==Phase::Drinking;
    const auto right=glm::normalize(glm::cross(actionStartDirection_,glm::vec3(0,1,0)));
    const auto world=twin?glm::rotate(glm::translate(glm::mat4(1),glm::vec3(0,0,-twinDistance()-1)),
                                     glm::pi<float>(),glm::vec3(0,1,0)):glm::mat4(1);
    const auto mug=glm::rotate(glm::translate(glm::mat4(1),pose.center),pose.tilt,right);
    renderer_.begin(vp*world*mug);
    const float light=glm::mix(1.f,.64f,night_);
    auto part=[&](glm::vec3 p,glm::vec3 size,glm::vec3 color) { renderer_.drawBox(p,size,color*light); };
    const glm::vec3 ceramic{.84f,.8f,.67f};
    part({0,-.12f,0},{.18f,.025f,.18f},ceramic);
    for(float sign:{-1.f,1.f}) {
        part({sign*.085f,0,0},{.02f,.24f,.18f},ceramic);
        part({0,0,sign*.085f},{.15f,.24f,.02f},ceramic);
    }
    part({0,.07f,0},{.15f,.012f,.15f},{.16f,.08f,.035f});
    part({.17f,0,0},{.025f,.15f,.04f},ceramic);
    for(float y:{-.065f,.065f}) part({.13f,y,0},{.1f,.025f,.04f},ceramic);
    if(drinking) {
        const auto anchor=actionStartEye_+right*.24f+actionStartDirection_*.12f-glm::vec3(0,.48f,0);
        const auto grip=glm::vec3(mug*glm::vec4(.18f,-.015f,0,1));
        const auto hand=glm::mix(anchor,grip,pose.grip);
        renderer_.begin(vp*world);
        renderer_.drawBox(hand,{.09f,.11f,.09f},{.68f,.47f,.32f});
        const auto offset=hand-anchor;
        const float length=glm::length(offset);
        if(length>.02f) {
            const auto up=offset/length;
            const auto reference=std::abs(up.z)>.95f?glm::vec3(1,0,0):glm::vec3(0,0,1);
            const auto side=glm::normalize(glm::cross(up,reference));
            const auto back=glm::cross(side,up);
            glm::mat4 arm(1);
            arm[0]=glm::vec4(side,0); arm[1]=glm::vec4(up,0); arm[2]=glm::vec4(back,0);
            arm[3]=glm::vec4((hand+anchor)*.5f,1);
            renderer_.begin(vp*world*arm);
            renderer_.drawBox({0,0,0},{.075f,length,.075f},{.17f,.25f,.31f});
        }
    }
}
inline void OfficeRoom::drawWorkingHands(const glm::mat4& vp) const {
    if(phase_!=Phase::Working || timer_<.9f || timer_>3.3f) return;
    const float reach=glm::smoothstep(.9f,1.15f,timer_)*(1-glm::smoothstep(3.05f,3.3f,timer_));
    for(bool twin:{false,true}) {
        const auto world=twin?glm::rotate(glm::translate(glm::mat4(1),glm::vec3(0,0,-twinDistance()-1)),
                                         glm::pi<float>(),glm::vec3(0,1,0)):glm::mat4(1);
        renderer_.begin(vp*world);
        for(float sign:{-1.f,1.f}) {
            const float tap=std::sin(timer_*22+sign)*.012f*reach;
            const float z=glm::mix(3.25f,2.5f,reach);
            renderer_.drawBox({sign*.19f,.96f+tap,z},{.14f,.07f,.17f},{.68f,.47f,.32f});
            renderer_.drawBox({sign*.21f,.96f,z+.33f},{.12f,.1f,.5f},{.17f,.25f,.31f});
        }
    }
}
inline void OfficeRoom::draw(const glm::mat4& inputVP,const glm::vec3& eye,const glm::vec3& direction,int width,int height) const {
    if(phase_==Phase::Corridor) {
        const auto local=eye-stairOrigin_;
        const bool inPassage=corridor_.inOfficePassage(local);
        corridor_.draw(glm::translate(inputVP,stairOrigin_),local,direction,renderer_,hudRenderer_,night_,inPassage?0:width,height);
        return;
    }
    auto vp=inputVP;
    const auto view=windowView(eye,direction);
    if(inspectingWindow())
        vp=inputVP*glm::inverse(glm::lookAt(eye,eye+direction,glm::vec3(0,1,0)))*
            glm::lookAt(view.eye,view.eye+view.direction,glm::vec3(0,1,0));
    const auto sky=glm::mix(glm::vec3(.55f,.72f,.82f),glm::vec3(.025f,.04f,.085f),night_);
    glClearColor(sky.x,sky.y,sky.z,1);
    if (!glIsEnabled(GL_STENCIL_TEST)) glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    renderer_.begin(vp);
    drawCity();
    drawOffice(false);
    drawOffice(true);
    if(passage_>0) {
        const float depth=(twinDistance()-1.f)*passage_;
        renderer_.drawBox({0,-.1f,-1.f-depth*.5f},{2.6f,.2f,depth},{.35f,.4f,.4f});
        for(float x:{-1.3f,1.3f})
            renderer_.drawBox({x,.5f,-1.f-depth*.5f},{.08f,1.f,depth},trim);
    }
    drawCoffee(vp,false);
    drawCoffee(vp,true);
    drawWorkingHands(vp);
    drawWorkProps(vp,view.eye);
    const auto twinWorld=glm::rotate(glm::translate(glm::mat4(1),glm::vec3(0,0,-twinDistance()-1)),
                                     glm::pi<float>(),glm::vec3(0,1,0));
    drawWorkProps(vp*twinWorld,twinPoint(view.eye));
    const auto localEye=eye-stairOrigin_;
    const auto stairVP=glm::translate(vp,stairOrigin_);
    const bool passageVisible=exitOpenOrMoving();
    const bool inPassage=passageVisible && corridor_.inOfficePassage(localEye);
    if(passageVisible) officePassage::draw(hudRenderer_,stairVP,localEye);
    hudRenderer_.begin(vp,view.eye);
    hudRenderer_.label(L"EXIT",twinPoint({3.8f,3.1f,7.7f}),{.65f,0,0},{0,.16f,0},{.8f,1,.86f});
    const float passageBlend=inPassage?officePassage::darknessProgress(localEye):0.f;
    OfficeCorridor::shadeAmbient(hudRenderer_,(OfficeCorridor::stairDarkness-corridor_.stairAmbientBoost())*passageBlend);
    if(passageVisible && (corridor_.holdingLamp() || corridor_.holdingMoon())) {
        const auto lightVP=stairVP*glm::inverse(officeStairSpace::model());
        if(corridor_.holdingLamp()) corridor_.drawCarriedLamp(lightVP,renderer_,localEye,direction);
        else corridor_.drawMoonAndLight(lightVP,hudRenderer_,localEye,direction);
    }
    corridor_.limitSight(stairVP,localEye,passageBlend);
    if(width>0 && height>0 && !(phase_==Phase::ExitReady && inPassage)) {
        const auto label=interactionLabel(eye,direction);
        interactionHud::draw(hudRenderer_,width,height,label);
    }
}
inline glm::vec3 OfficeRoom::resolveMovement(const glm::vec3& previous,const glm::vec3& desired,bool* grounded) {
    if(phase_==Phase::Corridor) {
        const auto p=corridor_.resolve(previous-stairOrigin_,desired-stairOrigin_,grounded);
        escaped_=corridor_.finished();
        if(corridor_.inOfficePassage(p) && p.x<officePassage::seamX) {
            phase_=Phase::ExitReady;
        }
        return p+stairOrigin_;
    }
    if(arriving) {
        auto p=desired;
        p.z=std::min(p.z,12.45f);
        p.x=std::clamp(p.x,-1.12f,1.12f);
        p.y=std::max(p.y,eyeHeight);
        *grounded=p.y<=eyeHeight;
        if(p.z<=spawnEye.z) arriving=false;
        return p;
    }
    if(restorePending_) { restorePending_=false; *grounded=true; return actionStartEye_; }
    if(usingWorkProp()) { *grounded=true; return actionStartEye_; }
    if(inspectingWindow()) { *grounded=true; return windowView(previous,actionStartDirection_).eye; }
    auto colliders=solids_;
    colliders.push_back({{2.7f,0,7.9f},{4.9f,2.8f,8.1f}});
    if(connected()) {
        for(const auto& b:solids_) colliders.push_back(twinSolid(b));
        if(phase_!=Phase::ExitReady) {
            const float lift=exitLift();
            colliders.push_back(twinSolid({{2.7f,lift,7.9f},{4.9f,2.8f+lift,8.1f}}));
        }
    }
    if(exitOpenOrMoving()) {
        for(const auto& w:officePassage::walls)
            colliders.push_back({stairOrigin_+glm::vec3(w.x0,0,w.z0),stairOrigin_+glm::vec3(w.x1,officePassage::height,w.z1)});
        for(const auto& r:officePassage::floor)
            colliders.push_back({stairOrigin_+glm::vec3(r.x0,officePassage::height,r.z0),
                                 stairOrigin_+glm::vec3(r.x1,officePassage::height+.14f,r.z1)});
    }
    auto windowWall=[&](Bounds b) {
        colliders.push_back(b);
        if(connected()) colliders.push_back(twinSolid(b));
    };
    if(!connected()) windowWall({{-6,0,-1.1f},{6,3.8f,-.9f}});
    else {
        windowWall({{-6,0,-1.1f},{-1.3f,3.8f,-.9f}});
        windowWall({{1.3f,0,-1.1f},{6,3.8f,-.9f}});
        for(float x:{-1.3f,1.3f})
            colliders.push_back({{x-.04f,0,-twinDistance()},{x+.04f,1,-1}});
    }
    const int steps=std::max(1,int(std::ceil(glm::length(desired-previous)/.07f)));
    const auto delta=(desired-previous)/float(steps);
    auto position=previous;
    for(int step=0;step<steps;++step) {
        for(int axis:{0,2}) {
            auto next=position; next[axis]+=delta[axis];
            for(const auto& b:colliders) {
                if(!overlap(next,b)) continue;
                if(delta[axis]>0) next[axis]=std::min(next[axis],b.min[axis]-radius);
                if(delta[axis]<0) next[axis]=std::max(next[axis],b.max[axis]+radius);
            }
            position=next;
        }
        const float floor=floorAt(position);
        float y=position.y+delta.y;
        if(delta.y<=0 && position.y-eyeHeight>=floor-.01f && y-eyeHeight<=floor) y=floor+eyeHeight;
        for(const auto& b:colliders) {
            if(!overlapXZ(position,b)) continue;
            if(delta.y<=0 && position.y-eyeHeight>=b.max.y-.001f && y-eyeHeight<=b.max.y)
                y=std::max(y,b.max.y+eyeHeight);
            if(delta.y>0 && position.y+.13f<=b.min.y && y+.13f>b.min.y)
                y=std::min(y,b.min.y-.13f);
        }
        position.y=y;
    }
    *grounded=delta.y<=0 && std::abs(position.y-eyeHeight-floorAt(position))<.01f;
    for(const auto& b:colliders)
        if(delta.y<=0 && overlapXZ(position,b) && std::abs(position.y-eyeHeight-b.max.y)<.01f) *grounded=true;

    if(position.y<-7) {
        position=connected() && previous.z<-twinDistance()?twinPoint({0,eyeHeight,0}):spawnEye;
        *grounded=true;
    }
    if(phase_==Phase::ExitReady) {
        const auto local=position-stairOrigin_;
        if(corridor_.inOfficePassage(local) && local.x>=officePassage::seamX) {
            phase_=Phase::Corridor;
        }
    }
    return position;
}
