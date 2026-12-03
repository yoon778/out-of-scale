#pragma once
#include "../school/SchoolRenderer.h"
#include "../shared/QuadMesh.h"

// All dimensions are in stairwell coordinates. The two bends hide both rooms
// from the middle of the cross passage, where the active room can change.
namespace officePassage {
    constexpr float doorX=-11.1f, doorZ=12.f, seamX=-7.3f;
    constexpr float landingMinZ=-2.f, landingMaxZ=.2f;
    // Keep the hall outside the stairwell's structural shell. Only the
    // short threshold crosses that shell, through its matching wall opening.
    constexpr float hallRight=-2.95f, hallLeft=hallRight-2.2f;
    constexpr float height=2.8f;
    constexpr float stairWallX=-2.4f;
    struct Rect { float x0,z0,x1,z1; };
    constexpr Rect floor[] {
        {-12.2f,6.2f,-10.f,doorZ}, {-12.2f,4.f,hallRight,6.2f}, {hallLeft,landingMinZ,hallRight,4.f},
        {hallRight,landingMinZ,stairWallX,landingMaxZ}
    };
    constexpr Rect walls[] {
        {-12.32f,3.88f,-12.2f,doorZ}, {-10.f,6.2f,-9.88f,doorZ},
        {-9.88f,6.2f,hallRight+.12f,6.32f}, {-12.2f,3.88f,hallLeft,4.f},
        {hallLeft-.12f,landingMinZ,hallLeft,4.f}, {hallLeft-.12f,landingMinZ-.12f,stairWallX,landingMinZ},
        {hallRight,landingMaxZ,hallRight+.12f,6.2f}, {hallRight+.12f,landingMaxZ,stairWallX,landingMaxZ+.12f}
    };
    inline bool contains(float x,float z) {
        for(const auto& r:floor)
            if(x>=r.x0 && x<=r.x1 && z>=r.z0 && z<=r.z1) return true;
        return false;
    }
    inline float darknessProgress(glm::vec3 eye) {
        // The route runs east and south through both bends.
        constexpr float landingCenterZ=(landingMinZ+landingMaxZ)*.5f;
        constexpr float length=(stairWallX-doorX)+(doorZ-landingCenterZ);
        const float east=glm::clamp(eye.x,doorX,stairWallX)-doorX;
        const float south=doorZ-glm::clamp(eye.z,landingCenterZ,doorZ);
        return glm::smoothstep(0.f,1.f,(east+south)/length);
    }
    inline void draw(school::Renderer& renderer,const glm::mat4& vp,glm::vec3 eye) {
        renderer.begin(vp,eye);
        auto slab=[&](Rect r,float bottom,float top,glm::vec3 color,bool omitStairEnd=false) {
            const glm::vec3 center{(r.x0+r.x1)*.5f,(bottom+top)*.5f,(r.z0+r.z1)*.5f};
            const glm::vec3 size{r.x1-r.x0,top-bottom,r.z1-r.z0};
            if(omitStairEnd) quadmesh::boxWithoutPositiveXFace(renderer,center,size,color);
            else renderer.box(center,size,color);
        };
        for(const auto& r:floor) {
            slab(r,-.16f,0,{.49f,.51f,.47f});
            slab(r,height,height+.14f,{.65f,.67f,.63f});
        }
        for(const auto& r:walls) {
            // The stairwell wall already covers the two ends beside the opening.
            const bool atStairs=r.x1==stairWallX;
            slab(r,0,.89f,{.26f,.36f,.36f},atStairs);
            slab(r,.89f,.93f,{.36f,.46f,.43f},atStairs);
            slab(r,.93f,height,{.64f,.67f,.63f},atStairs);
        }
        for(auto lamp:{glm::vec3(doorX,height-.04f,8.3f),glm::vec3(seamX,height-.04f,5.1f),
                       glm::vec3(hallRight-1.1f,height-.04f,1.7f)})
            renderer.box(lamp,{.55f,.07f,1.05f},{.93f,.90f,.76f});
        renderer.sign(L"계단실  →",{doorX,1.65f,4.012f},{.7f,0,0},{0,.15f,0});
        renderer.sign(L"←  계단실",{hallRight-.012f,1.65f,5.1f},{0,0,.7f},{0,.15f,0});
        renderer.sign(L"3F  계단  →",{hallRight-1.1f,1.65f,landingMinZ+.012f},{.7f,0,0},{0,.15f,0});
        renderer.flush();
    }
}
