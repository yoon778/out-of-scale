#pragma once
#include <GL/glm/glm.hpp>
#include <GL/glm/gtc/matrix_transform.hpp>
#include <cmath>

// One fixed world transform for the WALKABLE staircase, furniture and moon.
// Parallel storey joins converge at the maintenance observation position.
// Nothing is copied, replaced or rotated when the player leaves the cabinet.
namespace officeStairSpace {
inline const glm::vec3 observation{-15,-40,-50};
inline glm::mat4 model() {
    glm::mat4 m(1);
    m[1]=glm::vec4(observation/observation.y,1.f/observation.y);
    // The exterior uses office-building units; the interior lens preserves the
    // established walking scale. This is the same mesh transform, not a replica.
    const auto reference=glm::normalize(glm::vec3(16.6666667f,26.6666667f,21.3333333f));
    const auto orientation=glm::inverse(glm::lookAt(glm::vec3(0),glm::vec3(0,0,1),glm::vec3(0,1,0)))*
        glm::lookAt(glm::vec3(0),reference,glm::vec3(0,1,0));
    return glm::translate(glm::mat4(1),observation)*orientation*glm::scale(glm::mat4(1),glm::vec3(.25f))*
        glm::translate(glm::mat4(1),-observation)*m;
}
inline glm::vec3 stair(glm::vec3 p) {
    const auto q=model()*glm::vec4(p,1);
    return glm::vec3(q)/q.w;
}
inline glm::vec3 passage(glm::vec3 p,float floor) {
    const float t=glm::clamp((-p.z-37.2f)/2.f,0.f,1.f);
    const auto gallery=observation+glm::vec3(p.x+3.5f,p.y-floor-1.65f,p.z+39.7f);
    if(t>=1 || (p.x<=-1.299f && p.z< -37.2f)) return gallery;
    const auto start=stair({p.x,p.y,-37.2f});
    const auto end=observation+glm::vec3(p.x+3.5f,p.y-floor-1.65f,.5f);
    return glm::mix(start,end,t);
}
inline bool inPassage(glm::vec3 p) { return p.z< -37.2f; }
inline float floorFor(glm::vec3 p) { return std::round((p.y-1.65f+7.2f)/21.6f)*21.6f-7.2f; }
inline glm::vec3 point(glm::vec3 p) {
    return inPassage(p)?passage(p,floorFor(p)):stair(p);
}
inline glm::vec3 direction(glm::vec3,glm::vec3 worldDirection) { return worldDirection; }
inline glm::mat4 worldViewProjection(const glm::mat4& input,glm::vec3 eye,glm::vec3 direction) {
    if(!inPassage(eye)) return input*glm::inverse(model());
    const auto at=point(eye);
    const auto physicalView=glm::lookAt(at,at+direction,glm::vec3(0,1,0));
    const auto stairEye=stair(eye);
    const auto localLens=input*glm::inverse(model())*
        glm::inverse(glm::lookAt(stairEye,stairEye+direction,glm::vec3(0,1,0)));
    // Preserve a human-sized doorway and level floor while crossing the compact
    // non-Euclidean service connection. In the gallery this Jacobian is identity.
    constexpr float e=.002f;
    glm::mat3 jacobian;
    const float floor=floorFor(eye);
    for(int axis=0;axis<3;++axis) {
        auto p=eye;p[axis]+=e;
        jacobian[axis]=(passage(p,floor)-at)/e;
    }
    const auto local=glm::translate(glm::mat4(1),eye)*glm::mat4(glm::inverse(jacobian))*
        glm::translate(glm::mat4(1),-at);
    const auto passageLens=input*local*glm::inverse(physicalView);
    const float blend=glm::smoothstep(0.f,.3f,-eye.z-37.2f);
    return (localLens*(1-blend)+passageLens*blend)*physicalView;
}
}
