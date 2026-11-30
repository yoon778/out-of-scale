// Hand-placed blocks: keep silhouettes stable while the puzzle office moves.
inline void OfficeRoom::buildCity() {
    auto box=[&](glm::vec3 center,glm::vec3 size,glm::vec3 color,bool lit=false) {
        (lit?cityLights_:city_).push_back({{center-size*.5f,center+size*.5f},color});
    };
    box({0,-32.25f,-260},{360,.5f,540},{.28f,.31f,.31f});
    box({0,-31.97f,-250},{15,.04f,510},{.12f,.16f,.19f});
    // Heights are measured from the street. Opposite sides deliberately do not match.
    enum Style { Brick, Glass, Terrace, Apartment, Wing };
    struct Building { float x,z,w,d,h; Style style; };
    const Building buildings[]{
        {-20,-14,16,18,17,Brick}, {24,-22,20,16,34,Terrace},
        {-24,-46,12,16,61,Glass}, {18,-63,12,24,24,Brick},
        {-46,-23,20,14,40,Apartment}, {50,-55,18,20,70,Glass},
        {-18,-84,14,18,29,Apartment}, {-44,-100,26,30,77,Terrace},
        {34,-104,26,26,48,Wing}, {-22,-145,22,24,42,Wing},
        {19,-158,14,20,65,Glass}, {-75,-152,32,34,40,Apartment},
        {69,-150,22,28,31,Brick}, {-46,-205,32,24,88,Terrace},
        {42,-235,24,34,45,Apartment}, {-90,-300,40,38,110,Glass},
        {20,-310,16,30,72,Glass}, {-27,-355,28,26,35,Brick},
        {75,-370,42,40,98,Terrace}, {-124,-230,30,26,58,Wing}
    };
    int number=0;
    for(const auto& b:buildings) {
        const float side=b.x<0?-1.f:1.f;
        const glm::vec3 palette[]{
            {.57f,.36f,.25f},{.23f,.36f,.43f},{.59f,.58f,.5f},
            {.48f,.49f,.46f},{.35f,.4f,.43f}
        };
        const auto color=palette[b.style]*((number%3)==0?.9f:1.f);
        auto glow=[&](int row,int column) {
            const int pattern=(number*17+row*7+column*11)%9;
            return pattern<3?glm::vec3(.075f,.12f,.16f):
                (pattern<7?glm::vec3(.86f,.68f,.36f):glm::vec3(.38f,.57f,.64f));
        };
        auto volume=[&](float x,float z,float w,float d,float bottom,float height,int detail) {
            const float top=bottom+height,front=z+d*.5f+.10f,inner=x-side*(w*.5f+.10f);
            box({x,bottom+height*.5f,z},{w,height,d},color);
            box({x,top+.15f,z},{w+.25f,.3f,d+.25f},{.2f,.25f,.27f});
            if(detail==Glass) {
                // Narrow vertical glass bays and a different floor rhythm from masonry.
                for(int col=0;col<3;++col) {
                    const float dx=(col-1)*w*.28f;
                    box({x+dx,bottom+height*.5f,front},{w*.23f,height-1.2f,.08f},{.2f,.38f,.46f},true);
                }
                for(int col=0;col<2;++col)
                    box({inner,bottom+height*.5f,z+(col-.5f)*d*.43f},{.08f,height-1.2f,d*.34f},{.23f,.4f,.48f},true);
                for(int row=1;row<8;++row) {
                    const float y=bottom+height*row/8.f;
                    box({x,y,front+.07f},{w,.15f,.12f},{.14f,.22f,.27f});
                    box({inner-side*.07f,y,z},{.12f,.15f,d},{.14f,.22f,.27f});
                    if(row%3==number%3)
                        box({x-w*.28f,y+height/19.f,front+.08f},{w*.22f,height/12.f,.03f},glow(row,1),true);
                }
            } else {
                const int rows=std::max(2,std::min(8,int(height/3.8f)));
                const int cols=detail==Brick?3:2;
                for(int row=0;row<rows;++row) {
                    const float y=bottom+(row+.65f)*height/float(rows);
                    for(int col=0;col<cols;++col) {
                        const float dx=((col+.5f)/cols-.5f)*w*.86f;
                        box({x+dx,y,front},{w*(detail==Brick?.13f:.31f),1.6f,.08f},glow(row,col),true);
                    }
                    for(int col=0;col<2;++col)
                        box({inner,y,z+(col-.5f)*d*.48f},{.08f,1.6f,d*(detail==Brick?.15f:.3f)},glow(row,col+3),true);
                    if(detail==Apartment && row%2==0) {
                        box({x,y-1.05f,front+.32f},{w*.83f,.18f,.8f},{.62f,.61f,.54f});
                        box({x,y-.55f,front+.68f},{w*.83f,.75f,.08f},{.29f,.35f,.36f});
                    }
                }
            }
        };
        if(b.style==Terrace) {
            // Broad base, offset middle, then a narrow crown with planted roof terraces.
            volume(b.x,b.z,b.w,b.d,-32,b.h*.35f,Terrace);
            volume(b.x+side*b.w*.1f,b.z-b.d*.1f,b.w*.72f,b.d*.72f,-32+b.h*.35f,b.h*.4f,Terrace);
            volume(b.x+side*b.w*.18f,b.z-b.d*.18f,b.w*.43f,b.d*.45f,-32+b.h*.75f,b.h*.25f,Glass);
            for(int i=0;i<3;++i) {
                box({b.x+(i-1)*b.w*.23f,-32+b.h*.35f+.38f,b.z+b.d*.36f},{b.w*.13f,.65f,1.5f},{.24f,.32f,.25f});
            }
        } else if(b.style==Wing) {
            volume(b.x,b.z,b.w,b.d,-32,6,Brick);
            volume(b.x-side*b.w*.18f,b.z-b.d*.1f,b.w*.6f,b.d*.75f,-26,b.h-6,Wing);
            volume(b.x+side*b.w*.28f,b.z+b.d*.15f,b.w*.4f,b.d*.7f,-26,b.h*.48f,Apartment);
        } else {
            volume(b.x,b.z,b.w,b.d,-32,b.h,b.style);
        }
        // Different roof equipment keeps the skyline from repeating a single cap.
        const float top=b.h-32;
        if(b.style==Brick) {
            box({b.x-b.w*.2f,top+1.4f,b.z},{2.6f,2.8f,2.6f},{.35f,.3f,.25f});
            box({b.x+b.w*.22f,top+.65f,b.z-1},{3.2f,1.3f,2.2f},{.41f,.46f,.46f});
        } else if(b.style==Glass) {
            box({b.x,top+1.3f,b.z},{b.w*.35f,2.6f,b.d*.35f},{.18f,.27f,.31f});
            box({b.x,top+4.3f,b.z},{.18f,3.4f,.18f},{.48f,.52f,.52f});
        }
        if(number<7 && b.style!=Glass) {
            const float inner=b.x-side*(b.w*.5f+.45f);
            box({inner,-17,b.z},{.8f,.2f,b.d*.5f},{.28f,.32f,.32f});
            box({inner,-14.9f,b.z+2},{.8f,1.2f,1.5f},{.57f,.56f,.48f});
        }
        ++number;
    }
    // Pocket gardens occupy setbacks rather than forming another mirrored row.
    for(const auto& garden:{glm::vec3(-20,-31.8f,-112),glm::vec3(24,-31.8f,-42),
                            glm::vec3(48,-31.8f,-181),glm::vec3(-58,-31.8f,-65)}) {
        box(garden,{9,.4f,7},{.27f,.35f,.28f});
        for(int i=0;i<3;++i) {
            const auto p=garden+glm::vec3(-2.5f+i*2.6f,0,(i%2)*2.f-1);
            box(p+glm::vec3(0,1.5f,0),{.28f,3,.28f},{.34f,.26f,.18f});
            box(p+glm::vec3(0,3.2f,0),{2.2f,2.3f,2.2f},{.2f,.33f,.25f});
        }
    }
    for(float side:{-1.f,1.f}) {
        box({side*8.5f,-31.85f,-250},{2,.3f,510},{.48f,.47f,.41f});
        for(int i=0;i<7;++i) {
            const float z=-15-i*42.f;
            box({side*8.4f,-29.2f,z},{.16f,5.6f,.16f},{.19f,.24f,.25f});
            box({side*7.9f,-26.45f,z},{1.3f,.14f,.45f},{1,.77f,.4f},true);
        }
    }
    for(int i=0;i<31;++i)
        box({0,-31.93f,-8-i*16.f},{.16f,.025f,5},{.72f,.69f,.48f});
    for(float z:{-34.f,-125.f,-270.f}) {
        box({0,-31.92f,z},{300,.025f,6},{.17f,.2f,.21f});
        for(int i=0;i<5;++i)
            box({-5.f+i*2.5f,-31.89f,z+4.7f},{1.2f,.02f,2},{.7f,.7f,.61f});
    }
}
