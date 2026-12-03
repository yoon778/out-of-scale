#pragma once
#include <GL/glm/glm.hpp>
#include <algorithm>
#include <cmath>

namespace firstPerson {
inline constexpr float walkSpeed=4.f, jumpSpeed=4.8f, gravity=9.8f;
inline constexpr float sensitivity=.0025f, pitchLimit=1.553343f, fov=68.f;
inline glm::vec3 walk(glm::vec3& velocity,glm::vec3 input,float dt) {
    const auto target=input*(walkSpeed/std::max(1.f,glm::length(input)));
    const float response=glm::length(input)>.001f ? 26.f : 42.f;
    const float blend=-std::expm1(-response*dt);
    const auto step=target*dt+(velocity-target)*(blend/response);
    velocity+=(target-velocity)*blend;
    if(glm::length(target)==0.f && glm::length(velocity)<.001f) velocity={};
    return step;
}
inline float rise(float& speed,float dt) {
    const float dy=(speed-.5f*gravity*dt)*dt;
    speed-=gravity*dt;
    return dy;
}
}
