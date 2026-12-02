#include "OfficeStairDecor.h"
#include "OfficeTrafficDraw.h"
#include "OfficeRoadDraw.h"
#include "OfficeStairBuilding.h"
inline void OfficeCorridor::shadeAmbient(school::Renderer& hud,float darkness) {
    if(darkness<=0.f) return;
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT,viewport);
    officeCar::shadeScene(hud,darkness,viewport[2],viewport[3]);
}
inline bool OfficeCorridor::limitSight(const glm::mat4& vp,glm::vec3 eye,float amount) const {
    if(amount<=0.f) return false;
    if(!portableLight_) portableLight_=std::make_shared<OfficePortableLight>();
    return portableLight_->limitVisibility(vp,eye,amount,stairSightScale());
}
inline void OfficeCorridor::draw(const glm::mat4& inputVP,glm::vec3 eye,glm::vec3 direction,
                                 const BoxRenderer& renderer,school::Renderer& hud,float,int width,int height) const {
    if(!busy() && exitAngle_>75.f && officeOverlook::contains(eye.x,eye.z) && eye.z<officeOverlook::guardEntryFront+.65f &&
       eye.x>officeStairSpace::passageLeft) {
        const float floor=floorAt(eye);
        if(!guardFeeds_ || guardFeedFloor_!=floor) {
            guardFeeds_=std::make_shared<officeGuard::MonitorFeeds>();
            guardFeedFloor_=floor;
        }
        guardFeeds_->update(guardClock_,[&](int index) { drawGuardFeed(index,floor,renderer,hud); });
    }
    drawScene(inputVP,eye,direction,renderer,hud,width,height,false);
}
inline void OfficeCorridor::drawGuardFeed(int index,float floor,const BoxRenderer& renderer,school::Renderer& hud) const {
    const float aspect=float(officeGuard::feedWidth)/officeGuard::feedHeight;
    if(index<officeGuard::columns) {
        const std::array<glm::vec3,officeGuard::columns> eyes{{
            officeShowcase::observation,officeShowcase::observation,
            officeShowcase::observation+glm::vec3(-10,0,0),
            officeShowcase::observation+glm::vec3(12,-1.15f,5)
        }};
        const auto eye=eyes[index],target=officeShowcase::focus;
        const float angle=index==0 || index==3?61.f:49.f;
        const auto vp=glm::perspective(glm::radians(angle),aspect,.06f,190.f)*
                      glm::lookAt(eye,target,{0,1,0});
        const officeShowcase::BalconyView balcony{door_,holdingLamp_,glm::clamp(stairAmbientBoost()*4.f,0.f,1.f)};
        officeShowcase::draw(vp,eye,renderer,hud,index==0?nullptr:&balcony);
        return;
    }
    const float stairBase=moonState_==MoonState::Rolling?-std::floor(moonS_/routeLength)*loopDrop:floor+flightDrop;
    auto stairPoint=[&](float station,float lateral,float extraHeight=0) {
        return point(station,lateral)+glm::vec3(0,stairBase+extraHeight,0);
    };
    const float exitX=officeStairSpace::exitX;
    const std::array<glm::vec3,officeGuard::channels-officeGuard::columns> eyes{{
        stairPoint(10.f,-1.4f,.48f),stairPoint(45.f,-1.2f,.6f),stairPoint(32.f,-1.25f,.75f),stairPoint(4.1f,1.25f,.68f),
        {exitX+.55f,floor+2.55f,-34.25f},{exitX+.7f,floor+2.58f,-40.4f},
        {exitX-.55f,floor+2.58f,-38.24f},{-.7f,floor+2.65f,-43.75f}
    }};
    const std::array<glm::vec3,officeGuard::channels-officeGuard::columns> targets{{
        stairPoint(22.f,.3f,-.42f),stairPoint(58.f,.45f,-.5f),stairPoint(38.5f,0,-.65f),stairPoint(8.8f,-.6f,-.66f),
        {exitX,floor+1.46f,panelZ},{exitX,floor+1.5f,panelZ},
        {exitX,floor+1.56f,officeOverlook::guardEntryZ},{-5.4f,floor+1.5f,-41.9f}
    }};
    const auto eye=eyes[index-officeGuard::columns],direction=glm::normalize(targets[index-officeGuard::columns]-eye);
    const auto vp=glm::perspective(glm::radians(57.f),aspect,.06f,110.f)*glm::lookAt(eye,eye+direction,{0,1,0});
    drawScene(vp,eye,direction,renderer,hud,0,0,true);
}
inline void OfficeCorridor::drawScene(const glm::mat4& inputVP,glm::vec3 eye,glm::vec3 direction,
                                     const BoxRenderer& renderer,school::Renderer& hud,int width,int height,bool securityCamera) const {
    const auto projection=inputVP*glm::inverse(glm::lookAt(eye,eye+direction,glm::vec3(0,1,0)));
    const auto bayOffset=officeStairSpace::galleryOffset(levelBase(eye)-flightDrop);
    const auto worldEye=busy()?carEye():eye+bayOffset;
    const auto rideProjection=carTime_>=officeCar::sceneAt?officeCar::driverProjection(projection):projection;
    const auto worldVP=busy()?rideProjection*glm::lookAt(worldEye,worldEye+carDirection(),glm::vec3(0,1,0)):
        glm::translate(inputVP,-bayOffset);
    const auto vp=busy()?glm::translate(worldVP,bayOffset):inputVP;
    glClearColor(.075f,.095f,.1f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    if(roads_.started) {officeRoadDraw::draw(projection,roads_,renderer,hud,width,height);return;}
    if(busy() && carTime_>=officeCar::cityAt) { officeTrafficDraw::draw(projection,carTime_,traffic_,renderer,hud,width,height);return; }
    if(busy() && carTime_>=officeCar::sceneAt) {
        // The exterior is a deliberate cinematic set, independent of the
        // repeated gameplay storey, its projective transform and puzzle props.
        officeShowcase::draw(worldVP,worldEye,renderer,hud);
        officeCar::drawRoad(worldVP,worldEye,renderer,hud,carTime_);
        officeCar::drawCar(worldVP,worldEye,carTime_,renderer,hud,nullptr,0,1);
        officeCar::drawFade(hud,carTime_,width,height);
        return;
    }
    struct Face { glm::vec3 a,b,c,d,color; };
    std::vector<Face> faces;
    const int current=int(std::floor(station(eye)/routeLength));
    const bool inGallery=eye.z<panelZ && officeOverlook::contains(eye.x,eye.z);
    const bool balconyOpen=exitAngle_>0 && eye.z<panelZ+10.f && (!securityCamera || inGallery);
    const float balconyFloor=levelBase(eye)-flightDrop;
    if(balconyOpen && !officeOverlook::inGuardRoom(eye) &&
       school::Renderer::visible(vp,{-1.6f,balconyFloor+3.f,-49.f},{12.2f,3.6f,.55f}))
        officeShowcase::drawExteriorShell(vp*officeOverlook::exteriorModel(balconyFloor),renderer,true);
    officeStairBuilding::drawStairwell(vp,eye,-current*loopDrop,loopDrop,hud,balconyOpen,balconyFloor);
    const float miter=halfWidth*1.7320508f;
    for(int level=current-1;level<=current+1;++level) {
        const float base=-level*loopDrop;
        for(int i=0;i<3;++i) {
            const auto m=frame(i);const float y=base-i*flightDrop;
            renderer.begin(vp*m);
            auto box=[&](float u,float h,float t,glm::vec3 size,glm::vec3 color) {
                renderer.drawBox({u,h,-t},size,color);
            };
            auto face=[&](glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 d,glm::vec3 color) {
                faces.push_back({glm::vec3(m*glm::vec4(a,1)),glm::vec3(m*glm::vec4(b,1)),
                                 glm::vec3(m*glm::vec4(c,1)),glm::vec3(m*glm::vec4(d,1)),color});
            };
            auto wall=[&](float u,float from,float to,float low,float high,float startY,float endY,glm::vec3 color) {
                face({u,startY+low,-from},{u,endY+low,-to},{u,endY+high,-to},{u,startY+high,-from},color);
            };
            auto fullWall=[&](float u,float from,float to,float first,float last) {
                wall(u,from,to,0,.9f,first,last,{.26f,.36f,.36f});
                wall(u,from,to,.9f,3.5f,first,last,{.64f,.67f,.63f});
            };
            const glm::vec2 start[]{{-halfWidth,miter},{halfWidth,-miter},{halfWidth,-10},{-halfWidth,-10}};
            const glm::vec2 end[]{{-halfWidth,-30},{halfWidth,-30},{halfWidth,-edgeLength+miter},{-halfWidth,-edgeLength-miter}};
            const glm::vec2 flight[]{{-halfWidth,-10},{halfWidth,-10},{halfWidth,-30},{-halfWidth,-30}};
            auto plate=[&](const glm::vec2 (&outline)[4],float near,float far,float thickness,glm::vec3 color) {
                const glm::vec3 upper[]{{outline[0].x,near,outline[0].y},{outline[1].x,near,outline[1].y},
                    {outline[2].x,far,outline[2].y},{outline[3].x,far,outline[3].y}};
                const glm::vec3 down{0,-thickness,0};
                face(upper[0],upper[1],upper[2],upper[3],color);
                face(upper[3]+down,upper[2]+down,upper[1]+down,upper[0]+down,color);
                // Only the long edges are exposed; the ends mate with the next section.
                for(int edge:{1,3}) {
                    const auto a=upper[edge],b=upper[(edge+1)%4];
                    face(a,a+down,b+down,b,color);
                }
            };
            const float lower=y-flightDrop;
            const glm::vec3 landingColor{.49f,.51f,.47f},ceilingColor{.59f,.62f,.59f};
            plate(start,y,y,.26f,landingColor);
            plate(end,lower,lower,.26f,landingColor);
            // The visible riser joins the upper landing to the first tread.
            face({-halfWidth,y,-10},{halfWidth,y,-10},{halfWidth,y-riser,-10},{-halfWidth,y-riser,-10},landingColor);
            plate(start,y+3.66f,y+3.66f,.16f,ceilingColor);
            plate(flight,y+3.66f,lower+3.66f,.16f,ceilingColor);
            plate(end,lower+3.66f,lower+3.66f,.16f,ceilingColor);
            static const auto stairMesh=quadmesh::stairs({0,-riser,-10},{0,-flightDrop,-30},halfWidth*2,halfWidth*2,.26f,.26f,40);
            const auto stairModel=glm::translate(m,{0,y,0});
            hud.begin(vp*stairModel,glm::vec3(glm::inverse(stairModel)*glm::vec4(eye,1)));
            stairMesh.draw(hud,{.53f,.55f,.5f});
            for(int step=0;step<40;++step) {
                const float t=10+(step+.5f)*tread,top=-(step+1)*riser;
                hud.quad({0,top+.003f,-t-tread*.5f+.035f},{halfWidth,0,0},{0,0,-.035f},{.77f,.68f,.35f});
            }
            hud.flush();
            renderer.begin(vp*m);
            // The outside wall follows the flight; opaque landing walls conceal the repeating storeys.
            if(i==0) {
                if(officeEntrance_ && level==0) {
                    fullWall(-halfWidth,-miter,-officePassage::landingMaxZ,y,y);
                    wall(-halfWidth,-officePassage::landingMaxZ,-officePassage::landingMinZ,
                         officePassage::height,3.5f,y,y,{.64f,.67f,.63f});
                    fullWall(-halfWidth,-officePassage::landingMinZ,4.9f,y,y);
                } else fullWall(-halfWidth,-miter,4.9f,y,y);
                fullWall(-halfWidth,7.1f,10,y,y);
                wall(-halfWidth,4.9f,7.1f,2.6f,3.5f,y,y,{.64f,.67f,.63f});
            } else if(i==1) {
                fullWall(-halfWidth,-miter,-2.8867513f,y,y);fullWall(-halfWidth,.1154701f,10,y,y);
                wall(-halfWidth,-2.8867513f,.1154701f,2.65f,3.5f,y,y,{.64f,.67f,.63f});
            } else fullWall(-halfWidth,-miter,10,y,y);
            wall(-halfWidth,10,30,.9f,3.5f,y,y-flightDrop,{.64f,.67f,.63f});
            // Close the wedge above each tread while keeping the green band sloped.
            for(int step=0;step<40;++step) {
                const float t=10+step*tread;
                const float top=y-(step+1)*riser;
                face({-halfWidth,top,-t},{-halfWidth,top,-(t+tread)},
                     {-halfWidth,top+.9f,-(t+tread)},{-halfWidth,top+riser+.9f,-t},
                     {.26f,.36f,.36f});
            }
            fullWall(-halfWidth,30,edgeLength+miter,y-flightDrop,y-flightDrop);
            fullWall(halfWidth,miter,10,y,y);
            fullWall(halfWidth,30,edgeLength-miter,y-flightDrop,y-flightDrop);
            for(float t=10;t<=30;t+=2) {
                const float ground=y-(t-10)*(riser/tread);
                box(2.28f,ground+.57f,t,{.09f,1.14f,.09f},{.17f,.27f,.28f});
            }
            for(float h:{.55f,1.15f}) {
                const auto rail=glm::rotate(glm::translate(m,{2.28f,y-flightDrop*.5f+h,-20}),
                                            -std::atan(riser/tread),glm::vec3(1,0,0));
                renderer.begin(vp*rail);
                renderer.drawBox({0,0,0},{.1f,.1f,std::sqrt(400.f+flightDrop*flightDrop)},{.19f,.3f,.3f});

            }
            renderer.begin(vp*m);
            for(float t:{8.f,16.f,24.f,32.f}) {
                const float ground=y-glm::clamp(t-10.f,0.f,20.f)*(riser/tread);
                if(i==0 && t==lampStation) {
                    const auto lamp=ceilingLamp({0,base+eyeHeight,-6});
                    renderer.begin(vp);
                    renderer.drawBox(lamp+glm::vec3(0,.21f,0),{.31f,.1f,.22f},{.27f,.3f,.27f});
                    if(!holdingLamp_ && !floorLamp_) {
                        renderer.drawBox(lamp+glm::vec3(0,.12f,0),{.14f,.15f,.13f},{.25f,.29f,.26f});
                        const auto mount=glm::inverse(glm::lookAt(lamp,lamp+glm::vec3(0,-1,0),glm::vec3(0,0,-1)));
                        drawWorkLamp(renderer,vp,mount);
                    }
                    renderer.begin(vp*m);
                } else {
                    box(0,ground+3.28f,t,{.8f,.12f,1.4f},{.25f,.29f,.28f});
                    box(0,ground+3.2f,t,{.65f,.025f,1.25f},{.34f,.36f,.3f});
                }
            }
            box(0,y+2.93f,8.5f,{2.2f,.4f,.08f},{.16f,.29f,.27f});
            if(i==0) {
                box(2.31f,y+2,6,{.08f,1.6f,2},{.16f,.29f,.27f});
                box(1.4f,y+.98f,6.5f,{1.6f,.12f,5.6f},{.32f,.39f,.38f});
                box(.64f,y+.46f,6.5f,{.12f,.92f,5.6f},{.3f,.37f,.36f});
                for(int paper=0;paper<4;++paper)
                    box(1.7f-paper*.08f,y+1.052f+paper*.009f,7.5f+paper*.15f,{.45f,.015f,.62f},{.86f,.84f,.71f});
            }
            officeStairDecor::draw(vp,m,y,i,renderer);
        }
        // Facility room attached to the repeating 3F landing, with a manually opened door.
        renderer.begin(vp);
        auto box=[&](float x,float y,float s,glm::vec3 size,glm::vec3 color) {
            renderer.drawBox({-x,base+y,-(s-12)},size,color);
        };
        auto windowSide=[&](glm::vec2 a,glm::vec2 b) {
            const auto center=(a+b)*.5f;
            box(center.x,1.75f,center.y,{.16f,3.5f,std::abs(a.y-b.y)},{.64f,.67f,.63f});
        };
        // The reusable detail layout is mirrored by box/wall. Door transform is built directly.
        box(5.4f,-.11f,18,{6,.22f,7},{.49f,.48f,.42f});
        box(5.4f,3.6f,18,{6,.2f,7},{.65f,.67f,.63f});
        windowSide({8.4f,14.5f},{8.4f,15.9f});windowSide({8.4f,20.1f},{8.4f,21.5f});
        box(8.4f,.675f,18,{.16f,1.35f,4.2f},{.64f,.67f,.63f});
        box(8.4f,3.325f,18,{.16f,.35f,4.2f},{.64f,.67f,.63f});
        for(float h:{1.35f,3.15f}) box(8.3f,h,18,{.25f,.08f,4.35f},{.16f,.24f,.29f});
        for(float t:{15.9f,20.1f}) box(8.3f,2.25f,t,{.25f,1.8f,.08f},{.16f,.24f,.29f});
        // The corridor owns the surface at x=-2.4 on both sides of the facility door.
        hud.begin(vp,eye);
        for(float z:{-2.5f,-9.5f})
            quadmesh::boxWithoutPositiveXFace(hud,{-5.4f,base+1.75f,z},{6,3.5f,.16f},{.64f,.67f,.63f});
        hud.flush();
        renderer.begin(vp);
        box(5.5f,3.46f,18,{1.1f,.08f,.4f},{.75f,.72f,.59f});
        const auto doorModel=glm::rotate(glm::translate(glm::mat4(1),glm::vec3(-2.4f,base,-4.9f)),
                                         door_*glm::half_pi<float>(),glm::vec3(0,1,0));
        renderer.begin(vp*doorModel);
        renderer.drawBox({0,1.3f,-1.1f},{.1f,2.6f,2.2f},{.27f,.4f,.37f});
        renderer.drawBox({.06f,1.9f,-1.1f},{.025f,.6f,1.2f},{.52f,.61f,.59f});
        renderer.drawBox({.13f,1.1f,-1.8f},{.18f,.07f,.25f},{.8f,.73f,.5f});
        renderer.begin(vp);
        for(float s:{16.84f,19.16f}) box(2.29f,1.34f,s,{.22f,2.68f,.14f},{.2f,.28f,.27f});
        box(2.29f,2.65f,18,{.22f,.15f,2.45f},{.2f,.28f,.27f});
        box(2.27f,2.91f,18,{.05f,.3f,1.65f},{.16f,.26f,.25f});
        box(7.2f,.8f,18,{1.6f,.14f,3.2f},{.61f,.47f,.29f});
        for(float x:{6.6f,7.8f}) for(float s:{16.6f,19.4f}) box(x,.38f,s,{.12f,.76f,.12f},{.25f,.29f,.28f});
        box(5.4f,.8f,20.8f,{2.2f,1.6f,.7f},{.34f,.43f,.4f});

    }
    // Supports belong to the same repeated, walkable flights.
    renderer.begin(vp);
    for(int level=current-1;level<=current+1;++level) {
        const float base=-level*loopDrop;
        for(const auto& p:std::array<glm::vec2,3>{{{-2.7f,-2},{-2.7f,-36.f},{33.8f,-18}}}) {
            renderer.drawBox({p.x,base-loopDrop*.5f,p.y},{.18f,loopDrop,.18f},{.22f,.29f,.28f});
        }
        // Mount the room-side floor marker on solid wall beside the doorway.
        // At z=-6 its back occupied the entire open entrance.
        renderer.drawBox({-2.45f,base+1.95f,-3.65f},{.08f,.95f,1.6f},{.16f,.29f,.27f});
    }
    renderer.begin(vp);
    renderer.drawBox({-100,levelBase(eye)+5,-6},{.2f,50,100},{.025f,.04f,.09f});
    for(int star=0;star<35;++star) {
        const float y=levelBase(eye)+float((star*17)%40)-10,z=float((star*23)%80)-46;
        renderer.drawBox({-99,y,z},{.12f,.12f,.12f},{.7f,.76f,.85f});
    }
    hud.begin(vp,eye);
    for(const auto& f:faces) {
        const glm::vec3 corners[]{f.a,f.b,f.c,f.d};
        const auto onStairSide=[](glm::vec3 p) {return p.z>=panelZ;};
        if(std::all_of(std::begin(corners),std::end(corners),onStairSide)) {
            quadmesh::face(hud,f.a,f.b,f.c,f.d,f.color);
            continue;
        }
        // The outside stair slab ends at the exit wall. The vestibule owns
        // the surfaces on the other side of that plane.
        std::array<glm::vec3,6> clipped;
        size_t count=0;
        auto previous=corners[3];
        for(auto corner:corners) {
            if(onStairSide(previous)!=onStairSide(corner)) {
                const float t=(panelZ-previous.z)/(corner.z-previous.z);
                clipped[count++]=glm::mix(previous,corner,t);
            }
            if(onStairSide(corner)) clipped[count++]=corner;
            previous=corner;
        }
        for(size_t i=1;i+1<count;++i) hud.triangle(clipped[0],clipped[i],clipped[i+1],f.color);
    }
    hud.flush();
    if(floorLamp_ && school::Renderer::visible(vp,*floorLamp_,{.23f,.23f,.15f}))
        drawWorkLamp(renderer,vp,glm::translate(glm::mat4(1),*floorLamp_));
    if(officeEntrance_ && std::abs(current)<=1) officePassage::draw(hud,vp,eye);
    for(int level=current-1;level<=current+1;++level) drawExit(vp,eye,renderer,hud,level);
    if(exitAngle_>0.f && eye.z<panelZ+3.f) {
        officeGuard::drawRoom(vp,eye,balconyFloor,hud);
        if(!securityCamera && guardFeeds_ && guardFeedFloor_==balconyFloor)
            guardFeeds_->draw(vp,balconyFloor);
    }
    if(inGallery || exitAngle_>75)
        officeCar::drawCar(worldVP,worldEye,std::max(0.f,carTime_),renderer,hud);
    hud.begin(vp,eye);
    for(int level=current-1;level<=current+1;++level) {
        const float base=-level*loopDrop;
        for(int i=0;i<3;++i) {
            const auto at=vertex(i)+forward(i)*8.44f+glm::vec3(0,base-i*flightDrop+2.93f,0);
            if(glm::distance(at,eye)<50) hud.label(L"하행 · 계속 내려가기",at,right(i)*.96f,{0,.14f,0});
        }
        hud.label(L"3F",{-2.50f,base+1.95f,-3.65f},{0,0,.62f},{0,.32f,0});
        hud.label(L"3F",{2.25f,base+2.1f,-6},{0,0,.8f},{0,.48f,0});
        hud.label(L"시설관리실",{-2.23f,base+2.91f,-6},{0,0,-.72f},{0,.12f,0});
        if(inSideRoom(eye) && std::abs(eye.y-base-eyeHeight)<3)
            hud.label(L"점검 메모 · 계단 중간 작업등으로 비상구 표시 확인",
                      {-4.9f,base+1.89f,-9.46f},{.95f,0,0},{0,.07f,0});

    }
    if(securityCamera) {
        if(moonState_==MoonState::Rolling && !inMoonCover() &&
           glm::distance(eye,moonPosition_)<38.f) {
            const auto lightVP=vp*glm::inverse(officeStairSpace::model());
            hud.begin(lightVP,officeStairSpace::stair(eye));
            drawMoon(hud,eye,direction);
        }
        return;
    }
    if(!busy()) {
        const float passageBlend=inOfficePassage(eye)?officePassage::darknessProgress(eye):1.f;
        const float facilityBlend=inSideRoom(eye)?glm::smoothstep(0.f,1.2f,-2.4f-eye.x):0.f;
        const float galleryBlend=inGallery?glm::smoothstep(0.f,2.f,officeStairSpace::exitZ-eye.z):0.f;
        const float ambientLift=stairAmbientBoost()*(1.f-facilityBlend);
        const float darkness=((stairDarkness-ambientLift)*passageBlend-(stairDarkness-.61f)*facilityBlend)*(1.f-galleryBlend);
        shadeAmbient(hud,darkness);

        const auto lightVP=vp*glm::inverse(officeStairSpace::model());
        const bool trackMoon=moonState_==MoonState::Rolling && !inGallery && !inMoonCover();
        if(!trackMoon) drawMoonAndLight(lightVP,hud,eye,direction);
        drawCarriedLamp(lightVP,renderer,eye,direction);

        const float exitBlend=exitAngle_>75.f?glm::smoothstep(.25f,1.5f,eye.z-panelZ):1.f;
        const float visibility=passageBlend*(1.f-facilityBlend)*exitBlend;
        const bool capturedDepth=!inGallery && limitSight(vp,eye,visibility);
        if(trackMoon) {
            // A short pool of light travels around the moon, including beyond the near-field fade.
            drawMoonAndLight(lightVP,hud,eye,direction,false,capturedDepth);
            const float distance=glm::distance(eye,moonPosition_);
            const float brightness=glm::mix(1.f,.23f,glm::smoothstep(10.f,28.f,distance));
            hud.begin(lightVP,officeStairSpace::stair(eye));
            drawMoon(hud,eye,direction,brightness);
        }
        if(!inGallery && exitReveal_>=1.f) {
            const auto target=exitTarget(eye);
            const float signStrength=1.f-glm::smoothstep(4.f,7.f,glm::distance(eye,target));
            if(signStrength>0.f) {
                hud.begin(vp,eye);
                hud.label(L"EXIT",target+glm::vec3(0,1.01f,.038f),{.24f,0,0},{0,.074f,0},
                          glm::vec3(.78f,.9f,.58f)*signStrength);
            }
        }
    }
    if(busy()) officeCar::drawFade(hud,carTime_,width,height);
    if(width>0 && height>0 && !busy()) {
        hud.overlay(width,height);
        const float scale=std::min(width/1280.f,height/800.f);
        const auto text=label(eye,direction);
        const float w=hud.textWidth(text,21*scale)+28*scale;
        hud.panel((width-w)*.5f,height-68*scale,w,32*scale,{.12f,.2f,.19f});
        hud.text(text,(width-w)*.5f+14*scale,height-63*scale,21*scale);

        glEnable(GL_DEPTH_TEST);
    }
}
