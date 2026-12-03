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
    OfficeTrafficPuzzle arrival;
    const auto designEye=arrival.virtualEye(0,0);
    const auto direct=arrival.stopEye();
    for(float side:{-1.97f,1.97f}) {
        check(arrival.curbAmount(arrival.edgeError(direct,designEye,side))==0 &&
              arrival.curbAmount(arrival.edgeError(designEye,designEye,side))==1,
              "naked eye sees loose ink and aligned reflection sees a full kerb");
        float last=0;int partial=0;
        for(int step=0;step<=100;++step) {
            const float off=1.f-step/100.f;
            const auto eye=arrival.virtualEye(-.10f*off,.060f*off);
            const float amount=arrival.curbAmount(arrival.edgeError(eye,designEye,side));
            if(step>0) check(amount>=last-.0001f && amount-last<.12f,"each kerb gains relief continuously while swivelling");
            if(amount>.05f && amount<.95f) ++partial;
            last=amount;
        }
        check(partial>=25,"intermediate kerb relief spans a substantial portion of mirror travel");
    }
    for(int fps:{30,60,144}) {
        OfficeTrafficPuzzle p;p.update(0,47,0);p.holdingMirror=true;
        p.mirrorYaw=-.032f;p.mirrorPitch=.016f;
        for(int i=0;i<fps;++i)p.update(1.f/fps,47,0);
        check(!p.aligned() && p.roadPreview==0,"holding a near miss never reveals pavement");
        p.look(-p.mirrorYaw/.0025f,p.mirrorPitch/.0025f);
        p.update(1.f/fps,47,0);
        check(p.aligned() && p.roadPreview>0 && p.roadPreview<.05f,"alignment starts from an empty road");
        for(int i=1;i<fps/2;++i)p.update(1.f/fps,47,0);
        check(p.roadPreview>.55f && p.roadPreview<.63f && !p.connected,"halfway reveal remains optical");
        const float frozen=p.roadPreview;p.update(0,47,0);
        check(p.roadPreview==frozen,"pause freezes preview");
        p.look(-40,24);
        for(int i=0;i<fps/2;++i)p.update(1.f/fps,47,0);
        check(p.roadPreview==0 && !p.connected,"losing alignment withdraws the preview");
    }
    for(float side:{-1.97f,1.97f}) {
        bool hasSeparatedJoint=false;
        for(int joint=1;joint<int(arrival.threadCuts.size())-1;++joint) {
            const auto target=arrival.threadTarget(arrival.threadCuts[joint],side);
            for(float t:{0.f,.35f,.7f,1.f}) {
                const auto a=arrival.threadPoint(arrival.carrier(joint-1,side),target,designEye,t);
                const auto b=arrival.threadPoint(arrival.carrier(joint,side),target,designEye,t);
                if(t==0 && glm::distance(a,b)>3.f &&
                   glm::distance(glm::normalize(a-direct),glm::normalize(b-direct))>.06f) hasSeparatedJoint=true;
                check(glm::distance(glm::normalize(a-designEye),glm::normalize(b-designEye))<.00001f &&
                      (t<1 || (glm::distance(target,a)<.0001f && glm::distance(target,b)<.0001f)),
                      "actual ribbon ends share a mirror sightline and land on the same road edge");
            }
        }
        check(hasSeparatedJoint,"each road edge has independently separated foreground and background paint");
    }
    for(float side:{-2.06f,2.06f}) for(int i=0;i<=40;++i) {
        const auto end=arrival.threadTarget(-6.f+6.f*i/40.f,side);
        const auto ink=arrival.plinthPoint(end,designEye);
        const float surfaceY=officeCity::ground+arrival.apronSurface+arrival.apronRise(ink.x,0);
        check(ink.x>=arrival.apronToeX && ink.x<=arrival.wallX &&
              ink.z>=arrival.apronFromZ && ink.z<=arrival.apronToZ &&
              ink.y>surfaceY && ink.y-surfaceY<.01f,"the painted strips sit on the concrete apron");
    }
    // A conservative world-space envelope includes the landing, treads, rail and feet.
    bool landingClear=true;
    OfficeTrafficPuzzle turning;turning.stage=OfficeTrafficPuzzle::Stage::Reversing;
    const glm::vec2 low{turning.apronToeX-.08f,-120.4f},high{turning.wallX,turning.railCornerZ+.08f};
    for(int step=0;step<=300;++step) {
        turning.reverseDistance=turning.reverseLength*step/300.f;
        const auto car=turning.model(47);
        const glm::vec2 center{car[3].x,car[3].z},across{car[0].x,car[0].z},along{car[2].x,car[2].z};
        bool separated=false;
        for(const auto axis:{glm::vec2(1,0),glm::vec2(0,1),glm::normalize(across),glm::normalize(along)}) {
            const float carRadius=1.1f*std::abs(glm::dot(across,axis))+2.3f*std::abs(glm::dot(along,axis));
            const float landingRadius=glm::dot(glm::abs(axis),(high-low)*.5f);
            separated |= std::abs(glm::dot(center-(low+high)*.5f,axis))>carRadius+landingRadius;
        }
        landingClear &= separated;
    }
    check(landingClear,"the entire reversing car clears the stair and balustrade through the turn");
    const glm::vec3 farCorner(-14.5f,officeCity::ground+.23f,-106.5f);
    const auto painted=OfficeTrafficPuzzle::wallPoint(farCorner,designEye,0);
    const auto forming=OfficeTrafficPuzzle::wallPoint(farCorner,designEye,.5f);
    const auto sight=glm::normalize(farCorner-designEye);
    check(painted.x<forming.x && forming.x<farCorner.x &&
          glm::distance(glm::normalize(painted-designEye),sight)<.0001f &&
          glm::distance(glm::normalize(forming-designEye),sight)<.0001f &&
          OfficeTrafficPuzzle::wallPoint(farCorner,designEye,1)==farCorner,
          "the painted corner gains depth along its mirror sightline and lands on the driveable bend");
    for(float t:{0.f,.25f,.5f,.75f,1.f}) {
        for(float side:{-1.97f,1.97f}) {
            const glm::vec3 curb{-19,officeCity::ground+.078f,-112+side};
            const auto nearEdge=arrival.plinthPoint(curb,designEye,t);
            const auto farEdge=arrival.wallPoint(curb,designEye,t);
            check(glm::distance(glm::normalize(nearEdge-designEye),glm::normalize(farEdge-designEye))<.00001f,
                  "painted kerb and loading ramp keep one mirror contour throughout formation");
        }
        const glm::vec3 sill{-10.33f,officeCity::ground+4.49f,-116.5f};
        const auto image=arrival.wallPoint(sill,designEye,t);
        const auto surface=designEye+(sill-designEye)*((arrival.wallX-designEye.x)/(sill.x-designEye.x));
        const auto backing=arrival.wallBacking(surface,designEye,t);
        check(glm::distance(glm::normalize(image-designEye),glm::normalize(sill-designEye))<.00001f &&
              glm::distance(glm::normalize(backing-designEye),glm::normalize(sill-designEye))<.00001f &&
              image.x<backing.x,"painted workshop and masonry keep the same sightline without hiding the sill");
    }
    check(glm::distance(arrival.reverseAt(1),glm::vec3(-14.5f,-40,-106.5f))<.001f &&
          arrival.departAt(0)==arrival.reverseAt(1),"the reversing car follows the inner bend into its turning bay");
    check(arrival.seatEye(officeCar::sceneAt)==officeCar::cityApproachEye &&
          glm::distance(arrival.seatEye(arrival.stopAt),arrival.stopEye())<.001f &&
          arrival.stopAt-officeCar::sceneAt>=16.f,"city approach follows the driveway into the queue");
    check(glm::dot(arrival.approachHeading(0),arrival.approachHeading(arrival.entryArc))<.001f &&
          glm::distance(arrival.approachAt(arrival.entryArc),glm::vec3(-31,-40,-59))<.001f,
          "the entrance follows a quarter turn and joins the straight lane tangentially");
    bool entryClear=true;
    for(float d=0;d<arrival.approachLength;d+=.1f) {
        const auto center=arrival.approachAt(d),f=arrival.approachHeading(d),r=glm::cross(f,glm::vec3(0,1,0));
        for(float side:{-.75f,1.45f}) for(float axle:{-2.15f,2.15f}) {
            const auto q=center+r*side+f*axle;
            if(q.z<=-56 && (q.x<=-33.61f || q.x>=-27.84f)) entryClear=false;
        }
    }
    check(entryClear,"the turning vehicle clears the dock and the street wall with both axles");
    const auto harbourLength=OfficeRoadPuzzles::bridgeDistances().back();
    std::cout<<"Mill to bridge "<<arrival.departureSeconds<<" s, bridge to billboard "<<harbourLength<<" m, "<<harbourLength/5.f+.8f<<" s\n";
    check(arrival.departureSeconds>=28 && harbourLength/5.f>35,"both legs leave time to drive between puzzles");
    bool wheelsClear=true;
    for(float m=28;m<OfficeRoadPuzzles::bridgeTravel;m+=.25f) {
        const float z=officeCity::bridgeStopZ-m,x=OfficeRoadPuzzles::bridgeX(m);
        const glm::vec2 forward=glm::normalize(glm::vec2(OfficeRoadPuzzles::bridgeX(m+.1f)-OfficeRoadPuzzles::bridgeX(m-.1f),-.2f));
        const glm::vec2 right{-forward.y,forward.x};
        for(float axle:{-2.2f,2.2f}) for(float side:{-.8f,1.45f}) {
            auto wheel=glm::vec2(x,z)+forward*axle+right*side;
            wheelsClear &= std::abs(wheel.x-officeCity::roadX-officeCity::quayOffset(wheel.y))<officeCity::halfRoad;
        }
    }
    check(wheelsClear,"both axles stay on the paved harbour bend");
    float slowest=1000,fastest=0;
    for(int i=100;i<900;++i) {
        const float speed=glm::distance(OfficeTrafficPuzzle::departAt((i+1)/1000.f),OfficeTrafficPuzzle::departAt(i/1000.f))*1000.f/OfficeTrafficPuzzle::departureSeconds;
        slowest=std::min(slowest,speed);fastest=std::max(fastest,speed);
    }
    check(fastest/slowest<1.08f,"automatic bypass cruises evenly through old segment boundaries");
    check(glm::distance(OfficeTrafficPuzzle::departAt(.001f),OfficeTrafficPuzzle::departAt(0))*1000.f/OfficeTrafficPuzzle::departureSeconds<.1f &&
          glm::distance(OfficeTrafficPuzzle::departAt(1),OfficeTrafficPuzzle::departAt(.999f))*1000.f/OfficeTrafficPuzzle::departureSeconds<.1f,
          "automatic bypass starts and arrives at near-zero speed");
    for(int fps:{30,60,144}) {
        OfficeRoadPuzzles ride;ride.begin();ride.bridgeLocked=true;ride.bridgeForm=1;
        ride.update(1.f/fps,1,0);
        auto previous=ride.eye();float first=0,last=0,peak=0;
        for(int i=0;i<fps*(int(ride.bridgeDistances().back()/5.f)+3) && ride.stage==OfficeRoadPuzzles::Stage::BridgeDrive;++i) {
            ride.update(1.f/fps,0,0);
            const float speed=glm::distance(ride.eye(),previous)*fps;
            if(i==0)first=speed;last=speed;peak=std::max(peak,speed);previous=ride.eye();
        }
        if(first>=.2f || last>=.2f || peak<=4.9f || peak>=5.05f)
            std::cerr<<"bridge speeds at "<<fps<<" fps: "<<first<<", "<<peak<<", "<<last<<'\n';
        check(first<.2f && last<.2f && peak>4.9f && peak<5.05f,"bridge eases both ends but retains cruise speed");
        check(ride.stage==OfficeRoadPuzzles::Stage::Billboard && glm::distance(ride.eye(),glm::vec3(-31,-40,ride.billboardStopZ))<.001f,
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
        check(p.holdingMirror,"aimed E grips the mirror");
        for(int i=0;i<fps && p.mirrorYaw<0;++i) p.update(1.f/fps,47,0,1);
        check(!p.aligned(),"horizontal aim alone cannot align a tilted mirror");
        const auto gaze=p.direction(47),beforeTilt=p.mirrorNormal(47);
        for(int i=0;i<fps && p.mirrorPitch>0;++i) p.update(1.f/fps,47,-1,0);
        check(glm::distance(beforeTilt,p.mirrorNormal(47))>.055f && glm::distance(p.direction(47),gaze)<.0001f,
              "keyboard pitch tilts the glass without moving the camera or reversing");
        check(p.aligned() && p.eye(47)==start,"rotating the mirror aligns the curb without shifting the seat");
        const auto center=p.mirrorCenter(47),normal=p.mirrorNormal(47);
        const auto right=glm::normalize(glm::cross(glm::vec3(0,1,0),normal));
        const auto up=glm::cross(normal,right),origin=p.virtualEye(p.mirrorYaw,p.mirrorPitch);
        for(float z:{-113.85f,-110.15f}) {
            const auto ray=glm::vec3(-19,officeCity::ground+.16f,z)-origin;
            const auto hit=origin+ray*(glm::dot(center-origin,normal)/glm::dot(ray,normal))-center;
            check(std::abs(glm::dot(hit,right))<.315f && std::abs(glm::dot(hit,up))<.113f,
                  "both curb joints fit inside the usable mirror glass with margin");
        }
        check(!p.connected && p.aligned() && p.formation==0,"only the matching road edges align before confirmation");
        p.look(0,-800);check(!p.aligned() && p.mirrorPitch>0,"tilting away separates the physical road edges");
        p.look(0,p.mirrorPitch/.0025f);
        for(int i=0;i<fps;++i) p.update(1.f/fps,47,0);
        check(!p.connected,"holding the aligned reflection does not confirm the route");
        p.interact(47);check(p.connected,"E materializes the aligned alley");
        const float finalYaw=p.mirrorYaw;
        for(int i=0;i<fps;++i)p.update(1.f/fps,47,0);
        check(p.formation==1.f && p.mirrorYaw==finalYaw && glm::distance(p.direction(47),gaze)<.0001f,
              "materialization keeps the driver watching the same mirror image until reversing");
        for(int i=0;i<fps;++i)p.update(1.f/fps,47,-1);
        const float d=p.reverseDistance;p.look(800,0);p.update(0,47,-1);
        check(p.reverseDistance==d && p.connected,"pause and looking away preserve route");
        for(int i=0;i<fps*3;++i) p.update(1.f/fps,47,0);
        check(p.reverseSpeed==0 && p.reverseDistance-d<1.2f,"releasing the pedal brakes with bounded runout");
        auto previous=p.eye(47);bool continuous=true,clear=true;
        for(int i=0;i<fps*(int(p.departureSeconds)+16);++i) {
            const bool goForward=p.reverseDistance>=p.reverseLength;
            p.update(1.f/fps,47,goForward?1.f:-1.f);const auto at=p.eye(47);
            continuous=continuous && glm::distance(previous,at)<.6f;
            check(std::isfinite(at.x) && std::isfinite(at.z),"finite route");previous=at;
            const auto car=p.model(47);
            for(float x:{-1.1f,0.f,1.1f})for(float z:{-2.3f,0.f,2.3f}) {
                const auto q=glm::vec3(car*glm::vec4(x,0,z,1));
                if(q.z>=-147 && q.z<=-56 && q.x>=-40.7f && q.x<=-33.6f) clear=false;
                if(std::abs(q.x+27.6f)<.27f && q.z>=-147 && (q.z<=-120.4f || q.z>=-104.5f)) clear=false;
                if(std::abs(q.x+31.05f)<1.05f && std::abs(q.z-(p.stopEye().z+14.f))<2.5f) clear=false;
                for(const auto& building:officeCity::buildings)
                    if(std::abs(q.x-building.x)<building.w*.5f+.1f && std::abs(q.z-building.z)<building.d*.5f+.1f)clear=false;
                if(q.x>=-23.05f && q.x<=-20.65f && q.z>=-120.45f && q.z<=-115.55f) clear=false;
                if(q.x>=-23.05f && q.x<=-18.85f && q.z>=-108.95f && q.z<=-102.85f) clear=false;
                if((std::abs(q.x+12)<.25f && std::abs(q.z+131)<10.1f)||(std::abs(q.x+22)<.25f && std::abs(q.z+135)<11.1f))clear=false;
            }
        }
        check(p.finished() && continuous,"complete continuous bypass");
        check(clear,"car swept corners clear the workshops on both sides of the mural lane and the bypass walls");
        check(glm::distance(p.eye(47),glm::vec3(-35.6f,-40,officeCity::bridgeStopZ))<.001f,"same destination across fps");
        p=OfficeTrafficPuzzle{};check(!p.connected && !p.finished(),"reset clears puzzle");
    }
    for(int fps:{30,60,144}) {
        OfficeRoadPuzzles p;p.begin();
        auto tick=[&](float seconds,float f=0,float side=0){for(int i=0;i<int(seconds*fps);++i)p.update(1.f/fps,f,side);};
        auto aim=[&](glm::vec3 target){auto d=glm::normalize(target-p.eye());p.lookYaw=std::atan2(d.x,-d.z);p.lookPitch=std::asin(d.y);};
        auto walk=[&](glm::vec3 target){for(int i=0;i<fps*15 && glm::distance(p.foot,target)>.08f;++i){aim(target);p.lookPitch=0;p.update(1.f/fps,1,0);}check(glm::distance(p.foot,target)<.12f,"foot route reaches control without crossing blocked car");};
        for(bool bridge:{true,false}) {
            const auto parked=p.carEye();
            tick(3,1,1);
            check(p.carEye()==parked && p.parked() && !(bridge?p.bridgeLocked:p.billboardOpen),"seated keys cannot align or leave a blocked road");
            p.interact();tick(1);check(p.onFoot,"E opens the door and exits");
            if(bridge) {
                aim(p.workView());p.interact();
                check(!p.bridgeLocked && !p.bridgeAligned(),"looking from beside the car cannot assemble broken spans");
                const glm::vec3 approach{p.bridgeView.x,-40,p.bankZ+2.2f};
                walk(approach);walk(p.bridgeView);
                p.lookYaw=p.lookPitch=0;tick(3,1);
                const float limit=p.catwalkEnd(p.foot.x)+p.footMargin;
                check(p.foot.z>=limit-.001f && p.foot.z-limit<.13f,"walking towards the opposite bank stops at the broken slab");
                for(float x:{-27.15f,-26.7f,-26.0f,-25.72f})
                    check(!p.footClear({x,-40,p.catwalkEnd(x)-.1f}),"the entire open gap rejects foot movement");
                walk(p.bridgeView);aim(p.workView());
                check(p.bridgeAligned() && !p.bridgeLocked,"two ends and railings coincide only from the catwalk sightline");
                aim(parked);p.interact();
                check(!p.bridgeLocked,"standing on the sightline while looking away cannot confirm");
                aim(p.workView());p.interact();tick(.25f);
                check(p.bridgeLocked && p.bridgeForm>0 && p.bridgeForm<1,"same spans gain depth continuously after confirmation");
                tick(1);walk(approach);
            } else {
                walk({-27.f,-40,p.roadEndZ+2.3f});aim(p.control());p.interact();
                check(p.heldControl!=OfficeRoadPuzzles::Control::None,"walk to and grip the poster crank");
                const auto initial=p.boardModel();
                const glm::vec4 axle{p.hingeOffset,0,0,1},tip{-5.78f,-3,0,1};
                tick(1.f,0,1); // Rotate through the same A/D input as gameplay.
                const auto middle=p.boardModel();
                check(glm::distance(glm::vec3(initial*axle),p.hinge)<.001f &&
                      glm::distance(glm::vec3(middle*axle),p.hinge)<.001f,"the crank rotates the leaf around its fixed right post");
                check(glm::distance(glm::vec3(initial*tip),glm::vec3(middle*tip))>5.f &&
                      std::abs((middle*tip).y-officeCity::ground)<.001f,"the free edge swings horizontally towards the road");
                check(!p.footClear({p.boardCenter.x,-40,p.roadEndZ}),"pedestrian cannot enter the swinging leaf");
                check(!p.alignedControl() && p.inkReach()==0,"partial rotation cannot create an external road");
                p.interact();aim(p.control());p.interact();
                p.look(-p.boardAngle/.0025f,0);tick(.4f);
                check(p.alignedControl() && p.inkReach()==0,"aligned artwork stays flat until confirmation");
                for(float x:p.laneMarks) {
                    const auto seam=glm::vec3(p.boardModel()*glm::vec4(x,-3,0,1));
                    check(glm::distance(seam,glm::vec3(p.boardCenter.x+x,officeCity::ground,p.roadEndZ))<.001f,
                          "centre and both edge markings meet at the road threshold");
                }
                p.interact();tick(.5f);
                check(p.inkReach()>0 && p.inkReach()<1 && p.carEye()==parked,"depth builds inside the frame while the car stays parked");
                tick(1.5f);
                check(p.onFoot && p.billboardOpen && p.inkReach()==1,"confirm the aligned poster on foot");
            }
            walk(parked+glm::vec3(2.5f,0,-.42f));aim(p.door());p.interact();tick(1);
            check(!p.onFoot && std::abs(p.lookYaw)<.001f,"return via the door facing the road");
            p.update(1.f/fps,1,0);auto previous=p.eye();bool smooth=true;
            for(int i=0;i<fps*(bridge?int(p.bridgeDistances().back()/5.f)+3:16);++i) {
                p.update(1.f/fps,0,0);smooth &= glm::distance(previous,p.eye())<.26f;previous=p.eye();
                if(bridge && p.travel>8.f && p.travel<23.f) smooth &= std::abs(p.carEye().x-p.leftEye)<.001f;
            }
            check(smooth && (bridge?p.stage==OfficeRoadPuzzles::Stage::Billboard:p.stage==OfficeRoadPuzzles::Stage::Desk),"car crosses repaired route continuously");
        }
        tick(2,1);check(!p.finished() && !p.onFoot,"the car stops on the desktop and waits for a passenger exit");
        p.interact();tick(1);
        check(!p.footClear(p.homeThreshold+glm::vec3(2,0,0)),"front wall blocks walking beside the doorway");
        const auto carStop=p.foot;
        p.lookYaw=glm::pi<float>();p.lookPitch=0;
        check(p.direction().z>.999f && p.inModel() && !p.atHandle(),"free rear view of the model remains available at the car door");
        check(!p.footClear({-21,-40.f-p.deskDrop,p.roadEndZ-39.f}),"the full-sized mug blocks walking");
        check(p.footClear({-32,-40.f-p.deskDrop,p.roadEndZ-36.f}),"the player can walk round the car to inspect the diorama");
        aim(p.homeThreshold);tick(12,1);
        check(!p.finished() && !p.homeOpening && p.foot.z>=p.gateZ+.30f,"a closed door stops the walk on the porch");
        check(std::abs(carStop.y+p.deskDrop+40.f)<.001f && std::abs(p.foot.y+40.f)<.001f,"the bookmark reaches the threshold height");
        aim(p.carEye());p.interact();check(!p.homeOpening,"looking back from the porch cannot open the entrance");
        aim(p.homeThreshold);tick(.42f,-1);aim(p.homeHandle);p.interact();tick(1.2f);
        check(p.homeDoorAngle()>1.55f,"E turns the leaf into the vestibule");
        aim(p.homeThreshold);tick(2,1);
        check(p.finished() && glm::distance(p.foot,p.homeThreshold)<.15f,"crossing the visible bedroom doorway hands off at the same eye position");
        p=OfficeRoadPuzzles{};check(!p.started && !p.bridgeCrossing && !p.billboardOpen,"all city stages reset");
    }
    for(float wait:{0.f,4.f,11.f}) {
        OfficeTrafficPuzzle bypass;bypass.stage=OfficeTrafficPuzzle::Stage::Departing;
        bool outside=true,autonomous=false;
        for(int i=0;i<2600 && !bypass.finished();++i) {
            const float old=bypass.crossStreetX();
            bypass.update(1.f/60,47,i>=wait*60?1.f:0.f);
            if(i<wait*60 && bypass.crossStreetX()>old) autonomous=true;
            const auto eye=bypass.eye(47);
            outside &= glm::distance(glm::vec2(eye.x,eye.z),glm::vec2(bypass.crossStreetX(),-165.4f))>4.9f;
        }
        check(bypass.finished() && outside && (wait==0 || autonomous),"cross traffic clears the junction even if the player waits");
    }
    OfficeRoadPuzzles wharf;wharf.begin();wharf.stage=OfficeRoadPuzzles::Stage::BridgeDrive;
    bool clearTraffic=true;std::array<bool,3> passed{};
    for(int frame=0;frame<38*60;++frame) {
        wharf.update(1.f/60,0,0);
        const auto car=glm::vec2(wharf.carEye().x,wharf.carEye().z);
        for(int i=0;i<3;++i) {
            const auto at=officeRoadDraw::deliveryPosition(i,wharf.deliveryTime);
            clearTraffic &= glm::distance(at,car)>3.6f;
            if(std::abs(at.y-car.y)<1.f && car.x>at.x) passed[i]=true;
            for(int j=0;j<i;++j) clearTraffic &= glm::distance(at,officeRoadDraw::deliveryPosition(j,wharf.deliveryTime))>4.8f;
        }
    }
    check(clearTraffic && passed[0] && passed[1] && passed[2],"three moving vehicles pass in the other lane without intersecting");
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
        auto shot=[&](const char* name,float time=47.f){glViewport(0,0,1280,800);glEnable(GL_DEPTH_TEST);
            officeTrafficDraw::draw(projection,time,p,boxes,hud,1280,800);glFinish();
            check(hud.saveFrame((output/name).string(),1280,800),"capture saved");check(glGetError()==GL_NO_ERROR,"render GL clean");};
        OfficeRoadPuzzles road;road.begin();
        auto roadShot=[&](const char* name){glViewport(0,0,1280,800);officeRoadDraw::draw(projection,road,boxes,hud,1280,800);glFinish();check(hud.saveFrame((output/name).string(),1280,800),"road capture saved");check(glGetError()==GL_NO_ERROR,"road GL clean");};
        road.onFoot=true;road.lookYaw=1.35f;road.lookPitch=-.1f;
        road.boardingFrom=road.carEye();road.boardingTo=road.carEye()+glm::vec3(2.5f,0,-.42f);road.foot=road.boardingTo;
        for(const auto& frame:std::array<std::pair<float,const char*>,4>{{{.65f,"18-door-closed.ppm"},{.45f,"19-door-opening.ppm"},{.2f,"20-door-open.ppm"},{0.f,"21-door-exited.ppm"}}}) {
            road.boarding=frame.first;roadShot(frame.second);
        }
        road=OfficeRoadPuzzles{};road.begin();
        roadShot("10-broken-bridge.ppm");road.onFoot=true;road.foot={-27.f,-40,road.bankZ+2.f};
        const auto inspectionGaze=glm::normalize(road.workView()-road.foot);
        road.lookYaw=std::atan2(inspectionGaze.x,-inspectionGaze.z);road.lookPitch=std::asin(inspectionGaze.y);roadShot("11-inspection.ppm");
        road.foot={road.bridgeView.x,-40,road.bridgeView.z+2.1f};
        road.lookYaw=0;road.lookPitch=-.72f;
        roadShot("29-catwalk-floor.ppm");
        road.foot=road.bridgeView;road.lookYaw=.02f;road.lookPitch=-.37f;
        roadShot("36-catwalk-gap.ppm");
        road.foot=road.bridgeView;
        const auto bridgeGaze=glm::normalize(road.workView()-road.foot);
        road.lookYaw=std::atan2(bridgeGaze.x,-bridgeGaze.z);road.lookPitch=std::asin(bridgeGaze.y);
        roadShot("24-bridge-aligned.ppm");
        road.bridgeLocked=true;road.bridgeForm=1;roadShot("25-bridge-solid.ppm");
        road.onFoot=false;road.lookYaw=road.lookPitch=0;roadShot("12-bridge-ready.ppm");
        road.stage=OfficeRoadPuzzles::Stage::BridgeDrive;road.travel=15;
        roadShot("27-bridge-crossing.ppm");
        road.travel=68;road.deliveryTime=14.f;road.lookYaw=-.24f;roadShot("30-quay-front.ppm");
        road.travel=108;road.deliveryTime=23.f;road.lookYaw=.78f;roadShot("31-quay-water.ppm");
        road.travel=0;road.lookYaw=0;
        road.stage=OfficeRoadPuzzles::Stage::Billboard;roadShot("13-billboard-flat.ppm");
        road.onFoot=true;road.foot={-27,-40,road.roadEndZ+2.3f};
        auto faceBoard=[&]{auto d=glm::normalize(road.workView()-road.eye());road.lookYaw=std::atan2(d.x,-d.z);road.lookPitch=std::asin(d.y);};
        road.heldControl=OfficeRoadPuzzles::Control::Billboard;
        faceBoard();roadShot("14-billboard-side.ppm");
        road.turnHandle(.72f);faceBoard();roadShot("37-billboard-turn.ppm");
        road.turnHandle(-road.boardAngle);faceBoard();roadShot("38-billboard-latch.ppm");
        road.interact();road.roadForm=1;
        road.foot={-26.9f,-40,road.roadEndZ+6.f};faceBoard();roadShot("39-billboard-depth.ppm");
        road.billboardOpen=false;road.roadForm=0;road.lookPitch=0;
        road.onFoot=false;road.lookYaw=0;road.boardAngle=0;roadShot("15-painting-aligned.ppm");
        road.billboardOpen=true;road.roadForm=1;road.stage=OfficeRoadPuzzles::Stage::BillboardDrive;road.travel=9;roadShot("16-painting-open.ppm");
        road.travel=42;road.lookYaw=.55f;roadShot("17-model-desk.ppm");
        road.stage=OfficeRoadPuzzles::Stage::Desk;road.travel=road.deskStop;road.lookYaw=0;roadShot("40-model-arrival.ppm");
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
        p.stage=OfficeTrafficPuzzle::Stage::Approach;shot("26-entry-bend.ppm",3.f);p.stage=OfficeTrafficPuzzle::Stage::Stopped;
        shot("01-jam.ppm");p.lookYaw=std::atan2(8.f,-3.f);shot("02-closed-rear.ppm");
        const auto mirrorDirection=glm::normalize(p.mirrorCenter(47)-p.eye(47));
        p.lookYaw=std::atan2(mirrorDirection.x,-mirrorDirection.z);p.lookPitch=std::asin(mirrorDirection.y);
        p.holdingMirror=true;
        for(int i=0;i<20;++i)p.update(.02f,47,0);
        shot("03-mirror-wrong.ppm");
        auto swivelTo=[&](float yaw,float pitch) {
            p.look((yaw-p.mirrorYaw)/.0025f,(p.mirrorPitch-pitch)/.0025f);
            p.update(1.f/60,47,0);
        };
        swivelTo(-.079f,.008f);shot("28-mirror-near.ppm");
        swivelTo(-.065f,.036f);shot("33-first-kerb.ppm");
        swivelTo(-.032f,.016f);shot("32-thread-seams.ppm");
        swivelTo(0,0);shot("34-joined-kerbs.ppm");
        for(int i=1;i<27;++i)p.update(1.f/60,47,0);
        shot("35-spreading-pavement.ppm");
        for(int i=27;i<60;++i)p.update(1.f/60,47,0);
        shot("04-mirror-open.ppm");
        {
            auto eye=p.eye(47),c=p.mirrorCenter(47),n=p.mirrorNormal(47),d=p.direction(47),u=glm::vec3(0,1,0);
            auto re=school::Renderer::reflectPoint(eye,c,n);
            auto rv=driverProjection*glm::lookAt(re,re+d-2.f*glm::dot(d,n)*n,u-2.f*glm::dot(u,n)*n);
            hud.beginReflection();officeCar::drawRoad(rv,re,boxes,hud,47,true);officeTrafficDraw::scenery(rv,re,47,p,boxes,hud,true);
            GLint viewport[4];glGetIntegerv(GL_VIEWPORT,viewport);auto clip=rv*glm::vec4(c,1);auto ndc=clip/clip.w;
            int x=int((ndc.x*.5f+.5f)*viewport[2]),y=int((ndc.y*.5f+.5f)*viewport[3]);float depth=1;
            glReadPixels(x,y,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);
            auto hit=glm::inverse(rv)*glm::vec4(ndc.x,ndc.y,depth*2-1,1);hit/=hit.w;
            std::cout<<"mirror center hit "<<hit.x<<","<<hit.y<<","<<hit.z<<" angle "<<p.mirrorYaw<<'\n';
            hud.saveFrame((output/"09-reflection.ppm").string(),viewport[2],viewport[3]);hud.endReflection(1280,800);
        }
        p.interact(47);
        for(int i=0;i<7;++i)p.update(.05f,47,0);
        shot("22-mirror-forming.ppm");
        for(int i=0;i<8;++i)p.update(.05f,47,0);
        shot("23-mirror-solid.ppm");
        p.lookYaw=std::atan2(8.f,-3.f);p.lookPitch=0;
        for(int i=0;i<20;++i)p.update(.05f,47,0);
        shot("05-route-latched.ppm");
        p.update(.05f,47,-1);
        p.reverseDistance=12;shot("06-reversing.ppm");
        p.stage=OfficeTrafficPuzzle::Stage::Departing;p.departure=10;p.lookYaw=1.4f;p.lookPitch=0;shot("07-bypassed.ppm");
        p.lookYaw=0;p.departure=p.departureSeconds;shot("08-exit.ppm");
    }
    glfwDestroyWindow(window);glfwTerminate();std::cout<<checks<<" checks, "<<failures<<" failures\n";return failures?1:0;
}
