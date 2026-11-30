#include "OfficeStairDecor.h"
#include "OfficeTrafficDraw.h"
#include "OfficeRoadDraw.h"
#include "OfficeStairBuilding.h"
inline void OfficeCorridor::draw(const glm::mat4& inputVP,glm::vec3 eye,glm::vec3 direction,
                                 const BoxRenderer& renderer,school::Renderer& hud,float,int width,int height) const {
    const auto projection=inputVP*glm::inverse(glm::lookAt(eye,eye+direction,glm::vec3(0,1,0)));
    const auto worldEye=busy()?carEye():officeStairSpace::point(eye);
    const auto worldVP=busy()?projection*glm::lookAt(worldEye,worldEye+carDirection(),glm::vec3(0,1,0)):
        officeStairSpace::worldViewProjection(inputVP,eye,direction);
    const auto vp=worldVP*officeStairSpace::model();
    glClearColor(.075f,.095f,.1f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);renderer.clearNightLighting();
    if(roads_.started) {officeRoadDraw::draw(projection,roads_,renderer,hud,width,height);return;}
    if(busy() && carTime_>=officeCar::cityAt) { officeTrafficDraw::draw(projection,carTime_,traffic_,renderer,hud,width,height);return; }
    if(busy() && carTime_>=officeCar::sceneAt) {
        // The exterior is a deliberate cinematic set, independent of the
        // repeated gameplay storey, its projective transform and puzzle props.
        officeShowcase::draw(worldVP,worldEye,renderer,hud);
        officeCar::drawRoad(worldVP,worldEye,renderer,hud,carTime_);
        officeCar::drawCar(worldVP,worldEye,carTime_,renderer,hud);
        officeCar::drawFade(hud,carTime_,width,height);
        return;
    }
    struct Face { glm::vec3 a,b,c,d,color; };
    std::vector<Face> faces;
    const int current=int(std::floor(station(eye)/routeLength));
    officeStairBuilding::Landings bearings;
    const glm::vec3 centre(10.3923f,0,-18);
    for(int level=0;level<3;++level) for(int corner=0;corner<3;++corner) {
        const auto outward=glm::normalize(vertex(corner)-centre);
        const auto landing=vertex(corner)+outward*4.55f+
            glm::vec3(0,-(current-1+level)*loopDrop-corner*flightDrop,0);
        bearings[level][corner]=officeStairSpace::stair(landing);
    }
    // The endless local stair interior owns its depth. The finite outer shell
    // is background there; after the cabinet it uses ordinary shared depth.
    // This keeps the shell roof from cutting through an ascending repeat.
    GLboolean shellDepth;glGetBooleanv(GL_DEPTH_WRITEMASK,&shellDepth);
    if(!officeStairSpace::inPassage(eye)) glDepthMask(GL_FALSE);
    officeStairBuilding::draw(worldVP,officeStairSpace::point(eye),levelBase(eye)-flightDrop,bearings,renderer,hud);
    officeCar::drawRoad(worldVP,worldEye,renderer,hud,std::max(0.f,carTime_));
    glDepthMask(shellDepth);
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
            renderer.drawFlatPolygon(start,y,{.49f,.51f,.47f});
            renderer.drawFlatPolygon(end,y-flightDrop,{.49f,.51f,.47f});
            renderer.drawFlatPolygon(start,y+3.5f,{.59f,.62f,.59f});
            renderer.drawFlatPolygon(end,y-flightDrop+3.5f,{.59f,.62f,.59f});
            for(int step=0;step<40;++step) {
                const float t=10+(step+.5f)*tread,top=y-(step+1)*riser;
                box(0,top-.13f,t,{halfWidth*2,.26f,tread},{.53f,.55f,.5f});
                box(0,top+.006f,t-tread*.5f+.035f,{halfWidth*2,.012f,.07f},{.77f,.68f,.35f});
            }
            const auto slope=glm::rotate(glm::translate(m,{0,y-flightDrop*.5f+3.5f,-20}),
                                         -std::atan(riser/tread),glm::vec3(1,0,0));
            renderer.begin(vp*slope);
            renderer.drawBox({0,0,0},{halfWidth*2,.16f,std::sqrt(400.f+flightDrop*flightDrop)},{.57f,.6f,.57f});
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
            fullWall(-halfWidth,10,30,y,y-flightDrop);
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
                box(0,ground+3.28f,t,{.8f,.12f,1.4f},{.25f,.29f,.28f});
                box(0,ground+3.2f,t,{.65f,.025f,1.25f},i==0 && t==8?glm::vec3(.34f,.36f,.3f):glm::vec3(.94f,.91f,.7f));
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
        auto wall=[&](glm::vec2 a,glm::vec2 b,float) {
            const auto center=(a+b)*.5f;
            const glm::vec3 size=std::abs(a.x-b.x)<.01f?glm::vec3(.16f,3.5f,std::abs(a.y-b.y)):
                glm::vec3(std::abs(a.x-b.x),3.5f,.16f);
            box(center.x,1.75f,center.y,size,{.64f,.67f,.63f});
        };
        const float o=0;
        // The reusable detail layout is mirrored by box/wall. Door transform is built directly.
        box(5.4f,-.11f,18,{6,.22f,7},{.49f,.48f,.42f});
        box(5.4f,3.6f,18,{6,.2f,7},{.65f,.67f,.63f});
        wall({2.4f,14.5f},{8.4f,14.5f},o);wall({8.4f,14.5f},{8.4f,15.9f},o);wall({8.4f,20.1f},{8.4f,21.5f},o);
        box(8.4f,.675f,18,{.16f,1.35f,4.2f},{.64f,.67f,.63f});
        box(8.4f,3.325f,18,{.16f,.35f,4.2f},{.64f,.67f,.63f});
        for(float h:{1.35f,3.15f}) box(8.3f,h,18,{.25f,.08f,4.35f},{.16f,.24f,.29f});
        for(float t:{15.9f,20.1f}) box(8.3f,2.25f,t,{.25f,1.8f,.08f},{.16f,.24f,.29f});wall({8.4f,21.5f},{2.4f,21.5f},o);
        box(5.5f,3.25f,18,{1.8f,.12f,1.5f},{.97f,.92f,.73f});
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
        for(const auto& p:std::array<glm::vec2,3>{{{-2.7f,-2},{-2.7f,-38},{33.8f,-18}}}) {
            renderer.drawBox({p.x,base-loopDrop*.5f,p.y},{.18f,loopDrop,.18f},{.22f,.29f,.28f});
        }
        renderer.drawBox({-2.51f,base+1.95f,-6.f},{.08f,.95f,1.6f},{.16f,.29f,.27f});
    }
    renderer.begin(vp);
    renderer.drawBox({-100,levelBase(eye)+5,-6},{.2f,50,100},{.025f,.04f,.09f});
    for(int star=0;star<35;++star) {
        const float y=levelBase(eye)+float((star*17)%40)-10,z=float((star*23)%80)-46;
        renderer.drawBox({-99,y,z},{.12f,.12f,.12f},{.7f,.76f,.85f});
    }
    hud.begin(vp,eye);
    for(const auto& f:faces) { hud.triangle(f.a,f.b,f.c,f.color);hud.triangle(f.a,f.c,f.d,f.color); }
    hud.flush();
    if(officeEntrance_ && std::abs(current)<=1) officePassage::draw(hud,vp,eye);
    for(int level=current-1;level<=current+1;++level) drawPanel(vp,eye,renderer,hud,level);
    if(!busy()) drawMoonAndLight(worldVP,hud,eye,officeStairSpace::direction(eye,direction));
    officeCar::drawCar(worldVP,worldEye,std::max(0.f,carTime_),renderer,hud);
    hud.begin(vp,eye); // Restore stair space so labels stay attached after the world-space moon pass.
    for(int level=current-1;level<=current+1;++level) {
        const float base=-level*loopDrop;
        for(int i=0;i<3;++i) {
            const auto at=vertex(i)+forward(i)*8.44f+glm::vec3(0,base-i*flightDrop+2.93f,0);
            if(glm::distance(at,eye)<50) hud.label(L"하행 · 계속 내려가기",at,right(i)*.96f,{0,.14f,0});
        }
        hud.label(L"3F",{-2.56f,base+1.95f,-6},{0,0,.62f},{0,.32f,0});
        hud.label(L"3F",{2.25f,base+2.1f,-6},{0,0,.8f},{0,.48f,0});
        hud.label(L"시설관리실",{-2.23f,base+2.91f,-6},{0,0,-.72f},{0,.12f,0});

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
