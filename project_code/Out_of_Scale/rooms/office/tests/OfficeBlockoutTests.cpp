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
#include "../../../main.cpp"
#undef main
#include "../../school/SchoolPreview.cpp"
#include "../../../src/core/Player.cpp"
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
const glm::vec3 actionEyes[]{
    {0,1.65f,5.1f},{1.8f,1.65f,3.3f},{.95f,1.65f,.45f},{-3.5f,1.65f,1.6f},
    {-3.4f,1.65f,3.6f},{3.3f,1.65f,3.5f},workProps[0].eye,workProps[1].eye,
    workProps[2].eye,workProps[3].eye
};
const glm::vec3 actionTargets[]{
    {0,.7f,3.4f},{0,1.15f,2.09f},{.95f,1.2f,1.9f},{-5.05f,1.4f,1.6f},
    {-4.8f,1.3f,3.6f},{4.8f,1.1f,3.5f},workProps[0].target,workProps[1].target,
    workProps[2].target,workProps[3].target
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
    check(room.twinDistance()>1120 && room.twinDistance()<1130,"first action gently closes about 76 metres");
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
    check(!room.monitorOn() && room.actionCount()==2,"repeating monitor after its animation has no effect");
    check(std::wstring(room.interactionLabel(monitorEye,monitorAim)).find(L"사용 완료")!=std::wstring::npos,
          "used monitor displays completion instead of an E prompt");
    eye=walk(room,eye,{1.8f,1.65f,5.1f});
    eye=walk(room,eye,chairEye);
    room.interact(chairEye,chairAim);
    tick(room,6.6f);
    check(room.phase()==Phase::Night && room.nightAmount()==1 && room.actionCount()==2,
          "used chair cannot start work or change the time of day again");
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
        check(i==3?room.phase()==Phase::Drinking:room.actionCount()==count+1,"unused prop works at night");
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
    for(const auto& prop:workProps) {
        const float before=room.twinDistance();
        room.interact(prop.eye,glm::normalize(prop.target-prop.eye));
        check(!room.roomArrived(),"the window waits for the final approach to settle");
        if(room.actionCount()==OfficeRoom::approachSteps) {
            tick(room,.95f);
            check(room.roomArrived() && room.inspectingWindow() && room.passageOpening()==0,
                  "the bridge waits for the final hand gesture after arrival");
            tick(room,1.35f);
        } else {
            tick(room,2.3f);
        }
        check(room.twinDistance()<before,"each unused prop moves the room closer");
        if(screenshots && room.actionCount()==9) capture(room,"04-twin-near.ppm",windowEye,{0,1.5f,-8});
    }
    check(room.roomArrived() && std::abs(room.twinDistance()-1.8f)<.01f,"all ten distinct actions reach final distance");
    check(room.phase()==Phase::Opening && room.passageOpening()>0 && room.passageOpening()<1,
          "the window and bridge start opening automatically");
    blocked=room.resolveMovement(windowEye,{0,1.65f,-2},&grounded);
    check(blocked.z>-.7f,"the bridge blocks crossing while it unfolds");
    if(screenshots) capture(room,"05a-twin-connecting.ppm",windowEye,{0,1.15f,-7});
    tick(room,1.2f);
    check(room.phase()==Phase::Connected && room.passageOpening()==1,"the bridge connects without a window interaction");
    room.interact(monitorEye,monitorAim);
    check(room.actionCount()==OfficeRoom::approachSteps && std::abs(room.twinDistance()-1.8f)<.01f,"extra actions cannot overlap rooms");
    if(screenshots) {
        capture(room,"05-twin-arrived.ppm",windowEye,{0,1.5f,-7});
        capture(room,"07-source-wall.ppm",{2.5f,1.65f,5.5f},{3.8f,1.5f,8});
    }
    eye=walk(room,eye,{2.5f,1.65f,5.1f});
    eye=walk(room,eye,{2.5f,1.65f,.5f});
    eye=walk(room,eye,windowEye);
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
    constexpr float landingCenterZ=(officePassage::landingMinZ+officePassage::landingMaxZ)*.5f;
    const float passageStart=officePassage::darknessProgress({officePassage::doorX,1.65f,officePassage::doorZ});
    const float passageCorner=officePassage::darknessProgress(corner-origin);
    const float passageSeam=officePassage::darknessProgress(seam-origin);
    const float passageEnd=officePassage::darknessProgress({officePassage::stairWallX,1.65f,landingCenterZ});
    check(passageStart==0.f && passageCorner>passageStart && passageSeam>passageCorner && passageEnd==1.f,
          "darkness and sight restriction increase across both legs of the office passage");
    if(screenshots) {
        const auto entry=origin+glm::vec3(officePassage::doorX,1.65f,10.6f);
        capture(room,"45a-office-passage-entry.ppm",entry,corner);
    }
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
    if(screenshots) capture(room,"45c-office-passage-final-leg.ppm",eye,origin+glm::vec3(-3.5f,1.65f,-1.f));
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
        OfficePortableLight light;
        const glm::vec3 camera{0,1.65f,5};
        const auto vp=glm::perspective(glm::radians(68.f),1.6f,.05f,600.f)*glm::lookAt(camera,glm::vec3(0,1.65f,0),glm::vec3(0,1,0));
        auto scene=[&]() {
            glViewport(0,0,1280,800);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);
            renderer.begin(vp);renderer.drawBox({0,1.65f,0},{20,20,.2f},{.2f,.2f,.2f});
        };
        auto sample=[](int x,int y) { unsigned char pixel[3];glReadPixels(x,y,1,1,GL_RGB,GL_UNSIGNED_BYTE,pixel);return int(pixel[0])+pixel[1]+pixel[2]; };
        scene();const int before=sample(640,400),farBefore=sample(30,400);
        check(light.draw(vp,camera,{0,1.65f,1},.3f,1.25f),"lamp light shader compiles and renders");
        check(sample(640,400)>before+30,"nearby surface receives warm lamp light");
        check(sample(640,400)-before>sample(30,400)-farBefore+25,"lamp illumination decreases with distance");
        check(glIsEnabled(GL_DEPTH_TEST)==GL_TRUE,"lamp pass restores depth testing for signs and HUD");
        // Sample away from the halo so this measures light on the wall itself.
        const int oldSpill=sample(800,400);
        scene();const int unlitSpill=sample(800,400);
        check(light.draw(vp,camera,{0,1.65f,1},.3f,OfficePortableLight::roomStrength),"softened gameplay lamp light renders");
        const int newSpill=sample(800,400)-unlitSpill;
        check(newSpill>5 && newSpill<(oldSpill-unlitSpill)*.5f,"lamp still illuminates the room with less than half the previous spill");
        scene();const int covered=sample(640,400);
        check(light.draw(vp,camera,{0,1.65f,-2},.3f,1.25f),"occluded lamp pass renders");
        check(std::abs(sample(640,400)-covered)<3,"opaque wall hides lamp halo and back-facing spill");
        scene();
        const int centerWithoutBeam=sample(705,400),edgeWithoutBeam=sample(950,400);
        check(light.draw(vp,camera,{0,1.65f,1},.12f,.78f,{.62f,.48f,.25f},2.4f,{0,0,-1}),
              "tight work-lamp beam renders");
        check(sample(705,400)>centerWithoutBeam+15 && std::abs(sample(950,400)-edgeWithoutBeam)<=2,
              "work lamp lights its aim point while the outer portion of the wall stays dark");
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        renderer.begin(vp);
        renderer.drawBox({0,1.65f,-5},{20,20,.2f},{.2f,.2f,.2f});
        renderer.drawBox({-.45f,1.65f,3},{.52f,.55f,.15f},{.2f,.2f,.2f});
        const int nearBefore=sample(505,400),distantBefore=sample(760,400);
        check(light.limitVisibility(vp,camera,1.f),"short-range visibility pass renders");
        check(sample(505,400)>=nearBefore*.9f && sample(760,400)<distantBefore*.08f,
              "nearby footing stays visible while the distant wall fades to near black");
        check(glGetError()==GL_NO_ERROR,"light and visibility passes leave no OpenGL errors");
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
    const auto panelAt=OfficeCorridor::exitTarget(OfficeCorridor::point(34));
    for(const auto& view:std::vector<std::pair<const char*,glm::vec3>>{
        {"39-exit-before-light.ppm",{-.65f,-7.2f+1.65f,-30.5f}},
        {"40-exit-near.ppm",{-.65f,-7.2f+1.65f,-34.5f}},
        {"41-exit-side.ppm",{-2.f,-7.2f+1.65f,-36.9f}},
        {"45-exit-right-closed.ppm",{1.1f,-7.2f+1.65f,-36.2f}}})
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
    for(float lap:{-108.f,0.f,108.f}) for(int flight=0;flight<3;++flight) {
        const auto at=OfficeCorridor::point(lap+flight*36.f+20.f,1.6f);
        const glm::vec3 across{10.3923f-at.x,0,-18.f-at.z};
        for(float tilt:{-.42f,0.f,.42f}) {
            const auto view=glm::normalize(glm::normalize(across)+glm::vec3(0,tilt,0));
            shot(nullptr,at,view,false);
            std::array<float,96*64> depth;
            glReadPixels(592,368,96,64,GL_DEPTH_COMPONENT,GL_FLOAT,depth.data());
            check(std::none_of(depth.begin(),depth.end(),[](float value) { return value>=1.f; }),
                  "stairwell structure covers the shaft through each repeated flight");
        }
    }
    auto difference=[](const auto& a,const auto& b) {
        double total=0;for(size_t i=0;i<a.size();++i) total+=std::abs(int(a[i])-int(b[i]));return total/a.size()/255.;
    };
    const auto first=shot("61-landing-sign.ppm",OfficeCorridor::point(6),{1,0,0},false);
    int signInk=0;
    for(int y=430;y<620;++y) for(int x=450;x<830;++x) {
        const int i=(y*1280+x)*3;
        if(first[i]>15 && first[i+1]>15 && first[i+2]>15) ++signInk;
    }
    check(signInk>150,"3F lettering is faintly legible on the dark landing");
    const auto returned=shot(nullptr,OfficeCorridor::point(114),{1,0,0},false);
    check(difference(first,returned)<.005,"lower landing repeats the identical 3F view");
    for(float lap:{0.f,108.f}) for(float join:{2.5f,9.5f}) {
        const auto wall=shot(nullptr,OfficeCorridor::point(lap+join),{-1,0,0},false);
        auto greenBand=[&](int x,int channel) { return int(wall[(170*1280+x)*3+channel]); };
        bool continuous=true;
        for(int x=625;x<=655;++x) for(int channel=0;channel<3;++channel)
            continuous=continuous && std::abs(greenBand(x,channel)-greenBand(704,channel))<=3;
        check(continuous,"facility wall joins preserve the green band on both landings");
    }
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
    for(float doorwayOffset:{-.65f,0.f,.65f}) {
        const auto at=OfficeCorridor::point(114)+glm::vec3(0,0,doorwayOffset);
        shot(nullptr,at,{-1,0,0},false);
        float depth=1;glReadPixels(640,400,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);
        const float clearance=.05f*600.f/(600.f-depth*(600.f-.05f));
        check(clearance>5.f,"open facility doorway has no floor-marker board blocking the view");
    }
    shot("34b-facility-threshold.ppm",OfficeCorridor::point(114,-1.8f),{-1,0,0},false);
    eye=drive(corridor,eye,OfficeCorridor::point(114,-4.9f),60);
    corridor.interact(eye,face(eye,OfficeCorridor::ceilingLamp(eye)));
    check(!corridor.holdingLamp(),"the facility no longer contains the work lamp");
    const auto skyAim=face(eye,OfficeCorridor::skyMoon(eye));
    shot("35-facility-moon.ppm",eye,skyAim);
    corridor.interact(eye,skyAim);
    check(corridor.holdingMoon(),"E takes the moon from the intermediate room window");
    eye=drive(corridor,eye,OfficeCorridor::point(114),60);
    eye=drive(corridor,eye,OfficeCorridor::point(118.5f),60);
    const auto downhill=glm::normalize(glm::vec3(0,-.3f,-1));
    const auto launchEye=eye;
    corridor.interact(eye,downhill);
    check(corridor.moonState()==OfficeCorridor::MoonState::Rolling,"E rolls the moon into the dark flight");
    auto returnTrip=corridor;
    returnTrip.update(35,OfficeCorridor::point(114));
    check(returnTrip.moonReturns()>0 && returnTrip.exitReveal()==0 && returnTrip.exitAngle()==0,
          "the moon returns around the triangle without unlocking the exit");
    check(std::wstring(returnTrip.label(OfficeCorridor::point(114),{0,0,-1})).find(L"한 바퀴")!=std::wstring::npos,
          "the returning moon confirms the repeating stair route");
    {
        auto laps=corridor;
        const float startRoute=laps.moonRoute();
        const auto observer=OfficeCorridor::point(114,-4.9f);
        std::array<float,5> boost{},sight{OfficeCorridor{}.stairSightScale()};
        int nextLap=1;
        for(int frame=0;frame<60*180 && nextLap<=4;++frame) {
            laps.update(1.f/60,observer);
            const float travelled=laps.moonRoute()-startRoute+laps.moonReturns()*OfficeCorridor::routeLength;
            if(travelled<=nextLap*OfficeCorridor::routeLength+7.f) continue;
            boost[nextLap]=laps.stairAmbientBoost();
            sight[nextLap]=laps.stairSightScale();
            std::swap(corridor,laps);
            const auto name="36-lap-brightness-"+std::to_string(nextLap)+".ppm";
            shot(name.c_str(),eye,glm::normalize(glm::vec3(0,-.18f,1)),false);
            std::swap(corridor,laps);
            if(nextLap==1) {
                auto caughtMoon=laps;
                const auto catcher=caughtMoon.moonPosition()+glm::vec3(0,1,.9f);
                caughtMoon.interact(catcher,face(catcher,caughtMoon.moonPosition()));
                caughtMoon.update(3,catcher);
                check(caughtMoon.holdingMoon() && std::abs(caughtMoon.stairAmbientBoost()-.10f)<.002f,
                      "the light earned from a completed lap remains after catching the moon");
            }
            ++nextLap;
        }
        check(nextLap==5,"one unassisted moon roll can complete four circuits");
        check(boost[1]>.10f && boost[2]>boost[1]+.07f && boost[3]>boost[2]+.07f,
              "each completed lunar circuit raises the stair light");
        check(std::abs(boost[3]-.30f)<.002f && std::abs(boost[4]-boost[3])<.002f,
              "the fourth circuit cannot brighten the staircase past the cap");
        check(sight[1]>sight[0]+.16f && sight[2]>sight[1]+.16f && sight[3]>sight[2]+.16f &&
              std::abs(sight[3]-1.195f)<.002f && std::abs(sight[4]-sight[3])<.002f,
              "sight widens by perceptible steps and reaches the previous maximum on lap three");
        laps.enter();
        check(laps.stairAmbientBoost()==0.f && laps.stairSightScale()==.65f,
              "restarting the stage resets ambient brightness and sight range");
    }
    const auto unlit=shot("36-stairs-moon-ahead.ppm",eye,downhill,false);
    OfficeCorridor empty;
    std::swap(corridor,empty);
    const auto darkness=shot("36b-stairs-dark.ppm",eye,downhill,false);
    std::swap(corridor,empty);
    auto brightness=[](const auto& pixels) {
        double total=0;
        for(auto channel:pixels) total+=channel;
        return total/pixels.size();
    };
    check(brightness(darkness)<19 && brightness(unlit)>brightness(darkness)+8,
          "the stairs are nearly dark and the rolling moon reveals nearby surfaces");
    auto distantMoon=corridor;
    for(int frame=0;frame<240 && glm::distance(eye,distantMoon.moonPosition())<9.f;++frame)
        distantMoon.update(1.f/60,eye);
    check(glm::distance(eye,distantMoon.moonPosition())>7.4f,
          "the test moon rolls past the normal stair sight limit");
    std::swap(corridor,distantMoon);
    const auto distantAim=face(eye,corridor.moonPosition());
    const auto distantFrame=shot("36c-stairs-distant-moon.ppm",eye,distantAim,false);
    unsigned char moonPixel[3]{};
    glReadPixels(640,400,1,1,GL_RGB,GL_UNSIGNED_BYTE,moonPixel);
    check(moonPixel[0]>110 && moonPixel[1]>100,"rolling moon remains recognizable beyond the dark stair visibility limit");
    const auto facingAway=glm::normalize(glm::vec3(0,-.18f,1));
    const auto slightlyBrighter=shot("36d-stairs-ambient-while-rolling.ppm",eye,facingAway,false);
    std::swap(corridor,distantMoon);
    std::swap(corridor,empty);
    const auto ambientBaseline=shot("36e-stairs-ambient-at-rest.ppm",eye,facingAway,false);
    const auto darkAtSameAim=shot("36f-stairs-distant-before-moon.ppm",eye,distantAim,false);
    std::swap(corridor,empty);
    auto patchBrightness=[](const auto& frame,int left,int bottom,int width,int height) {
        double total=0;
        for(int y=bottom;y<bottom+height;++y) for(int x=left;x<left+width;++x) {
            const auto pixel=(y*1280+x)*3;
            total+=frame[pixel]+frame[pixel+1]+frame[pixel+2];
        }
        return total/(width*height*3);
    };
    check(patchBrightness(distantFrame,580,348,120,17)>patchBrightness(darkAtSameAim,580,348,120,17)+12,
          "moonlight reaches the tread below the distant orb, outside its bright silhouette");
    check(patchBrightness(distantFrame,605,510,65,30)<patchBrightness(darkAtSameAim,605,510,65,30)+3,
          "surfaces beyond the light pool remain dark");
    check(brightness(slightlyBrighter)>brightness(ambientBaseline)+.8,
          "the stair ambience lifts slightly even while looking away from the rolling moon");
    const auto catchEye=corridor.moonPosition()+glm::vec3(0,1,.9f);
    corridor.interact(catchEye,face(catchEye,corridor.moonPosition()));
    check(corridor.holdingMoon(),"the rolled moon can still be picked up");
    const auto mountStation=OfficeCorridor::routeLength+OfficeCorridor::lampStation;
    eye=drive(corridor,eye,OfficeCorridor::point(mountStation-.9f,-.45f),60);
    const auto lampAim=face(eye,OfficeCorridor::ceilingLamp(eye));
    corridor.interact(eye,lampAim);
    check(corridor.holdingMoon() && !corridor.holdingLamp(),"the mid-flight lamp requires free hands");
    corridor.interact(launchEye,downhill);
    corridor.update(.8f,eye);
    shot("37-mid-flight-work-lamp.ppm",eye,lampAim);
    check(std::wstring(corridor.label(eye,lampAim)).find(L"천장 스탠드 떼기")!=std::wstring::npos,
          "the work lamp is available midway down the flight");
    corridor.interact(eye,lampAim);
    check(corridor.holdingLamp() && corridor.moonState()==OfficeCorridor::MoonState::Rolling,
          "the lamp can be taken while the moon rolls");
    corridor.interact(eye,lampAim);
    check(!corridor.holdingLamp(),"E returns the lamp to its middle-flight mounting plate");
    corridor.interact(eye,lampAim);
    check(corridor.holdingLamp(),"the player can collect the remounted work lamp");
    corridor.interact(eye,downhill);
    check(corridor.holdingLamp(),"E on the stair floor keeps the lamp in hand");
    const auto heldLamp=corridor;

    {
        const auto saved=corridor;
        corridor=heldLamp;
        const float base=-OfficeCorridor::loopDrop-OfficeCorridor::flightDrop;
        const float exitX=officeStairSpace::exitX;
        const glm::vec3 front{exitX,base+1.65f,-35.5f};
        const auto aim=face(front,OfficeCorridor::exitTarget(front));
        const glm::vec3 beyond{exitX,front.y,-38.1f};
        OfficeCorridor dark;
        dark.update(2,front,aim);
        dark.interact(front,aim);
        check(dark.exitReveal()==0 && dark.exitAngle()==0,"an empty hand cannot reveal or open the exit");
        const auto closedPosition=dark.resolve(front,beyond,&grounded);
        check(closedPosition.z>officeStairSpace::exitZ,"hidden exit physically blocks crossing");
        const glm::vec3 distantEye{exitX,front.y,-33};
        corridor.update(2,distantEye,face(distantEye,OfficeCorridor::exitTarget(distantEye)));
        corridor.update(2,front,{1,0,0});
        check(corridor.exitReveal()==0,"distant or off-target lamp light cannot reveal the exit");
        corridor.update(.75f,front,aim);
        check(std::abs(corridor.exitReveal()-.5f)<.01f,"aligned lamp light progressively reveals the exit");
        shot("47-lamp-lit-exit-revealing.ppm",front,aim,false);
        corridor.interact(front,aim);
        corridor.update(0,front,aim);
        check(corridor.exitAngle()==0 && std::abs(corridor.exitReveal()-.5f)<.01f,
              "early E and paused time do not finish the reveal");
        corridor.update(.5f,front,{1,0,0});
        check(corridor.exitReveal()<.1f,"partial reveal fades when looking away");
        corridor.update(1.51f,front,aim);
        corridor.update(3,front,{1,0,0});
        check(corridor.exitReveal()==1 && corridor.exitAngle()==0,"full reveal persists and still requires E");
        check(corridor.resolve(front,beyond,&grounded).z>officeStairSpace::exitZ,
              "revealed door blocks crossing until opened");
        shot("48-lamp-lit-exit-ready.ppm",front,aim,false);
        corridor.interact(front,aim);
        const auto opening=corridor;
        corridor.update(1,front,aim);
        check(corridor.exitAngle()>85 && !corridor.finished(),"E opens the revealed door");
        shot("43-lamp-lit-exit-open.ppm",front,aim,false);
        const auto oldRoute=corridor.resolve({.72f,front.y,-35.6f},{.72f,front.y,-38.1f},&grounded);
        check(oldRoute.z>officeStairSpace::exitZ,"wall seals the former straight-ahead entrance");
        auto at=drive(corridor,front,beyond,60);
        check(glm::distance(at,beyond)<.1f && grounded && !corridor.finished(),
              "walking crosses the relocated threshold onto the supported floor");
        shot("62-compact-passage.ppm",at,glm::normalize(glm::vec3(-.5f,-.25f,-1)),false);
        const auto viewDistance=[] {
            float depth=1.f;
            glReadPixels(640,400,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);
            return .05f*600.f/(600.f-depth*(600.f-.05f));
        };
        shot(nullptr,beyond,{-1,0,0},false);
        check(std::abs(viewDistance()-1.3f)<.12f,"the left wall renders at its collision plane");
        auto pastDoorLeaf=beyond;
        pastDoorLeaf.z=-39.f;
        shot(nullptr,pastDoorLeaf,{1,0,0},false);
        check(std::abs(viewDistance()-(officeStairSpace::passageRight-exitX))<.12f,"the right wall renders consistently beyond the door leaf");
        check(!corridor.carAimed(beyond,face(beyond,corridor.carHandle(beyond))),
              "the car cannot be boarded through the closed side of the vestibule");
        const auto pressedAgainstWall=corridor.resolve(beyond,{-2.8f,beyond.y,beyond.z},&grounded);
        check(pressedAgainstWall.x>officeStairSpace::passageLeft,
              "the walkway partition blocks a premature turn through the wall");
        const auto overlook=officeOverlook::observation(base);
        const auto showcase=officeOverlook::showcaseModel(base);
        const auto inGallery=[&](glm::vec3 p){return glm::vec3(showcase*glm::vec4(p,1));};
        const auto focus=inGallery(officeShowcase::focus);
        const auto blockedStraight=corridor.resolve(at,overlook,&grounded);
        check(blockedStraight.z>officeOverlook::passageEnd && grounded,
              "the passage end wall prevents a straight walk to the balcony");
        const glm::vec3 entrance{exitX,base+1.65f,officeOverlook::guardEntryZ};
        const glm::vec3 guardEntry{officeOverlook::guardCenter,entrance.y,entrance.z};
        const glm::vec3 guardView{guardEntry.x,guardEntry.y,officeOverlook::guardExitZ};
        const glm::vec3 balconyGate{exitX,guardView.y,guardView.z};
        at=drive(corridor,drive(corridor,at,entrance,60),guardEntry,60);
        check(glm::distance(at,guardEntry)<.1f && officeOverlook::inGuardRoom(at),
              "the stair exit leads through the guard room entrance");
        at=drive(corridor,at,guardView,60);
        const auto gateStop=corridor.resolve(at,balconyGate,&grounded);
        check(gateStop.x>officeOverlook::passageRight && grounded,
              "the guard room shutter blocks the balcony before viewing CCTV");
        const auto deskStop=corridor.resolve({8.1f,at.y,-41.f},{9.6f,at.y,-41.f},&grounded);
        check(deskStop.x<8.75f && grounded,"the guard desk blocks movement at the edge of the room");
        const glm::vec3 board{corridor.carHandle(at).x+1.35f,at.y,-39.7f};
        corridor.interact(board,face(board,corridor.carHandle(board)));
        check(!corridor.busy(),"the car cannot be boarded before watching the guard monitors");
        const auto screens=face(at,{at.x,base+1.84f,officeGuard::screenZ});
        corridor.update(1.f,at,-screens);
        check(!corridor.guardViewed(),"entering the guard room without looking does not open the shutter");
        for(int channel=0;channel<officeGuard::channels;++channel) {
            corridor.update(.20f,at,screens);
            shot(channel==officeGuard::channels-1?"78-stair-guard-monitors.ppm":nullptr,at,screens,false);
        }
        check(corridor.guardViewed(),"looking at the monitor wall opens the balcony shutter");
        at=drive(corridor,drive(corridor,at,balconyGate,60),overlook,60);
        at=corridor.resolve(at,overlook,&grounded);
        check(glm::distance(at,overlook)<.06f && grounded && !corridor.busy(),
              "the marked Penrose observation point is reachable on foot through the exit");
        shot("76-penrose-walk-aligned.ppm",at,face(at,focus),false);
        check(viewDistance()>10,"the opened facade leaves the steps visible beyond the balcony rail");
        const auto overlookView=[&](glm::vec3 eye) {
            return glm::perspective(glm::radians(68.f),1.6f,.05f,600.f)*glm::lookAt(eye,focus,glm::vec3(0,1,0));
        };
        const auto alignment=[&](glm::vec3 eye,int vertex) {
            const auto vp=overlookView(eye);
            const auto a=vp*glm::vec4(inGallery(officeShowcase::corner(vertex,vertex)),1);
            const auto b=vp*glm::vec4(inGallery(officeShowcase::corner((vertex+2)%3,vertex)),1);
            return glm::length((glm::vec2(a)/a.w-glm::vec2(b)/b.w)*glm::vec2(640,400));
        };
        for(int vertex=0;vertex<3;++vertex)
            check(alignment(at,vertex)<.03f,"all three stairs align at the painted floor mark");
        const auto railStop=corridor.resolve(at,{at.x,at.y,officeStairSpace::balconyEdgeZ-2},&grounded);
        check(std::abs(railStop.z-(officeStairSpace::balconyEdgeZ+.25f))<.09f && grounded,
              "the front rail stops walking at the visible balcony edge");
        const float boardingX=corridor.carHandle(at).x+1.35f;
        const auto side=glm::vec3(boardingX,at.y,at.z);
        at=drive(corridor,at,side,60);
        at=corridor.resolve(at,side,&grounded);
        check(glm::distance(at,side)<.06f && grounded && !corridor.busy(),
              "the open deck supports a continuous sideways walk toward parking");
        for(int vertex=0;vertex<3;++vertex)
            check(alignment(at,vertex)>8.f,"sideways walking exposes depth behind each stair junction");
        shot("77-penrose-walk-separated.ppm",at,face(at,focus),false);
        check(viewDistance()>10,"the viewing opening stays clear along the sideways route");
        check(!corridor.carAimed(at,face(at,corridor.carHandle(at))),"car can be reached after the foot reveal");
        const auto firstView=glm::vec3(corridor.carHandle(at).x-.7f,base+1.65f,-39.7f);
        at=drive(corridor,at,{boardingX,base+1.65f,-39.7f},60);
        const auto walkingCorridor=corridor;
        shot("68-car-parked.ppm",at,face(at,corridor.carHandle(at)),false);
        check(std::abs(viewDistance()-glm::distance(at,corridor.carHandle(at)))<.22f,
              "the visible car handle aligns with its interaction target after the turn");
        shot("68b-car-park-return-view.ppm",at,glm::normalize(glm::vec3(.8f,.05f,.65f)),false);
        const auto blockedCar=corridor.resolve(at,firstView,&grounded);
        check(glm::distance(blockedCar,firstView)>.6f,"parked car blocks walking through its body");
        check(!corridor.carAimed(at,{0,0,1}),"boarding requires aiming at the car handle");
        corridor.interact(at,face(at,corridor.carHandle(at)));
        const auto boarding=corridor;
        check(corridor.busy() && !corridor.finished(),"E boards the vehicle without completing the office immediately");
        auto resetRide=corridor;resetRide.enter();
        check(!resetRide.busy() && !resetRide.finished() && resetRide.carTime()<0 && !resetRide.guardViewed(),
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
            const auto vp=officeCar::driverProjection(glm::perspective(glm::radians(68.f),size.x/size.y,.05f,600.f))*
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
            const auto vp=officeCar::driverProjection(glm::perspective(glm::radians(68.f),1.6f,.05f,600.f))*
                glm::lookAt(corridor.carEye(),corridor.carEye()+corridor.carDirection(),glm::vec3(0,1,0));
            const auto inverseVP=glm::inverse(vp);
            const auto eye=corridor.carEye();
            // A subpixel seam sample can round to the other side of the edge.
            for(int py=std::max(0,y-1);py<=std::min(799,y+1);++py) for(int px=std::max(0,x-1);px<=std::min(1279,x+1);++px) {
                const auto ray=inverseVP*glm::vec4((px+.5f)/640.f-1,(py+.5f)/400.f-1,1,1);
                const auto direction=glm::vec3(ray)/ray.w-eye;
                const auto surface=eye+direction*((sample.y-eye.y)/direction.y);
                const auto expected=vp*glm::vec4(surface,1);
                float observed=1;glReadPixels(px,py,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&observed);
                if(std::abs(observed-(expected.z/expected.w*.5f+.5f))<.000004f) return true;
            }
            std::cout<<"solid depth mismatch arm "<<arm<<" vertex "<<vertex<<" at "<<x<<","<<y<<" time "<<corridor.carTime()<<"\n";
            return false;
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
        for(float z:{-38.1f,-39.f,-39.7f}) {
            const glm::vec3 edge{officeStairSpace::passageLeft,base+1.65f,z};
            const glm::vec3 step{.002f,0,0};
            const float actual=glm::distance(officeStairSpace::galleryPoint(edge-step),
                                            officeStairSpace::galleryPoint(edge+step));
            check(std::abs(actual-.004f)<.0001f,"garage and boarding coordinates preserve the passage scale");
        }

        const auto stepsBefore=corridor.descendedSteps();
        const auto sideView=glm::vec3(-9.3f,base+1.65f,-39.7f);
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
        auto walkAt=drive(walkingBay,at,{boardingX,base+1.65f,-42.8f},60);
        walkAt=drive(walkingBay,walkAt,{-9.3f,base+1.65f,-42.8f},60);
        walkAt=drive(walkingBay,walkAt,{-9.3f,base+1.65f,-39.3f},60);
        check(glm::distance(walkAt,glm::vec3(-9.3f,base+1.65f,-39.3f))<.1f && !walkingBay.finished(),
              "foot traffic reaches the far end without skipping the car and city puzzles");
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
            auto c=heldLamp;
            for(int frame=0;frame<fps*2;++frame) c.update(1.f/fps,front,aim);
            check(c.exitReveal()==1 && c.exitAngle()==0,"lamp light reveal completes across frame rates");
        }
        auto c=opening;
        c.enter();
        check(c.exitReveal()==0 && c.exitAngle()==0 && !c.holdingLamp() && !c.finished(),"stair restart restores the mounted lamp and resets the exit");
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
        check(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"stair lamp size target ready");
        glViewport(0,0,size.x,size.y);
        const auto vp=glm::perspective(glm::radians(68.f),float(size.x)/size.y,.05f,600.f)*glm::lookAt(eye,eye+glm::vec3(0,0,-1),glm::vec3(0,1,0));
        corridor.draw(vp,eye,{0,0,-1},renderer,hud,1,size.x,size.y);
        check(hud.saveFrame((output/("stair-lamp-"+std::to_string(size.x)+"x"+std::to_string(size.y)+".ppm")).string(),size.x,size.y),"stair lamp size capture saved");
        check(glGetError()==GL_NO_ERROR,"stair lamp size has no GL errors");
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
        stairRestartVerified=scene.room.phase()==OfficeRoom::Phase::Corridor && scene.room.corridor().exitReveal()==0
            && scene.room.corridor().exitAngle()==0 && !scene.room.escaped()
            && !scene.room.corridor().holdingLamp()
            && scene.room.corridor().moonState()==OfficeCorridor::MoonState::Sky
            && !scene.room.corridor().roadPuzzles().started && !scene.room.corridor().traffic().connected
            && glm::distance(scene.player.eyePosition(),OfficeCorridor::point(6))<.05f;
        check(stairRestartVerified,"actual F9 after Home resets stair spawn, lamp, exit and escape");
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
        check(!scene.room.monitorOn() && scene.room.actionCount()==2,"real repeated E leaves the used monitor off");
    }
    if(frames==630) {
        scene.player=Player({0,1.65f,5.1f},0);
        press(GLFW_KEY_E);
    }
    if(frames>=1020 && frames<=2700 && (frames-1020)%240==0) {
        if(frames==1020) check(scene.room.nightAmount()==1 && scene.room.phase()==OfficeRoom::Phase::Night,
                             "real repeated E leaves the used chair idle");
        const int prop=(frames-1020)/240;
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
              "real E operates unused props at night");
    }
    if(frames==4380) {
        check(scene.room.roomArrived(),"real varied interactions complete gradual approach");
        check(scene.room.printCount()>0 && scene.room.coffeeCount()>0,"real callbacks operate printer and coffee");
    }
    if(frames==4460) {
        check(scene.room.phase()==OfficeRoom::Phase::Connected,"the main game loop connects rooms automatically");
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
            OfficeCorridor::point(114.2f),OfficeCorridor::point(114,-4.9f),OfficeCorridor::point(114),OfficeCorridor::point(118.5f),
            OfficeCorridor::point(OfficeCorridor::routeLength+OfficeCorridor::lampStation-.9f,-.45f),
            {officeStairSpace::exitX,-27.15f,-35.25f},
            {officeStairSpace::exitX,-27.15f,-38.1f},
            {officeStairSpace::exitX,-27.15f,officeOverlook::guardEntryZ},
            {officeOverlook::guardCenter,-27.15f,officeOverlook::guardEntryZ},
            {officeOverlook::guardCenter,-27.15f,officeOverlook::guardExitZ},
            {officeStairSpace::exitX,-27.15f,officeOverlook::guardExitZ},
            officeOverlook::observation(-28.8f),
            {officeCar::handle(-28.8f).x+1.35f,-27.15f,officeStairSpace::observationZ},
            {officeCar::handle(-28.8f).x+1.35f,-27.15f,-39.7f}};
        const auto worldEye=scene.player.eyePosition();
        const auto eye=worldEye-stairOrigin(scene.room);
        constexpr int targetCount=int(std::size(targets));
        if(index<targetCount && glm::distance(eye,targets[index])<.15f &&
           (index!=6 || scene.room.corridor().moonState()==OfficeCorridor::MoonState::Rolling) &&
           (index!=7 || scene.room.corridor().holdingLamp()) &&
           (index!=8 || scene.room.corridor().exitAngle()>85) &&
           (index!=12 || scene.room.corridor().guardViewed())) {
            ++index;aiming=false;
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
        if(index==5 && !scene.room.corridor().holdingMoon()) {
            const auto heading=glm::normalize(OfficeCorridor::skyMoon(eye)-eye);
            scene.player=Player(worldEye,std::atan2(heading.x,-heading.z));scene.player.look(0,0);
            scene.player.look(0,(-glm::radians(12.f)-std::asin(heading.y))/.0025f);press(GLFW_KEY_E);
            check(scene.room.corridor().holdingMoon(),"real E takes the moon from the facility");aiming=false;
        }
        if(index==6 && glm::distance(eye,targets[6])<.15f) {
            walking=false;
            scene.player=Player(worldEye,0);press(GLFW_KEY_E);
            check(scene.room.corridor().moonState()==OfficeCorridor::MoonState::Rolling,"real E rolls the moon into the dark flight");
            return;
        }
        if(index==7 && glm::distance(eye,targets[7])<.15f) {
            walking=false;
            const auto heading=glm::normalize(OfficeCorridor::ceilingLamp(eye)-eye);
            scene.player=Player(worldEye,std::atan2(heading.x,-heading.z));scene.player.look(0,0);
            scene.player.look(0,(-glm::radians(12.f)-std::asin(heading.y))/.0025f);press(GLFW_KEY_E);
            check(scene.room.corridor().holdingLamp(),"real E detaches the lamp midway down the first flight");
            return;
        }
        if(index==8 && glm::distance(eye,targets[8])<.15f) {
            static bool exitPressed=false;
            walking=false;
            const auto heading=glm::normalize(OfficeCorridor::exitTarget(eye)-eye);
            if(!aiming) {
                scene.player=Player(worldEye,std::atan2(heading.x,-heading.z));scene.player.look(0,0);
                scene.player.look(0,(-glm::radians(12.f)-std::asin(heading.y))/.0025f);
                aiming=true;
            }
            if(!exitPressed && scene.room.corridor().exitReveal()==1) {
                check(scene.room.corridor().holdingLamp(),
                      "real player reveals the exit while still holding the lamp");
                press(GLFW_KEY_E);exitPressed=true;
            }
            return;
        }
        if(index==12 && glm::distance(eye,targets[12])<.15f) {
            walking=false;
            scene.player=Player(worldEye,glm::pi<float>());
            return;
        }
        if(index>=targetCount) {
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
                    if(t.stage==OfficeTrafficPuzzle::Stage::Stopped) {
                        aimCar(t.mirrorCenter(c.carTime()));
                        if(!t.connected && t.lean<t.targetLean) carKey=GLFW_KEY_D;
                        else if(!t.connected) press(GLFW_KEY_E);
                        else carKey=GLFW_KEY_S;
                    } else if(t.stage==OfficeTrafficPuzzle::Stage::Reversing) carKey=GLFW_KEY_S;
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
            check(props.actionCount()==before+1 && !props.inspectingWindow(),"used hand prop cannot restart its gesture");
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
        for(int n=1;n<=OfficeRoom::approachSteps;++n) {
            // Let each delayed action finish before measuring another step.
            const int action=n%OfficeRoom::approachSteps;
            paced.interact(actionEyes[action],glm::normalize(actionTargets[action]-actionEyes[action]));
            if(action==0) paced.update(OfficeRoom::workDuration,eye,aim);
            if(action==5) paced.update(OfficeRoom::coffeeDuration,eye,aim);
            paced.update(.86f,eye,aim);
            const float early= paced.twinDistance();
            paced.update(1.4f,eye,aim);
            if(action!=0 && action!=5)
                check(n<=4?early>paced.twinDistance():early==paced.twinDistance(),
                      "distant motion is still moving at 0.86 seconds, visible motion has settled");
            if(n==3) check(paced.twinDistance()>600 && windowPixels(n)==empty,
                           "opposite office is outside the window view after three actions");
            if(n==4) check(paced.twinDistance()<600 && windowPixels(n)!=empty,
                           "opposite office enters the rendered window after four actions");
            if(n==7 || n==9 || n==10) windowPixels(n);
        }
        check(paced.roomArrived() && std::abs(paced.twinDistance()-1.8f)<.001f,"accelerated approach stops at the walkable window");
        for(int fps:{30,60,144}) {
            OfficeRoom motion;motion.interact(monitorEye,monitorAim);
            float previous=motion.twinDistance(),first=0,last=0,peak=0;
            for(int i=0;i<int(std::ceil(2.2f*fps));++i) {
                motion.update(1.f/fps,eye,aim);
                const float speed=(previous-motion.twinDistance())*fps;
                if(i==0)first=speed;last=speed;peak=std::max(peak,speed);
                check(speed>=-.001f,"eased room approach never moves away");previous=motion.twinDistance();
            }
            check(first<peak*.02f && last<peak*.02f,"opposite room starts and settles without full-speed snapping");
            const float resting=motion.twinDistance();motion.update(0,eye,aim);
            check(motion.twinDistance()==resting,"paused approach does not drift");
        }

    }
    {
        const auto& eyes=actionEyes;
        const auto& targets=actionTargets;
        const int total=OfficeRoom::approachSteps;
        const glm::vec3 windowEye{0,1.65f,.5f};
        const auto windowAim=glm::normalize(glm::vec3(.8f,-.55f,-1.35f));
        for(int first=0;first<total;++first) {
            OfficeRoom unordered;
            for(int n=0;n<total;++n) {
                const int action=(first+n)%total;
                const auto aim=glm::normalize(targets[action]-eyes[action]);
                if(n==total-1) {
                    unordered.interact(windowEye,windowAim);
                    check(unordered.phase()!=OfficeRoom::Phase::Opening,"nine distinct actions cannot unlock the window");
                }
                unordered.interact(eyes[action],aim);
                tick(unordered,6.6f);
                check(unordered.actionCount()==n+1 && unordered.roomArrived()==(n==total-1),
                      "any prop can start or finish the ten-action approach");
                const float distance=unordered.twinDistance();
                unordered.interact(eyes[action],aim);
                check(!unordered.inspectingWindow(),"used prop cannot restart an animation");
                tick(unordered,6.6f);
                check(unordered.actionCount()==n+1 && unordered.twinDistance()==distance,
                      "used prop cannot change action count or distance");
            }
            check(unordered.phase()==OfficeRoom::Phase::Connected,"every action order connects the rooms automatically");
        }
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
