#include <GL/glew.h>
#include <GL/glfw3.h>
#include "../OfficeTrafficDraw.h"
#include "../OfficeRoadDraw.h"
#include <filesystem>
#include <iostream>
#include <fstream>
#include <vector>
int checks=0,failures=0;
void check(bool ok,const char* name) { ++checks;if(!ok){++failures;std::cerr<<"FAIL "<<name<<'\n';} }
int main(int argc,char** argv) {
    check(glm::dot(officeCar::heading(officeCar::revealAt-.001f),officeCar::heading(officeCar::revealAt+.001f))>.99999f,
          "reveal tangent junction does not snap the car cabin");
    float slowest=1000,fastest=0;
    for(int i=100;i<900;++i) {
        const float speed=glm::distance(OfficeTrafficPuzzle::departAt((i+1)/1000.f),OfficeTrafficPuzzle::departAt(i/1000.f))*1000.f/18.f;
        slowest=std::min(slowest,speed);fastest=std::max(fastest,speed);
    }
    check(fastest/slowest<1.08f,"automatic bypass cruises evenly through old segment boundaries");
    check(glm::distance(OfficeTrafficPuzzle::departAt(.001f),OfficeTrafficPuzzle::departAt(0))*1000.f/18.f<.1f &&
          glm::distance(OfficeTrafficPuzzle::departAt(1),OfficeTrafficPuzzle::departAt(.999f))*1000.f/18.f<.1f,
          "automatic bypass starts and arrives at near-zero speed");
    for(int fps:{30,60,144}) {
        OfficeRoadPuzzles ride;ride.begin();ride.laneX=ride.rightEye;
        ride.update(1.f/fps,1,0);
        auto previous=ride.eye();float first=0,last=0,peak=0;
        for(int i=0;i<fps*10 && ride.stage==OfficeRoadPuzzles::Stage::BridgeDrive;++i) {
            ride.update(1.f/fps,0,0);
            const float speed=glm::distance(ride.eye(),previous)*fps;
            if(i==0)first=speed;last=speed;peak=std::max(peak,speed);previous=ride.eye();
        }
        check(first<.2f && last<.2f && peak>4.9f && peak<5.05f,"bridge eases both ends but retains cruise speed");
        check(ride.stage==OfficeRoadPuzzles::Stage::Billboard && glm::distance(ride.eye(),glm::vec3(-31,-40,-213.8f))<.001f,
              "bridge eased arrival keeps the exact next puzzle position");
        ride=OfficeRoadPuzzles{};ride.begin();ride.onFoot=true;ride.boarding=.65f;
        check(ride.doorAngle()==0,"exiting starts with a closed door without popping open");
        check(ride.prompt()[0]==0,"boarding hides unavailable interaction prompts");
        ride.update(0,0,0);check(ride.boarding==.65f && ride.doorAngle()==0,"paused boarding holds door and timer");
        float previousAngle=0;bool smooth=true;
        for(int i=0;i<fps;++i){ride.update(1.f/fps,0,0);const float angle=ride.doorAngle();smooth &= angle>=previousAngle && angle-previousAngle<.11f;previousAngle=angle;}
        check(smooth && ride.doorAngle()==OfficeRoadPuzzles::openDoorAngle,"door opens continuously and reaches full travel");
        ride.onFoot=false;ride.boarding=.65f;previousAngle=ride.doorAngle();smooth=true;
        for(int i=0;i<fps;++i){ride.update(1.f/fps,0,0);const float angle=ride.doorAngle();smooth &= angle<=previousAngle && previousAngle-angle<.11f;previousAngle=angle;}
        check(smooth && ride.doorAngle()==0,"boarding closes the door continuously after entering");
    }
    for(int fps:{30,60,144}) {
        OfficeTrafficPuzzle p;
        p.update(0,47,0);check(p.stage==OfficeTrafficPuzzle::Stage::Stopped,"arrival stops");
        const auto start=p.eye(47);
        for(int i=0;i<fps*120;++i) p.update(1.f/fps,47,-1);
        check(!p.connected && glm::distance(start,p.eye(47))<.0001f,"wrong mirror cannot reverse or finish on timer");
        const auto delta=glm::normalize(p.mirrorCenter(47)-start);
        p.look(std::atan2(delta.x,-delta.z)/.0025f,-std::asin(delta.y)/.0025f);
        p.interact(47);
        check(!p.connected,"unmatched view rejects E");
        while(p.lean<p.targetLean) p.update(1.f/fps,47,0,1);
        auto direction=glm::normalize(p.mirrorCenter(47)-p.eye(47));
        p.lookYaw=std::atan2(direction.x,-direction.z);p.lookPitch=std::asin(direction.y);
        check(p.aligned(),"both projected curb edges meet across the two gates");
        const auto center=p.mirrorCenter(47),normal=p.mirrorNormal(47);
        const auto right=glm::normalize(glm::cross(glm::vec3(0,1,0),normal));
        const auto up=glm::cross(normal,right),origin=p.virtualEye(p.lean);
        for(float z:{-113.85f,-110.15f}) {
            const auto ray=glm::vec3(-19,officeCity::ground+.16f,z)-origin;
            const auto hit=origin+ray*(glm::dot(center-origin,normal)/glm::dot(ray,normal))-center;
            check(std::abs(glm::dot(hit,right))<.315f && std::abs(glm::dot(hit,up))<.113f,
                  "both curb joints fit inside the usable mirror glass with margin");
        }
        p.interact(47);check(!p.connected,"brief alignment requires holding the view");
        for(int i=0;i<fps;++i) p.update(1.f/fps,47,-1);
        check(!p.connected,"holding S cannot materialize the route");
        p.interact(47);check(p.connected,"E materializes the aligned alley");
        const float heldLean=p.lean;
        for(int i=0;i<fps;++i)p.update(1.f/fps,47,0);
        check(p.formation==1.f && p.lean==heldLean,"materialization keeps the selected eye position");
        for(int i=0;i<fps;++i)p.update(1.f/fps,47,-1);
        const float d=p.reverseDistance;p.look(800,0);p.update(0,47,-1);
        check(p.reverseDistance==d && p.connected,"pause and looking away preserve route");
        for(int i=0;i<fps*3;++i) p.update(1.f/fps,47,0);
        check(p.reverseDistance==d,"release stops immediately");
        p.update(1.f/fps,47,1);check(p.reverseDistance<d,"W reverses the test movement");
        auto previous=p.eye(47);bool continuous=true,clear=true;
        for(int i=0;i<fps*40;++i) {
            p.update(1.f/fps,47,-1);const auto at=p.eye(47);
            continuous=continuous && glm::distance(previous,at)<.6f;
            check(std::isfinite(at.x) && std::isfinite(at.z),"finite route");previous=at;
            const auto car=p.model(47);
            for(float x:{-1.1f,0.f,1.1f})for(float z:{-2.3f,0.f,2.3f}) {
                const auto q=glm::vec3(car*glm::vec4(x,0,z,1));
                for(const auto& building:officeCity::buildings)
                    if(std::abs(q.x-building.x)<building.w*.5f+.1f && std::abs(q.z-building.z)<building.d*.5f+.1f)clear=false;
                for(float post:{-117.4f,-106.6f})if(std::abs(q.x+23)<.45f && std::abs(q.z-post)<.6f)clear=false;
                if((std::abs(q.x+12)<.25f && std::abs(q.z+131)<10.1f)||(std::abs(q.x+22)<.25f && std::abs(q.z+135)<11.1f))clear=false;
            }
        }
        check(p.finished() && continuous,"complete continuous bypass");
        check(clear,"car swept corners clear city buildings gate and lane walls");
        check(glm::distance(p.eye(47),glm::vec3(-35.6f,-40,-180))<.001f,"same destination across fps");
        p=OfficeTrafficPuzzle{};check(!p.connected && !p.finished(),"reset clears puzzle");
    }
    for(int fps:{30,60,144}) {
        OfficeRoadPuzzles p;p.begin();
        auto tick=[&](float seconds,float f=0,float side=0){for(int i=0;i<int(seconds*fps);++i)p.update(1.f/fps,f,side);};
        auto aim=[&](glm::vec3 target){auto d=glm::normalize(target-p.eye());p.lookYaw=std::atan2(d.x,-d.z);p.lookPitch=std::asin(d.y);};
        auto walk=[&](glm::vec3 target){for(int i=0;i<fps*15 && glm::distance(p.foot,target)>.08f;++i){aim(target);p.lookPitch=0;p.update(1.f/fps,1,0);}check(glm::distance(p.foot,target)<.12f,"foot route reaches control without crossing blocked car");};
        tick(120,1);check(p.stage==OfficeRoadPuzzles::Stage::Bridge,"broken bridge blocks timer and W");
        check(p.approach==4.5f,"wrong lane brakes before the missing deck");
        tick(5,-1);
        check(p.approach==0,"reverse to lane selection");
        aim(p.door());p.interact();tick(1);check(p.onFoot,"door E exits car");
        walk({-26.5f,-40,-182});
        walk({-26.5f,-40,-195});
        walk({-26.5f,-40,-182});
        walk(p.carEye()+glm::vec3(2.5f,0,-.42f));
        aim(p.door());p.interact();tick(1);check(!p.onFoot,"E returns to seat");
        tick(2,0,1);
        p.lookYaw=p.lookPitch=0;p.update(1.f/fps,1,0);check(p.bridgeCrossing,"safe lane crosses painted water");
        auto previous=p.eye();bool continuous=true;
        for(int i=0;i<fps*10;++i){p.update(1.f/fps,0,0);continuous &= glm::distance(previous,p.eye())<.25f;previous=p.eye();}
        check(continuous && p.stage==OfficeRoadPuzzles::Stage::Billboard,"bridge crossing joins billboard continuously");
        check(p.inkReach()==0 && p.boardCenter.x>-27.7f && p.boardCenter.z<p.roadEndZ-8,
              "the roadside poster is separate from the end of the asphalt");
        auto unfolding=p;
        unfolding.rotateBoard(.14f);
        check(unfolding.inkReach()>0 && unfolding.inkReach()<1 && !unfolding.pictureFits(),
              "a partial turn only unfolds part of the printed lane");
        auto seated=p;
        const auto initialView=seated.direction();
        for(int frame=0;frame<int(.6f*fps);++frame) seated.update(1.f/fps,0,1);
        check(!seated.onFoot && std::abs(seated.boardAngle)<.075f && glm::distance(initialView,seated.direction())<.0001f,
              "driver rotates the poster without turning away or moving the car");
        for(int frame=0;frame<2*fps && !seated.billboardOpen;++frame) seated.update(1.f/fps,1,0);
        check(seated.billboardOpen,"seated poster alignment and forward drive enter the printed road");
        check(seated.inkReach()==1 && std::abs(seated.coastX(seated.roadEndZ)+31.f)<.001f,
              "the fully extended paper meets the centre of the old lane");
        auto entering=seated;
        for(int frame=0;frame<fps*8 && entering.carEye().z>p.boardCenter.z;++frame) entering.update(1.f/fps,0,0);
        check(std::abs(entering.carEye().x-p.boardCenter.x)<.3f && entering.direction().x>.30f,
              "the car actually turns and passes through the off-road frame");
        auto crank=p;
        crank.onFoot=true;crank.foot={-27,-40,-221};
        const auto towardBoard=glm::normalize(crank.boardCenter-crank.eye());
        crank.lookYaw=std::atan2(towardBoard.x,-towardBoard.z);crank.lookPitch=std::asin(towardBoard.y);
        crank.interact();
        for(int frame=0;frame<fps;++frame) crank.update(1.f/fps,0,1);
        check(crank.heldControl && crank.boardAngle>0 && glm::dot(towardBoard,crank.direction())>.99f,
              "the reachable crank works while looking at the billboard");
        tick(120,1);check(!p.billboardOpen,"wrong billboard stays solid");
        aim(p.door());p.interact();tick(1);walk({-27,-40,-221});aim(p.control());p.interact();check(p.heldControl==3,"billboard crank reachable");
        p.look(-p.boardAngle/.0025f,0);p.interact();check(!p.pictureFits(),"angle alone insufficient at wrong car distance");
        walk(p.carEye()+glm::vec3(2.5f,0,-.42f));aim(p.door());p.interact();tick(1);p.lookYaw=p.lookPitch=0;
        tick(2,-1);check(!p.billboardOpen,"backward positioning does not auto enter");
        for(int i=0;i<fps*4 && !p.billboardOpen;++i)p.update(1.f/fps,1,0);
        check(p.billboardOpen,"W enters aligned painting");p.look(700,0);tick(15);check(p.finished(),"look away retains real road to completion");
        p=OfficeRoadPuzzles{};check(!p.started && !p.bridgeCrossing && !p.billboardOpen,"all city stages reset");
    }
    check(glfwInit()!=0,"GLFW initialize");glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    auto* window=glfwCreateWindow(1280,800,"hidden mirror QA",nullptr,nullptr);
    if(!window) return 2;glfwMakeContextCurrent(window);glewExperimental=GL_TRUE;
    check(glewInit()==GLEW_OK,"OpenGL initialize");while(glGetError()!=GL_NO_ERROR){}
    {
        BoxRenderer boxes;school::Renderer hud;check(boxes.initialize() && hud.initialize(),"real renderers initialize");
        const auto output=std::filesystem::path(argc>1?argv[1]:"build/office-mirror");std::filesystem::create_directories(output);
        const auto projection=glm::perspective(glm::radians(68.f),1.6f,.05f,600.f);
        OfficeTrafficPuzzle p;p.update(0,47,0);
        auto shot=[&](const char* name){glViewport(0,0,1280,800);glEnable(GL_DEPTH_TEST);
            officeTrafficDraw::draw(projection,47,p,boxes,hud,1280,800);glFinish();
            check(hud.saveFrame((output/name).string(),1280,800),"capture saved");check(glGetError()==GL_NO_ERROR,"render GL clean");};
        OfficeRoadPuzzles road;road.begin();
        auto roadShot=[&](const char* name){glViewport(0,0,1280,800);officeRoadDraw::draw(projection,road,boxes,hud,1280,800);glFinish();check(hud.saveFrame((output/name).string(),1280,800),"road capture saved");check(glGetError()==GL_NO_ERROR,"road GL clean");};
        road.onFoot=true;road.lookYaw=1.35f;road.lookPitch=-.1f;
        road.boardingFrom=road.carEye();road.boardingTo=road.carEye()+glm::vec3(2.5f,0,-.42f);road.foot=road.boardingTo;
        for(const auto& frame:std::array<std::pair<float,const char*>,4>{{{.65f,"18-door-closed.ppm"},{.45f,"19-door-opening.ppm"},{.2f,"20-door-open.ppm"},{0.f,"21-door-exited.ppm"}}}) {
            road.boarding=frame.first;roadShot(frame.second);
        }
        road=OfficeRoadPuzzles{};road.begin();
        roadShot("10-broken-bridge.ppm");road.onFoot=true;road.foot={-26.5f,-40,-195};road.lookYaw=-1.35f;road.lookPitch=-.35f;roadShot("11-inspection.ppm");
        road.onFoot=false;road.lookYaw=road.lookPitch=0;road.laneX=road.rightEye;roadShot("12-bridge-ready.ppm");
        road.stage=OfficeRoadPuzzles::Stage::Billboard;roadShot("13-billboard-flat.ppm");
        road.onFoot=true;road.foot={-27,-40,-224};road.lookYaw=-.9f;roadShot("14-billboard-side.ppm");
        road.onFoot=false;road.lookYaw=0;road.boardAngle=road.slide=0;roadShot("15-painting-aligned.ppm");
        road.billboardOpen=true;road.stage=OfficeRoadPuzzles::Stage::BillboardDrive;road.travel=9;roadShot("16-painting-open.ppm");
        road.travel=42;road.lookYaw=.55f;roadShot("17-model-desk.ppm");
        const auto mirrorCenter=p.mirrorCenter(47),mirrorNormal=p.mirrorNormal(47);
        const auto mirrorRight=glm::normalize(glm::cross(glm::vec3(0,1,0),mirrorNormal));
        const auto mirrorUp=glm::normalize(glm::cross(mirrorNormal,mirrorRight));
        const auto driverProjection=officeCar::driverProjection(projection);
        const auto forwardView=driverProjection*glm::lookAt(p.eye(47),p.eye(47)+p.direction(47),glm::vec3(0,1,0));
        bool mirrorInsideView=true;
        for(float x:{-1.f,1.f}) for(float y:{-1.f,1.f}) {
            const auto corner=mirrorCenter+mirrorRight*(x*officeTrafficDraw::mirrorHalfSize.x)+mirrorUp*(y*officeTrafficDraw::mirrorHalfSize.y);
            const auto clip=forwardView*glm::vec4(corner,1);
            mirrorInsideView=mirrorInsideView && std::abs(clip.x)<clip.w && std::abs(clip.y)<clip.w;
        }
        check(mirrorInsideView,"the mirror frame fits in the default driver view");
        shot("01-jam.ppm");p.lookYaw=std::atan2(8.f,-3.f);shot("02-closed-rear.ppm");
        const auto mirrorDirection=glm::normalize(p.mirrorCenter(47)-p.eye(47));
        p.lookYaw=std::atan2(mirrorDirection.x,-mirrorDirection.z);p.lookPitch=std::asin(mirrorDirection.y);
        shot("03-mirror-wrong.ppm");
        p.lean=p.targetLean;
        const auto alignedView=glm::normalize(p.mirrorCenter(47)-p.eye(47));
        p.lookYaw=std::atan2(alignedView.x,-alignedView.z);p.lookPitch=std::asin(alignedView.y);
        for(int i=0;i<20;++i)p.update(.02f,47,0);
        shot("04-mirror-open.ppm");
        {
            auto eye=p.eye(47),c=p.mirrorCenter(47),n=p.mirrorNormal(47),d=p.direction(47),u=glm::vec3(0,1,0);
            auto re=school::Renderer::reflectPoint(eye,c,n);
            auto rv=driverProjection*glm::lookAt(re,re+d-2.f*glm::dot(d,n)*n,u-2.f*glm::dot(u,n)*n);
            hud.beginReflection();officeCar::drawRoad(rv,re,boxes,hud,47);officeTrafficDraw::scenery(rv,re,p,boxes,hud,true);
            GLint viewport[4];glGetIntegerv(GL_VIEWPORT,viewport);auto clip=rv*glm::vec4(c,1);auto ndc=clip/clip.w;
            int x=int((ndc.x*.5f+.5f)*viewport[2]),y=int((ndc.y*.5f+.5f)*viewport[3]);float depth=1;
            glReadPixels(x,y,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);
            auto hit=glm::inverse(rv)*glm::vec4(ndc.x,ndc.y,depth*2-1,1);hit/=hit.w;
            std::cout<<"mirror center hit "<<hit.x<<","<<hit.y<<","<<hit.z<<" angle "<<p.lean<<'\n';
            hud.saveFrame((output/"09-reflection.ppm").string(),viewport[2],viewport[3]);hud.endReflection(1280,800);
        }
        p.interact(47);
        for(int i=0;i<15;++i)p.update(.05f,47,-1);p.lookYaw=std::atan2(8.f,-3.f);shot("05-route-latched.ppm");
        p.reverseDistance=12;shot("06-reversing.ppm");
        p.stage=OfficeTrafficPuzzle::Stage::Departing;p.departure=10;p.lookYaw=1.4f;p.lookPitch=0;shot("07-bypassed.ppm");
        p.lookYaw=0;p.departure=18;shot("08-exit.ppm");
    }
    glfwDestroyWindow(window);glfwTerminate();std::cout<<checks<<" checks, "<<failures<<" failures\n";return failures?1:0;
}
