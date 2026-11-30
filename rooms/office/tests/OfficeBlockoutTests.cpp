// Public movement/interaction checks plus the real team loop in a hidden GL window.
#include <GL/glew.h>
#include <GL/glfw3.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

void officePoll();
double officeTime();
int officeKey(GLFWwindow*, int);
int officeAttrib(GLFWwindow*, int);
GLFWmonitor* officeMonitor();
void officeTitle(GLFWwindow*, const char*);
#define glfwPollEvents officePoll
#define glfwGetTime officeTime
#define glfwGetKey officeKey
#define glfwGetWindowAttrib officeAttrib
#define glfwGetPrimaryMonitor officeMonitor
#define glfwSetWindowTitle officeTitle
#define OFFICE_PANEL_SILENT
#define main teamMain
#include "../../../project_code/Out_of_Scale/main.cpp"
#undef main
#include "../../school/SchoolPreview.cpp"
#include "../../../project_code/Out_of_Scale/src/core/Player.cpp"
#undef glfwPollEvents
#undef glfwGetTime
#undef glfwGetKey
#undef glfwGetWindowAttrib
#undef glfwGetPrimaryMonitor
#undef glfwSetWindowTitle

namespace {
int checks=0,failures=0,frames=0;
bool inOffice=false,inHome=false,walking=false,corridorLoopVerified=false;
bool homeTransitionVerified=false,stairRestartVerified=false,p1Verified=false,p2Verified=false,p3Verified=false;
int sprintKey=0,carKey=0;
bool schoolShortcutMode=false,schoolShortcutVerified=false;
GLFWwindow* window=nullptr;
std::filesystem::path output;
struct WorkPropCase { glm::vec3 eye,target; const wchar_t* name; const char* image; float captureTime; };
const WorkPropCase workProps[]{
    {{-1.85f,1.65f,3.35f},{-.88f,.88f,2.43f},L"도장","47-stamp.ppm",1.08f},
    {{-3.55f,1.65f,5.62f},{-5.04f,1.73f,5.62f},L"세단","48-shredder.ppm",.98f},
    {{-2.7f,1.65f,6.2f},{-2.7f,1.85f,7.82f},L"일력","49-calendar.ppm",.93f},
    {{4.12f,1.65f,.92f},{5.83f,1.72f,.92f},L"업무 카드","50-board.ppm",.96f}
};
void check(bool ok,const char* message) {
    ++checks;
    if(!ok) { ++failures; std::cerr<<"FAIL: "<<message<<"\n"; }
}
void press(int key) {
    auto callback=glfwSetKeyCallback(window,nullptr);
    glfwSetKeyCallback(window,callback);
    if(callback) callback(window,key,0,GLFW_PRESS,0);
}
void tick(OfficeRoom& room,float seconds) {
    glm::vec3 eye{};
    bool grounded=false;
    for(int i=0;i<int(seconds*60)+1;++i) {
        room.update(1.f/60,eye,{0,0,-1});
        eye=room.resolveMovement(eye,eye,&grounded);
    }
}
void capture(OfficeRoom& room,const char* name,glm::vec3 eye,glm::vec3 target) {
    glViewport(0,0,1280,800);
    const auto direction=glm::normalize(target-eye);
    const auto vp=glm::perspective(glm::radians(68.f),1.6f,.05f,600.f)*glm::lookAt(eye,target,glm::vec3(0,1,0));
    room.draw(vp,eye,direction,1280,800);
    school::Renderer saver;
    check(saver.saveFrame((output/name).string(),1280,800),"render capture saved");
    check(glGetError()==GL_NO_ERROR,"render has no GL errors");
}
glm::vec3 walk(OfficeRoom& room,glm::vec3 eye,glm::vec3 target,float fps=60) {
    bool grounded=false;
    for(int frame=0;frame<int(fps*10) && glm::distance(eye,target)>.07f;++frame) {
        const auto offset=target-eye;
        auto delta=glm::normalize(glm::vec3(offset.x,0,offset.z))*std::min(4.f/fps,glm::length(offset));
        delta.y=-4.9f/(fps*fps);
        eye=room.resolveMovement(eye,eye+delta,&grounded);
    }
    check(glm::distance(eye,target)<.08f && grounded,"route waypoint reached on floor");
    return eye;
}
glm::vec3 stairOrigin(const OfficeRoom& room) {
    return room.twinPoint({3.8f,0,8.f})-glm::vec3(officePassage::doorX,0,officePassage::doorZ);
}
void solve(OfficeRoom& room,bool screenshots) {
    using Phase=OfficeRoom::Phase;
    const glm::vec3 chairEye{0,1.65f,5.1f},chair{0,.7f,3.4f};
    const glm::vec3 monitorEye{1.8f,1.65f,3.3f},monitor{0,1.15f,2.09f};
    const glm::vec3 windowEye{0,1.65f,.5f},handle{.8f,1.1f,-.85f};
    const auto monitorAim=glm::normalize(monitor-monitorEye);
    const auto chairAim=glm::normalize(chair-chairEye);
    const auto windowAim=glm::normalize(handle-windowEye);
    bool grounded=false;
    check(room.phase()==Phase::Day && room.twinDistance()>1199,"twin starts beyond visible city");
    check(glm::distance(room.twinPoint({2,1,3}),glm::vec3(-2,1,-room.twinDistance()-4))<.01f,
          "twin uses rigid 180 degree rotation");
    auto blocked=room.resolveMovement(windowEye,{0,1.65f,-2},&grounded);
    check(blocked.z>-.7f,"window stays solid before arrival");
    blocked=room.resolveMovement({3.8f,1.65f,6.5f},{3.8f,1.65f,10},&grounded);
    check(blocked.z<7.7f && !room.escaped(),"source has solid rear wall instead of exit");
    if(screenshots) capture(room,"01-day.ppm",{2,1.65f,5.8f},{0,1,-20});
    room.interact(chairEye,{0,0,1});
    check(room.phase()==Phase::Day,"wrong aim does not start work");
    room.interact(chairEye,chairAim);
    tick(room,1);
    check(room.nightAmount()>0 && room.nightAmount()<1,"night transition animates");
    check(glm::distance(room.resolveMovement(chairEye,chairEye+glm::vec3(1,0,0),&grounded),glm::vec3(0,1.25f,3.35f))<.01f,
          "work moves actual player onto chair at seated eye height");
    room.interact(chairEye,chairAim);
    tick(room,3.3f);
    check(room.phase()==Phase::Night && room.actionCount()==1,"work finishes once despite repeated E");
    tick(room,2.3f);
    check(room.twinDistance()>1170 && room.twinDistance()<1180,"first action gently closes about 24 metres");
    if(screenshots) capture(room,"02-twin-distant.ppm",windowEye,{0,1.5f,-80});
    room.interact(windowEye,windowAim);
    check(room.phase()==Phase::Night,"window cannot open before arrival");
    auto eye=walk(room,chairEye,{1.8f,1.65f,5.1f});
    eye=walk(room,eye,monitorEye);
    const float beforeMonitor=room.twinDistance();
    room.interact(monitorEye,monitorAim);
    check(!room.monitorOn() && room.actionCount()==2,"monitor operation advances approach");
    room.interact(monitorEye,monitorAim);
    check(!room.monitorOn() && room.actionCount()==2,"rapid repeat input cannot stack actions");
    tick(room,.5f);
    check(room.twinDistance()<beforeMonitor && room.twinDistance()>beforeMonitor*.9f,"approach moves gradually over 2.2 seconds");
    tick(room,1.8f);
    room.interact(monitorEye,monitorAim);
    tick(room,2.3f);
    check(room.monitorOn() && room.actionCount()==3,"repeating monitor after its animation advances approach");
    eye=walk(room,eye,{1.8f,1.65f,5.1f});
    eye=walk(room,eye,chairEye);
    room.interact(chairEye,chairAim);
    tick(room,2.1f);
    check(room.phase()==Phase::Working && room.nightAmount()>.3f && room.nightAmount()<.7f,"second work animates sunrise");
    tick(room,4.5f);
    check(room.phase()==Phase::Day && room.nightAmount()==0 && room.actionCount()==4,"night becomes day again");
    check(!room.roomArrived() && room.twinDistance()>250,"four actions no longer finish approach");
    if(screenshots) capture(room,"08-sunrise.ppm",{2,1.65f,5.8f},{0,1,-20});
    const glm::vec3 propEyes[]{{.95f,1.65f,.45f},{-3.5f,1.65f,1.6f},{-3.4f,1.65f,3.6f},{3.3f,1.65f,3.5f}};
    const glm::vec3 propTargets[]{{.95f,1.2f,1.9f},{-5.05f,1.4f,1.6f},{-4.8f,1.3f,3.6f},{4.8f,1.1f,3.5f}};
    const wchar_t* propNames[]{L"스탠드",L"문서",L"서류",L"커피"};
    eye=walk(room,eye,{-3.4f,1.65f,5.1f});
    eye=walk(room,eye,propEyes[2]);
    eye=walk(room,eye,propEyes[1]);
    eye=walk(room,eye,{-3.5f,1.65f,.45f});
    eye=walk(room,eye,propEyes[0]);
    eye=walk(room,eye,{2.5f,1.65f,.45f});
    eye=walk(room,eye,{2.5f,1.65f,3.5f});
    eye=walk(room,eye,propEyes[3]);
    eye=walk(room,eye,{3.3f,1.65f,5.1f});
    eye=walk(room,eye,chairEye);

    for(int i=0;i<4;++i) {
        const auto aim=glm::normalize(propTargets[i]-propEyes[i]);
        check(std::wstring(room.interactionLabel(propEyes[i],aim)).find(propNames[i])!=std::wstring::npos,
              "aim selects the intended new prop");
        const int count=room.actionCount();
        room.interact(propEyes[i],-aim);
        room.interact(propEyes[i]+glm::vec3(0,0,10),aim);
        check(room.actionCount()==count,"new props reject wrong aim and out of reach");
        room.interact(propEyes[i],aim);
        check(i==3?room.phase()==Phase::Drinking:room.actionCount()==count+1,"new prop works in returned daylight");
        tick(room,.4f);
        if(screenshots) capture(room,("prop-"+std::to_string(i)+".ppm").c_str(),propEyes[i],propTargets[i]);
        tick(room,i==3?5.5f:1.9f);
    }
    check(room.lampOn() && room.printCount()==1 && room.filesSorted() && room.coffeeCount()==1,
          "all four new props change visible state");
    if(screenshots) {
        capture(room,"03-twin-mid.ppm",windowEye,{0,1.5f,-24});
        capture(room,"14-city-street.ppm",{0,1.65f,-.5f},{0,-22,-48});
        capture(room,"15-city-side.ppm",{0,1.65f,-.5f},{17,0,-20});
    }
    room.interact(chairEye,chairAim);
    tick(room,6.6f);
    check(room.nightAmount()==1 && room.phase()==Phase::Night,"third work changes day back to night");
    if(screenshots) capture(room,"16-city-night-mid.ppm",windowEye,{0,1.5f,-24});
    for(int i=0;room.actionCount()<OfficeRoom::approachSteps && i<20;++i) {
        const int prop=i%4;
        const float before=room.twinDistance();
        room.interact(propEyes[prop],glm::normalize(propTargets[prop]-propEyes[prop]));
        tick(room,prop==3?6.f:2.3f);
        check(room.twinDistance()<before && room.twinDistance()>before*.48f,
              "visible approach grows steadily without skipping the last stage");
        if(screenshots && room.actionCount()==14) capture(room,"04-twin-near.ppm",windowEye,{0,1.5f,-8});
    }
    check(room.roomArrived() && std::abs(room.twinDistance()-1.8f)<.01f,"18 small steps reach final distance");
    room.interact(monitorEye,monitorAim);
    tick(room,2.3f);
    check(room.actionCount()==OfficeRoom::approachSteps && std::abs(room.twinDistance()-1.8f)<.01f,"extra actions cannot overlap rooms");
    if(screenshots) {
        capture(room,"05-twin-arrived.ppm",windowEye,{0,1.5f,-7});
        capture(room,"07-source-wall.ppm",{2.5f,1.65f,5.5f},{3.8f,1.5f,8});
    }
    eye=walk(room,eye,{2.5f,1.65f,5.1f});
    eye=walk(room,eye,{2.5f,1.65f,.5f});
    eye=walk(room,eye,windowEye);
    room.interact(windowEye,windowAim);
    tick(room,.5f);
    blocked=room.resolveMovement(windowEye,{0,1.65f,-2},&grounded);
    check(room.phase()==Phase::Opening && blocked.z>-.7f,"opening window blocks early crossing");
    room.interact(windowEye,windowAim);
    tick(room,.8f);
    check(room.phase()==Phase::Connected && room.passageOpening()==1,"window finishes despite repeated E");
    const float d=room.twinDistance();
    eye=walk(room,eye,{0,1.65f,-d-1});
    check(!room.escaped(),"entering twin is not yet exit");
    // The same desk in the rotated room blocks the same local path.
    const auto deskBlocked=room.resolveMovement(room.twinPoint({0,1.65f,.5f}),room.twinPoint({0,1.65f,3}),&grounded);
    check(deskBlocked.z>-d-2.5f,"twin desk has transformed collision");
    eye=walk(room,eye,{-2.5f,1.65f,-d-1});
    eye=walk(room,eye,{-2.5f,1.65f,-d-7.5f});
    eye=walk(room,eye,{-3.8f,1.65f,-d-7.5f});
    if(screenshots) capture(room,"06-twin-inside.ppm",{-2.5f,1.65f,-d-3},{-3.8f,1.7f,-d-9});
    const auto exitHandle=room.twinPoint({3.2f,1.1f,7.75f});
    const auto exitAim=glm::normalize(exitHandle-eye);
    blocked=room.resolveMovement(eye,eye+glm::vec3(0,0,-3),&grounded);
    check(!room.escaped() && blocked.z>-d-8.7f,"twin exit stays solid until opened");
    room.interact({3.8f,1.65f,6.5f},glm::normalize(glm::vec3(-.6f,-.55f,1.25f)));
    check(room.phase()==Phase::Connected,"source wall cannot activate twin exit");
    room.interact(eye,exitAim);
    tick(room,.5f);
    check(room.phase()==Phase::ExitOpening,"twin exit opens with E");
    blocked=room.resolveMovement(eye,eye+glm::vec3(0,0,-3),&grounded);
    check(blocked.z>-d-8.7f && !room.escaped(),"opening shutter blocks while below head height");
    tick(room,.25f);
    const auto underDoor=room.resolveMovement(eye,eye+glm::vec3(0,-.01f,-2.4f),&grounded);
    check(room.phase()==Phase::ExitOpening && grounded && underDoor.z<-d-9.f,"can walk under the rising shutter as soon as headroom clears");
    tick(room,.35f);
    check(room.phase()==Phase::ExitReady,"twin exit fully opens");
    for(float fps:{30.f,60.f,144.f}) {
        auto sample=walk(room,windowEye,{0,1.65f,-d-1},fps);
        check(sample.y==1.65f,"window seam stays grounded across frame rates");
    }
    const auto recovered=room.resolveMovement({2,-6.9f,2},{2,-7.2f,2},&grounded);
    check(grounded && recovered==OfficeRoom::spawnEye && room.phase()==Phase::ExitReady,"source fall recovery preserves puzzle");
    const auto twinRecovered=room.resolveMovement({0,-6.9f,-d-2},{0,-7.2f,-d-2},&grounded);
    check(grounded && twinRecovered.z<-d,"twin fall recovery remains in twin");
    const auto origin=stairOrigin(room);
    const auto corner=origin+glm::vec3(officePassage::doorX,1.65f,5.1f);
    const auto seam=origin+glm::vec3(officePassage::seamX,1.65f,5.1f);
    if(screenshots) capture(room,"45-office-exit-open.ppm",eye+glm::vec3(.12f,0,1.65f),corner);
    eye=walk(room,eye,corner);
    const auto lastOffice=seam-glm::vec3(.04f,0,0);
    const auto firstStairs=seam+glm::vec3(.04f,0,0);
    eye=walk(room,eye,lastOffice);
    if(screenshots) capture(room,"45b-office-stair-bend.ppm",eye,eye+glm::vec3(1,0,-.16f));
    auto seamView=[&](glm::vec3 aim) {
        glViewport(0,0,320,200);
        const auto vp=glm::perspective(glm::radians(68.f),1.6f,.05f,600.f)*glm::lookAt(seam,seam+aim,glm::vec3(0,1,0));
        room.draw(vp,seam,aim,320,200);
        std::vector<unsigned char> pixels(320*200*3);
        glReadPixels(0,0,320,200,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
        return pixels;
    };
    for(glm::vec3 aim:{glm::vec3(1,0,0),glm::vec3(-1,0,0),glm::vec3(0,0,1),glm::vec3(0,0,-1)}) {
        const auto before=seamView(aim);
        eye=room.resolveMovement(eye,firstStairs,&grounded);
        check(room.phase()==Phase::Corridor && grounded && glm::distance(eye,firstStairs)<.001f,"crossing preserves position and standing height");
        const auto after=seamView(aim);
        size_t changed=0;
        for(size_t i=0;i<after.size();++i) if(std::abs(int(after[i])-int(before[i]))>3) ++changed;
        if(changed>=after.size()/1000)
            std::cerr<<"bend direction "<<aim.x<<","<<aim.z<<" changed channels "<<changed<<"\n";
        check(changed<after.size()/1000,"both renderers agree at the blind bend");
        eye=room.resolveMovement(eye,lastOffice,&grounded);
        check(room.phase()==Phase::ExitReady && grounded && glm::distance(eye,lastOffice)<.001f,"reverse crossing preserves position and office progress");
    }
    const glm::vec3 jumpOffset{0,.55f,.47f};
    eye=room.resolveMovement(lastOffice+jumpOffset,firstStairs+jumpOffset,&grounded);
    check(!grounded && glm::distance(eye,firstStairs+jumpOffset)<.001f,"airborne entry keeps lateral offset and jump height");
    eye=room.resolveMovement(eye,lastOffice+jumpOffset,&grounded);
    check(!grounded && glm::distance(eye,lastOffice+jumpOffset)<.001f,"airborne return keeps lateral offset and jump height");
    eye=room.resolveMovement(eye,lastOffice,&grounded);
    for(float fps:{30.f,60.f,144.f}) {
        const auto start=seam-glm::vec3(.75f,0,0);
        Player player(start,glm::half_pi<float>());walking=true;player.setSprinting(true);
        bool continuous=true;
        for(int i=0;i<int(fps*.28f);++i) {
            const auto previous=player.eyePosition(),look=player.viewDirection();
            player.update(window,1.f/fps,OfficeRoom::halfSize,true);
            const auto resolved=room.resolveMovement(previous,player.eyePosition(),&grounded);
            player.setRoomPosition(resolved,grounded);
            if(previous.x>seam.x-.12f) continuous=continuous && (resolved.x-previous.x)*fps>6.8f;
            continuous=continuous && grounded && glm::distance(look,player.viewDirection())<.001f;
        }
        walking=false;
        check(continuous && room.phase()==Phase::Corridor,"sprint speed and view survive the handoff across frame rates");
        eye=walk(room,player.eyePosition(),lastOffice,fps);
    }
    eye=walk(room,eye,origin+glm::vec3(-3.5f,1.65f,5.1f));
    eye=walk(room,eye,origin+glm::vec3(-3.5f,1.65f,-1.f));
    eye=walk(room,eye,origin+glm::vec3(0,1.65f,-1.f));
    if(screenshots) capture(room,"46-office-stair-landing.ppm",eye,origin+OfficeCorridor::point(18));
    eye=walk(room,eye,origin+OfficeCorridor::point(8));
    check(room.phase()==Phase::Corridor && !room.escaped(),"walk from office exit to first stair flight");
}
void corridorChecks() {
    BoxRenderer renderer;school::Renderer hud;
    check(renderer.initialize() && hud.initialize(),"staircase renderers initialize");
    {
        OfficeMoonLight light;
        const glm::vec3 camera{0,1.65f,5};
        const auto vp=glm::perspective(glm::radians(68.f),1.6f,.05f,600.f)*glm::lookAt(camera,glm::vec3(0,1.65f,0),glm::vec3(0,1,0));
        auto scene=[&]() {
            glViewport(0,0,1280,800);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);
            renderer.begin(vp);renderer.drawBox({0,1.65f,0},{20,20,.2f},{.2f,.2f,.2f});
        };
        auto sample=[](int x,int y) { unsigned char pixel[3];glReadPixels(x,y,1,1,GL_RGB,GL_UNSIGNED_BYTE,pixel);return int(pixel[0])+pixel[1]+pixel[2]; };
        scene();const int before=sample(640,400),farBefore=sample(30,400);
        check(light.draw(vp,camera,{0,1.65f,1},.3f,1.25f),"moon light shader compiles and renders");
        check(sample(640,400)>before+30,"nearby surface receives warm moon light");
        check(sample(640,400)-before>sample(30,400)-farBefore+25,"moon illumination decreases with distance");
        check(glIsEnabled(GL_DEPTH_TEST)==GL_TRUE,"moon pass restores depth testing for signs and HUD");
        scene();const int covered=sample(640,400);
        check(light.draw(vp,camera,{0,1.65f,-2},.3f,1.25f),"occluded moon pass renders");
        check(std::abs(sample(640,400)-covered)<3,"opaque wall hides moon halo and back-facing spill");
        check(glGetError()==GL_NO_ERROR,"moon lighting leaves no OpenGL errors");
    }
    OfficeCorridor corridor;auto eye=corridor.enter();bool grounded=false;
    auto drive=[&](OfficeCorridor& c,glm::vec3 start,glm::vec3 target,int fps) {
        const auto heading=glm::normalize(target-start);
        Player player(start,std::atan2(heading.x,-heading.z));const auto look=player.viewDirection();
        walking=true;int ticks=0;bool continuous=true;
        while(glm::length(glm::vec2(player.eyePosition().x-target.x,player.eyePosition().z-target.z))>.10f && ticks++<fps*20) {
            const auto before=player.eyePosition();player.update(window,1.f/fps,OfficeRoom::halfSize,true);
            c.update(1.f/fps,before);
            const auto resolved=c.resolve(before,player.eyePosition(),&grounded);
            continuous=continuous && glm::distance(resolved,before)<4.5f/fps &&
                std::abs(resolved.y-OfficeCorridor::floorAt(resolved)-1.65f)<.005f;
            player.setRoomPosition(resolved,grounded);
        }
        walking=false;
        check(glm::distance(player.eyePosition(),target)<.12f,"real Player reaches stair waypoint");
        check(continuous,"stairs preserve continuous position and grounded support");
        check(glm::distance(player.viewDirection(),look)<.001f,"stairs never forcibly rotate camera");
        return player.eyePosition();
    };
    for(int fps:{30,60,144}) {
        OfficeCorridor c;auto p=c.enter();
        for(int lap=0;lap<3;++lap) {
            const float o=lap*OfficeCorridor::routeLength;
            for(float s:{o+36,o+72,o+108,o+114.2f}) p=drive(c,p,OfficeCorridor::point(s),fps);
            check(c.loops()==lap+1 && !c.busy(),"three flights return to repeating 3F without blackout");
            check(std::abs(p.y-(1.65f-(lap+1)*OfficeCorridor::loopDrop))<.005f,"each lap physically descends 21.6 metres");
            check(c.descendedSteps()==(lap+1)*120 && c.ascendedSteps()==0,"each descending lap counts 120 real steps");
        }
        for(float s:{324.f,288.f,252.f,222.f}) p=drive(c,p,OfficeCorridor::point(s),fps);
        check(c.ascendedSteps()==120 && c.descendedSteps()==360,"return trip counts ascent separately");
        const auto paused=p;c.update(0,p);p=c.resolve(p,p,&grounded);
        check(p==paused,"paused stairs remain stationary");
        Player player(OfficeCorridor::point(12),0);const auto start=player.eyePosition();walking=true;
        for(int frame=0;frame<fps*2;++frame) {
            const auto before=player.eyePosition();player.update(window,1.f/fps,80,true);
            const auto resolved=c.resolve(before,player.eyePosition(),&grounded);player.setRoomPosition(resolved,grounded);
        }
        walking=false;
        check(std::abs((start.z-player.eyePosition().z)-(8-4.f/26))<.025f,"stair descent preserves 30/60/144 fps walking speed");
        Player runner(OfficeCorridor::point(12),0);runner.setSprinting(true);walking=true;
        for(int frame=0;frame<fps*2;++frame) {
            const auto before=runner.eyePosition();runner.update(window,1.f/fps,80,true);
            runner.setRoomPosition(c.resolve(before,runner.eyePosition(),&grounded),grounded);
        }
        check(std::abs((start.z-runner.eyePosition().z)-(14.4f-7.2f/26))<.025f,
              "sprint covers 1.8x walking distance at 30/60/144 fps without stair snagging");
        runner.setSprinting(false);const auto released=runner.eyePosition();
        for(int frame=0;frame<fps;++frame) {
            const auto before=runner.eyePosition();runner.update(window,1.f/fps,80,true);
            runner.setRoomPosition(c.resolve(before,runner.eyePosition(),&grounded),grounded);
        }
        check(std::abs((released.z-runner.eyePosition().z)-(4.f+3.2f/26))<.025f,
              "releasing sprint smoothly returns to walking speed");
        walking=false;

    }
    {
        OfficeCorridor c;auto p=c.enter();
        for(float s:{0.f,-36.f,-72.f,-102.2f}) p=drive(c,p,OfficeCorridor::point(s),60);
        check(c.loops()==1 && c.ascendedSteps()==120 && c.roomUnlocked(),"ascending first also completes one loop");
    }
    auto blocked=corridor.resolve(OfficeCorridor::point(20),OfficeCorridor::point(20,8),&grounded);
    check(blocked.x<2.16f,"inner railing prevents falling into central shaft");
    blocked=corridor.resolve(OfficeCorridor::point(20),OfficeCorridor::point(20,-8),&grounded);
    check(blocked.x>-2.16f,"outer stair wall prevents escape");
    const auto landing=OfficeCorridor::point(6);
    auto airborne=corridor.resolve(landing,landing+glm::vec3(0,5,0),&grounded);
    check(airborne.y<=3.12f && !grounded,"landing ceiling blocks high jumps");
    auto caught=corridor.resolve(landing,landing-glm::vec3(0,3,0),&grounded);
    check(grounded && std::abs(caught.y-1.65f)<.001f,"landing supports falling player");
    auto shot=[&](const char* name,glm::vec3 at,glm::vec3 direction,bool overlay=true) {
        glViewport(0,0,1280,800);
        const auto vp=glm::perspective(glm::radians(68.f),1.6f,.05f,600.f)*glm::lookAt(at,at+direction,glm::vec3(0,1,0));
        corridor.draw(vp,at,direction,renderer,hud,1,overlay?1280:0,overlay?800:0);
        std::vector<unsigned char> pixels(1280*800*3);glReadPixels(0,0,1280,800,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
        if(name) check(hud.saveFrame((output/name).string(),1280,800),"stair capture saved");
        check(glGetError()==GL_NO_ERROR,"stairs render without GL errors");return pixels;
    };
    {
        shot(nullptr,OfficeCorridor::point(-19),glm::normalize(glm::vec3(.02f,1,.02f)),false);
        float depth=1;glReadPixels(640,400,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);
        const float clearance=.05f*600.f/(600.f-depth*(600.f-.05f));
        check(clearance>1.3f && clearance<2.5f,"building ceiling does not cut through the existing ascending stair interior");
    }
    const auto panelAt=glm::vec3(0,-7.2f+1.25f,-37.2f);
    for(const auto& view:std::vector<std::pair<const char*,glm::vec3>>{
        {"39-cabinet-front.ppm",{-.65f,-7.2f+1.65f,-30.5f}},
        {"40-cabinet-near.ppm",{-.65f,-7.2f+1.65f,-34.5f}},
        {"41-cabinet-side.ppm",{-2.f,-7.2f+1.65f,-36.9f}},
        {"45-cabinet-right-closed.ppm",{1.1f,-7.2f+1.65f,-36.2f}}})
        shot(view.first,view.second,glm::normalize(panelAt-view.second),false);
    for(int flight=0;flight<3;++flight) {
        const auto at=OfficeCorridor::point(flight*36.f+4.f,1.1f);
        const auto target=OfficeCorridor::point(flight*36.f+14.f,-1.5f);
        shot(("decor-flight-"+std::to_string(flight)+".ppm").c_str(),at,glm::normalize(target-at),false);
        const auto middle=OfficeCorridor::point(flight*36.f+17.f,1.f);
        const auto detail=OfficeCorridor::point(flight*36.f+23.f,-2.f)+glm::vec3(0,.5f,0);
        shot(("decor-middle-"+std::to_string(flight)+".ppm").c_str(),middle,glm::normalize(detail-middle),false);
    }
    shot("30-stairs-down.ppm",OfficeCorridor::point(8),glm::normalize(glm::vec3(0,-.28f,-1)));
    shot("31-stair-corner.ppm",OfficeCorridor::point(33),glm::normalize(OfficeCorridor::point(40)-OfficeCorridor::point(33)));
    shot("32-triangular-shaft.ppm",OfficeCorridor::point(20,1.6f),glm::normalize(glm::vec3(1,-.2f,0)));
    shot("33-stairs-up.ppm",OfficeCorridor::point(24),glm::normalize(glm::vec3(0,.3f,1)));
    auto difference=[](const auto& a,const auto& b) {
        double total=0;for(size_t i=0;i<a.size();++i) total+=std::abs(int(a[i])-int(b[i]));return total/a.size()/255.;
    };
    const auto first=shot("61-landing-sign.ppm",OfficeCorridor::point(6),{1,0,0},false);
    int signInk=0;
    for(int y=430;y<620;++y) for(int x=450;x<830;++x) {
        const int i=(y*1280+x)*3;
        if(first[i]>190 && first[i+1]>190 && first[i+2]>190) ++signInk;
    }
    check(signInk>150,"3F lettering remains on its real landing sign after the world-space moon pass");
    const auto returned=shot(nullptr,OfficeCorridor::point(114),{1,0,0},false);
    check(difference(first,returned)<.005,"lower landing repeats the identical 3F view");
    const auto before=shot(nullptr,OfficeCorridor::point(107.98f),OfficeCorridor::forward(2),false);
    const auto after=shot(nullptr,OfficeCorridor::point(108.02f),OfficeCorridor::forward(2),false);
    check(difference(before,after)<.03,"storey streaming introduces no blackout at landing join");
    eye=corridor.enter();
    auto face=[](glm::vec3 from,glm::vec3 target) { return glm::normalize(target-from); };
    corridor.interact(eye,face(eye,OfficeCorridor::doorHandle(eye)));corridor.update(3,eye);
    check(!corridor.roomUnlocked() && corridor.doorAmount()==0,"first 3F visit keeps facility room locked");
    for(float s:{36.f,72.f,108.f,114.2f}) eye=drive(corridor,eye,OfficeCorridor::point(s),60);
    corridor.update(3,eye);
    check(corridor.roomUnlocked() && corridor.doorAmount()==0,"one stair loop unlocks but never automatically opens door");
    blocked=corridor.resolve(eye,OfficeCorridor::point(114,-4),&grounded);
    check(blocked.x>-2.1f,"unlocked door remains physically closed");
    corridor.interact(eye,face(eye,OfficeCorridor::doorHandle(eye)));corridor.update(.4f,eye);
    check(corridor.doorAmount()>0 && corridor.doorAmount()<1,"E begins door rotation");
    const auto amount=corridor.doorAmount();corridor.update(0,eye);
    check(corridor.doorAmount()==amount,"pause holds rotating door");corridor.update(1,eye);
    shot("34-stair-facility-room.ppm",OfficeCorridor::point(114),{-1,0,0});
    corridor.interact(eye,face(eye,OfficeCorridor::skyMoon(eye)));
    check(corridor.moonState()==OfficeCorridor::MoonState::Sky,"moon cannot be grabbed through facility wall");
    eye=drive(corridor,eye,OfficeCorridor::point(114,-5.5f),60);
    shot("35-window-moon.ppm",eye,face(eye,OfficeCorridor::skyMoon(eye)));
    corridor.interact(eye,{1,0,0});
    check(corridor.moonState()==OfficeCorridor::MoonState::Sky,"moon requires aiming through window");
    corridor.interact(eye,face(eye,OfficeCorridor::skyMoon(eye)));
    check(corridor.moonState()==OfficeCorridor::MoonState::Held && !corridor.finished(),"E grabs distant sky moon");
    const auto pose=corridor.carriedMoon(eye,{-1,0,0});
    check(pose.scale>.05f && pose.scale<.6f && glm::distance(pose.center,eye)<3,"perspective shrinks sky moon into carried object");
    shot("36-held-moon.ppm",eye,{-1,0,0});
    corridor.interact(eye,{0,-.4f,-.9165f});
    check(corridor.moonState()==OfficeCorridor::MoonState::Held,"cannot roll moon inside facility room");
    eye=drive(corridor,eye,OfficeCorridor::point(114),60);
    eye=drive(corridor,eye,OfficeCorridor::point(120),60);
    const auto down=glm::normalize(glm::vec3(0,-.3f,-1));
    corridor.interact(eye,{0,1,0});
    check(corridor.moonState()==OfficeCorridor::MoonState::Held,"look down the stairs before rolling");
    const auto heldMoon=corridor;
    corridor.interact(eye+glm::vec3(1.4f,0,0),down);
    check(corridor.moonState()==OfficeCorridor::MoonState::Rolling,"E rolls carried moon down stairs");
    shot("37-moon-rolling.ppm",eye,face(eye,corridor.moonPosition()));
    auto rolling=heldMoon;
    const auto returnLaunch=OfficeCorridor::point(156);
    rolling.interact(returnLaunch,glm::normalize(OfficeCorridor::forward(1)+glm::vec3(0,-.3f,0)));
    corridor=rolling;
    const auto frozen=corridor.moonPosition();corridor.update(0,eye);
    check(glm::distance(frozen,corridor.moonPosition())<.0001f,"pause freezes moon physics");
    {
        auto c=heldMoon;const auto start=OfficeCorridor::point(110,1.4f);
        c.interact(start,down);c.update(1.3f,start);
        const auto near=OfficeCorridor::point(114);
        c.interact(near,face(near,c.moonPosition()));
        check(c.moonState()==OfficeCorridor::MoonState::Rolling,"cannot catch moon concealed by service casing");
        c=rolling;c.update(25,eye);
        const int firstReturns=c.moonReturns();
        auto catchAt=c.moonPosition()+glm::vec3(0,1.3f,.8f);
        c.interact(catchAt,face(catchAt,c.moonPosition()));
        const auto launchAgain=OfficeCorridor::point(156);
        c.interact(launchAgain,glm::normalize(OfficeCorridor::forward(1)+glm::vec3(0,-.3f,0)));
        c.update(25,eye);
        check(firstReturns>0 && c.moonReturns()>firstReturns,"recovered moon can repeat the impossible return after a new free release");
        c.enter();
        check(c.moonState()==OfficeCorridor::MoonState::Sky && c.moonReturns()==0 && !c.roomUnlocked(),"reenter resets sky moon and facility lock");
    }
    {
        auto left=heldMoon,right=heldMoon;
        left.interact(eye,glm::normalize(glm::vec3(-.25f,-.3f,-1)));
        right.interact(eye,glm::normalize(glm::vec3(.25f,-.3f,-1)));
        left.update(1,eye);right.update(1,eye);
        check(glm::distance(left.moonPosition(),right.moonPosition())>.8f,"aim changes the moon path rather than snapping to one rail");
        bool safe=true,bounced=false;const auto launch=OfficeCorridor::point(128,1.6f);
        auto wall=heldMoon;wall.interact(launch,glm::normalize(glm::vec3(.8f,-.3f,-.2f)));
        for(int i=0;i<240;++i) {
            wall.update(1.f/120,launch);const auto q=wall.moonPosition();
            safe=safe && q.x<2.17f && q.x>-2.17f;
            bounced=bounced || wall.moonVelocity().x<-.1f;
        }
        check(safe && bounced,"sideways launch sweeps safely and bounces off the real inner railing");
        auto stopped=heldMoon;const auto flat=OfficeCorridor::point(114);
        stopped.interact(flat,glm::normalize(glm::vec3(-1,-.4f,0)));stopped.update(90,flat);
        check(glm::length(stopped.moonVelocity())<.08f,"friction can stop the moon on a flat landing instead of auto steering");
        auto near=stopped.moonPosition()+glm::vec3(.9f,1.3f,0);
        stopped.interact(near,face(near,stopped.moonPosition()));
        check(stopped.moonState()==OfficeCorridor::MoonState::Held,"a stopped moon remains recoverable");
        // A follower stays near the moon: visible endpoints must never jump a storey.
        auto followed=rolling;bool continuous=true;
        for(int i=0;i<120*26;++i) {
            const auto previousMoon=followed.moonPosition();
            const auto observer=previousMoon+glm::vec3(0,1.3f,0);
            followed.update(1.f/120,observer);
            continuous=continuous && std::abs(followed.moonPosition().y-previousMoon.y)<.5f;
        }
        check(continuous && followed.moonReturns()==0,"closely observed moon never visibly teleports between floors");
    }
    {
        bool contained=true;
        for(float side:{-.8f,-.3f,0.f,.3f,.8f}) {
            auto c=heldMoon;c.interact(eye,glm::normalize(glm::vec3(side,-.3f,-1)));
            for(int frame=0;frame<60*120;++frame) {
                c.update(1.f/120,eye);const auto q=c.moonPosition();
                bool inner=true;float outer=1e6f;
                for(int edge=0;edge<3;++edge) {
                    const float distance=glm::dot(q-OfficeCorridor::vertex(edge),OfficeCorridor::right(edge));
                    inner=inner && distance>OfficeCorridor::halfWidth+.001f;outer=std::min(outer,distance);
                }
                contained=contained && !inner && (outer>=-OfficeCorridor::halfWidth-.01f || OfficeCorridor::inSideRoom(q));
                contained=contained && std::isfinite(q.y) && q.y>=OfficeCorridor::groundAt(c.moonRoute())-.01f;
            }
        }
        check(contained,"varied release directions stay on stair floors and cannot tunnel into shaft or through outer walls");
    }
    {
        for(int flight=0;flight<3;++flight) for(float lateral:{-.6f,0.f,.6f}) {
            auto c=heldMoon;
            const float start=126.f+flight*OfficeCorridor::edgeLength;
            const auto launch=OfficeCorridor::point(start,lateral);
            c.interact(launch,glm::normalize(OfficeCorridor::forward(flight)+glm::vec3(0,-.3f,0)));
            bool reached=false,safe=true;
            for(int tick=0;tick<120*12;++tick) {
                const auto previousPosition=c.moonPosition();c.update(1.f/120,eye);
                const auto delta=c.moonPosition()-previousPosition,v=c.moonVelocity();
                safe=safe && glm::length(glm::vec2(delta.x,delta.z))<.12f &&
                    glm::length(glm::vec2(v.x,v.z))<=6.001f;
                if(flight==0 && lateral==0.f && (tick==360 || tick==420 || tick==480)) {
                    const auto activeCorridor=corridor;corridor=c;
                    const auto watch=OfficeCorridor::point(139.5f,-1.2f);
                    shot(tick==360?"65-corner-entry.ppm":tick==420?"66-corner-round.ppm":"67-corner-exit.ppm",
                         watch,face(watch,OfficeCorridor::point(144)-glm::vec3(0,1,0)),false);
                    corridor=activeCorridor;
                }
                const float progress=c.moonRoute()+c.moonReturns()*OfficeCorridor::routeLength-start;
                if(progress>29.f) {reached=true;break;}
            }
            std::cout<<"corner "<<flight<<" lateral "<<lateral<<" reached "<<reached<<"\n";
            check(reached,"a downhill release clears the corner and reaches the next stair flight without another push");
            check(safe,"corner assistance preserves the speed cap and never snaps the moon position");
        }
    }
    {
        auto c=heldMoon;const auto launch=OfficeCorridor::point(126);
        c.interact(launch,down);c.update(35,eye);
        check(c.moonRoute()+c.moonReturns()*OfficeCorridor::routeLength>234.f && c.moonReturns()>0,
              "one downhill release continues around all three corners and returns without being pushed again");
    }
    float routes[3];glm::vec3 positions[3];int n=0;
    for(int fps:{30,60,144}) {
        auto c=rolling;
        for(int frame=0;frame<25*fps;++frame) c.update(1.f/fps,eye);
        check(c.moonReturns()>0,"rolling moon returns from above at every frame rate");
        positions[n]=c.moonPosition();routes[n++]=c.moonRoute();
    }
    check(std::abs(routes[0]-routes[1])<.002f && std::abs(routes[1]-routes[2])<.002f,"fixed-step moon matches at 30/60/144 fps");
    check(glm::distance(positions[0],positions[1])<.002f && glm::distance(positions[1],positions[2])<.002f,"free sphere position matches across frame rates");
    for(int frame=0;frame<5000;++frame) {
        corridor.update(.01f,eye);
        if(corridor.moonReturns()>0 && OfficeCorridor::localStation(corridor.moonRoute())>10.5f && OfficeCorridor::localStation(corridor.moonRoute())<13.f) break;
    }
    check(corridor.moonReturns()>0,"moon emerges from upper landing after descending a full loop");
    shot("38-moon-returned.ppm",eye,face(eye,corridor.moonPosition()));
    corridor.interact(eye,face(eye,corridor.moonPosition()));
    check(corridor.moonState()==OfficeCorridor::MoonState::Held,"returning moon can be caught again");
    corridor.interact(eye,down);
    check(corridor.moonState()==OfficeCorridor::MoonState::Rolling && !corridor.finished(),"caught moon can be rolled again without ending room");
    {
        const auto saved=corridor;
        bool planeOnly=true;float realDepth=0;
        for(const auto& part:officeCabinet::parts()) {
            const auto h=part.size*.5f;
            for(float z:{part.center.z-h.z,part.center.z+h.z})
                planeOnly=planeOnly && std::abs((officeCabinet::centerZ-officeCabinet::plane+z)*officeCabinet::depth(1))<.001f;
            planeOnly=planeOnly && part.center.y-h.y>=-.0001f && part.center.y+h.y<2.4f;
            realDepth=std::max(realDepth,part.size.z);
        }
        check(planeOnly && realDepth>.6f,"solid cabinet has real depth and compresses into submillimeter upright paint without floor fragments");
        const auto& wav=officePanelAudio::wave();
        check(wav.size()==8864 && std::string(reinterpret_cast<const char*>(wav.data()),4)=="RIFF", "original plywood cue has a valid bounded PCM container");
        corridor=heldMoon;
        const float base=-OfficeCorridor::loopDrop-OfficeCorridor::flightDrop;
        const auto launch=OfficeCorridor::point(142);
        const auto side=glm::vec3(-2,base+1.65f,-36.9f);
        const auto front=glm::vec3(0,base+1.65f,-35.8f);
        OfficeCorridor latched;
        const auto solidStop=latched.resolve({0,base+1.65f,-35.5f},{0,base+1.65f,-36.8f},&grounded);
        check(solidStop.z> -36.2f && latched.cabinetFlatness()==0,"intact cabinet blocks walking at its visible front without flattening");
        latched.interact(side,face(side,latched.panelGrip(side)));
        check(!latched.panelUnlatched() && latched.panelAngle()==0,"empty-hand E cannot open latched panel");
        auto closedSide=latched.resolve(side,{-2,side.y,-38},&grounded);
        check(closedSide.z> -37 && !latched.panelGripAimed(side,face(side,latched.panelGrip(side))),
              "closed side wall hides the exit and does not expose an active grip");
        const auto cupboard=latched.resolve({1.9f,base+1.65f,-31.8f},{1.9f,base+1.65f,-34.3f},&grounded);
        check(glm::distance(cupboard,glm::vec3(1.9f,base+1.65f,-34.3f))<.01f,"removed archive cupboard leaves its entire former footprint walkable");
        auto propMoon=heldMoon;
        const auto propLaunch=glm::vec3(2.1f,base+1.65f,-35.1f);
        propMoon.interact(propLaunch,glm::normalize(glm::vec3(0,-.3f,1)));
        bool cupboardPassed=false;
        for(int i=0;i<120;++i) {
            propMoon.update(1.f/120,propLaunch);
            if(propMoon.moonVelocity().z>.1f && propMoon.moonPosition().z> -32.5f) {cupboardPassed=true;break;}
        }
        check(cupboardPassed && !propMoon.panelUnlatched(),
              "rolling moon crosses the removed cupboard footprint without an invisible collision");
        // Release a held moon through the real E interaction for the aimed experiment.
        corridor=heldMoon;corridor.interact(launch,down);
        for(int i=0;i<360 && !corridor.panelUnlatched();++i) {
            corridor.update(1.f/120,launch);
        }
        check(corridor.panelUnlatched() && corridor.moonPosition().z> -36.2f,"moon hits the solid cabinet front and starts the reveal");
        check(corridor.moonVelocity().z>0 && corridor.cabinetFlatness()==0 && corridor.panelAngle()==0,
              "first impact reflects the moon without instantly replacing or opening the cabinet");
        const auto revealEye=glm::vec3(-1.65f,base+1.65f,-34.5f);
        shot("46-cabinet-solid.ppm",revealEye,face(revealEye,{0,base+1.2f,-36.8f}),false);
        corridor.update(officeCabinet::collapseSeconds*.5f,launch);
        check(std::abs(corridor.cabinetFlatness()-.5f)<.001f && corridor.panelAngle()==0,"depth folds halfway before the panel hinge moves");
        corridor.interact(side,face(side,corridor.panelGrip(side)));
        check(!corridor.panelGripAimed(side,face(side,corridor.panelGrip(side))),"E cannot pull the panel while the cabinet is still folding");
        const auto halfway=corridor.cabinetFlatness();corridor.update(0,launch);
        check(corridor.cabinetFlatness()==halfway,"pause also freezes the depth reveal");
        shot("47-cabinet-folding.ppm",revealEye,face(revealEye,{0,base+1.2f,-36.8f}),false);
        for(int i=0;i<60;++i) corridor.update(1.f/60,launch);
        check(corridor.cabinetFlatness()==1 && std::abs(corridor.panelAngle()-2.5f)<.01f && !corridor.finished(),"flattening completes before leaving a persistent gap without finishing");
        shot("48-cabinet-painted.ppm",revealEye,face(revealEye,{0,base+1.2f,-36.8f}),false);
        auto closeRelease=heldMoon;
        closeRelease.interact({0,base+1.65f,-35.9f},down);
        check(closeRelease.panelUnlatched(),"releasing close to the visible cabinet registers the swept launch collision");
        auto grazing=heldMoon;
        const auto grazeAt=glm::vec3(-1.2f,base+1.65f,-36.08f);
        grazing.interact(grazeAt,glm::normalize(glm::vec3(1,-.3f,-.2f)));
        bool lightContact=false;
        for(int i=0;i<120;++i) {
            grazing.update(1.f/120,grazeAt);
            if(grazing.moonVelocity().z>0 && grazing.moonPosition().z< -36.f && std::abs(grazing.moonPosition().x)<1.1f) { lightContact=true;break; }
        }
        check(lightContact && !grazing.panelUnlatched(),"weak glancing contact reflects physically without releasing the latch");
        const auto angle=corridor.panelAngle();corridor.update(0,launch);
        check(corridor.panelAngle()==angle,"pause freezes panel motion");
        check(!corridor.panelGripAimed(front,face(front,corridor.panelGrip(front))),"painted front cannot activate the occluded rear grip");
        check(corridor.panelGripAimed(side,face(side,corridor.panelGrip(side))),"side approach sees and reaches the actual grip");
        auto at=drive(corridor,launch,OfficeCorridor::point(142,-1.8f),60);
        at=drive(corridor,at,side,60);
        shot("42-panel-ajar-side.ppm",side,face(side,{0,base+1.25f,-37.2f}),false);
        const auto back=glm::vec3(-2.05f,base+1.65f,-36.9f);
        shot("44-panel-plywood-back.ppm",back,face(back,{-1.2f,base+1.25f,-36.95f}),false);
        auto sideways=corridor.resolve(side,{-2,side.y,-37.55f},&grounded);
        check(sideways.z> -37.f,"solid wall closes the former side gap even beside the unlatched panel");
        sideways=corridor.resolve(sideways,{0,side.y,-38.3f},&grounded);
        check(sideways.z> -37.2f && !corridor.finished(),"inset painting cannot be bypassed around its left edge");
        const auto hidden=glm::vec3(-2,base+1.65f,-38.4f);
        check(!corridor.panelGripAimed(hidden,face(hidden,corridor.panelGrip(hidden))),"alcove side wall occludes rear grip interaction");
        const auto obstacle=corridor.resolve(front,{0,front.y,-40.3f},&grounded);
        check(obstacle.z> -37.2f && !corridor.finished(),"ajar panel still blocks the player and exit");
        corridor.interact(side,face(side,corridor.panelGrip(side)));
        const auto opening=corridor;
        const auto blocker=glm::vec3(0,base+1.65f,-36.25f);
        corridor.update(2,blocker);
        check(corridor.panelAngle()<80,"opening panel stops before sweeping into the player");
        corridor.update(2,side);
        check(corridor.panelAngle()>85 && !corridor.finished(),"moving clear resumes opening without automatic exit");
        shot("43-panel-open.ppm",{-.55f,base+1.65f,-35.f},face({-.55f,base+1.65f,-35.f},{0,base+1.3f,-39.5f}),false);
        at=drive(corridor,at,{- .5f,base+1.65f,-36.f},60);
        at=drive(corridor,at,{- .5f,base+1.65f,-38.1f},60);
        check(!corridor.finished(),"walking behind the cupboard reaches the service passage without ending the office");
        shot("62-compact-passage.ppm",at,glm::normalize(glm::vec3(-.5f,-.25f,-1)),false);
        at=drive(corridor,at,{-.5f,base+1.65f,-39.7f},60);
        shot("64-compact-doorway.ppm",at,glm::normalize(glm::vec3(-1,-.15f,0)),false);
        const auto firstView=glm::vec3(-3.5f,base+1.65f,-39.7f);
        at=drive(corridor,at,{-1.9f,base+1.65f,-39.7f},60);
        const auto walkingCorridor=corridor;
        shot("68-car-parked.ppm",at,face(at,corridor.carHandle(at)),false);
        const auto blockedCar=corridor.resolve(at,firstView,&grounded);
        check(glm::distance(blockedCar,firstView)>.6f,"parked car blocks walking through its body");
        check(!corridor.carAimed(at,{0,0,1}),"boarding requires aiming at the car handle");
        corridor.interact(at,face(at,corridor.carHandle(at)));
        const auto boarding=corridor;
        check(corridor.busy() && !corridor.finished(),"E boards the vehicle without completing the office immediately");
        auto resetRide=corridor;resetRide.enter();
        check(!resetRide.busy() && !resetRide.finished() && resetRide.carTime()<0,
              "F9 reset removes boarding and resets the parked vehicle route");
        const auto pausedEye=corridor.carEye();corridor.update(0,at);
        check(glm::distance(pausedEye,corridor.carEye())<.0001f && corridor.carTime()==0,"pause freezes boarding and the car clock");
        check(glm::distance(corridor.resolve(at,at+glm::vec3(3,2,0),&grounded),at)<.001f,
              "walking and jumping cannot move the player out of a departing vehicle");
        check(officeCar::fade(officeCar::sceneAt)==1 && officeCar::fade(0)==0 && officeCar::fade(1.5f)==0,
              "the exterior set switches only during full boarding blackout");
        corridor.update(officeCar::sceneAt,at);
        const auto black=shot("74-car-scene-transfer.ppm",at,{0,0,1},true);
        check(std::all_of(black.begin(),black.end(),[](unsigned char c){return c<3;}),
              "boarding blackout completely hides the scene replacement");
        corridor.update(2-officeCar::sceneAt,at);
        check(glm::distance(corridor.carEye(),officeShowcase::observation)<.001f,
              "boarding seats the player at the independent exterior alignment point");
        const auto view=glm::normalize(officeShowcase::focus-officeShowcase::observation);
        auto pixel=[&](glm::vec3 target,glm::vec2 size) {
            const auto vp=glm::perspective(glm::radians(68.f),size.x/size.y,.05f,600.f)*
                glm::lookAt(corridor.carEye(),corridor.carEye()+corridor.carDirection(),glm::vec3(0,1,0));
            const auto clip=vp*glm::vec4(target,1);
            return (glm::vec2(clip)/clip.w*.5f+.5f)*size;
        };
        for(int corner=0;corner<3;++corner) {
            const auto a=officeShowcase::corner(corner,corner);
            const auto b=officeShowcase::corner((corner+2)%3,corner);
            check(glm::distance(a,b)>10,"showcase landings really occupy different depths");
            for(const auto size:{glm::vec2(1280,800),glm::vec2(1920,1080),glm::vec2(2560,1080)})
                check(glm::distance(pixel(a,size),pixel(b,size))<.02f,
                      "staged exterior joins align at all three triangle vertices");
            const auto edgeA=officeShowcase::seamEdge(corner,corner);
            const int other=(corner+2)%3;
            const auto edgeB=officeShowcase::seamEdge(other,corner);
            for(int edge=0;edge<2;++edge) for(float lower:{0.f,.32f})
                for(const auto size:{glm::vec2(1280,800),glm::vec2(1920,1080),glm::vec2(2560,1080)})
                    check(glm::distance(pixel(edgeA[edge]-glm::vec3(0,lower*officeShowcase::routeScale(corner,corner),0),size),
                                        pixel(edgeB[edge]-glm::vec3(0,lower*officeShowcase::routeScale(other,corner),0),size))<.03f,
                          "top and bottom of the solid cut faces meet exactly in the initial view");
        }
        auto solidVisible=[&](int arm,int vertex) {
            const auto center=officeShowcase::corner(arm,vertex);
            const auto sample=center+officeShowcase::seamNormal(vertex)*(.55f*officeShowcase::routeScale(arm,vertex)*officeShowcase::seamSide(arm,vertex))-
                glm::vec3(0,.32f*officeShowcase::routeScale(arm,vertex),0);
            const auto q=pixel(sample,{1280,800});
            const int x=int(q.x),y=int(q.y);
            if(x<0 || x>=1280 || y<0 || y>=800) return false;
            const auto vp=glm::perspective(glm::radians(68.f),1.6f,.05f,600.f)*
                glm::lookAt(corridor.carEye(),corridor.carEye()+corridor.carDirection(),glm::vec3(0,1,0));
            auto ray=glm::inverse(vp)*glm::vec4((x+.5f)/640.f-1,(y+.5f)/400.f-1,1,1);
            const auto direction=glm::vec3(ray)/ray.w-corridor.carEye();
            const auto surface=corridor.carEye()+direction*((sample.y-corridor.carEye().y)/direction.y);
            const auto expected=vp*glm::vec4(surface,1);
            float observed=1;glReadPixels(x,y,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&observed);
            const bool matches=std::abs(observed-(expected.z/expected.w*.5f+.5f))<.000004f;
            if(!matches) {
                auto hit=glm::inverse(vp)*glm::vec4((x+.5f)/640.f-1,(y+.5f)/400.f-1,observed*2-1,1);
                hit/=hit.w;
                std::cout<<"solid depth mismatch arm "<<arm<<" vertex "<<vertex<<" at "<<x<<","<<y<<" time "<<corridor.carTime()
                         <<" hit "<<hit.x<<","<<hit.y<<","<<hit.z<<" expected "<<surface.x<<","<<surface.y<<","<<surface.z<<"\n";
            }
            return matches;
        };
        auto solidGap=[&](int vertex) {
            std::vector<glm::vec2> a,b;
            for(const auto q:officeShowcase::landingHalf(vertex,vertex)) a.push_back(pixel(q,{1280,800}));
            for(const auto q:officeShowcase::landingHalf((vertex+2)%3,vertex)) b.push_back(pixel(q,{1280,800}));
            float gap=-1e9f;
            for(const auto* polygon:{&a,&b}) for(size_t i=0;i<polygon->size();++i) {
                const auto e=(*polygon)[(i+1)%polygon->size()]-(*polygon)[i];
                const auto axis=glm::normalize(glm::vec2(-e.y,e.x));
                float amin=1e9f,amax=-1e9f,bmin=1e9f,bmax=-1e9f;
                for(auto v:a) { const float d=glm::dot(v,axis);amin=std::min(amin,d);amax=std::max(amax,d); }
                for(auto v:b) { const float d=glm::dot(v,axis);bmin=std::min(bmin,d);bmax=std::max(bmax,d); }
                gap=std::max(gap,std::max(bmin-amax,amin-bmax));
            }
            return gap;
        };
        const auto framed=shot("57-real-stairs-aligned.ppm",at,view,false);
        for(int vertex=0;vertex<3;++vertex) {
            check(std::abs(solidGap(vertex))<.03f,"complementary floor polygons touch without a gap or overlay in the first view");
            for(const int arm:{vertex,(vertex+2)%3})
                check(solidVisible(arm,vertex),"actual concrete underside on both halves is visible at its correct depth");
        }
        const auto firstRide=corridor;
        corridor=walkingCorridor;
        const auto otherBoard=at-glm::vec3(0,OfficeCorridor::loopDrop,0);
        corridor.interact(otherBoard,face(otherBoard,corridor.carHandle(otherBoard)));
        corridor.update(2,otherBoard);
        const auto otherExterior=shot("75-car-independent-exterior.ppm",otherBoard,view,false);
        check(corridor.busy() && difference(framed,otherExterior)<.0001,
              "boarding from another maze storey produces the same independent exterior set");
        corridor=firstRide;
        bool visibleStairs=true,walkablePitch=true;
        for(int arm=0;arm<3;++arm) {
            const auto points=officeShowcase::straightFlight(arm);
            const auto delta=points[2]-points[1];
            walkablePitch=walkablePitch && std::abs(delta.y)/glm::length(glm::vec2(delta.x,delta.z))<.6f;
            const auto world=(points[1]+points[2])*.5f;
            const auto q=pixel(world,{1280,800});
            const int index=(int(q.y)*1280+int(q.x))*3;
            visibleStairs=visibleStairs && index>=0 && index+2<int(framed.size());
            if(index>=0 && index+2<int(framed.size())) visibleStairs=visibleStairs && int(framed[index])+framed[index+1]+framed[index+2]>100;
        }
        check(visibleStairs && walkablePitch,"three long straight flights stay visible with ordinary stair slopes");
        check(officeShowcase::stepsPerFlight==40 && std::abs(officeShowcase::flightWidth-OfficeCorridor::halfWidth*2)<.001f,
              "exterior matches the walked maze's forty treads and base width");
        auto buildingCoverage=[]() {
            std::vector<float> depth(1280*800);
            glReadPixels(0,0,1280,800,GL_DEPTH_COMPONENT,GL_FLOAT,depth.data());
            return std::count_if(depth.begin(),depth.end(),[](float d){return d<.9999f;})/float(depth.size());
        };
        const float firstCoverage=buildingCoverage();
        std::cout<<"building coverage first "<<firstCoverage<<"\n";
        check(firstCoverage>.6f,"company building and courtyard frame the staged staircase");
        const auto holdEye=corridor.carEye(),holdLook=corridor.carDirection();
        corridor.update(7,at);
        check(glm::distance(corridor.carEye(),holdEye)<.001f && glm::dot(corridor.carDirection(),holdLook)>.9999f,
              "the aligned Penrose view remains available for over eight seconds after the fade");
        const auto lip=glm::vec3(0,base+1.65f,-37.2f);
        check(glm::distance(officeStairSpace::point(lip+glm::vec3(0,0,.001f)),
                            officeStairSpace::point(lip-glm::vec3(0,0,.001f)))<.02f,
              "the playable cupboard passage remains continuous before boarding");

        const auto stepsBefore=corridor.descendedSteps();
        const auto sideView=glm::vec3(-7,base+1.65f,-39.7f);
        corridor.update(13.f,at);
        check(corridor.carEye().x<officeStairSpace::observation.x-3.f,
              "car follows the lateral curve before leaving the building");
        for(int corner=0;corner<3;++corner) {
            const auto a=officeShowcase::corner(corner,corner),b=officeShowcase::corner((corner+2)%3,corner);
            check(glm::distance(pixel(a,{1280,800}),pixel(b,{1280,800}))>20,
                  "slow lateral vehicle movement reveals the separate exterior landing depths");
            check(solidGap(corner)>20,"side view opens an actual air gap between the solid floor polygons");
        }
        const auto separated=shot("58-real-stairs-side.ppm",at,view,false);
        for(int vertex=0;vertex<3;++vertex) for(const int arm:{vertex,(vertex+2)%3})
            check(solidVisible(arm,vertex),"separated concrete halves remain visible at their distinct depths");
        const float sideCoverage=buildingCoverage();
        std::cout<<"building coverage side "<<sideCoverage<<"\n";
        check(sideCoverage>.6f,"side observation retains the company facade and courtyard");
        check(difference(framed,separated)>.025,"lateral movement exposes the fixed exterior stair seam");
        check(!corridor.finished() && corridor.descendedSteps()==stepsBefore,
              "level balcony reveals do not add stair loops or automatically complete the office");
        auto walkingBay=walkingCorridor;
        const auto railing=walkingBay.resolve(sideView,sideView+glm::vec3(0,0,6),&grounded);
        check(railing.z< -37.4f && grounded,"vehicle bay railing blocks walking into the shaft");
        const auto lowerView=sideView-glm::vec3(0,OfficeCorridor::loopDrop,0);
        check(std::abs(OfficeCorridor::floorAt(lowerView)-(base-OfficeCorridor::loopDrop))<.001f,
              "each repeated balcony retains its own landing height");
        auto balconyMoon=heldMoon;
        balconyMoon.interact(sideView,{0,-.3f,.953939f});
        bool railBounce=false;
        for(int i=0;i<240;++i) {
            balconyMoon.update(1.f/120,sideView);
            if(balconyMoon.moonVelocity().z<-.1f) railBounce=true;
        }
        check(railBounce && balconyMoon.moonPosition().z< -37.21f && balconyMoon.moonPosition().y>base,
              "rolling moon stays on the balcony and rebounds from its rail");
        auto walkAt=drive(walkingBay,at,{-1.9f,base+1.65f,-42.8f},60);
        walkAt=drive(walkingBay,walkAt,{-9.3f,base+1.65f,-42.8f},60);
        walkAt=drive(walkingBay,walkAt,{-9.3f,base+1.65f,-39.3f},60);
        check(!walkingBay.finished(),"the former walking exit no longer skips boarding and the reveal");
        corridor.update(officeCar::revealAt-corridor.carTime(),at);
        shot("69-car-separated.ppm",at,view,false);
        corridor.update(5,at);
        shot("70-car-departure.ppm",at,view,false);
        check(!corridor.finished(),"the departing car keeps the stairwell visible before the Home transition");
        corridor.update(officeCar::cityAt-corridor.carTime(),at);
        check(!corridor.finished(),"leaving the stairwell starts a city drive instead of ending the office");
        const auto cityStart=corridor.carEye();
        corridor.update(7,at);
        shot("71-car-city-street.ppm",at,view,false);
        corridor.update(7,at);
        shot("72-car-city-crossing.ppm",at,view,false);
        corridor.update(6,at);
        shot("73-car-city-blocks.ppm",at,view,false);
        check(!corridor.finished() && glm::distance(corridor.carEye(),OfficeTrafficPuzzle::stopEye())<.01f,
              "city drive stops at unsolved traffic puzzle");
        corridor.update(120,at);check(!corridor.finished(),"time cannot skip city puzzles");
        for(int fps:{30,60,144}) {
            auto ride=boarding;bool continuous=true,clearPortal=true;
            auto previousEye=ride.carEye(),previousDirection=ride.carDirection();
            for(int tick=0;tick<int(OfficeTrafficPuzzle::stopAt*fps)+2;++tick) {
                ride.update(1.f/fps,at);
                continuous=continuous && glm::distance(ride.carEye(),previousEye)<.32f && glm::dot(ride.carDirection(),previousDirection)>.98f;
                const auto car=ride.trafficActive()?ride.traffic().model(ride.carTime()):officeCar::carModel(ride.carTime());
                for(float x:{-1.f,1.f}) for(float z:{-2.2f,2.2f}) {
                    const auto q=glm::vec3(car*glm::vec4(x,0,z,1));clearPortal=clearPortal && officeCity::vehicleClear(q,.1f) && q.z< -47.4f;
                }
                previousEye=ride.carEye();previousDirection=ride.carDirection();
            }
            check(continuous && clearPortal,"vehicle camera stays continuous and car corners clear the building portal");
            check(!ride.finished() && glm::distance(ride.carEye(),OfficeTrafficPuzzle::stopEye())<.002f,"same traffic stop at 30/60/144 fps");
        }
        for(int fps:{30,60,144}) {
            auto c=heldMoon;c.interact(launch,down);
            for(int i=0;i<fps*3;++i) c.update(1.f/fps,launch);
            check(c.panelUnlatched() && c.cabinetFlatness()==1 && std::abs(c.panelAngle()-2.5f)<.01f,"moon flattening and resting angle agree across frame rates");
        }
        const auto other=side+glm::vec3(0,OfficeCorridor::loopDrop,0);
        auto c=opening;
        check(c.panelGripAimed(other,face(other,c.panelGrip(other))),"repeated floors share the unlatched panel state");
        c.enter();
        check(!c.panelUnlatched() && c.cabinetFlatness()==0 && c.panelAngle()==0 && !c.finished(),"stair restart restores solid cabinet latch and completion");
        corridor=saved;
    }
    GLuint fbo,color,depth;glGenFramebuffers(1,&fbo);glGenTextures(1,&color);glGenRenderbuffers(1,&depth);
    for(auto size:{glm::ivec2(1280,720),glm::ivec2(2560,1080),glm::ivec2(1080,2340)}) {
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);glBindTexture(GL_TEXTURE_2D,color);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,size.x,size.y,0,GL_RGB,GL_UNSIGNED_BYTE,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,color,0);
        glBindRenderbuffer(GL_RENDERBUFFER,depth);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,size.x,size.y);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
        check(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"stair moon size target ready");
        glViewport(0,0,size.x,size.y);
        const auto vp=glm::perspective(glm::radians(68.f),float(size.x)/size.y,.05f,600.f)*glm::lookAt(eye,eye+glm::vec3(0,0,-1),glm::vec3(0,1,0));
        corridor.draw(vp,eye,{0,0,-1},renderer,hud,1,size.x,size.y);
        check(hud.saveFrame((output/("stair-moon-"+std::to_string(size.x)+"x"+std::to_string(size.y)+".ppm")).string(),size.x,size.y),"stair moon size capture saved");
        check(glGetError()==GL_NO_ERROR,"stair moon size has no GL errors");
    }
    glBindFramebuffer(GL_FRAMEBUFFER,0);glDeleteFramebuffers(1,&fbo);glDeleteTextures(1,&color);glDeleteRenderbuffers(1,&depth);
    glViewport(0,0,1280,800);
}

}
double officeTime() { return frames/60.; }
int officeKey(GLFWwindow*,int key) { return (walking && key==GLFW_KEY_W) || (carKey && key==carKey) || (sprintKey && key==sprintKey)?GLFW_PRESS:GLFW_RELEASE; }
int officeAttrib(GLFWwindow* w,int attr) { return attr==GLFW_FOCUSED?GLFW_TRUE:glfwGetWindowAttrib(w,attr); }
GLFWmonitor* officeMonitor() { return nullptr; }
void officeTitle(GLFWwindow*,const char* title) {
    inOffice=std::string(title).find("| Office |")!=std::string::npos;
    inHome=std::string(title).find("Home")!=std::string::npos;
}
void officePoll() {
    ++frames;
    if(schoolShortcutMode) {
        if(inOffice) {schoolShortcutVerified=sceneFor<OfficeRoom>(window).room.phase()==OfficeRoom::Phase::Corridor;glfwSetWindowShouldClose(window,1);}
        else press(GLFW_KEY_F9);
        if(frames>120){check(false,"school F9 timeout");glfwSetWindowShouldClose(window,1);}
        return;
    }
    if(frames>25000) { check(false,"team loop timeout"); glfwSetWindowShouldClose(window,1); return; }
    if(inHome) {
        check(glm::distance(sceneFor<HomeRoom>(window).player.eyePosition(),HomeRoom::spawnEye)<.05f,"Home spawn after automatic transition");
        check(p1Verified && p2Verified && p3Verified,"actual callbacks solve all three city puzzles before Home");
        homeTransitionVerified=true;press(GLFW_KEY_F9);
        return;
    }
    if(!inOffice) return;
    auto& scene=sceneFor<OfficeRoom>(window);
    if(homeTransitionVerified) {
        stairRestartVerified=scene.room.phase()==OfficeRoom::Phase::Corridor && !scene.room.corridor().panelUnlatched()
            && scene.room.corridor().panelAngle()==0 && !scene.room.escaped()
            && scene.room.corridor().moonState()==OfficeCorridor::MoonState::Sky
            && !scene.room.corridor().roadPuzzles().started && !scene.room.corridor().traffic().connected
            && glm::distance(scene.player.eyePosition(),OfficeCorridor::point(6))<.05f;
        check(stairRestartVerified,"actual F9 after Home resets stair spawn moon latch and escape");
        glfwSetWindowShouldClose(window,1);return;
    }
    if(frames==1) {
        scene.player=Player({0,1.65f,5.1f},0);
        press(GLFW_KEY_E);
        check(scene.room.phase()==OfficeRoom::Phase::Working,"real E callback starts work");
    }
    if(frames==30) press(GLFW_KEY_ESCAPE);
    if(frames==60) {
        check(scene.pause->isPaused() && scene.room.nightAmount()<.2f,"pause stops sunset");
        press(GLFW_KEY_ESCAPE);
    }
    if(frames==120)
        check(glm::distance(scene.player.eyePosition(),glm::vec3(0,1.25f,3.35f))<.01f,
              "real loop physically seats player on chair");
    if(frames==300)
        check(glm::distance(scene.player.eyePosition(),glm::vec3(0,1.65f,5.1f))<.01f,
              "real loop returns standing player after work");
    if(frames==330) {
        check(scene.room.phase()==OfficeRoom::Phase::Night,"real update finishes work");
        scene.player=Player({1.8f,1.65f,3.3f},std::atan2(-1.8f,1.21f));
        press(GLFW_KEY_E);
        check(!scene.room.monitorOn() && scene.room.actionCount()==2,"real E operates monitor");
    }
    if(frames==480) {
        press(GLFW_KEY_E);
        check(scene.room.monitorOn() && scene.room.actionCount()==3,"real repeated action advances approach");
    }
    if(frames==630) {
        scene.player=Player({0,1.65f,5.1f},0);
        press(GLFW_KEY_E);
    }
    if(frames>=1020 && frames<=4140 && (frames-1020)%240==0) {
        if(frames==1020) check(scene.room.nightAmount()==0 && scene.room.phase()==OfficeRoom::Phase::Day,
                             "real repeat work cycles night to day");
        const int prop=((frames-1020)/240)%8;
        const glm::vec3 eyes[]{{.95f,1.65f,.45f},{-3.5f,1.65f,1.6f},{-3.4f,1.65f,3.6f},{3.3f,1.65f,3.5f}};
        const float yaw[]{glm::pi<float>(),-glm::half_pi<float>(),-glm::half_pi<float>(),glm::half_pi<float>()};
        if(prop<4) scene.player=Player(eyes[prop],yaw[prop]);
        else {
            const auto& item=workProps[prop-4];
            const auto aim=glm::normalize(item.target-item.eye);
            scene.player=Player(item.eye,std::atan2(aim.x,-aim.z));
            scene.player.look(0,0);
            scene.player.look(0,(-glm::radians(12.f)-std::asin(aim.y))/.0025f);
            check(std::wstring(scene.room.interactionLabel(item.eye,scene.player.viewDirection())).find(item.name)!=std::wstring::npos,
                  "real player aims at the intended work prop");
        }
        const int before=scene.room.actionCount();
        press(GLFW_KEY_E);
        check(prop==3?scene.room.phase()==OfficeRoom::Phase::Drinking:scene.room.actionCount()==before+1,
              "real E operates new props in daylight");
    }
    if(frames==4380) {
        check(scene.room.roomArrived(),"real varied interactions complete gradual approach");
        check(scene.room.printCount()>0 && scene.room.coffeeCount()>0,"real callbacks operate printer and coffee");
        scene.player=Player({0,1.65f,.5f},std::atan2(.8f,1.35f));
        press(GLFW_KEY_E);
    }
    if(frames==4460) {
        check(scene.room.phase()==OfficeRoom::Phase::Connected,"real E connects windows");
        scene.player=Player({0,1.65f,.5f},0);
        walking=true;sprintKey=GLFW_KEY_LEFT_SHIFT;
    }
    if(frames==4490) {
        check(scene.player.eyePosition().z< -2.5f,"real left Shift accelerates company movement");
        sprintKey=GLFW_KEY_RIGHT_SHIFT;
    }
    if(frames==4520) {
        walking=false;sprintKey=0;
        check(scene.player.eyePosition().z<-scene.room.twinDistance(),"real WASD crosses window gap");
        scene.player=Player(scene.room.twinPoint({3.8f,1.65f,6.5f}),std::atan2(.6f,1.25f));
        press(GLFW_KEY_E);
        check(scene.room.phase()==OfficeRoom::Phase::ExitOpening,"real E opens twin-only exit");
    }
    if(frames==4600) {
        check(scene.room.phase()==OfficeRoom::Phase::ExitReady,"real twin exit finishes opening");
        scene.player=Player(scene.room.twinPoint({3.8f,1.65f,6.5f}),0);
        walking=true;
    }
    static bool reachedLanding=false;
    if(frames>=4601 && !reachedLanding) {
        static int turn=0,aimedTurn=-1;
        const glm::vec3 route[]{{officePassage::doorX,1.65f,5.1f},{-3.5f,1.65f,5.1f},
                                {-3.5f,1.65f,-1},{0,1.65f,-1}};
        const auto eye=scene.player.eyePosition(),origin=stairOrigin(scene.room);
        if(glm::distance(eye,origin+route[turn])<.12f && ++turn==4) reachedLanding=true;
        if(!reachedLanding) {
            const auto offset=origin+route[turn]-eye;
            if(aimedTurn!=turn) {
                scene.player=Player(eye,std::atan2(offset.x,-offset.z));aimedTurn=turn;
            }
            walking=true;return;
        }
    }
    if(reachedLanding && scene.room.phase()==OfficeRoom::Phase::Corridor) {
        static int index=0,doorWait=0;static bool aiming=false;
        const glm::vec3 targets[]{OfficeCorridor::point(36),OfficeCorridor::point(72),OfficeCorridor::point(108),
            OfficeCorridor::point(114.2f),OfficeCorridor::point(114,-5.5f),OfficeCorridor::point(114),OfficeCorridor::point(132),
            OfficeCorridor::point(142),{-2,-27.15f,-36.9f},{-.5f,-27.15f,-36.f},{-.5f,-27.15f,-38.1f},
            {-.5f,-27.15f,-39.7f},{-1.9f,-27.15f,-39.7f}};
        const auto worldEye=scene.player.eyePosition();
        const auto eye=worldEye-stairOrigin(scene.room);
        if(index<13 && glm::distance(eye,targets[index])<.15f) {
            // Reach the flat cabinet landing before throwing. The removed
            // cupboard must not act as an accidental bank shot for this route.
            if(index!=7 || scene.room.corridor().panelUnlatched()) { ++index;aiming=false; }
        }
        if(index==4 && !corridorLoopVerified) {
            corridorLoopVerified=scene.room.corridor().loops()==1;
            check(corridorLoopVerified && scene.room.corridor().descendedSteps()==120 && scene.room.corridor().doorAmount()==0,
                  "real three-flight descent returns to 3F and only unlocks room");
        }
        if(index==4 && scene.room.corridor().doorAmount()<1) {
            walking=false;aiming=false;
            if(doorWait++==0) {
                const auto heading=glm::normalize(OfficeCorridor::doorHandle(eye)-eye);
                scene.player=Player(worldEye,std::atan2(heading.x,-heading.z));press(GLFW_KEY_E);
            }
            return;
        }
        if(index==5 && scene.room.corridor().moonState()==OfficeCorridor::MoonState::Sky) {
            const auto heading=glm::normalize(OfficeCorridor::skyMoon(eye)-eye);
            scene.player=Player(worldEye,std::atan2(heading.x,-heading.z));scene.player.look(0,0);
            scene.player.look(0,(-glm::radians(12.f)-std::asin(heading.y))/.0025f);press(GLFW_KEY_E);
            check(scene.room.corridor().moonState()==OfficeCorridor::MoonState::Held,"real E grabs moon from facility window");aiming=false;
        }
        if(index==7 && !scene.room.corridor().panelUnlatched() && glm::distance(eye,targets[7])<.15f) {
            static bool released=false;
            walking=false;
            if(!released) {
                scene.player=Player(worldEye,0);press(GLFW_KEY_E);released=true;
                check(scene.room.corridor().moonState()==OfficeCorridor::MoonState::Rolling,"real E rolls moon toward landing cabinet");
            }
            return;
        }
        if(index==9 && scene.room.corridor().panelAngle()<85) {
            walking=false;aiming=false;
            if(!scene.room.corridor().panelGripAimed(eye,officeStairSpace::direction(eye,scene.player.viewDirection()))) {
                const auto heading=glm::normalize(scene.room.corridor().panelGrip(eye)-eye);
                scene.player=Player(worldEye,std::atan2(heading.x,-heading.z));scene.player.look(0,0);
                scene.player.look(0,(-glm::radians(12.f)-std::asin(heading.y))/.0025f);
            }
            if(scene.room.corridor().panelGripAimed(eye,officeStairSpace::direction(eye,scene.player.viewDirection()))) press(GLFW_KEY_E);
            return;
        }
        if(index>=13) {
            walking=false;
            if(!scene.room.corridor().busy()) {
                const auto heading=glm::normalize(scene.room.corridor().carHandle(eye)-eye);
                scene.player=Player(worldEye,std::atan2(heading.x,-heading.z));scene.player.look(0,0);
                scene.player.look(0,(-glm::radians(12.f)-std::asin(heading.y))/.0025f);
                press(GLFW_KEY_E);
                check(scene.room.corridor().busy(),"real E boards the company escape vehicle");
            }
            if(scene.room.carControls()) {
                const auto& c=scene.room.corridor();const auto& t=c.traffic();const auto& r=c.roadPuzzles();carKey=0;
                p1Verified |= t.finished();p2Verified |= r.bridgeBuilt;p3Verified |= r.billboardOpen;
                static double mx=0,my=0;
                auto mouse=[&](float dx,float dy){auto callback=glfwSetCursorPosCallback(window,nullptr);glfwSetCursorPosCallback(window,callback);if(callback){callback(window,mx,my);mx+=dx;my+=dy;callback(window,mx,my);}};
                auto aimCar=[&](glm::vec3 target){const auto d=glm::normalize(target-c.carEye());const auto view=c.carDirection();
                    mouse(std::remainder(std::atan2(d.x,-d.z)-std::atan2(view.x,-view.z),glm::two_pi<float>())/.0025f,(std::asin(view.y)-std::asin(d.y))/.0025f);};
                if(!r.started) {
                    if(t.stage==OfficeTrafficPuzzle::Stage::Stopped){aimCar(t.mirrorCenter(c.carTime()));press(GLFW_KEY_E);mouse(-t.mirrorAngle/.0025f,0);press(GLFW_KEY_E);}
                    if(t.stage==OfficeTrafficPuzzle::Stage::Stopped || t.stage==OfficeTrafficPuzzle::Stage::Reversing)carKey=GLFW_KEY_S;
                } else if(r.parked() && r.boarding<=0) {
                    static int step=0;static bool board=false;
                    if(r.stage==OfficeRoadPuzzles::Stage::Billboard && !board){board=true;step=0;}
                    auto walkTo=[&](glm::vec3 target){if(glm::distance(r.foot,target)<.09f)return true;aimCar(target);carKey=GLFW_KEY_W;return false;};
                    if(step==0){aimCar(r.door());press(GLFW_KEY_E);if(r.onFoot)++step;}
                    else if(step==1){if(walkTo({-27,-40,board?-221.f:-179.f}))++step;}
                    else if(step==2){aimCar(r.control(board?3:1));press(GLFW_KEY_E);if(r.heldControl)++step;}
                    else if(step==3){mouse(board?-r.boardAngle/.0025f:-r.panelSide/.006f,0);press(GLFW_KEY_E);step=board?7:4;}
                    else if(step==4){if(walkTo({-27,-40,-182}))++step;}
                    else if(step==5){aimCar(r.control(2));press(GLFW_KEY_E);if(r.heldControl)++step;}
                    else if(step==6){mouse(-r.panelHeight/.006f,0);press(GLFW_KEY_E);++step;}
                    else if(step==7){if(walkTo(r.carEye()+glm::vec3(2.5f,0,-.42f)))++step;}
                    else if(step==8){aimCar(r.door());press(GLFW_KEY_E);if(!r.onFoot)++step;}
                    else {aimCar(r.carEye()+glm::vec3(0,0,-10));carKey=GLFW_KEY_W;}
                }
            }
            return;
        }
        if(!aiming) {
            const auto heading=glm::normalize(targets[index]-eye);
            scene.player=Player(worldEye,std::atan2(heading.x,-heading.z));aiming=true;
        }
        walking=true;
    }


}
int main(int argc,char** argv) {
    output=argc>1?argv[1]:".";
    std::filesystem::create_directories(output);
    if(!glfwInit()) return 2;
    glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3); glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    window=glfwCreateWindow(1280,800,"Office checks",nullptr,nullptr);
    if(!window) return 3;
    glfwMakeContextCurrent(window); glewExperimental=GL_TRUE;
    if(glewInit()!=GLEW_OK) return 4;
    while(glGetError()!=GL_NO_ERROR) {}
    if(argc>2 && std::string(argv[2])=="--stairs-only") {
        { OfficeRoom entrance;check(entrance.initialize(),"focused office entrance initializes");solve(entrance,false); }
        corridorChecks();glfwDestroyWindow(window);glfwTerminate();
        std::cout<<checks<<" checks, "<<failures<<" failures\n";return failures?1:0;
    }

    glfwSwapInterval(0); glEnable(GL_DEPTH_TEST);
    {
        OfficeRoom room;
        check(room.initialize(),"office initializes");
        solve(room,true);
    }
    for(bool night:{false,true}) {
        OfficeRoom props;
        check(props.initialize(),"work props initialize");
        if(night) {
            const glm::vec3 chairEye{0,1.65f,5.1f};
            props.interact(chairEye,glm::normalize(glm::vec3(0,.7f,3.4f)-chairEye));
            tick(props,6.6f);
        }
        for(const auto& item:workProps) {
            const auto aim=glm::normalize(item.target-item.eye);
            const auto before=props.actionCount();
            check(std::wstring(props.interactionLabel(item.eye,aim)).find(item.name)!=std::wstring::npos,"day/night prop prompt matches aim");
            props.interact(item.eye,aim);
            props.interact(item.eye,aim);
            check(props.actionCount()==before+1,"new prop advances once and ignores rapid repeat");
            props.update(item.captureTime,item.eye,aim);
            const auto close=props.windowView(item.eye,aim);
            const auto closeDistance=glm::distance(close.eye,item.target);
            check(props.inspectingWindow() && closeDistance<glm::distance(item.eye,item.target)-.1f,
                  "first-person gesture leans within reach of its target");
            bool grounded=false;
            check(glm::distance(props.resolveMovement(item.eye,item.eye+glm::vec3(1,0,0),&grounded),item.eye)<.001f,
                  "leaning holds the body in place");
            props.update(0,item.eye,aim);
            check(props.windowView(item.eye,aim).eye==close.eye,"paused hand gesture keeps its view");
            if(!night) capture(props,item.image,item.eye,item.target);
            props.update(1.6f,item.eye,aim);
            check(!props.inspectingWindow() && props.windowView(item.eye,aim).eye==item.eye,"gesture returns normal view and control");
            props.interact(item.eye,aim);
            check(props.actionCount()==before+2,"new prop can be reused");
            props.update(2.3f,item.eye,aim);
        }
    }
    {
        OfficeRoom paced;
        check(paced.initialize(),"approach preview initializes");
        const glm::vec3 eye{0,1.65f,.4f},aim{0,0,-1};
        const glm::vec3 monitorEye{1.8f,1.65f,3.3f},monitorAim=glm::normalize(glm::vec3(0,1.15f,2.09f)-monitorEye);
        auto windowPixels=[&](int action) {
            capture(paced,("approach-"+std::to_string(action)+".ppm").c_str(),eye,eye+aim);
            std::array<unsigned char,48*32*3> pixels{};
            glReadPixels(616,384,48,32,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
            return pixels;
        };
        const auto empty=windowPixels(0);
        for(int n=1;n<=18;++n) {
            paced.interact(monitorEye,monitorAim);
            paced.update(.86f,eye,aim);
            const float early= paced.twinDistance();
            paced.update(1.4f,eye,aim);
            check(n<=6?early>paced.twinDistance():early==paced.twinDistance(),
                  "distant motion is still moving at 0.86 seconds, visible motion has settled");
            if(n==5) check(windowPixels(n)==empty,"opposite office is still outside the window view after five actions");
            if(n==6) check(windowPixels(n)!=empty,"opposite office enters the rendered window after six actions");
            if(n==12 || n==17 || n==18) windowPixels(n);
        }
        check(paced.roomArrived() && std::abs(paced.twinDistance()-1.8f)<.001f,"accelerated approach stops at the walkable window");
    }
    {
        OfficeRoom board;
        const auto& item=workProps[3];
        const auto aim=glm::normalize(item.target-item.eye);
        for(int i=0;i<3;++i) {
            board.interact(item.eye,aim);
            board.update(2.1f,item.eye,aim);
        }
        check(std::wstring(board.interactionLabel(item.eye,aim)).find(L"새 업무")!=std::wstring::npos,"three completed cards offer a new batch");
        board.interact(item.eye,aim);
        board.update(2.1f,item.eye,aim);
        board.interact(item.eye,aim);
        check(board.inspectingWindow() && board.actionCount()==4,"three-card hand return is one uninterrupted action");
        board.update(1.2f,item.eye,aim);
        check(!board.inspectingWindow() && std::wstring(board.interactionLabel(item.eye,aim)).find(L"완료 칸")!=std::wstring::npos,"control returns after replacing the three cards");
    }
    {
        OfficeRoom alternate;
        for(int i=0;i<OfficeRoom::approachSteps;++i) {
            alternate.interact({0,1.65f,5.1f},glm::normalize(glm::vec3(0,-.95f,-1.7f)));
            tick(alternate,6.6f);
            check(alternate.nightAmount()==(i%2?0.f:1.f),"work repeatedly alternates day and night");
        }
        check(alternate.roomArrived() && alternate.actionCount()==OfficeRoom::approachSteps,"work alone can bring twin closer each time");
    }
    {
        const glm::vec3 eyes[]{{0,1.65f,5.1f},{1.8f,1.65f,3.3f},{.95f,1.65f,.45f},
                               {-3.5f,1.65f,1.6f},{-3.4f,1.65f,3.6f},{3.3f,1.65f,3.5f}};
        const glm::vec3 targets[]{{0,.7f,3.4f},{0,1.15f,2.09f},{.95f,1.2f,1.9f},
                                  {-5.05f,1.4f,1.6f},{-4.8f,1.3f,3.6f},{4.8f,1.1f,3.5f}};
        for(int first=0;first<6;++first) {
            OfficeRoom unordered;
            for(int n=0;n<6;++n) {
                const int action=(first+6-n)%6;
                unordered.interact(eyes[action],glm::normalize(targets[action]-eyes[action]));
                tick(unordered,6.6f);
                check(unordered.actionCount()==n+1,"every action can start a fresh room and follow any other action");
            }
        }
        OfficeRoom noWork;
        for(int i=0;i<OfficeRoom::approachSteps;++i) {
            const int action=1+i%5;
            noWork.interact(eyes[action],glm::normalize(targets[action]-eyes[action]));
            tick(noWork,6.6f);
        }
        check(noWork.roomArrived() && noWork.nightAmount()==0,"all progress can be made without working first or at all");
        noWork.interact({0,1.65f,.5f},glm::normalize(glm::vec3(.8f,-.55f,-1.35f)));
        check(noWork.phase()==OfficeRoom::Phase::Opening,"free action order still unlocks the crossing");
        OfficeRoom motion;
        check(motion.initialize(),"motion capture room initializes");
        const auto aim=glm::normalize(targets[0]-eyes[0]);
        motion.interact(eyes[0],aim);
        const auto initial=motion.windowView(eyes[0],aim);
        check(glm::distance(initial.eye,eyes[0])<.001f,"seating starts without camera teleport");
        tick(motion,.45f);
        const auto halfway=motion.windowView(eyes[0],aim);
        check(glm::distance(halfway.eye,eyes[0])>.1f && halfway.eye.y>1.25f,"walk around chair before sitting");
        tick(motion,1.4f);
        capture(motion,"09-seated-work.ppm",eyes[0],targets[0]);
        check(glm::distance(motion.windowView(eyes[0],aim).eye,glm::vec3(0,1.25f,3.35f))<.001f,
              "camera and physical seated pose agree");
        tick(motion,5);
        const auto coffeeAim=glm::normalize(targets[5]-eyes[5]);
        motion.interact(eyes[5],coffeeAim);
        const auto rest=glm::vec3(4.8f,1.02f,3.5f);
        check(motion.coffeeCount()==0 && motion.actionCount()==1,"coffee counts only after putting cup down");
        tick(motion,.3f);
        check(glm::distance(motion.coffeePose().center,rest)<.001f && motion.coffeePose().grip>0,"hand reaches before lifting cup");
        tick(motion,.6f);
        capture(motion,"10-coffee-lift.ppm",eyes[5],targets[5]);
        check(glm::distance(motion.coffeePose().center,rest)>.15f,"cup travels toward player");
        tick(motion,.9f);
        const auto sipping=motion.coffeePose();
        capture(motion,"11-coffee-sip.ppm",eyes[5],targets[5]);
        check(sipping.tilt>.5f && glm::distance(sipping.center,eyes[5])<.5f,"cup tilts at mouth for a sip");
        motion.update(0,eyes[5],coffeeAim);
        check(motion.coffeePose().center==sipping.center,"paused coffee does not advance");
        motion.interact(eyes[5],coffeeAim);
        tick(motion,.3f);
        check(motion.coffeePose().center==sipping.center,"sip holds briefly and repeated E does not restart it");
        tick(motion,.7f);
        capture(motion,"12-coffee-return.ppm",eyes[5],targets[5]);
        check(motion.coffeePose().tilt<sipping.tilt,"cup straightens while returning");
        tick(motion,1);
        check(motion.coffeeCount()==1 && motion.actionCount()==2 && !motion.inspectingWindow(),
              "coffee completes once and releases controls");
        check(motion.coffeePose().center==rest && motion.coffeePose().tilt==0 && motion.coffeePose().grip==0,
              "cup and hand return exactly to rest");
        capture(motion,"13-coffee-rest.ppm",eyes[5],targets[5]);
    }
    corridorChecks();
    check(runGame(window,Map::Office)==0,"real team loop finishes");
    check(corridorLoopVerified && homeTransitionVerified && stairRestartVerified,"real loop reaches Home and F9 restarts the full stair puzzle");
    check(glGetError()==GL_NO_ERROR,"team loop has no GL errors");
    schoolShortcutMode=true;inOffice=inHome=false;frames=0;carKey=0;walking=false;
    glfwSetWindowShouldClose(window,0);
    check(runGame(window,Map::School)==0 && schoolShortcutVerified,"real school F9 enters company stairs");
    glfwDestroyWindow(window); glfwTerminate();
    std::cout<<checks<<" checks, "<<failures<<" failures\n";
    return failures?1:0;
}
