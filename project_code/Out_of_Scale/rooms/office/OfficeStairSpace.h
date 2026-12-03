#pragma once
#include <GL/glm/glm.hpp>
#include <GL/glm/gtc/matrix_transform.hpp>
#include <cmath>

// One fixed world transform for the WALKABLE staircase, furniture and fixtures.
// Parallel storey joins converge at the maintenance observation position.
// The service passage joins the stairwell to the vehicle gallery.
namespace officeStairSpace {
inline constexpr float exitX=-.95f, exitZ=-37.2f;
inline constexpr float passageLeft=exitX-1.3f, passageRight=exitX+2.2f;
inline constexpr float galleryJoinZ=-41.50f, balconyEdgeZ=-44.6f, observationZ=-42.45f, passageHeight=3.25f;
inline constexpr float parkingSetback=3.15f;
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
// The playable garage uses the same coordinates as the stairs. Only the car
// and the boarding camera translate between the garage and cinematic space.
inline glm::vec3 galleryOffset(float floor) {
    return observation+glm::vec3(3.5f+parkingSetback,-floor-1.65f,39.7f);
}
inline float floorFor(glm::vec3 p) { return std::round((p.y-1.65f+7.2f)/21.6f)*21.6f-7.2f; }
inline glm::vec3 galleryPoint(glm::vec3 p) { return p+galleryOffset(floorFor(p)); }
}
