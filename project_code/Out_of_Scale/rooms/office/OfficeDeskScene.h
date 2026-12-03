#pragma once
#include "OfficeRoadPuzzles.h"
#include "../shared/QuadMesh.h"

namespace officeDesk {
using Road=OfficeRoadPuzzles;
inline glm::mat4 origin() {
    return glm::translate(glm::mat4(1),{Road::boardCenter.x,officeCity::ground,Road::roadEndZ});
}

// Local +Z points back along the road. All display pieces sit on the same cut edge.
inline void city(const glm::mat4& vp,glm::vec3 eye,const BoxRenderer& boxes,school::Renderer& hud) {
    boxes.begin(vp);
    auto box=[&](float x,float y,float z,float w,float h,float d,glm::vec3 c) {
        boxes.drawBox({x,y,z},{w,h,d},c);
    };
    const glm::vec3 ply{.72f,.54f,.33f},ink{.16f,.25f,.26f},cream{.91f,.84f,.64f};
    const glm::vec3 turf{.44f,.51f,.34f},asphalt{.19f,.25f,.27f},gold{.99f,.72f,.26f};
    box(1,-.62f,-9.5f,42,.48f,25,ply);
    box(1,-.56f,-9.5f,42.04f,.055f,25.04f,{.48f,.31f,.20f});
    box(1,-.40f,-9.5f,42.08f,.08f,25.08f,cream);
    box(1,-.34f,-9.5f,42,.055f,25,{.23f,.47f,.52f});
    for(auto ends:{glm::vec2(-20,-12),glm::vec2(-8,7),glm::vec2(11,22)}) {
        const float x=(ends.x+ends.y)*.5f,w=ends.y-ends.x;
        box(x,-.19f,-9.5f,w,.31f,25,ply);
        box(x,-.026f,-9.5f,w,.04f,25,turf);
    }
    // Exposed plywood, locator pins and black leads along the cut edge of the base.
    for(float x:{-18.f,-13.f,-6.f,5.f,13.f,20.f}) {
        box(x,-.47f,-22.04f,.24f,.23f,.11f,ink);
        box(x,-.46f,-22.105f,.115f,.035f,.035f,cream);
    }
    hud.begin(vp,eye);
    for(float wire:{0.f,.16f}) {
        auto cable=[&](float t){return glm::vec3(13+9*t,-.49f-.30f*std::sin(t*glm::pi<float>()),-22.f-2.5f*std::sin(t*glm::pi<float>())-wire);};
        for(int i=0;i<22;++i) hud.line(cable(i/22.f),cable((i+1)/22.f),.065f,wire==0?ink:glm::vec3(.58f,.26f,.18f));
    }
    hud.flush();boxes.begin(vp);
    // The factory, restored canal bridge and ferry landing lead directly to the full-width ramp.
    for(float sign:{-1.f,1.f}) {
        auto rise=[](float x){return .82f*glm::smoothstep(3.5f,7.f,x)*(1.f-glm::smoothstep(12.f,16.5f,x));};
        hud.begin(vp,eye);
        for(int i=0;i<60;++i) {
            const float x=3.5f+i*.25f;
            auto point=[&](float at,float z,float lift){return glm::vec3(sign*at,rise(at)+lift,z-18);};
            auto strip=[&](float z1,float z2,float h,glm::vec3 c){
                quadmesh::face(hud,point(x,z1,h),point(x,z2,h),point(x+.25f,z2,h),point(x+.25f,z1,h),c);
            };
            strip(-1.25f,1.25f,.055f,asphalt);
            for(float edge:{-1.12f,1.12f}) strip(edge-.035f,edge+.035f,.07f,cream);
            if(i%5<3) strip(-.04f,.04f,.08f,gold);
            quadmesh::face(hud,point(x,-1.25f,.055f),point(x+.25f,-1.25f,.055f),
                            point(x+.25f,-1.25f,-.14f),point(x,-1.25f,-.14f),cream);
        }
        hud.flush();boxes.begin(vp);
        for(float x:{6.9f,9.5f,12.1f}) box(sign*x,.24f,-18,.42f,1.07f,2.26f,ink);
        for(float edge:{-1.f,1.f}) {
            for(int i=0;i<7;++i)
                box(sign*(6.8f+i*.94f),1.24f,-18+edge*1.18f,.072f,.72f,.08f,ink);
            box(sign*9.6f,1.59f,-18+edge*1.18f,5.8f,.072f,.085f,gold);
        }
        box(sign*17.4f,.018f,-11.8f,2.23f,.075f,10.2f,asphalt);
        for(float z=-16;z<-7;z+=1.5f) box(sign*17.4f,.07f,z,.065f,.02f,.73f,gold);
    }
    // Stair tower and the green wraparound bands of the departure building.
    const glm::vec3 green{.17f,.43f,.35f},window{.22f,.34f,.38f},concrete{.75f,.74f,.65f};
    box(14.2f,5.2f,-5.7f,8.5f,10.4f,6.2f,concrete);
    box(14.2f,10.54f,-5.7f,8.86f,.27f,6.55f,green);
    box(14.4f,10.99f,-5.1f,3.3f,.72f,2.6f,window);
    for(int i=0;i<6;++i) {
        const float h=1.04f+i*1.55f;
        box(14.2f,h-.62f,-5.7f,8.65f,.21f,6.36f,green);
        for(int j=0;j<6;++j)
            box(10.64f+j*1.38f,h,-8.84f,1.08f,.84f,.09f,(i+j)%5?window:cream);
        for(int j=0;j<4;++j) box(9.89f,h,-7.9f+j*1.48f,.15f,.86f,1.10f,window);
    }
    box(18.04f,5.67f,-8.05f,2.15f,11.34f,3.45f,{.38f,.44f,.42f});
    for(int row=0;row<7;++row) {
        box(18.04f,1.1f+1.46f*row,-9.8f,1.78f,.80f,.10f,window);
        box(18.04f,.75f+1.46f*row,-9.88f,1.96f,.09f,.12f,cream);
    }
    box(17.38f,.91f,-10.08f,2.24f,1.81f,.52f,ink);
    box(17.38f,1.8f,-10.28f,2.32f,.51f,.19f,green);
    box(14.03f,10.85f,-8.69f,7.56f,1.16f,.38f,green);
    for(int n=0;n<6;++n) {
        const float y=1.09f+n*1.46f;
        box(18.03f,y,-9.91f,1.57f,1.16f,.06f,ink);
        for(int step=0;step<7;++step) {
            const float dx=(step-3)*.21f*(n%2?1.f:-1.f);
            box(18.03f+dx,y-.44f+step*.144f,-9.99f,.23f,.14f,.16f,cream);
        }
    }
    // Tee-shaped mill yard and the painted spool on the wall beside the alley.
    const glm::vec3 brick{.66f,.39f,.26f};
    box(14.03f,1.41f,-13.93f,4.48f,2.82f,3.30f,brick);
    box(14.85f,2.98f,-13.15f,.76f,5.96f,.76f,brick);
    for(float y:{4.8f,5.65f}) box(14.85f,y,-13.15f,.79f,.19f,.79f,cream);
    box(14.03f,1.18f,-15.64f,4.39f,2.33f,.14f,{.79f,.69f,.51f});
    for(float y:{.46f,1.21f}) box(15.21f,y,-15.75f,.96f,.12f,.12f,brick);
    for(int i=0;i<4;++i) box(15.21f,.60f+.15f*i,-15.74f,.76f,.10f,.12f,i%2?green:brick);
    // Varied rooflines on the two banks leave the central road visible.
    for(auto tower:{glm::vec3(-17,6,-4),glm::vec3(-12,8,-2),glm::vec3(-8,4,-6),
                    glm::vec3(-15,3,-12),glm::vec3(6,6,-2),glm::vec3(20,5,-2)}) {
        const float x=tower.x,h=tower.y,z=tower.z;
        box(x,h*.5f,z,3.64f,h,4.5f,x< -10?glm::vec3(.59f,.51f,.41f):glm::vec3(.46f,.55f,.56f));
        box(x,h+.1f,z,3.88f,.19f,4.72f,ink);
        for(float y=.83f;y<h-.28f;y+=1.22f) for(float dx:{-1.17f,0.f,1.17f})
            box(x+dx,y,z-2.28f,.82f,.65f,.07f,window);
    }
    for(float x:{-17.6f,-15.9f}) {
        box(x,2.f,-14.3f,1.36f,4.f,1.42f,concrete);
        box(x,4.07f,-14.3f,1.44f,.18f,1.51f,ink);
    }
    hud.begin(vp,eye);
    for(int i=0;i<4;++i) {
        const float x=11.78f+i*1.12f;
        glm::vec3 a{x,2.82f,-15.62f},b{x+1.12f,2.82f,-15.62f},c=b+glm::vec3(0,.72f,0);
        hud.triangle(a,b,c,brick);
        quadmesh::face(hud,a,c,c+glm::vec3(0,0,3.4f),a+glm::vec3(0,0,3.4f),window);
    }
    hud.label(L"업무동 · 중앙 계단실",{14.03f,10.85f,-8.92f},{-3.52f,0,0},{0,.45f,0},cream);
    hud.label(L"EXIT",{17.38f,1.80f,-10.39f},{-.81f,0,0},{0,.20f,0},cream);
    hud.label(L"동 천 방 직",{14.05f,1.85f,-15.73f},{-1.74f,0,0},{0,.36f,0},green);
    for(float x:{-6.4f,-8.24f}) {
        auto ring=[&](float t,float h,float r){return glm::vec3(x+r*std::cos(t),h,-13.3f+r*std::sin(t));};
        for(int i=0;i<16;++i) {
            const float a=i*glm::two_pi<float>()/16,b=(i+1)*glm::two_pi<float>()/16;
            quadmesh::face(hud,ring(a,0,.83f),ring(b,0,.83f),ring(b,4.3f,.83f),ring(a,4.3f,.83f),concrete*(.88f+.12f*std::cos(a)));
            hud.triangle(ring(a,4.3f,.83f),ring(b,4.3f,.83f),ring(a,4.8f,0),green);
        }
    }
    hud.flush();boxes.begin(vp);
    // Small cars sit on the same asphalt that exits the diorama.
    for(float x:{-15.9f,-8.7f,4.25f,15.87f}) {
        const float lift=x==-8.7f?.82f:.06f;
        box(x,lift+.31f,-18.5f,1.55f,.4f,.69f,x<0?green:brick);
        box(x,lift+.61f,-18.5f,.94f,.41f,.64f,window);
        for(float dx:{-.48f,.48f}) box(x+dx,lift+.23f,-18.85f,.27f,.28f,.12f,ink);
    }
}

inline void furniture(const glm::mat4& vp,glm::vec3 eye,const BoxRenderer& boxes,school::Renderer& hud) {
    boxes.begin(vp);
    const float surface=-Road::deskDrop;
    auto part=[&](float x,float y,float z,float w,float h,float d,glm::vec3 c) {
        boxes.drawBox({x,surface+y,z},{w,h,d},c);
    };
    const glm::vec3 walnut{.52f,.35f,.23f},brass{.76f,.55f,.28f},jade{.16f,.34f,.30f};
    part(0,-.65f,-39,86,1.3f,97,walnut);
    for(int i=0;i<36;++i) {
        const float z=8.f-2.65f*i;
        part(0,-.001f,z,86,.004f,.024f,{.35f,.24f,.16f});
        part(float((i*43)%57)-28,.002f,z-1.05f,14.f+(i%6),.005f,.018f,walnut*.84f);
    }
    hud.begin(vp,eye);
    // Long, tapered grain swirls break up the straight seams under the model.
    for(int i=0;i<96;++i) {
        const float x=-39.f+float((i*37)%71),z=-7.2f-float((i*53)%79);
        const float len=3.f+(i%9)*.65f;
        hud.triangle({x,surface+.006f,z},{x+len,surface+.006f,z+.045f},{x+len*.72f,surface+.006f,z-.052f},
                     i%2?walnut*1.1f:walnut*.88f);
    }
    hud.flush();boxes.begin(vp);
    // A used pencil next to the display edge gives the cars a familiar scale.
    const auto pencil=glm::rotate(glm::translate(glm::mat4(1),{13,surface+.44f,-23.55f}),.04f,glm::vec3(0,1,0));
    boxes.begin(vp*pencil);
    boxes.drawBox({0,0,0},{12,.84f,.84f},{.93f,.61f,.16f});
    boxes.drawBox({6.35f,0,0},{.84f,.88f,.88f},{.56f,.59f,.58f});
    boxes.drawBox({7.24f,0,0},{.94f,.82f,.82f},{.74f,.34f,.28f});
    hud.begin(vp*pencil,glm::vec3(glm::inverse(pencil)*glm::vec4(eye,1)));
    for(int i=0;i<4;++i) {
        auto edge=[&](int n){return glm::vec3(-6,n==0 || n==3?-.42f:.42f,n<2?-.42f:.42f);};
        hud.triangle(edge(i),edge((i+1)%4),{-7.8f,0,0},{.86f,.71f,.51f});
    }
    hud.line({-7.7f,0,0},{-8.1f,0,0},.11f,{.16f,.16f,.16f});
    hud.flush();boxes.begin(vp);
    // Large everyday objects frame the cut edges of the model.
    part(-26,.52f,-30,15,1.04f,45,{.18f,.21f,.22f});
    for(int row=0;row<5;++row) for(int i=0;i<14;++i) {
        const float x=-31.7f+row*2.8f,z=-49.6f+i*3.f;
        if(row==4 && i>=3 && i<10) continue;
        part(x,1.32f,z,2.57f,.75f,2.76f,{.28f,.31f,.31f});
        part(x,1.73f,z,2.25f,.10f,2.38f,{.40f,.43f,.42f});
        part(x+.25f,1.80f,z+.65f,.61f,.05f,.12f,{.85f,.82f,.67f});
    }
    part(-20.5f,1.47f,-31.5f,2.54f,.92f,20.61f,{.40f,.43f,.42f});
    part(26,.48f,-16,11,.96f,9.8f,jade);
    part(26,1.12f,-16,7.4f,.36f,6.9f,brass);
    hud.begin(vp,eye);
    const auto pos=[&](float x,float y,float z){return glm::vec3(x,surface+y,z);};
    hud.line(pos(26,1,-16),pos(28,19,-16),.57f,jade);
    hud.line(pos(28,19,-16),pos(14,19,-10),.55f,jade);
    hud.line(pos(14,19,-10),pos(14,17,-10),.51f,brass);
    for(int i=0;i<32;++i) {
        const float a=glm::two_pi<float>()*i/32,b=glm::two_pi<float>()*(i+1)/32;
        auto ring=[&](float t,float r,float y){return pos(14+r*std::cos(t),y,-10+r*std::sin(t));};
        quadmesh::face(hud,ring(a,4.8f,13),ring(b,4.8f,13),ring(b,1.7f,17),ring(a,1.7f,17),jade);
        hud.triangle(ring(a,4.8f,13),ring(b,4.8f,13),pos(14,13,-10),{1.f,.88f,.56f});
    }
    // A stitched bookmark bridges the height of the model's supporting book.
    const float x=Road::homeThreshold.x-Road::boardCenter.x;
    auto ribbon=[&](float dx,float z,float y) {
        return glm::vec3(x+dx,Road::deskHeight(z)+y,z-Road::roadEndZ);
    };
    for(float z=Road::bookmarkStart;z>Road::bookmarkEnd;z-=.25f) {
        const float next=std::max(Road::bookmarkEnd,z-.25f);
        auto strip=[&](float l,float r,float h,glm::vec3 c) {
            quadmesh::face(hud,ribbon(l,z,h),ribbon(r,z,h),ribbon(r,next,h),ribbon(l,next,h),c);
        };
        strip(-1.98f,1.98f,.014f,{.58f,.19f,.14f});
        for(float dx:{-1.78f,1.72f}) strip(dx,dx+.06f,.025f,{.97f,.71f,.38f});
    }
    hud.flush();boxes.begin(vp);
    const float top=Road::bookmarkEnd-Road::roadEndZ-6.2f;
    part(x,.41f,top,14.4f,.74f,12.35f,{.85f,.75f,.55f});
    for(float h:{.06f,.81f}) part(x,h,top,14.7f,.10f,12.43f,jade);
    part(x-7.21f,.46f,top,.41f,.83f,12.45f,jade);
    for(int page=0;page<5;++page)
        part(x,.18f+page*.11f,top+6.20f,14.27f,.018f,.04f,{.63f,.52f,.35f});
    // Porch posts frame an open-sided scale model.
    for(float side:{-1.f,1.f}) {
        part(x+side*1.38f,2.28f,top+5.33f,.15f,2.85f,.15f,walnut);
        part(x+side*1.21f,2.29f,top+2.34f,.26f,2.94f,2.54f,walnut);
    }
    part(x,3.78f,top+3.46f,3.38f,.19f,4.32f,jade);
}
// A souvenir of the trip on the real desktop. All three models share the desk
// plane and remain clear of the monitor, cabinet and playable bookcase.
inline void keepsakes(const glm::mat4& vp,glm::vec3 eye,const BoxRenderer& boxes,school::Renderer& hud) {
    if(!school::Renderer::visible(vp,{2.2f,1.14f,1.02f},{1.1f,.4f,.6f})) return;
    auto base=glm::translate(glm::mat4(1),{1.87f,1.027f,.87f});
    base=glm::scale(base,{-.022f,.022f,-.022f});
    const auto view=glm::vec3(glm::inverse(base)*glm::vec4(eye,1));
    city(vp*base,view,boxes,hud);
    boxes.begin(vp*base);
    boxes.drawBox({0,-.055f,-9.5f},{7,.10f,25},{.19f,.25f,.27f});
    for(int i=0;i<6;++i) boxes.drawBox({0,.02f,-20.f+i*4.f},{.13f,.04f,1.8f},{.92f,.71f,.31f});
    boxes.drawBox({0,3.06f,.06f},{11.8f,6.18f,.22f},{.16f,.28f,.28f});
    hud.begin(vp*base,view);
    hud.printImage(L"sunset-coast.png",{0,2.71f,-.12f},{-5.65f,0,0},{0,2.52f,0});
    hud.flush();
    const auto car=glm::translate(glm::mat4(1),{-4.f,-.86f,-24.6f});
    officeCar::drawCar(vp*base,view,47,boxes,hud,&car);
    boxes.begin(vp);
    const glm::vec3 trim{.26f,.37f,.36f},ivory{.84f,.77f,.61f};
    for(float x:{2.59f,3.11f,3.63f}) boxes.drawBox({x,1.024f,.94f},{.49f,.035f,.51f},trim);
    boxes.drawBox({2.59f,1.165f,.91f},{.41f,.25f,.25f},ivory);
    for(int floor=0;floor<3;++floor) for(int i=0;i<5;++i)
        boxes.drawBox({2.43f+.08f*i,1.09f+.073f*floor,1.04f},{.056f,.044f,.012f},trim);
    boxes.drawBox({2.59f,1.305f,.91f},{.44f,.038f,.28f},{.63f,.35f,.23f});
    for(float x:{3.f,3.2f}) {
        boxes.drawBox({x,1.109f,.92f},{.17f,.14f,.32f},{.35f,.41f,.25f});
        boxes.drawBox({x,1.18f,.92f},{.19f,.034f,.34f},{.22f,.29f,.22f});
    }
    boxes.drawBox({3.63f,1.14f,.76f},{.46f,.20f,.028f},ivory);
    boxes.drawBox({3.48f,1.08f,.93f},{.13f,.08f,.25f},{.44f,.60f,.54f});
    boxes.drawBox({3.76f,1.10f,.95f},{.14f,.12f,.21f},{.50f,.32f,.21f});
}
inline void reach(const glm::mat4& vp,const Road& p,school::Renderer& hud) {
    if(p.stage!=Road::Stage::Desk || !p.onFoot) return;
    const float t=p.boarding>0?1.f-p.boarding/.65f:p.doorTime;
    if(t<=0 || t>=.57f) return;
    const auto eye=p.eye(),right=glm::vec3(std::cos(p.lookYaw),0,std::sin(p.lookYaw));
    const auto start=eye+.27f*right-glm::vec3(0,.43f,0);
    const auto contact=p.boarding>0?p.door():p.homeHandle;
    const float amount=glm::smoothstep(0.f,.16f,t)*(1.f-glm::smoothstep(.21f,.57f,t));
    const auto hand=glm::mix(start,contact,amount);
    const auto cuff=glm::mix(start,hand,.84f);
    hud.begin(vp,eye);
    hud.line(start,cuff,.104f,{.17f,.23f,.27f});
    hud.line(cuff,hand,.079f,{.79f,.61f,.45f});
    hud.box(hand,{.115f,.11f,.115f},{.83f,.66f,.51f});
    hud.flush();
}

}
