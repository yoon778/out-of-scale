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
    for(int fps:{30,60,144}) {
        OfficeTrafficPuzzle p;
        p.update(0,47,0);check(p.stage==OfficeTrafficPuzzle::Stage::Stopped,"arrival stops");
        const auto start=p.eye(47);
        for(int i=0;i<fps*120;++i) p.update(1.f/fps,47,-1);
        check(!p.connected && glm::distance(start,p.eye(47))<.0001f,"wrong mirror cannot reverse or finish on timer");
        const auto delta=glm::normalize(p.mirrorCenter(47)-start);
        p.look(std::atan2(delta.x,-delta.z)/.0025f,-std::asin(delta.y)/.0025f);
        check(p.aimed(47),"mouse can aim at mirror");p.interact(47);check(p.adjusting,"E grabs mirror");
        p.look(.34f/.0025f,0);check(p.aligned(),"mouse aligns mirror");
        p.update(1.f/fps,47,-1);check(!p.connected,"adjusting prevents movement");
        p.interact(47);check(!p.adjusting,"E releases mirror");
        p.update(0,47,-1);check(!p.connected,"paused S cannot latch route");
        p.update(1.f/fps,47,-1);check(p.connected,"S latches selected route");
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
        check(glm::distance(p.eye(47),glm::vec3(-31,-40,-174))<.001f,"same destination across fps");
        p=OfficeTrafficPuzzle{};check(!p.connected && !p.adjusting && !p.finished(),"reset clears puzzle");
    }
    for(int fps:{30,60,144}) {
        OfficeRoadPuzzles p;p.begin();
        auto tick=[&](float seconds,float f=0,float side=0){for(int i=0;i<int(seconds*fps);++i)p.update(1.f/fps,f,side);};
        auto aim=[&](glm::vec3 target){auto d=glm::normalize(target-p.eye());p.lookYaw=std::atan2(d.x,-d.z);p.lookPitch=std::asin(d.y);};
        auto walk=[&](glm::vec3 target){for(int i=0;i<fps*15 && glm::distance(p.foot,target)>.08f;++i){aim(target);p.lookPitch=0;p.update(1.f/fps,1,0);}check(glm::distance(p.foot,target)<.12f,"foot route reaches control without crossing blocked car");};
        tick(120,1);check(p.stage==OfficeRoadPuzzles::Stage::Bridge,"broken bridge blocks timer and W");
        aim(p.door());p.interact();tick(1);check(p.onFoot,"door E exits car");
        walk({-27,-40,-179});aim(p.control(1));p.interact();check(p.heldControl==1,"first winch reachable");p.look(-p.panelSide/.006f,0);p.interact();
        check(!p.bridgeFits(),"width alone insufficient");
        walk({-27,-40,-182});aim(p.control(2));p.interact();check(p.heldControl==2,"second winch reachable");p.look(-p.panelHeight/.006f,0);p.interact();check(p.bridgeFits(),"width and height connect");
        walk({-28.5f,-40,-174.42f});aim(p.door());p.interact();tick(1);check(!p.onFoot,"E returns to seat");
        p.lookYaw=p.lookPitch=0;p.update(1.f/fps,1,0);check(p.bridgeBuilt,"drive latches bridge");
        auto previous=p.eye();bool continuous=true;
        for(int i=0;i<fps*10;++i){p.update(1.f/fps,0,0);continuous &= glm::distance(previous,p.eye())<.25f;previous=p.eye();}
        check(continuous && p.stage==OfficeRoadPuzzles::Stage::Billboard,"bridge crossing joins billboard continuously");
        tick(120,1);check(!p.billboardOpen,"wrong billboard stays solid");
        aim(p.door());p.interact();tick(1);walk({-27,-40,-221});aim(p.control(3));p.interact();check(p.heldControl==3,"billboard crank reachable");
        p.look(-p.boardAngle/.0025f,0);p.interact();check(!p.pictureFits(),"angle alone insufficient at wrong car distance");
        walk(p.carEye()+glm::vec3(2.5f,0,-.42f));aim(p.door());p.interact();tick(1);p.lookYaw=p.lookPitch=0;
        tick(2,-1);check(!p.billboardOpen,"backward positioning does not auto enter");
        for(int i=0;i<fps*4 && !p.billboardOpen;++i)p.update(1.f/fps,1,0);
        check(p.billboardOpen,"W enters aligned painting");p.look(700,0);tick(15);check(p.finished(),"look away retains real road to completion");
        p=OfficeRoadPuzzles{};check(!p.started && !p.bridgeBuilt && !p.billboardOpen,"all city stages reset");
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
        roadShot("10-broken-bridge.ppm");road.onFoot=true;road.foot={-27,-40,-180};road.lookYaw=-.3f;roadShot("11-winches.ppm");
        road.onFoot=false;road.lookYaw=0;road.panelSide=road.panelHeight=0;roadShot("12-bridge-ready.ppm");
        road.stage=OfficeRoadPuzzles::Stage::Billboard;roadShot("13-billboard-flat.ppm");
        road.onFoot=true;road.foot={-27,-40,-224};road.lookYaw=-.9f;roadShot("14-billboard-side.ppm");
        road.onFoot=false;road.lookYaw=0;road.boardAngle=road.slide=0;roadShot("15-painting-aligned.ppm");
        road.billboardOpen=true;road.stage=OfficeRoadPuzzles::Stage::BillboardDrive;road.travel=9;roadShot("16-painting-open.ppm");
        road.travel=42;road.lookYaw=.55f;roadShot("17-model-desk.ppm");
        shot("01-jam.ppm");p.lookYaw=std::atan2(8.f,-3.f);shot("02-closed-rear.ppm");
        p.lookYaw=.277f;p.lookPitch=.411f;shot("03-mirror-wrong.ppm");
        p.interact(47);p.look(.34f/.0025f,0);shot("04-mirror-open.ppm");
        {
            auto eye=p.eye(47),c=p.mirrorCenter(47),n=p.mirrorNormal(47),d=p.direction(47),u=glm::vec3(0,1,0);
            auto re=school::Renderer::reflectPoint(eye,c,n);
            auto rv=projection*glm::lookAt(re,re+d-2.f*glm::dot(d,n)*n,u-2.f*glm::dot(u,n)*n);
            hud.beginReflection();officeCar::drawRoad(rv,re,boxes,hud,47);officeTrafficDraw::scenery(rv,re,p,boxes,hud,true);
            GLint viewport[4];glGetIntegerv(GL_VIEWPORT,viewport);auto clip=rv*glm::vec4(c,1);auto ndc=clip/clip.w;
            int x=int((ndc.x*.5f+.5f)*viewport[2]),y=int((ndc.y*.5f+.5f)*viewport[3]);float depth=1;
            glReadPixels(x,y,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);
            auto hit=glm::inverse(rv)*glm::vec4(ndc.x,ndc.y,depth*2-1,1);hit/=hit.w;
            std::cout<<"mirror center hit "<<hit.x<<","<<hit.y<<","<<hit.z<<" angle "<<p.mirrorAngle<<'\n';
            hud.saveFrame((output/"09-reflection.ppm").string(),viewport[2],viewport[3]);hud.endReflection(1280,800);
        }
        p.interact(47);
        p.update(.05f,47,-1);p.lookYaw=std::atan2(8.f,-3.f);shot("05-route-latched.ppm");
        p.reverseDistance=12;shot("06-reversing.ppm");
        p.stage=OfficeTrafficPuzzle::Stage::Departing;p.departure=10;p.lookYaw=1.4f;p.lookPitch=0;shot("07-bypassed.ppm");
        p.lookYaw=0;p.departure=18;shot("08-exit.ppm");
    }
    glfwDestroyWindow(window);glfwTerminate();std::cout<<checks<<" checks, "<<failures<<" failures\n";return failures?1:0;
}
