#pragma once
#include "../shared/BoxRenderer.h"
#include <array>
#include <cmath>

// World-space street shared by the departure camera and scenery. Buildings stay
// fixed; nearby curbs, shop fronts and lamps provide parallax from the car seat.
namespace officeCity {
inline constexpr float ground=-41.65f,roadX=-34.2f,halfRoad=6.5f;
inline constexpr float bridgeStopZ=-234.f,nearBankZ=bridgeStopZ-8.f,farBankZ=nearBankZ-15.f;
inline constexpr float terminusZ=farBankZ-159.f;
inline float quayOffset(float z) {
    const float metres=farBankZ-z;
    return 23.f*(glm::smoothstep(9.f,62.f,metres)-glm::smoothstep(87.f,143.f,metres));
}
inline constexpr std::array<float,2> junctions{{-112,-168}};
struct Building { float x,z,w,d,h; int style; };
inline constexpr std::array<Building,18> buildings{{
    {-50,-77,12,16,19,0},{-55,-96,17,13,31,1},
    {-18,-82,14,20,12,2},{-14,-98,19,10,25,3},
    {-50,-130,12,18,14,2},{-55,-150,18,15,28,0},
    {-5,-130,16,17,34,1},{-7,-151,12,13,16,3},
    {-51,-187,14,18,24,3},{-54,-210,18,19,13,2},
    {-17,-187,15,17,18,0},{-13,-211,20,20,32,1},
    {-74,-83,18,22,42,1},{5,-92,18,23,37,0},
    {-76,-139,23,24,35,3},{7,-143,22,20,46,1},
    {-76,-200,21,26,40,0},{9,-202,23,24,39,3}
}};
inline bool intersection(float z,float margin=0) {
    for(float j:junctions) if(std::abs(z-j)<6.f+margin) return true;
    return false;
}
inline bool vehicleClear(glm::vec3 p,float radius=0) {
    if(p.z> -66) return true; // Entrance swept-volume checks belong to the stairwell.
    if(std::abs(p.x-roadX)>halfRoad-radius) return false;
    for(const auto& b:buildings)
        if(std::abs(p.x-b.x)<b.w*.5f+radius && std::abs(p.z-b.z)<b.d*.5f+radius) return false;
    return p.z> -229+radius;
}
inline void draw(const glm::mat4& vp,glm::vec3 eye,const BoxRenderer& boxes,float time,bool puzzles=false) {
    boxes.begin(vp);
    auto box=[&](glm::vec3 p,glm::vec3 size,glm::vec3 c) { p.y+=ground;boxes.drawBox(p,size,c); };
    const glm::vec3 asphalt{.17f,.21f,.23f},paving{.45f,.47f,.45f},white{.78f,.79f,.72f};
    if(puzzles) {
        box({-34,-.7f,(nearBankZ-56.f)*.5f},{145,1,-56.f-nearBankZ},{.21f,.27f,.27f});
        box({-34,-.73f,(farBankZ+terminusZ-20.f)*.5f},{145,1,farBankZ-terminusZ+20.f},{.44f,.46f,.34f});
        box({roadX,-.1f,(nearBankZ-56.f)*.5f},{13,.2f,-56.f-nearBankZ},asphalt);
        // A small turning bay and its platform close the last bus stop.
        box({-40.f,-.105f,terminusZ+5.f},{12.f,.2f,10.f},asphalt);
        box({-46.8f,.10f,terminusZ+5.f},{1.8f,.40f,11.f},paving);
        for(float z:{terminusZ+1.3f,terminusZ+8.7f}) box({-45.1f,.02f,z},{1.8f,.025f,.10f},white);
        for(float x:{-44.f,-41.5f,-39.f}) {
            box({x,.30f,terminusZ-.12f},{.18f,.65f,.18f},{.33f,.38f,.38f});
            box({x,.49f,terminusZ-.12f},{.19f,.10f,.19f},{.97f,.78f,.36f});
        }
        // The canal runs below both decks and out beyond the roadside pavement.
        box({-34,-2.18f,nearBankZ-7.5f},{145,.16f,15},{.20f,.39f,.41f});
    } else {
        box({-34,-.7f,-145},{145,1,230},{.21f,.27f,.27f});
        box({roadX,-.1f,-143},{13,.2f,174},asphalt);
    }
    for(float j:junctions) {
        if(puzzles && j==-112.f) {
            // Only a recessed loading door interrupts this street frontage.
            box({-25.3f,-.09f,j},{5.2f,.18f,10},asphalt);
        } else box({-34,-.09f,j},{135,.18f,12},asphalt);
    }
    if(puzzles) {
        // The old west carriageway is a raised loading platform. Only one vehicle fits beside it.
        box({-37.15f,.34f,-101.5f},{7.1f,.68f,91.f},paving);
        box({-33.72f,1.04f,-101.5f},{.24f,.76f,91.f},{.49f,.51f,.48f});
        for(float z=-60;z>=-147;z-=5.5f)
            box({-33.58f,1.12f,z},{.035f,.14f,.32f},{.91f,.75f,.40f});
        // Side walls return into the painted mill yard, leaving the centre clear for reversing.
        for(const auto ends:{glm::vec2(-56,-104.5f),glm::vec2(-120.4f,-147)}) {
            const float z=(ends.x+ends.y)*.5f,len=ends.x-ends.y;
            box({-27.6f,1.65f,z},{.36f,3.3f,len},{.42f,.47f,.45f});
            box({-27.6f,3.31f,z},{.48f,.14f,len},{.29f,.34f,.33f});
            for(float post=ends.x-.45f;post>ends.y;post-=4.5f)
                box({-27.78f,1.65f,post},{.16f,3.32f,.20f},{.35f,.40f,.39f});
        }
        for(float z:{-104.5f,-120.4f})
            box({-25.25f,1.65f,z},{4.7f,3.3f,.28f},{.42f,.47f,.45f});
        for(float x:{-33.3f,-27.98f})
            box({x,.018f,-101.5f},{.1f,.023f,91.f},white);
    }
    for(float side:{-1.f,1.f}) {
        const float x=roadX+side*8.2f;
        for(const auto span:std::array<glm::vec2,3>{{{-67,-106},{-118,-162},{-174,-230}}}) {
            const float mid=(span.x+span.y)*.5f,len=std::abs(span.y-span.x);
            if(puzzles && span.y== -230) {
                const float len=-174.f-nearBankZ,z=(-174.f+nearBankZ)*.5f;
                box({x,.1f,z},{3.4f,.2f,len},paving);
                box({roadX+side*6.6f,.17f,z},{.22f,.34f,len},{.63f,.65f,.61f});
                continue;
            }
            box({x,.1f,mid},{3.4f,.2f,len},paving);
            box({roadX+side*6.6f,.17f,mid},{.22f,.34f,len},{.63f,.65f,.61f});
        }
    }
    for(float z=-67;z>(puzzles?nearBankZ+2.f:-230.f);z-=6) if(!intersection(z,3)) {
        if(puzzles && z>=-147.f) continue;
        for(float x:{roadX-.14f,roadX+.14f}) box({x,.012f,z},{.09f,.022f,3},{.9f,.71f,.32f});
        for(float side:{-1.f,1.f}) box({roadX+side*5.9f,.012f,z},{.1f,.022f,5.8f},white);
    }
    for(float j:junctions) {
        if(puzzles && j==-112.f) continue;
        for(float end:{-1.f,1.f}) for(int n=0;n<11;++n)
            box({roadX-5.8f+n*1.15f,.025f,j+end*8.3f},{.6f,.03f,3.4f},white);
        for(float side:{-1.f,1.f}) {
            const float x=roadX+side*7.3f;
            box({x,2.7f,j-7.2f},{.16f,5.4f,.16f},{.19f,.24f,.24f});
            box({x-side*1.8f,5.3f,j-7.2f},{3.6f,.16f,.16f},{.22f,.25f,.24f});
            box({x-side*3.5f,4.9f,j-7.2f},{.42f,.95f,.3f},{.1f,.14f,.15f});
            box({x-side*3.5f,4.62f,j-7.01f},{.24f,.22f,.06f},{.36f,.92f,.59f});
        }
    }
    const std::array<glm::vec3,4> palette{{{.39f,.43f,.45f},{.24f,.34f,.4f},{.52f,.43f,.35f},{.43f,.47f,.44f}}};
    for(const auto& b:buildings) {
        if(std::abs(b.z-eye.z)>130) continue;
        const auto c=palette[b.style];
        box({b.x,b.h*.5f+.2f,b.z},{b.w,b.h,b.d},c);
        if(b.style==1 || b.style==3)
            box({b.x+1,b.h+2.1f,b.z-1},{b.w*.7f,4,b.d*.7f},c*.88f);
        box({b.x,b.h+.3f,b.z},{b.w+.3f,.3f,b.d+.3f},c*.75f);
        box({b.x-1,b.h+.9f,b.z},{2.6f,1.2f,2},{.29f,.34f,.35f});
        const float face=b.x<roadX?1.f:-1.f;
        for(float y=4.6f;y<b.h-1;y+=3.2f) {
            const int row=int(y/3.2f);
            for(float z=-b.d*.5f+1.5f;z<b.d*.5f-1;z+=2.8f) {
                const bool lit=(row+int(z+30)+b.style)%4!=0;
                box({b.x+face*(b.w*.5f+.025f),y,b.z+z},{.05f,1.25f,1.3f},
                    lit?glm::vec3(.68f,.64f,.46f):glm::vec3(.15f,.24f,.3f));
            }
            for(float x=-b.w*.5f+1.5f;x<b.w*.5f-1;x+=3)
                box({b.x+x,y,b.z+b.d*.5f+.025f},{1.4f,1.25f,.05f},{.37f,.46f,.48f});
        }
        // These rear elevations face the mural yard. Give them floor lines and windows
        // so the plain tower sides above the low workshops read as occupied buildings.
        if(puzzles && (b.z==-98 || b.z==-92)) {
            const float rear=b.z-b.d*.5f;
            box({b.x,-.06f,b.z},{b.w,.54f,b.d},{.34f,.36f,.34f});
            for(float h=4.7f;h<b.h-1.f;h+=3.2f) {
                box({b.x,h-.82f,rear-.025f},{b.w,.12f,.065f},c*.88f);
                for(float x=b.x-b.w*.5f+2.f;x<b.x+b.w*.5f-1.f;x+=3.75f) {
                    box({x,h,rear-.042f},{1.88f,1.33f,.09f},c*.63f);
                    box({x,h,rear-.10f},{1.66f,1.12f,.035f},{.39f,.48f,.48f});
                }
            }
        }
        // Each frontage belongs to its building: shop arcade, glazed offices,
        // loading warehouse or apartments with inset balcony doors.
        const float street=b.x+face*b.w*.5f;
        auto facade=[&](float out,float y,float along,glm::vec3 size,glm::vec3 tint) {
            box({street+face*out,y,b.z+along},size,tint);
        };
        const glm::vec3 glass{.23f,.38f,.41f},trim{.75f,.72f,.60f};
        if(b.style==0) {
            for(float z=-b.d*.5f+2.f;z<b.d*.5f-1.f;z+=4.f) {
                facade(.08f,1.55f,z,{.14f,2.5f,3.5f},glass);
                facade(.13f,1.55f,z+.8f,{.12f,2.55f,.09f},trim);
                facade(.65f,3.f,z,{1.4f,.18f,3.75f},{.28f,.49f,.44f});
                facade(1.23f,2.86f,z,{.13f,.24f,3.75f},trim);
            }
        } else if(b.style==1) {
            for(float y=3.8f;y<b.h;y+=3.2f) {
                facade(.065f,y,0,{.15f,1.38f,b.d-.9f},glass);
                facade(.14f,y-.75f,0,{.30f,.22f,b.d},trim);
            }
            for(float z=-b.d*.5f+1.4f;z<b.d*.5f;z+=4.8f)
                facade(.18f,b.h*.51f,z,{.16f,b.h-.9f,.17f},c*.78f);
        } else if(b.style==2) {
            for(float z:{-.24f*b.d,.24f*b.d}) {
                facade(.08f,1.7f,z,{.15f,3.25f,b.d*.35f},c*.66f);
                for(float h=.55f;h<3.3f;h+=.48f)
                    facade(.17f,h,z,{.08f,.065f,b.d*.34f},c*.86f);
            }
            facade(.8f,3.58f,0,{1.75f,.20f,b.d*.91f},{.42f,.38f,.32f});
            for(float z:{-.29f*b.d,.29f*b.d})
                box({b.x,b.h+.88f,b.z+z},{b.w*.64f,1.24f,2.3f},glass);
        } else {
            for(float y=4.5f;y<b.h-1;y+=6.4f) for(float z:{-.23f*b.d,.23f*b.d}) {
                facade(.43f,y-.77f,z,{1.05f,.19f,3.55f},trim);
                facade(.90f,y-.28f,z,{.11f,.86f,3.45f},c*.80f);
                for(float side:{-1.67f,1.67f})
                    facade(.48f,y-.28f,z+side,{.94f,.86f,.11f},c*.8f);
            }
        }
    }
    for(float z=-76;z>(puzzles?nearBankZ+3.f:-225.f);z-=18) {
        if(intersection(z,5)) continue;
        for(float side:{-1.f,1.f}) {
            const float x=roadX+side*7.4f;
            box({x,2.8f,z},{.13f,5.6f,.13f},{.23f,.28f,.29f});
            box({x-side*.8f,5.5f,z},{1.6f,.12f,.14f},{.31f,.35f,.35f});
            box({x-side*1.5f,5.42f,z},{.55f,.1f,.45f},{1,.85f,.5f});
            const float tx=x+side*1.8f;
            box({tx,1.1f,z-5},{.24f,2.2f,.24f},{.32f,.28f,.22f});
            box({tx,2.9f,z-5},{2.2f,2.3f,2.1f},{.19f,.32f,.27f});
            box({tx+.4f,3.85f,z-5.2f},{1.4f,1.1f,1.5f},{.23f,.37f,.29f});
        }
    }
    // A bus shelter and opposing traffic provide human-scale motion cues.
    box({-24.3f,2.65f,-139},{2.7f,.15f,5.4f},{.3f,.42f,.43f});
    for(float z:{-141.4f,-136.6f}) box({-24.3f,1.4f,z},{.12f,2.8f,.12f},{.35f,.4f,.39f});
    box({-23.5f,.7f,-139},{.7f,.17f,3.5f},{.48f,.4f,.29f});
    for(int i=0;i<(puzzles?0:3);++i) {
        const float z=-221+std::fmod(time*4.f+i*48.f,149.f),x=roadX-3.2f;
        const glm::vec3 c=i==0?glm::vec3(.51f,.57f,.57f):i==1?glm::vec3(.35f,.27f,.23f):glm::vec3(.24f,.38f,.46f);
        box({x,.65f,z},{1.8f,.75f,4},c);
        box({x,1.2f,z-.2f},{1.55f,.65f,2},{.16f,.25f,.3f});
        for(float side:{-1.f,1.f}) for(float end:{-1.f,1.f})
            box({x+side*.83f,.3f,z+end*1.3f},{.25f,.6f,.65f},{.1f,.13f,.14f});
        for(float side:{-1.f,1.f}) box({x+side*.6f,.7f,z+2.01f},{.3f,.18f,.04f},{.96f,.87f,.61f});
    }
}
}
