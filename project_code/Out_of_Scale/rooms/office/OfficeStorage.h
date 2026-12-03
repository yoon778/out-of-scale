#pragma once
#include <array>
#include "../shared/BoxRenderer.h"
#include "../school/SchoolRenderer.h"
// Solid everyday storage props on the landing. Bounds are shared by
// walking, rolling and occlusion; no extra puzzle interactions live here.
namespace officeStorage {
struct Bounds { glm::vec3 center,size; };
inline const std::array<Bounds,1> props{{
    {{2.15f,1.15f,-36.68f},{.85f,2.3f,.65f}}
}};
inline bool blocksPlayer(glm::vec3 eye,float floor) {
    for(const auto& b:props) {
        const auto p=eye-glm::vec3(0,floor,0),half=b.size*.5f;
        if(std::abs(p.x-b.center.x)<half.x+.25f && std::abs(p.z-b.center.z)<half.z+.25f &&
            p.y-1.65f<b.center.y+half.y && p.y+.2f>b.center.y-half.y) return true;
    }
    return false;
}
inline void draw(const glm::mat4& vp,float base,const BoxRenderer& renderer) {
    renderer.begin(vp);
    auto box=[&](glm::vec3 c,glm::vec3 size,glm::vec3 color) {renderer.drawBox(c+glm::vec3(0,base,0),size,color);};
    // A genuine narrow steel locker, beside the exit.
    box({2.15f,1.08f,-36.68f},{.85f,2.16f,.65f},{.53f,.60f,.61f});
    box({2.15f,1.12f,-36.344f},{.77f,1.98f,.025f},{.77f,.84f,.82f});
    box({2.15f,.12f,-36.68f},{.78f,.24f,.59f},{.23f,.29f,.29f});
    box({1.87f,1.14f,-36.31f},{.035f,.22f,.055f},{.76f,.77f,.69f});
    for(float y:{.45f,.51f,.57f,1.82f,1.88f,1.94f})
        box({2.15f,y,-36.325f},{.4f,.017f,.012f},{.18f,.25f,.26f});
    box({2.18f,2.24f,-36.7f},{.55f,.16f,.43f},{.61f,.49f,.32f});
}
}
