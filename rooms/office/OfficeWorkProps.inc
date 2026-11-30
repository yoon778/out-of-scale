inline void OfficeRoom::beginWorkGesture(Target target,glm::vec3 eye,glm::vec3 direction) {
    gestureDuration_=(target.action==Action::Board && finishedCards_==0)?3.2f:2.f;
    cooldown_=gestureDuration_;
    actionStartEye_=eye; actionStartDirection_=direction;
    const auto focus=target.position+glm::vec3(0,target.action==Action::Calendar?.16f:0.f,0);
    const auto offset=focus-eye;
    const float distance=glm::length(offset);
    const float framing=(target.action==Action::Calendar || target.action==Action::Board)?1.20f:.90f;
    auto travel=offset*(std::max(0.f,distance-framing)/std::max(distance,.001f));
    if(target.action==Action::Shredder) travel.y+=.26f;
    float lean=glm::length(travel);
    const auto towards=lean>.001f?travel/lean:direction;
    for(const auto& solid:solids_) {
        const auto hit=perspective::rayBoxDistance(eye,towards,(solid.min+solid.max)*.5f,
            (solid.max-solid.min)*.5f+glm::vec3(.08f));
        if(hit) lean=std::min(lean,*hit);
    }
    workCloseEye_=eye+towards*lean;
    const auto aim=focus-workCloseEye_;
    workAim_=glm::dot(aim,aim)>.0001f?glm::normalize(aim):direction;
}

inline void OfficeRoom::drawWorkProps(const glm::mat4& vp,glm::vec3 eye) const {
    auto& r=hudRenderer_;
    r.begin(vp,eye);
    const float light=glm::mix(1.f,.64f,night_);
    const glm::vec3 paper=glm::vec3(.97f,.94f,.83f)*light;
    const glm::vec3 ink=trim*light,red=glm::vec3(.72f,.19f,.13f)*light;
    const float gesture=gestureTime();
    // The hand reaches the object before its moving part starts.
    auto progress=[&](Action action) {
        return activeProp_==action?glm::clamp((gesture-.30f)/.44f,0.f,1.f):1.f;
    };
    glm::vec3 contact{};

    // Lift the stamp from its pad, press the signature box, then return it.
    const float stamp=progress(Action::Stamp);
    const auto form=stampPosition+glm::vec3(.09f,.01f,0);
    const auto pad=stampPosition+glm::vec3(-.20f,.01f,0);
    r.box(form,{.32f,.012f,.43f},paper);
    for(int i=0;i<3;++i)
        r.box(form+glm::vec3(-.02f,.009f,-.14f+i*.035f),{.22f,.003f,.009f},ink);
    r.box(pad,{.16f,.025f,.17f},ink);
    const auto seal=form+glm::vec3(.04f,.012f,.09f);
    if(stamped_ && stamp>=.48f) r.label(L"승인",seal,{.064f,0,0},{0,0,-.031f},red);
    const float across=glm::smoothstep(.10f,.34f,stamp)-glm::smoothstep(.66f,.90f,stamp);
    const float lift=glm::smoothstep(0.f,.14f,stamp)-glm::smoothstep(.34f,.48f,stamp)
                    +glm::smoothstep(.54f,.68f,stamp)-glm::smoothstep(.88f,1.f,stamp);
    const auto foot=glm::mix(pad+glm::vec3(0,.015f,0),seal,across)+glm::vec3(0,.15f*lift,0);
    r.box(foot+glm::vec3(0,.016f,0),{.14f,.032f,.085f},ink);
    r.box(foot+glm::vec3(0,.07f,0),{.046f,.085f,.046f},red);
    r.box(foot+glm::vec3(0,.123f,0),{.10f,.04f,.065f},red);
    if(activeProp_==Action::Stamp) contact=foot+glm::vec3(.035f,.115f,.007f);

    // The sheet disappears into the slot while strips emerge behind the bin window.
    const auto slot=shredderSlot;
    r.box(slot,{.70f,.05f,.54f},glm::vec3(.61f,.66f,.63f)*light);
    r.box(slot+glm::vec3(0,.028f,0),{.050f,.012f,.43f},ink);
    r.box(slot+glm::vec3(.23f,.03f,.17f),{.061f,.012f,.061f},glm::vec3(.27f,.70f,.46f)*light);
    const float feed=shredded_?glm::smoothstep(.04f,.87f,progress(Action::Shredder)):0.f;
    if(activeProp_==Action::Shredder) {
        // Let the rollers take the last few centimetres. Fingers stay above the slot.
        contact=slot+glm::vec3(.015f,.034f+std::max(.075f,.36f*(1.f-feed)),.115f);
    }
    if(feed<1.f) {
        const float exposed=.36f*(1.f-feed);
        r.box(slot+glm::vec3(0,.034f+exposed*.5f,0),{.012f,exposed,.34f},paper);
        for(int line=0;line<3;++line) {
            const float y=exposed-.06f-line*.047f;
            if(y>.01f) r.box(slot+glm::vec3(.008f,.034f+y,0),{.003f,.010f,.23f},ink);
        }
    }
    r.box(slot+glm::vec3(.345f,-.32f,0),{.014f,.30f,.39f},glm::vec3(.30f,.40f,.40f)*light);
    for(int i=0;i<7 && feed>0.f;++i) {
        const float length=(.18f+.025f*(i%3))*feed;
        r.box(slot+glm::vec3(.355f,-.18f-length*.5f,(i-3)*.044f),{.008f,length,.026f},paper);
    }

    // A tear-off calendar exposes the new date underneath the turning sheet.
    const auto cal=calendarPosition;
    r.box(cal,{.82f,.92f,.06f},ink);
    r.box(cal+glm::vec3(0,.35f,-.045f),{.76f,.16f,.04f},red);
    const auto hinge=cal+glm::vec3(0,.25f,-.057f);
    auto page=[&](int day,glm::vec3 top,glm::vec3 up,float halfHeight) {
        const auto center=top-up*halfHeight;
        const glm::vec3 right{-.355f,0,0};
        r.quad(center,right,up*halfHeight,paper);
        r.label(std::to_wstring(day),center+glm::normalize(glm::cross(right,up))*.004f,
                right*(day<10?.29f:.51f),up*halfHeight*.68f,ink);
    };
    page(calendarDay_,hinge,{0,1,0},.30f);
    const float turn=glm::smoothstep(0.f,.82f,progress(Action::Calendar));
    const float angle=turn*glm::pi<float>();
    const glm::vec3 pageUp{0,std::cos(angle),std::sin(angle)};
    const float halfPage=.30f*(1.f-glm::smoothstep(.5f,1.f,turn));
    const auto sheetTop=hinge-glm::vec3(0,0,.012f);
    if(turn<.995f) {
        page(calendarDay_==1?31:calendarDay_-1,sheetTop,pageUp,halfPage);
    }
    if(activeProp_==Action::Calendar) contact=sheetTop-pageUp*(halfPage*1.86f)+glm::vec3(-.29f,0,-.012f);

    // Move one magnetic task card at a time. A fresh batch refills the left column.
    const auto board=boardPosition;
    r.box(board,{.045f,1.12f,1.85f},ink);
    r.box(board-glm::vec3(.026f,0,0),{.016f,1.04f,1.77f},paper);
    r.box(board-glm::vec3(.041f,0,0),{.01f,.91f,.014f},ink);
    const glm::vec3 right{0,0,.24f},up{0,.075f,0};
    r.label(L"할 일",board+glm::vec3(-.05f,.36f,-.43f),right,up,ink);
    r.label(L"완료",board+glm::vec3(-.05f,.36f,.43f),right,up,ink);
    const wchar_t* tasks[]{L"견적",L"발주",L"검수"};
    const glm::vec3 colors[]{{.95f,.77f,.39f},{.52f,.78f,.72f},{.88f,.65f,.58f}};
    const float boardTime=progress(Action::Board);
    const int previous=(finishedCards_+3)%4;
    for(int i=0;i<3;++i) {
        const float cardTime=finishedCards_==0?glm::clamp(boardTime*3.f-i,0.f,1.f):boardTime;
        const float slide=glm::smoothstep(.03f,.65f,cardTime);
        const float column=glm::mix(float(i<previous),float(i<finishedCards_),slide);
        const auto card=board+glm::vec3(-.055f,.14f-i*.23f,glm::mix(-.43f,.43f,column));
        r.box(card,{.015f,.18f,.56f},colors[i]*light);
        r.label(tasks[i],card-glm::vec3(.012f,0,0),right*.67f,up*.72f,ink);
        const int movingCard=finishedCards_==0?std::min(2,int(boardTime*3.f)):finishedCards_-1;
        if(activeProp_==Action::Board && i==movingCard) {
            contact=card+glm::vec3(-.018f,-.045f,.18f);
            if(finishedCards_==0 && i<2)
                contact+=glm::vec3(0,-.23f,.86f)*glm::smoothstep(.65f,1.f,cardTime);
        }
    }
    if(usingWorkProp()) drawWorkHand(contact,light);
    r.flush();
}

inline void OfficeRoom::drawWorkHand(glm::vec3 contact,float light) const {
    const float t=gestureTime();
    const float reach=glm::smoothstep(.06f,.30f,t)*(1.f-glm::smoothstep(.74f,.95f,t));
    if(reach<=0.f) return;
    const auto view=windowView(actionStartEye_,actionStartDirection_);
    auto right=glm::cross(view.direction,glm::vec3(0,1,0));
    right=glm::length(right)>.001f?glm::normalize(right):glm::vec3(1,0,0);
    const auto up=glm::normalize(glm::cross(right,view.direction));
    const auto shoulder=view.eye+right*.22f-up*.40f-view.direction*.08f;
    const auto rest=shoulder+view.direction*.16f-up*.08f;
    const auto tip=glm::mix(rest,contact,reach)+up*(.18f*reach*(1.f-reach));
    // Angle the wrist across the view so the sleeve doesn't hide the grip.
    const float downward=activeProp_==Action::Shredder || activeProp_==Action::Stamp?.65f:.12f;
    const auto forward=glm::normalize(view.direction*.58f-right*.74f-up*downward);
    const auto side=glm::normalize(glm::cross(forward,up));
    const auto palmUp=glm::normalize(glm::cross(side,forward));
    const auto palm=tip-forward*.075f;
    const auto wrist=palm-forward*.080f;
    auto elbow=glm::mix(shoulder,wrist,.46f)+right*.13f-up*.04f;
    if(activeProp_==Action::Shredder)
        elbow.y=glm::mix(elbow.y,std::max(elbow.y,shredderSlot.y+.15f),reach);
    const glm::vec3 skin=glm::vec3(.70f,.49f,.35f)*light,sleeve=glm::vec3(.17f,.25f,.31f)*light;
    // Each segment has solid sides even when viewed along the forearm.
    auto segment=[&](glm::vec3 a,glm::vec3 b,float width,float depth,glm::vec3 color) {
        const auto d=b-a;
        if(glm::dot(d,d)<.000001f) return;
        const auto axis=glm::normalize(d);
        auto cross=glm::cross(axis,up);
        if(glm::dot(cross,cross)<.001f) cross=glm::cross(axis,right);
        const auto w=glm::normalize(cross)*(width*.5f);
        const auto h=glm::normalize(glm::cross(w,axis))*(depth*.5f);
        const auto c=(a+b)*.5f;
        auto& r=hudRenderer_;
        r.quad(c+h,w,d*.5f,color); r.quad(c-h,-w,d*.5f,color);
        r.quad(c+w,d*.5f,h,color); r.quad(c-w,-d*.5f,h,color);
        r.quad(a,w,h,color); r.quad(b,-w,h,color);
    };
    segment(shoulder,elbow,.105f,.095f,sleeve);
    segment(elbow,wrist,.086f,.078f,sleeve);
    segment(wrist,wrist+forward*.022f,.088f,.078f,glm::vec3(.78f,.79f,.75f)*light);
    segment(wrist+forward*.02f,palm,.083f,.043f,skin);
    for(int i=0;i<4;++i) {
        const auto knuckle=palm+side*((i-1.5f)*.020f);
        const auto bend=knuckle+forward*(.045f-i*.004f)+palmUp*.011f;
        segment(knuckle,bend,.018f,.019f,skin);
        segment(bend,bend+forward*.026f-palmUp*(.010f+.010f*reach),.016f,.016f,skin);
    }
    const auto thumbBase=palm-forward*.028f-side*.035f;
    segment(thumbBase,thumbBase+forward*.057f-side*.016f-palmUp*.018f,.025f,.022f,skin);
}
