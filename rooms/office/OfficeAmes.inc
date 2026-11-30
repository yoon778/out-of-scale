// The observation point is on the high tread of the adjustable file tray.
static constexpr float viewU=5.f, viewV=6.55f, viewY=3.30f;
static constexpr float windowV=8.f, recordsFront=8.16f;
static constexpr float recordsLeft=.20f, recordsRight=16.10f;
static constexpr float recordsLeftBack=16.75f, rearWallSlope=.22f;
static constexpr float rearWallOrigin=recordsLeftBack-recordsLeft*rearWallSlope;
static constexpr float recordsBack=rearWallOrigin+recordsRight*rearWallSlope;
static constexpr float viewToRear=rearWallOrigin+viewU*rearWallSlope-viewV;
static constexpr float windowLeft=3.74f, windowRight=6.26f;
static constexpr float windowBottom=2.52f, windowTop=4.06f;
static constexpr float exitFront=6.91f, exitThreshold=7.55f, exitV=7.86f, exitY=2.05f;
static constexpr float exitLeft=.55f, exitRight=2.43f;
static constexpr float copyRight=11.2f, trayMinU=2.90f;
static constexpr float recordsDoorLeft=8.46f, recordsDoorRight=10.78f;
static constexpr auto recordsAccessCode=std::array{2,4,1};
static constexpr float recordsPanelU=8.04f, recordsPanelV=7.91f, recordsPanelY=1.58f;
static constexpr float recordsNoticeHeight=2.57f;
static constexpr float receivingU=8.06f, receivingV=3.48f, receivingTop=.86f;
static constexpr glm::vec3 archiveSize{.56f,.38f,.48f};
struct SortingBay { float left,right,front,back,top,placementU,placementV; };
// Locate both worktops along their window sightlines. A is a tall file cabinet
// near the aisle and B is a low credenza against the sloping back wall.
static constexpr float framingDepth=8.45f;
static constexpr auto makeSortingBay=[](float side,float v) {
    const float ratio=(v-viewV)/framingDepth;
    const float u=viewU+side*2.67f*ratio;
    const float top=viewY+(.99f-viewY)*ratio;
    return SortingBay{u-1.04f*ratio,u+1.04f*ratio,v-.85f*ratio,v+.85f*ratio,top,u,v};
};
static constexpr std::array<SortingBay,2> sortingBays{{
    makeSortingBay(-1.f,13.35f),makeSortingBay(1.f,16.20f),
}};
static constexpr float lampModelScale=1.90f;
static constexpr glm::vec2 lampFootRadii{.181f,.126f};
static constexpr glm::vec3 deskLampSize{.53f*lampModelScale,.654f*lampModelScale,.34f*lampModelScale};

static constexpr float uAt(float x) { return x+15.f; }
static constexpr float vAt(float z) { return 13.f-z; }
static constexpr float recordsBackAt(float u) {
    return rearWallOrigin+u*rearWallSlope;
}
static constexpr float projectedRearHeight(float u,float referenceY) {
    return viewY+(referenceY-viewY)*(recordsBackAt(u)-viewV)/viewToRear;
}
static constexpr float recordsCeilingAt(float u) {
    return projectedRearHeight(u,4.56f);
}
static bool inRecords(glm::vec3 position) {
    const float u=uAt(position.x), v=vAt(position.z);
    return u>=recordsLeft && u<=recordsRight && v>=recordsFront && v<=recordsBackAt(u);
}
static float walkingFloor(glm::vec3 position) {
    if(!inRecords(position)) return 0.f;
    const auto u=uAt(position.x), v=vAt(position.z);
    for(const auto& bay:sortingBays)
        if(u>=bay.left && u<=bay.right && v>=bay.front && v<=bay.back)
            return bay.top;
    return 0.f;
}
static Bounds windowBarrier() {
    return {office::point(windowLeft,recordsFront,windowBottom),office::point(windowRight,windowV,windowTop)};
}
static glm::vec3 inspectionEye() { return office::point(viewU,viewV,viewY); }
static glm::vec3 inspectionDirection() { return glm::normalize(glm::vec3(0,-.20f,-1.f)); }
static Bounds recordsDoorBarrier() {
    return {office::point(recordsDoorLeft,recordsFront-.012f,-.08f),
            office::point(recordsDoorRight,windowV+.012f,2.58f)};
}
static glm::vec3 recordsButtonCenter(int button) {
    return office::point(recordsPanelU+(button%2==0?-.091f:.091f),recordsPanelV-.024f,
                         recordsPanelY+(button<2?.038f:-.119f));
}

void buildRecordsPanel() {
    constexpr float w=.217f;
    box(recordsPanelU-w,recordsPanelU+w,recordsPanelV+.006f,windowV,
        recordsPanelY-.229f,recordsPanelY+.244f,trim,false);
    box(recordsPanelU-w+.017f,recordsPanelU+w-.017f,recordsPanelV,recordsPanelV+.006f,
        recordsPanelY-.207f,recordsPanelY+.225f,{.42f,.45f,.42f},false);
    for(int button=0;button<4;++button) {
        const auto pos=recordsButtonCenter(button);
        const float u=uAt(pos.x), v=vAt(pos.z);
        box(u-.070f,u+.070f,v-.016f,recordsPanelV,pos.y-.058f,pos.y+.058f,{.66f,.68f,.62f},false);
        const auto bits=glyph(static_cast<char>('1'+button));
        constexpr float pixel=.012f;
        for(int row=0;row<7;++row) for(int column=0;column<5;++column) {
            if(!(bits[row]&(1<<(4-column)))) continue;
            const float x=u+(column-2.5f)*pixel;
            const float y=pos.y+(3.5f-row)*pixel;
            box(x,x+pixel*.92f,v-.019f,v-.016f,y-pixel*.92f,y,trim,false);
        }
    }
}
void build() {
    constexpr glm::vec3 pale{.75f,.77f,.74f}, laminate{.44f,.51f,.51f};
    constexpr glm::vec3 green{.21f,.48f,.40f};
    box(0,copyRight,0,recordsFront,-2.f,0,{.52f,.56f,.54f},false);
    box(0,copyRight,0,recordsFront,ceilingHeight,ceilingHeight+.16f,pale);
    box(0,copyRight,-.20f,0,-2.f,ceilingHeight,wall);
    box(-.2f,0,0,recordsFront,-2.f,ceilingHeight,wall);
    box(11.2f,11.4f,0,recordsFront,-2.f,ceilingHeight,wall);

    // The upper observation window and the walk-in door share a wall.
    box(0,windowLeft,windowV,recordsFront,-2.f,ceilingHeight,wall);
    box(windowLeft,windowRight,windowV,recordsFront,-2.f,windowBottom,wall);
    box(windowLeft,windowRight,windowV,recordsFront,windowTop,ceilingHeight,wall);
    box(windowRight,recordsDoorLeft,windowV,recordsFront,-2.f,ceilingHeight,wall);
    box(recordsDoorRight,recordsRight+.20f,windowV,recordsFront,-3.f,ceilingHeight,wall);
    box(recordsDoorLeft,recordsDoorRight,windowV,recordsFront,2.58f,ceilingHeight,wall);
    for(float u:{windowLeft,windowRight})
        box(u-.10f,u+.10f,7.96f,recordsFront+.025f,windowBottom-.09f,windowTop+.09f,trim);
    box(windowLeft,windowRight,7.94f,recordsFront+.025f,windowBottom-.09f,windowBottom+.024f,trim);
    box(windowLeft,windowRight,7.96f,recordsFront+.025f,windowTop-.022f,windowTop+.09f,trim);
    box(viewU-.19f,viewU+.19f,7.932f,7.939f,windowBottom-.044f,windowBottom-.002f,green,false);
    for(float u:{recordsDoorLeft-.16f,recordsDoorRight-.014f})
        box(u,u+.174f,7.94f,recordsFront+.025f,.006f,2.566f,trim,false);
    box(recordsDoorLeft-.16f,recordsDoorRight+.16f,7.94f,recordsFront+.025f,2.566f,2.63f,trim,false);
    sign("RECORDS",(recordsDoorLeft+recordsDoorRight)*.5f,7.95f,2.76f,.036f);
    buildRecordsPanel();
    desk(3.2f,2.29f,1.95f,.93f);
    copier(.82f,1.25f);
    desk(receivingU,receivingV,2.28f,.84f);
    box(receivingU-.95f,receivingU+.95f,receivingV-.40f,receivingV+.34f,.06f,.77f,laminate);
    sign("FILES",receivingU,receivingV-.426f,.42f,.023f);
    for(float u:{2.1f,5.6f,9.15f})
        box(u-1.03f,u+1.03f,3.05f,3.29f,ceilingHeight-.07f,ceilingHeight,paper,false);
    for(float u:{.01f,11.16f})
        box(u,u+.03f,.08f,7.92f,.02f,.14f,trim,false);

    // Glazed office partition separates the tray workspace from the egress aisle.
    box(2.72f,2.88f,2.80f,windowV,0,ceilingHeight,{},true,false);
    for(float h:{.055f,1.07f,ceilingHeight-.16f})
        box(2.70f,2.90f,2.80f,windowV,h,h+.095f,trim,false);
    for(float v:{2.83f,4.57f,6.32f,7.95f})
        box(2.69f,2.91f,v-.035f,v+.035f,0,ceilingHeight,trim,false);

    box(exitLeft,exitRight,exitFront,exitV,0,exitY,laminate);
    box(exitLeft-.11f,exitLeft,exitFront+.12f,exitV,exitY,4.49f,trim);
    box(exitRight,exitRight+.11f,exitFront+.12f,exitV,exitY,4.49f,trim);
    box(exitLeft-.11f,exitRight+.11f,exitFront+.12f,exitV,4.37f,4.49f,trim);
    box(exitLeft,exitRight,exitV,exitV+.035f,exitY,4.37f,{.20f,.31f,.29f},false);
    box(exitLeft,exitRight,exitFront-.006f,exitFront,exitY-.075f,exitY,green,false);
    sign("EXIT",(exitLeft+exitRight)*.5f,exitFront+.07f,4.57f,.033f);

    box(0,recordsLeft,recordsFront,recordsLeftBack+.20f,-2.f,ceilingHeight,wall);
    box(recordsRight,recordsRight+.20f,recordsFront,recordsBack+.20f,-2.f,ceilingHeight,wall);
    // The visible wall and ceiling are continuous. Keep the existing AABB collision close to both planes.
    constexpr int rearSegments=80;
    for(int i=0;i<rearSegments;++i) {
        const float left=glm::mix(recordsLeft,recordsRight,float(i)/rearSegments);
        const float right=glm::mix(recordsLeft,recordsRight,float(i+1)/rearSegments);
        box(left,right,recordsBackAt(left),recordsBackAt(right)+.20f,-2.f,ceilingHeight,{},true,false);
        box(left,right,recordsFront,recordsBackAt(right),recordsCeilingAt(left),ceilingHeight+.16f,{},true,false);
    }
    for(size_t i=0;i<sortingBays.size();++i) recordsSortingCabinet(i);
    // Keep the center clear for carrying an enlarged box back to the doorway.
    recordsShelf(12.60f,17.95f,1.65f,4);
    recordsShelf(14.57f,17.95f,1.85f,4);
    recordsShelf(1.13f,11.30f,1.18f,3);
    recordsSupplyCabinet(15.05f,13.82f);
    box(7.82f,8.45f,8.99f,9.76f,0.f,.93f,laminate);
    for(int drawer=0;drawer<3;++drawer) {
        const float y=.11f+drawer*.265f;
        box(7.856f,8.414f,9.76f,9.775f,y,y+.242f,{.51f,.56f,.53f},false);
        box(8.02f,8.25f,9.775f,9.807f,y+.103f,y+.136f,trim,false);
    }
    box(7.91f,8.36f,9.16f,9.62f,.93f,.956f,{.64f,.53f,.36f},false);
    box(7.94f,8.30f,9.20f,9.56f,.956f,.975f,paper,false);
}

void recordsSortingCabinet(size_t index) {
    const auto& bay=sortingBays[index];
    const auto cabinetBox=[&](float u0,float u1,float v0,float v1,float y0,float y1,glm::vec3 color,bool solid=true) {
        const auto bounds=box(u0,u1,v0,v1,y0,y1,color,solid,false);
        sortingCabinetBoxes_[index].push_back({bounds,color});
    };
    constexpr glm::vec3 steel{.39f,.47f,.46f}, drawer{.50f,.56f,.53f}, worktop{.64f,.66f,.60f};
    const float faceTop=bay.top-.075f;
    cabinetBox(bay.left,bay.right,bay.front,bay.back,0.f,bay.top-.055f,steel);
    cabinetBox(bay.left-.007f,bay.right+.007f,bay.front-.007f,bay.back+.007f,
        bay.top-.055f,bay.top,worktop);
    cabinetBox(bay.left+.045f,bay.right-.045f,bay.front+.13f,bay.front+.24f,
        bay.top+.001f,bay.top+.006f,{.24f,.39f,.37f},false);
    constexpr float faceBottom=.075f;
    const float height=faceTop-faceBottom;
    const float middle=(bay.left+bay.right)*.5f;
    const int drawers=index==0?4:2;
    for(int row=0;row<drawers;++row) {
        const float y=faceBottom+height*row/drawers;
        const float top=faceBottom+height*(row+1)/drawers;
        cabinetBox(bay.left+.055f,bay.right-.055f,bay.front-.012f,bay.front,
            y,top-.015f,drawer,false);
        cabinetBox(middle-.105f,middle+.105f,bay.front-.038f,bay.front-.012f,
            y+(top-y)*.53f,y+(top-y)*.53f+.021f,trim,false);
    }
    cabinetBox(bay.right,bay.right+.010f,bay.front+.065f,bay.back-.065f,
        faceBottom,faceTop,steel*.92f,false);
}

void recordsSupplyCabinet(float u,float v) {
    constexpr glm::vec3 casework{.49f,.54f,.50f}, front{.59f,.62f,.56f};
    constexpr float foot=0.f, top=1.16f;
    box(u-.73f,u+.73f,v-.43f,v+.43f,foot-.26f,top,casework);
    box(u-.75f,u+.75f,v-.45f,v+.45f,top-.045f,top,{.62f,.58f,.48f},false);
    for(float offset:{-.36f,.36f}) {
        box(u+offset-.333f,u+offset+.333f,v-.444f,v-.43f,foot+.08f,top-.068f,front,false);
        const float handle=u+offset*.25f;
        box(handle-.018f,handle+.018f,v-.477f,v-.444f,foot+.70f,foot+.83f,trim,false);
    }
    box(u-.56f,u-.04f,v-.23f,v+.12f,top,top+.09f,{.65f,.53f,.35f},false);
    box(u-.53f,u-.08f,v-.19f,v+.09f,top+.09f,top+.125f,paper,false);
    box(u+.22f,u+.51f,v-.19f,v+.15f,top,top+.24f,{.57f,.56f,.48f},false);
    box(u+.23f,u+.50f,v-.198f,v-.19f,top+.082f,top+.141f,paper,false);
}

void recordsShelf(float u,float v,float width,int rows) {
    constexpr glm::vec3 steel{.32f,.40f,.39f}, wood{.56f,.49f,.38f};
    constexpr glm::vec3 folders[]{{.29f,.45f,.41f},{.62f,.49f,.34f},{.56f,.58f,.54f},{.48f,.37f,.34f}};
    const float left=u-width*.5f, right=u+width*.5f;
    constexpr float foot=0.f, base=0.f;
    const float top=foot+.20f+.52f*rows;
    constexpr float upright=.045f;
    box(left,right,v-.23f,v+.23f,std::min(base,foot-.20f),top,{},true,false);
    box(left,right,v+.17f,v+.23f,base,top,steel,false);
    for(float x:{left,right-upright})
        box(x,x+upright,v-.23f,v+.17f,base,top,steel,false);
    box(left+upright,right-upright,v-.23f,v+.17f,top-.042f,top,steel,false);
    for(int row=0;row<rows;++row) {
        const float y=foot+.14f+row*.52f;
        box(left+upright,right-upright,v-.23f,v+.17f,y,y+.048f,wood,false);
        const float shelf=y+.048f;
        const float slot=(width-.15f)/7.f;
        const int start=row%3==1?1:0;
        const int end=row%3==2?7:5;
        for(int i=start;i<end;++i) {
            const float x=left+.078f+i*slot;
            const float binder=(i+row)%3==0?slot*.84f:slot*.69f;
            const float front=v-.179f+.012f*((i+row)%3);
            const float h=.253f+.034f*((i+row*2)%4);
            box(x,x+binder,front,v+.105f,shelf,shelf+h,folders[(row+i)%4],false);
            box(x+binder*.21f,x+binder*.79f,front-.005f,front,shelf+.058f,shelf+.106f,paper,false);
        }
        if(end<7) {
            const float x=left+.078f+end*slot;
            const float edge=right-.070f;
            if(row%3==0) {
                box(x,edge,v-.18f,v+.105f,shelf,shelf+.18f,{.59f,.52f,.39f},false);
                box(x-.006f,edge+.006f,v-.188f,v+.111f,shelf+.159f,shelf+.186f,
                    {.65f,.58f,.45f},false);
                box(glm::mix(x,edge,.22f),glm::mix(x,edge,.78f),v-.185f,v-.18f,
                    shelf+.066f,shelf+.106f,paper,false);
            } else {
                box(x,edge,v-.156f,v+.10f,shelf,shelf+.064f,{.77f,.75f,.68f},false);
                box(x+.013f,edge-.011f,v-.170f,v+.077f,shelf+.064f,shelf+.098f,
                    {.68f,.58f,.41f},false);
            }
        }
    }
}


static glm::vec3 recordsNoticePoint() {
    return office::point(viewU,recordsBackAt(viewU)-.10f,recordsNoticeHeight);
}

static void appendRecordsInterior(std::vector<MeshVertex>& mesh) {
    constexpr glm::vec3 lowerWall{.59f,.64f,.60f}, dado{.67f,.63f,.54f}, skirting{.48f,.53f,.49f};
    const auto quad=[&](glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 d,glm::vec3 color) {
        for(auto p:{a,b,c,a,c,d}) mesh.push_back({p,color});
    };
    const auto ceilingPoint=[](float u,float v,float inset=0.f) {
        return office::point(u,v,recordsCeilingAt(u)-inset);
    };
    quad(ceilingPoint(recordsLeft,recordsFront),ceilingPoint(recordsRight,recordsFront),
         ceilingPoint(recordsRight,recordsBack),ceilingPoint(recordsLeft,recordsLeftBack),{.83f,.84f,.80f});
    const auto rearPoint=[](float u,float y,float inset=0.f) {
        return office::point(u,recordsBackAt(u)-inset,y);
    };
    quad(rearPoint(recordsLeft,0),rearPoint(recordsRight,0),
         rearPoint(recordsRight,recordsCeilingAt(recordsRight)),rearPoint(recordsLeft,recordsCeilingAt(recordsLeft)),
         {.77f,.76f,.70f});
    for(float u:{recordsLeft+.012f,recordsRight-.012f}) {
        const auto back=recordsBackAt(u);
        const float trimBottom=projectedRearHeight(u,1.03f);
        const float trimTop=projectedRearHeight(u,1.074f);
        const auto sideBand=[&](float frontBottom,float backBottom,float frontTop,float backTop,glm::vec3 color) {
            quad(office::point(u,recordsFront,frontBottom),office::point(u,back,backBottom),
                 office::point(u,back,backTop),office::point(u,recordsFront,frontTop),color*.94f);
        };
        sideBand(0,0,.106f,.106f,skirting);
        sideBand(.106f,.106f,1.03f,trimBottom,lowerWall);
        sideBand(1.03f,trimBottom,1.074f,trimTop,dado);
    }

    const auto rearBand=[&](float bottomLeft,float bottomRight,float topLeft,float topRight,float inset,glm::vec3 color) {
        quad(rearPoint(recordsLeft,bottomLeft,inset),rearPoint(recordsRight,bottomRight,inset),
             rearPoint(recordsRight,topRight,inset),rearPoint(recordsLeft,topLeft,inset),color);
    };
    const float trimLeft=projectedRearHeight(recordsLeft,1.03f);
    const float trimRight=projectedRearHeight(recordsRight,1.03f);
    rearBand(0,0,.106f,.106f,.019f,skirting);
    rearBand(.106f,.106f,trimLeft,trimRight,.019f,lowerWall);
    rearBand(trimLeft,trimRight,projectedRearHeight(recordsLeft,1.074f),
             projectedRearHeight(recordsRight,1.074f),.024f,dado);

    const auto panel=[&](float left,float right,float bottom,float top,float inset,glm::vec3 color) {
        // Intersect rays from the inspection eye with the angled wall so the frames line up through the window.
        const auto pointOnWall=[&](float u,float y) {
            const float offset=u-viewU;
            const float factor=(viewToRear-inset)/(viewToRear-rearWallSlope*offset);
            return office::point(viewU+offset*factor,viewV+viewToRear*factor,viewY+(y-viewY)*factor);
        };
        quad(pointOnWall(left,bottom),pointOnWall(right,bottom),pointOnWall(right,top),pointOnWall(left,top),color);
    };
    constexpr glm::vec3 frames{.35f,.43f,.40f}, teal{.32f,.47f,.43f};

    const auto lettering=[&](std::string_view text,float x,float top,float pixel,float inset,glm::vec3 color) {
        for(char c:text) {
            const auto bits=glyph(c);
            for(int row=0;row<7;++row) for(int column=0;column<5;++column) {
                if(!(bits[row]&(1<<(4-column)))) continue;
                const float left=x+column*pixel;
                const float y=top-row*pixel;
                panel(left,left+pixel*.92f,y-pixel*.92f,y,inset,color);
            }
            x+=pixel*6.f;
        }
    };
    for(size_t i=0;i<sortingBays.size();++i) {
        const auto& bay=sortingBays[i];
        const float u=viewU+(bay.placementU-viewU)*viewToRear/(bay.placementV-viewV);
        panel(u-1.05f,u+1.05f,1.11f,4.27f,.022f,frames);
        panel(u-1.00f,u+1.00f,1.17f,4.21f,.030f,{.70f,.73f,.67f});
        panel(u-1.00f,u+1.00f,1.17f,1.53f,.040f,{.58f,.64f,.59f});
        panel(u-.76f,u+.76f,3.70f,4.13f,.045f,teal);
        lettering(i==0?"A":"B",u-.62f,4.043f,.047f,.053f,paper);
        lettering("FILES",u-.18f,3.99f,.024f,.053f,paper);
    }

    panel(viewU-.80f,viewU+.80f,3.21f,4.20f,.022f,{.56f,.48f,.37f});
    panel(viewU-.755f,viewU+.755f,3.25f,4.155f,.029f,{.64f,.56f,.44f});
    for(float offset:{-.62f,-.20f,.22f}) {
        const float left=viewU+offset, top=3.98f+.11f*offset;
        panel(left,left+.37f,top-.60f,top,.040f,{.83f,.81f,.72f});
        panel(left+.155f,left+.21f,top-.045f,top+.011f,.050f,teal);
        for(int row=0;row<4;++row) {
            const float y=top-.18f-row*.082f;
            panel(left+.066f,left+.30f-row*.025f,y-.016f,y,.049f,{.56f,.59f,.53f});
        }
    }

    const float notice=recordsNoticeHeight;
    panel(viewU-.94f,viewU+.94f,notice-.48f,notice+.62f,.030f,frames);
    panel(viewU-.885f,viewU+.885f,notice-.42f,notice+.56f,.038f,paper);
    lettering("ACCESS",viewU-.58f,notice+.47f,.033f,.045f,trim);
    for(size_t i=0;i<recordsAccessCode.size();++i) {
        const float x=viewU+(static_cast<float>(i)-1.f)*.49f;
        panel(x-.215f,x+.215f,notice-.335f,notice+.18f,.046f,{.73f,.75f,.68f});
        const char digit=static_cast<char>('0'+recordsAccessCode[i]);
        lettering(std::string_view(&digit,1),x-.146f,notice+.143f,.058f,.051f,trim);
    }

    constexpr int columns=18, rows=12;
    for(int x=0;x<columns;++x) for(int y=0;y<rows;++y) {
        const float u0=glm::mix(recordsLeft,recordsRight,float(x)/columns);
        const float u1=glm::mix(recordsLeft,recordsRight,float(x+1)/columns);
        const auto tileCorner=[](float u,int row) {
            return office::point(u,glm::mix(recordsFront,recordsBackAt(u),float(row)/rows));
        };
        const auto color=(x+y)%2?glm::vec3(.568f,.596f,.562f):glm::vec3(.636f,.651f,.608f);
        quad(tileCorner(u0,y),tileCorner(u1,y),tileCorner(u1,y+1),tileCorner(u0,y+1),color);
    }
    for(float u:{2.45f,7.55f,12.85f}) for(float v:{10.48f,16.44f}) {
        const auto light=[&](float width,float depth,float inset,glm::vec3 color) {
            quad(ceilingPoint(u-width,v-depth,inset),ceilingPoint(u+width,v-depth,inset),
                 ceilingPoint(u+width,v+depth,inset),ceilingPoint(u-width,v+depth,inset),color);
        };
        light(.86f,.20f,.026f,{.71f,.72f,.67f});
        light(.78f,.138f,.033f,{.97f,.96f,.85f});
    }
}
