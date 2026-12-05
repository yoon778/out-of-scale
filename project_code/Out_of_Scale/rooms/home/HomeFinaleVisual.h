#pragma once

#include "FinaleDecor.h"
#include "../shared/BoxRenderer.h"

#include <GL/glm/gtc/matrix_transform.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <span>
#include <vector>

namespace home_finale {
// Daylight beyond the last door; the whiteout as the player walks into it uses the same colour.
inline constexpr glm::vec3 exitLight{1.0f, .98f, .92f};

namespace visual_detail {
struct Range {
    GLint first;
    GLsizei count;
};

inline constexpr float exitDoorHeight = 2.70f;
inline constexpr glm::vec3 wall{.33f, .39f, .41f};
inline constexpr glm::vec3 column{.30f, .35f, .37f};
inline constexpr glm::vec3 darkTrim{.18f, .24f, .26f};
inline constexpr glm::vec3 bronze{.79f, .64f, .42f};
inline constexpr glm::vec3 ivory{.93f, .89f, .73f};
inline constexpr glm::vec3 oak{.57f, .37f, .23f};
inline constexpr glm::vec3 sage{.36f, .47f, .36f};
inline constexpr float midZ = (frontZ + backZ) * .5f;
inline constexpr float aisle = 2.40f;

inline void shadedBox(std::vector<MeshVertex>& vertices, glm::vec3 center, glm::vec3 size, glm::vec3 color,
                      bool glowing) {
    constexpr std::array<glm::vec3, 8> corners{{
        {-.5f, -.5f, -.5f}, {.5f, -.5f, -.5f}, {.5f, .5f, -.5f}, {-.5f, .5f, -.5f},
        {-.5f, -.5f, .5f}, {.5f, -.5f, .5f}, {.5f, .5f, .5f}, {-.5f, .5f, .5f},
    }};
    constexpr int indices[6][6]{{0,3,2,0,2,1}, {4,5,6,4,6,7}, {0,4,7,0,7,3},
                                {1,2,6,1,6,5}, {0,1,5,0,5,4}, {3,7,6,3,6,2}};
    constexpr float light[]{.88f,.78f,.81f,.95f,.63f,1.0f};
    for (std::size_t face = 0; face < std::size(indices); ++face) {
        for (int index : indices[face])
            vertices.push_back({center + corners[index] * size, glowing ? color : color * light[face]});
    }
}

inline void box(std::vector<MeshVertex>& vertices, glm::vec3 center, glm::vec3 size, glm::vec3 color) {
    shadedBox(vertices, center, size, color, false);
}

// Light sources are not shaded per face, so they read as flat glowing surfaces.
inline void glowBox(std::vector<MeshVertex>& vertices, glm::vec3 center, glm::vec3 size, glm::vec3 color) {
    shadedBox(vertices, center, size, color, true);
}

inline void surface(std::vector<MeshVertex>& vertices, const Box& bounds, glm::vec3 color) {
    box(vertices, bounds.center, bounds.size, color);
}

inline void plane(std::vector<MeshVertex>& vertices, float x0, float x1, float z0, float z1,
                  float y, glm::vec3 nearColor, glm::vec3 farColor) {
    const MeshVertex a{{x0,y,z0},nearColor}, b{{x1,y,z0},nearColor};
    const MeshVertex c{{x1,y,z1},farColor}, d{{x0,y,z1},farColor};
    vertices.insert(vertices.end(),{a,d,b,b,d,c});
}

inline void districtFloor(std::vector<MeshVertex>& v, float x0, float x1, float z0, float z1,
                          glm::vec3 color, glm::vec3 seams, float width, float length) {
    plane(v,x0,x1,z0,z1,.002f,color,color * .93f);
    for (float x = x0 + width; x < x1 - .02f; x += width)
        plane(v,x-.012f,x+.012f,z0,z1,.004f,seams,seams);
    for (float z = z0 + length; z < z1 - .02f; z += length)
        plane(v,x0,x1,z-.014f,z+.014f,.004f,seams,seams);
}

inline void districtFloors(std::vector<MeshVertex>& v) {
    constexpr float split = hallCenterX;
    const auto oakFloor = glm::vec3{.62f,.46f,.30f};
    const auto barracksFloor = glm::vec3{.39f,.46f,.45f};
    const auto officeFloor = glm::vec3{.63f,.67f,.70f};
    const auto homeFloor = glm::vec3{.58f,.37f,.26f};
    districtFloor(v,left,split-aisle,frontZ,midZ-aisle,oakFloor,oakFloor*.80f,.65f,3.06f);
    districtFloor(v,left,split-aisle,midZ+aisle,backZ,barracksFloor,barracksFloor*.76f,2.9f,2.6f);
    districtFloor(v,split+aisle,right,midZ+aisle,backZ,officeFloor,officeFloor*.69f,1.24f,1.24f);
    districtFloor(v,split+aisle,right,frontZ,midZ-aisle,homeFloor,homeFloor*.79f,2.55f,.52f);

    // A continuous stone cross connects the four different floors.
    constexpr glm::vec3 cross{.27f,.32f,.34f};
    plane(v,split-aisle,split+aisle,frontZ,backZ,.002f,cross,cross);
    plane(v,left,split-aisle,midZ-aisle,midZ+aisle,.002f,cross,cross);
    plane(v,split+aisle,right,midZ-aisle,midZ+aisle,.002f,cross,cross);
    for (float offset : {-aisle,aisle}) {
        const float x = split + offset;
        const float z = midZ + offset;
        plane(v,x-.022f,x+.022f,frontZ,midZ-aisle,.005f,bronze,bronze*.80f);
        plane(v,x-.022f,x+.022f,midZ+aisle,backZ,.005f,bronze*.80f,bronze);
        plane(v,left,split-aisle,z-.022f,z+.022f,.005f,bronze,bronze);
        plane(v,split+aisle,right,z-.022f,z+.022f,.005f,bronze,bronze);
    }
}

inline void disc(std::vector<MeshVertex>& v, glm::vec3 center, float rx, float rz,
                 glm::vec3 inside, glm::vec3 edge) {
    constexpr int segments = 20;
    const auto point = [&](int i) {
        const float theta = static_cast<float>(i) * (2.0f * std::numbers::pi_v<float> / segments);
        return MeshVertex{center + glm::vec3{std::cos(theta)*rx,0,std::sin(theta)*rz},edge};
    };
    for (int i = 0; i < segments; ++i) {
        v.push_back({center,inside});
        v.push_back(point(i));
        v.push_back(point(i+1));
    }
}

inline void skyFields(std::vector<MeshVertex>& v) {
    constexpr float y = ceiling + 1.36f;
    constexpr glm::vec3 dayNear{.69f,.88f,.95f}, dayFar{.35f,.65f,.88f};
    constexpr glm::vec3 nightNear{.065f,.105f,.23f}, nightFar{.12f,.21f,.36f};
    constexpr glm::vec3 duskNear{.49f,.43f,.59f}, duskFar{.94f,.49f,.31f};
    constexpr glm::vec3 dawnNear{.94f,.68f,.56f}, dawnFar{.70f,.81f,.88f};
    plane(v,left,hallCenterX,frontZ,midZ,y,dayNear,dayFar);
    plane(v,left,hallCenterX,midZ,backZ,y,nightNear,nightFar);
    plane(v,hallCenterX,right,midZ,backZ,y,duskNear,duskFar);
    plane(v,hallCenterX,right,frontZ,midZ,y,dawnNear,dawnFar);

    // Deep mullions align each sky field with the aisle even when viewed off axis.
    constexpr float rimBottom = ceiling - .24f;
    constexpr float rimMid = (y + rimBottom)*.5f;
    constexpr float rimHeight = y - rimBottom;
    box(v,{hallCenterX,rimMid,midZ},{right-left,rimHeight,.42f},darkTrim);
    box(v,{hallCenterX,rimMid,midZ},{.42f,rimHeight,backZ-frontZ},darkTrim);
    box(v,{hallCenterX,rimBottom-.038f,midZ},{right-left,.070f,.16f},ivory*.90f);
    box(v,{hallCenterX,rimBottom-.04f,midZ},{.16f,.070f,backZ-frontZ},ivory*.90f);
    for (float x : {left+.075f,right-.075f})
        box(v,{x,rimMid,midZ},{.17f,rimHeight,backZ-frontZ},darkTrim);
    for (float z : {frontZ+.075f,backZ-.075f})
        box(v,{hallCenterX,rimMid,z},{right-left,rimHeight,.17f},darkTrim);

    // Broad clouds read from the floor as well as from the upper platforms.
    for (const auto& p : std::array<glm::vec3,4>{{
             {-6.45f,y-.06f,14.11f},{-4.93f,y-.055f,14.6f},
             {-3.50f,y-.050f,15.17f},{-3.61f,y-.049f,18.65f}}}) {
        const auto edge = glm::mix(dayNear,dayFar,(p.z-frontZ)/(midZ-frontZ));
        disc(v,p,2.43f,.72f,{.98f,.99f,1.0f},edge);
    }

    const glm::vec3 moon{-3.76f,y-.10f,28.42f};
    constexpr glm::vec3 moonlight{1.0f,.92f,.71f};
    const auto arc = [&](int i) {
        const float theta = static_cast<float>(i) * (.5f * std::numbers::pi_v<float> / 10.0f);
        const float height = std::sin(theta)*1.78f;
        const float spread = std::cos(theta);
        return std::array{moon + glm::vec3{-1.76f*spread,0,height},
                          moon + glm::vec3{-.45f*spread,0,height}};
    };
    for (int i = -10; i < 10; ++i) {
        const auto from = arc(i), to = arc(i+1);
        v.insert(v.end(),{{from[0],moonlight},{to[0],moonlight},{from[1],moonlight},
                         {from[1],moonlight},{to[0],moonlight},{to[1],moonlight}});
    }
    for (int i = 0; i < 13; ++i) {
        const float x = left + 1.15f + static_cast<float>((i * 7) % 11);
        const float z = midZ + 1.32f + static_cast<float>((i * 17) % 10);
        const float radius = i % 3 == 0 ? .091f : .053f;
        plane(v,x-radius,x+radius,z-radius*.58f,z+radius*.58f,y-.092f,moonlight*.76f,moonlight);
    }
    disc(v,{12.36f,y-.09f,29.72f},1.64f,1.64f,{1.0f,.88f,.61f},duskFar);
    disc(v,{10.62f,y-.09f,13.04f},1.90f,1.90f,{1.0f,.96f,.71f},dawnNear);
}

inline void classroom(std::vector<MeshVertex>& vertices) {
    constexpr glm::vec3 plaster{.67f, .72f, .57f};
    constexpr glm::vec3 greenBoard{.22f, .38f, .34f};
    const float x = left;
    constexpr float depth = midZ - frontZ;
    constexpr float middle = (frontZ + midZ)*.5f;
    box(vertices, {x + .02f,2.46f,middle}, {.08f,4.92f,depth-.16f}, plaster);
    box(vertices, {x + .073f,.77f,middle}, {.028f,1.54f,depth-.16f}, {.43f,.52f,.38f});
    box(vertices, {x + .105f,1.53f,middle}, {.08f,.078f,depth-.16f}, oak);
    box(vertices, {x + .12f,2.48f,17.0f}, {.19f,2.05f,6.15f}, oak);
    box(vertices, {x + .226f,2.50f,17.0f}, {.027f,1.88f,5.93f}, greenBoard);
    box(vertices, {x + .28f,1.49f,17.0f}, {.29f,.07f,6.15f}, bronze);
    for (int i = 0; i < 4; ++i) {
        const float z = 14.73f + static_cast<float>(i) * .77f;
        box(vertices, {x + .247f,2.54f,z}, {.016f,.018f,.44f}, {.67f,.75f,.63f});
        box(vertices, {x + .247f,2.50f,z + .21f}, {.016f,.10f,.018f}, {.67f,.75f,.63f});
    }
    for (float z : {11.36f}) {
        box(vertices, {x + .09f,2.75f,z}, {.14f,2.40f,3.86f}, ivory);
        box(vertices, {x + .171f,2.80f,z}, {.035f,2.16f,3.60f}, {.53f,.78f,.91f});
        box(vertices, {x + .194f,2.80f,z}, {.037f,2.16f,.095f}, ivory);
        box(vertices, {x + .194f,2.45f,z}, {.037f,.085f,3.60f}, ivory);
        box(vertices, {x + .22f,1.64f,z}, {.42f,.105f,3.91f}, ivory);
    }
}

inline void barracks(std::vector<MeshVertex>& vertices) {
    const float z = backZ;
    constexpr glm::vec3 olive{.46f, .51f, .36f};
    constexpr glm::vec3 steel{.65f, .67f, .60f};
    const float rear = (left+hallCenterX)*.5f;
    box(vertices, {rear,2.50f,z - .032f}, {13.55f,5.0f,.07f}, olive);
    box(vertices, {rear,.53f,z - .082f}, {13.55f,1.06f,.042f}, sage * .72f);
    box(vertices, {rear,4.95f,z - .12f}, {13.55f,.15f,.18f}, bronze * .72f);
    for (const float x : {-7.85f,-4.45f,-1.05f,2.22f}) {
        box(vertices, {x,3.68f,z - .096f}, {2.80f,1.58f,.15f}, steel);
        box(vertices, {x,3.68f,z - .184f}, {2.54f,1.34f,.034f}, {.26f,.34f,.37f});
        box(vertices, {x,3.54f,z - .213f}, {2.53f,.038f,.025f}, steel);
        box(vertices, {x,3.70f,z - .213f}, {.083f,1.34f,.025f}, steel);
    }
    for (const float x : {-6.85f,-2.95f,1.65f})
        box(vertices, {x,5.04f,z - .58f}, {2.70f,.096f,.22f}, ivory * .92f);
    box(vertices,{left+.02f,2.51f,(midZ+backZ)*.5f},{.10f,5.02f,backZ-midZ-.18f},olive);
}

inline void office(std::vector<MeshVertex>& vertices) {
    constexpr glm::vec3 blueSteel{.40f,.53f,.58f};
    constexpr glm::vec3 glass{.62f,.43f,.36f};
    const float x = right;
    constexpr float depth = backZ-midZ;
    constexpr float middle = (backZ+midZ)*.5f;
    box(vertices, {x - .04f,2.61f,middle}, {.1f,5.22f,depth-.16f}, blueSteel);
    for (int bay = 0; bay < 3; ++bay) {
        const float z = 23.87f + static_cast<float>(bay) * 4.19f;
        box(vertices, {x - .105f,2.85f,z}, {.13f,3.46f,3.93f}, darkTrim);
        box(vertices, {x - .179f,2.85f,z}, {.024f,3.20f,3.65f}, glass);
        box(vertices, {x - .20f,2.87f,z + .01f}, {.042f,3.2f,.07f}, blueSteel);
        box(vertices, {x - .212f,3.83f,z}, {.032f,.045f,3.66f}, ivory * .76f);
        box(vertices, {x - .212f,1.73f,z}, {.032f,.045f,3.66f}, ivory * .68f);
    }
    box(vertices, {x - .11f,.52f,middle}, {.16f,1.04f,depth-.16f}, darkTrim);
    box(vertices, {x - .32f,4.77f,middle}, {.36f,.055f,depth-.60f}, ivory);
    box(vertices,{(hallCenterX+right)*.5f,2.58f,backZ-.04f},{right-hallCenterX-.25f,5.16f,.11f},blueSteel);
}

inline void bedroom(std::vector<MeshVertex>& vertices) {
    constexpr glm::vec3 plaster{.77f,.66f,.54f};
    const float z = frontZ;
    const float segment = hallCenterX - entranceHalfWidth - left - .13f;
    {
        const float x = hallCenterX + entranceHalfWidth + segment * .5f;
        box(vertices, {x,2.24f,z + .035f}, {segment,4.48f,.082f}, plaster);
        box(vertices, {x,.77f,z + .09f}, {segment,1.54f,.031f}, oak);
        box(vertices, {x,1.55f,z + .127f}, {segment,.083f,.14f}, bronze * .81f);
        for (int i = 0; i < 3; ++i) {
            const float frameX = x + (static_cast<float>(i) - 1.0f) * 2.10f;
            const float height = i == 1 ? 1.15f : .86f;
            box(vertices, {frameX,2.63f,z + .135f}, {1.51f,height,.15f}, oak * .66f);
            box(vertices, {frameX,2.63f,z + .22f}, {1.32f,height - .16f,.024f}, ivory);
            box(vertices, {frameX,2.61f,z + .242f}, {.94f,height * .42f,.020f}, sage * .89f);
            box(vertices, {frameX + .21f,2.78f,z + .255f}, {.18f,.17f,.014f}, bronze);
        }
    }
    box(vertices,{right-.023f,2.24f,(frontZ+midZ)*.5f},{.085f,4.48f,midZ-frontZ-.15f},plaster);
    const float schoolX = (left + hallCenterX - entranceHalfWidth)*.5f;
    box(vertices,{schoolX,2.43f,frontZ+.034f},{segment,4.86f,.081f},{.67f,.72f,.57f});
    box(vertices,{schoolX,.81f,frontZ+.086f},{segment,1.62f,.027f},sage);
}

// ---- Exhibits from the earlier rooms (positions and collision in FinaleDecor.h) ----
inline void quad(std::vector<MeshVertex>& v, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, glm::vec3 color) {
    v.insert(v.end(),{{a,color},{b,color},{c,color},{a,color},{c,color},{d,color}});
}

// A square bar between two points, for slanted pillars and stripes.
inline void beam(std::vector<MeshVertex>& v, glm::vec3 from, glm::vec3 to, float width, glm::vec3 color) {
    const auto axis = glm::normalize(to - from);
    const auto reference = std::abs(axis.z) < .9f ? glm::vec3{0,0,1} : glm::vec3{1,0,0};
    const auto s = glm::normalize(glm::cross(axis, reference)) * (width * .5f);
    const auto t = glm::normalize(glm::cross(axis, s)) * (width * .5f);
    const std::array<glm::vec3,4> ring{s+t, -s+t, -s-t, s-t};
    constexpr float shade[]{1.0f,.82f,.66f,.86f};
    for (std::size_t i = 0; i < ring.size(); ++i) {
        const auto j = (i + 1) % ring.size();
        quad(v, from+ring[i], from+ring[j], to+ring[j], to+ring[i], color * shade[i]);
    }
}

// The office tyre profile: rubber tread with a pale rim on the outer face.
inline void tire(std::vector<MeshVertex>& v, glm::vec3 center, float side) {
    constexpr glm::vec3 rubber{.10f,.12f,.13f}, rim{.51f,.55f,.54f};
    constexpr int segments = 14;
    constexpr float radius = .34f, hubRadius = .1768f, halfWidth = .12f;
    const auto at = [&](int i, float r, float x) {
        const float a = static_cast<float>(i) * (2.0f * std::numbers::pi_v<float> / segments);
        return center + glm::vec3{x, std::sin(a) * r, std::cos(a) * r};
    };
    const float outer = side * halfWidth;
    for (int i = 0; i < segments; ++i) {
        const float shade = .78f + .22f * std::sin((static_cast<float>(i) + .5f) * (2.0f * std::numbers::pi_v<float> / segments));
        quad(v, at(i,radius,-halfWidth), at(i+1,radius,-halfWidth), at(i+1,radius,halfWidth), at(i,radius,halfWidth), rubber * shade);
        for (float face : {-1.0f, 1.0f}) {
            const float x = face * halfWidth;
            v.insert(v.end(),{{center+glm::vec3{x,0,0},rubber*.75f},{at(i,radius,x),rubber*.75f},{at(i+1,radius,x),rubber*.75f}});
        }
        const float x = outer + side * .006f;
        v.insert(v.end(),{{center+glm::vec3{x,0,0},rim},{at(i,hubRadius,x),rim},{at(i+1,hubRadius,x),rim}});
    }
}

// The player's car as it is parked in the office stairwell (front towards +Z).
inline void ownCar(std::vector<MeshVertex>& v, glm::vec3 paint) {
    constexpr glm::vec3 trim{.08f,.11f,.13f}, seat{.22f,.25f,.24f}, chrome{.65f,.67f,.64f};
    const auto part = [&](glm::vec3 center, glm::vec3 size, glm::vec3 color) { appendOutlinedBox(v, center, size, color); };
    part({0,.53f,0},{1.9f,.48f,4.2f},paint);
    part({0,.94f,1.5f},{1.82f,.4f,1.12f},paint);
    part({0,.85f,-1.65f},{1.82f,.45f,.8f},paint);
    for (float x : {-.9f,.9f}) {
        part({x,1.05f,-.1f},{.08f,.6f,2.6f},paint);
        beam(v,{x,1.25f,1.01f},{x,2.76f,.67f},.045f,trim);
        part({x,2.01f,-1.25f},{.05f,1.5f,.05f},trim);
        part({x*1.07f,1.37f,.42f},{.07f,.07f,.28f},chrome);
    }
    for (float x : {-.46f,.46f}) {
        part({x,.82f,-.3f},{.65f,.2f,.7f},seat);
        part({x,1.13f,-.64f},{.65f,.65f,.17f},seat);
        part({x,1.35f,-.64f},{.36f,.22f,.16f},seat);
    }
    part({0,2.76f,-.31f},{1.92f,.08f,2.37f},paint);
    part({0,1.13f,.83f},{1.72f,.25f,.34f},trim);
    part({-.35f,1.27f,.65f},{.34f,.12f,.04f},{.2f,.47f,.48f});
    part({0,.75f,2.12f},{1.2f,.13f,.04f},{.95f,.88f,.61f});
    part({0,.72f,-2.12f},{1.2f,.12f,.04f},{.65f,.12f,.08f});
    for (float side : {-1.0f,1.0f})
        for (float z : {-1.45f,1.4f}) tire(v,{side*.90f,.34f,z},side);
}

// A street car from the drive home (front towards -Z), with its sloped glass cabin.
inline void streetCar(std::vector<MeshVertex>& v, const decor::Car& car) {
    const float length = car.length, height = car.height;
    const auto color = car.paint;
    appendOutlinedBox(v,{0,.65f,0},{1.9f,.75f,length},color);
    for (float x : {-.7f,.7f}) {
        appendOutlinedBox(v,{x,.8f,length*.5f+.02f},{.29f,.16f,.04f},{1.f,.12f,.045f});
        appendOutlinedBox(v,{x,.78f,-length*.5f-.02f},{.30f,.15f,.04f},{.98f,.89f,.65f});
    }
    const float front = -length*.28f, back = length*.33f;
    constexpr glm::vec3 glass{.16f,.24f,.26f};
    for (float side : {-1.0f,1.0f}) {
        const float base = side*.88f, roof = side*.74f;
        quad(v,{base,1.f,front},{base,1.f,back},{roof,height,back-.48f},{roof,height,front+.44f},glass);
        beam(v,{base,1.f,.12f},{roof,height,.12f},.08f,color);
        beam(v,{base,1.f,back},{roof,height,back-.48f},.09f,color);
        beam(v,{base,1.f,front},{roof,height,front+.44f},.07f,color);
        for (float axle : {-.32f,.32f}) tire(v,{side*.92f,.34f,length*axle},side);
    }
    quad(v,{-.88f,1.f,back},{.88f,1.f,back},{.74f,height,back-.48f},{-.74f,height,back-.48f},glass*1.15f);
    quad(v,{.88f,1.f,front},{-.88f,1.f,front},{-.74f,height,front+.44f},{.74f,height,front+.44f},glass*1.3f);
    quad(v,{-.74f,height,front+.44f},{-.74f,height,back-.48f},{.74f,height,back-.48f},{.74f,height,front+.44f},color);
}

// The road works barrier from the jam, at indoor height (runs along X).
inline void workFence(std::vector<MeshVertex>& v) {
    constexpr glm::vec3 amber{.97f,.66f,.20f}, red{.60f,.18f,.12f}, cream{.97f,.93f,.80f}, dark{.16f,.18f,.19f};
    for (float x : {-1.4f,1.4f}) {
        appendOutlinedBox(v,{x,.04f,0},{.36f,.08f,.5f},dark);
        appendOutlinedBox(v,{x,.80f,0},{.12f,1.60f,.14f},dark);
        appendOutlinedBox(v,{x,1.66f,0},{.22f,.14f,.22f},amber);
    }
    appendOutlinedBox(v,{0,.55f,0},{2.9f,.34f,.10f},amber);
    for (int i = 0; i < 7; ++i) {
        const float x = -1.2f + .4f * static_cast<float>(i);
        beam(v,{x-.09f,.40f,0},{x+.09f,.70f,0},.105f,dark);
    }
    appendOutlinedBox(v,{0,1.27f,0},{2.9f,.52f,.08f},red);
    appendOutlinedBox(v,{0,1.37f,0},{1.7f,.08f,.086f},cream);
    appendOutlinedBox(v,{0,1.19f,0},{1.2f,.05f,.086f},cream);
}

// The stairwell work lamp, twice its size, on a pedestal (lens towards -Z).
inline void workLamp(std::vector<MeshVertex>& v) {
    box(v,{0,.42f,0},{.62f,.84f,.5f},{.30f,.34f,.35f});
    box(v,{0,.855f,0},{.68f,.03f,.56f},bronze * .8f);
    constexpr float scale = 2.2f;
    const glm::vec3 origin{0,.87f + .13f * scale,0};
    const auto part = [&](glm::vec3 center, glm::vec3 size, glm::vec3 color) {
        appendOutlinedBox(v, origin + center * scale, size * scale, color);
    };
    part({0,0,0},{.4f,.26f,.19f},{.55f,.35f,.09f});
    part({0,0,-.096f},{.36f,.22f,.026f},{.19f,.22f,.21f});
    part({0,0,-.113f},{.295f,.156f,.016f},{1.f,.94f,.67f});
    for (float y : {-.073f,-.039f,-.005f,.029f}) part({0,y,.098f},{.23f,.014f,.02f},{.32f,.24f,.13f});
    part({.139f,.052f,.101f},{.041f,.057f,.02f},{.23f,.28f,.23f});
    for (float x : {-.124f,.124f}) part({x,.158f,.01f},{.036f,.09f,.048f},{.18f,.21f,.2f});
    part({0,.204f,.01f},{.28f,.039f,.05f},{.18f,.21f,.2f});
}

// A plain bed from home (headboard towards -X).
inline void homeBed(std::vector<MeshVertex>& v) {
    box(v,{0,.17f,0},{2.1f,.34f,1.5f},oak);
    box(v,{.03f,.45f,0},{2.0f,.22f,1.42f},{.92f,.89f,.82f});
    box(v,{.36f,.575f,0},{1.34f,.07f,1.46f},{.42f,.55f,.62f});
    box(v,{-.68f,.62f,0},{.42f,.13f,.95f},{.96f,.95f,.90f});
    box(v,{-1.01f,.45f,0},{.08f,.90f,1.5f},oak * .85f);
}

inline void decorPiece(std::vector<MeshVertex>& v, const decor::Piece& piece) {
    const auto first = v.size();
    const auto size = decor::modelSize(piece.model);
    bool unit = true;
    if (const auto* team = std::get_if<catalog::Team>(&piece.model)) {
        home_team_props::append(v, *team, box);
    } else if (const auto* military = std::get_if<MilitaryModel>(&piece.model)) {
        appendMilitaryModel(v, *military);
    } else if (const auto* car = std::get_if<decor::Car>(&piece.model)) {
        unit = false;
        if (car->own) ownCar(v, car->paint);
        else streetCar(v, *car);
    } else {
        unit = false;
        switch (std::get<decor::Extra>(piece.model)) {
        case decor::Extra::WorkFence: workFence(v); break;
        case decor::Extra::WorkLamp: workLamp(v); break;
        case decor::Extra::Bed: homeBed(v); break;
        }
    }
    const auto turn = glm::rotate(glm::mat4{1.0f}, .5f*std::numbers::pi_v<float>*piece.turns, {0,1,0});
    const glm::vec3 offset{piece.floor.x, decor::base(piece), piece.floor.y};
    for (auto i = first; i < v.size(); ++i) {
        auto local = v[i].position;
        if (unit) local = local * size + glm::vec3{0, size.y * .5f, 0};
        v[i].position = offset + glm::vec3{turn * glm::vec4{local, 1.0f}};
    }
}

inline void exhibits(std::vector<MeshVertex>& v) {
    constexpr glm::vec3 stone{.24f,.28f,.29f};
    constexpr float h = decor::plinthHeight;
    for (const auto& plinth : decor::plinths) {
        const auto solid = decor::plinthBox(plinth);
        box(v, solid.center, solid.size, stone);
        const auto low = plinth.low, high = plinth.high;
        for (float z : {low.y, high.y})
            box(v, {solid.center.x,h+.004f,z + (z == low.y ? .02f : -.02f)}, {solid.size.x,.008f,.04f}, bronze * .78f);
        for (float x : {low.x, high.x})
            box(v, {x + (x == low.x ? .02f : -.02f),h+.004f,solid.center.z}, {.04f,.008f,solid.size.z}, bronze * .78f);
    }
    // Parking bays between the cars.
    constexpr glm::vec3 paint{.86f,.84f,.74f};
    plane(v, 9.15f, 9.23f, 24.45f, 29.05f, h+.003f, paint, paint);
    plane(v, 9.43f, 9.51f, 29.25f, 34.20f, h+.003f, paint, paint);
    plane(v, 6.60f, 12.20f, 29.11f, 29.19f, h+.003f, paint, paint);
    // A rug under the bed by the right wall.
    constexpr glm::vec3 rug{.56f,.36f,.33f};
    plane(v, 14.55f, 17.55f, 8.95f, 11.95f, .007f, rug, rug * .92f);
    plane(v, 14.75f, 17.35f, 9.15f, 11.75f, .008f, rug * .78f, rug * .74f);
    for (const auto& piece : decor::pieces) decorPiece(v, piece);
}

inline void architecture(std::vector<MeshVertex>& vertices) {
    constexpr float hallWidth = right - left;
    constexpr float hallLength = backZ - frontZ;
    constexpr float entryBegin = entranceZ + .04f;
    constexpr float doorTop = exitHeight + exitDoorHeight;
    box(vertices, {hallCenterX,-.13f,midZ}, {hallWidth,.26f,hallLength}, {.33f,.36f,.35f});
    box(vertices, {hallCenterX,-.12f,(entryBegin + frontZ) * .5f},
        {2 * entranceHalfWidth,.24f,frontZ - entryBegin}, oak * .70f);
    box(vertices, {left - .13f,ceiling * .5f,midZ}, {.26f,ceiling,hallLength}, wall);
    box(vertices, {right + .13f,ceiling * .5f,midZ}, {.26f,ceiling,hallLength}, wall);
    box(vertices, {hallCenterX,exitHeight * .5f,backZ + .07f}, {hallWidth,exitHeight,.25f}, wall);
    box(vertices, {hallCenterX,(ceiling + doorTop) * .5f,backZ + .07f},
        {hallWidth,ceiling - doorTop,.25f}, wall);
    constexpr float farSideWidth = hallWidth * .5f - exitHalfWidth;
    constexpr float nearSideWidth = hallWidth * .5f - entranceHalfWidth;
    for (float side : {-1.0f,1.0f}) {
        box(vertices, {hallCenterX+side*(exitHalfWidth+farSideWidth*.5f),exitHeight+exitDoorHeight*.5f,backZ+.07f},
            {farSideWidth,exitDoorHeight,.25f}, wall);
        box(vertices, {hallCenterX+side*(entranceHalfWidth+nearSideWidth*.5f),ceiling*.5f,frontZ-.11f},
            {nearSideWidth,ceiling,.22f}, wall);
        box(vertices, {hallCenterX+side*(entranceHalfWidth-.065f),1.45f,frontZ+.08f},
            {.13f,2.9f,.33f}, oak * .68f);
        box(vertices, {hallCenterX+side*(exitHalfWidth+.07f),exitHeight+exitDoorHeight*.5f,backZ-.20f},
            {.24f,exitDoorHeight,.45f}, bronze);
    }
    box(vertices, {hallCenterX,(ceiling+2.90f)*.5f,frontZ-.11f},
        {2*entranceHalfWidth,ceiling-2.90f,.22f}, wall);
    box(vertices, {hallCenterX,2.942f,frontZ+.08f}, {2*entranceHalfWidth+.25f,.15f,.33f}, oak * .68f);

    classroom(vertices);
    barracks(vertices);
    office(vertices);
    bedroom(vertices);
    districtFloors(vertices);
    exhibits(vertices);
    skyFields(vertices);

    for (float z : {frontZ+.21f,backZ-.28f}) {
        for (float x : {left+.22f,right-.22f}) {
            box(vertices, {x,ceiling*.5f,z}, {.44f,ceiling,.44f}, column);
            box(vertices, {x,5.18f,z}, {.56f,.16f,.56f}, bronze * .68f);
        }
    }
    for (float z : {13.35f,19.0f,24.65f,30.30f}) {
        for (float x : {left+.09f,right-.09f}) {
            box(vertices, {x,13.0f,z}, {.21f,15.4f,.40f}, column);
        }
    }
    // Faint bands establish scale even where no furniture reaches the upper walls.
    for (float y : {5.35f,10.75f,16.45f}) {
        for (float x : {left+.065f,right-.065f})
            box(vertices, {x,y,midZ}, {.13f,.077f,hallLength-.50f}, bronze * .50f);
    }
    for (const auto& rest : rests) {
        surface(vertices, rest, darkTrim);
        box(vertices, {rest.center.x,rest.center.y,rest.center.z-rest.size.z*.5f-.018f},
            {rest.size.x,.065f,.045f}, bronze * .78f);
    }
    surface(vertices, exitLanding, {.55f,.44f,.32f});
    surface(vertices, exitSill, {.78f,.64f,.43f});
    box(vertices, {hallCenterX,doorTop+.11f,backZ-.19f},
        {2*exitHalfWidth+.34f,.24f,.43f}, bronze);
    box(vertices, {hallCenterX,doorTop+.37f,backZ-.20f}, {1.32f,.12f,.12f}, ivory);
    // Beyond the door there is only light: every surface of the niche glows.
    for (float side : {-1.0f,1.0f}) {
        glowBox(vertices, {hallCenterX+side*(exitHalfWidth+.13f),exitHeight+1.35f,exitZ+.04f},
                {.18f,2.70f,1.23f}, exitLight * glm::vec3{1.0f,.97f,.91f});
    }
    glowBox(vertices, {hallCenterX,exitHeight+2.72f,exitZ+.06f}, {2*exitHalfWidth,.12f,1.25f},
            exitLight * glm::vec3{1.0f,.99f,.95f});
    glowBox(vertices, {hallCenterX,exitHeight+1.34f,exitZ+.64f}, {2*exitHalfWidth,2.68f,.055f}, exitLight);
}

// Light falling through the open door onto the landing. It fades into the landing's own
// colour, so drawing it shorter while the door opens reads as the light spreading.
inline constexpr float spillStartZ = backZ - .03f;
inline void exitSpill(std::vector<MeshVertex>& v) {
    constexpr float y = exitLanding.center.y + exitLanding.size.y * .5f + .004f;
    constexpr float farZ = exitLanding.center.z - exitLanding.size.z * .5f + .35f;
    constexpr float farHalfWidth = exitLanding.size.x * .5f - .12f;
    const glm::vec3 nearColor = exitLight * glm::vec3{1.0f,.94f,.80f};
    constexpr glm::vec3 landingTop{.55f,.44f,.32f};
    const MeshVertex a{{hallCenterX-exitHalfWidth,y,spillStartZ},nearColor};
    const MeshVertex b{{hallCenterX+exitHalfWidth,y,spillStartZ},nearColor};
    const MeshVertex c{{hallCenterX+farHalfWidth,y,farZ},landingTop};
    const MeshVertex d{{hallCenterX-farHalfWidth,y,farZ},landingTop};
    v.insert(v.end(),{a,d,b,b,d,c});
}

// Bands around the door frame, from bright to the wall colour, like a glare on the wall.
inline constexpr int haloBands = 3;
inline constexpr float haloWidth = .24f;
inline glm::vec3 haloColor(int band) {
    const float t = (static_cast<float>(band) + 1.0f) / (haloBands + 1.0f);
    return exitLight + (wall * .88f - exitLight) * t;
}
inline void exitHalo(std::vector<MeshVertex>& v, int band) {
    constexpr float frameHalfWidth = exitHalfWidth + .19f;
    constexpr float frameTop = exitHeight + exitDoorHeight + .48f;
    constexpr float z = backZ - .07f;
    const float inner = static_cast<float>(band) * haloWidth;
    const float outer = inner + haloWidth;
    const float height = frameTop + outer - exitHeight;
    for (float side : {-1.0f,1.0f})
        glowBox(v, {hallCenterX+side*(frameHalfWidth+inner+haloWidth*.5f),exitHeight+height*.5f,z},
                {haloWidth,height,.02f}, haloColor(band));
    glowBox(v, {hallCenterX,frameTop+inner+haloWidth*.5f,z},
            {2*(frameHalfWidth+inner),haloWidth,.02f}, haloColor(band));
}

using catalog::Bookmark;

inline void notebookStroke(std::vector<MeshVertex>& v, glm::vec2 from, glm::vec2 to,
                           float y, float width, glm::vec3 color) {
    const auto delta = to - from;
    const auto edge = glm::normalize(glm::vec2{-delta.y,delta.x}) * width * .5f;
    const auto point = [y,color](glm::vec2 p) { return MeshVertex{{p.x,y,p.y},color}; };
    const auto a = point(from-edge), b = point(from+edge);
    const auto c = point(to+edge), d = point(to-edge);
    v.insert(v.end(),{a,b,c,c,d,a});
}

inline void envelope(std::vector<MeshVertex>& v, float z) {
    constexpr glm::vec3 envelopePaper{.89f,.70f,.50f};
    constexpr glm::vec3 seam{.56f,.36f,.27f};
    box(v,{.267f,.470f,z},{.33f,.020f,.276f},seam);
    plane(v,.110f,.424f,z-.13f,z+.128f,.481f,envelopePaper,envelopePaper*.94f);
    v.insert(v.end(),{{{.116f,.484f,z-.128f},{.99f,.84f,.67f}},
                      {{.263f,.484f,z+.033f},{.96f,.78f,.59f}},
                      {{.418f,.484f,z-.128f},{.99f,.84f,.67f}}});
    notebookStroke(v,{.116f,z-.127f},{.263f,z+.032f},.487f,.010f,seam);
    notebookStroke(v,{.263f,z+.032f},{.418f,z-.127f},.487f,.010f,seam);
    disc(v,{.263f,.491f,z+.031f},.033f,.030f,{.75f,.31f,.24f},{.60f,.23f,.18f});
}

inline void employeeBadge(std::vector<MeshVertex>& v, float z) {
    constexpr glm::vec3 teal{.20f,.43f,.52f};
    box(v,{.275f,.471f,z},{.305f,.022f,.275f},teal);
    plane(v,.136f,.415f,z-.116f,z+.121f,.484f,{.79f,.89f,.89f},{.93f,.94f,.86f});
    plane(v,.137f,.412f,z-.122f,z-.079f,.488f,teal,teal);
    plane(v,.154f,.251f,z-.064f,z+.088f,.489f,{.43f,.65f,.71f},{.32f,.54f,.62f});
    disc(v,{.202f,.492f,z-.017f},.024f,.031f,{.88f,.69f,.47f},{.79f,.57f,.42f});
    disc(v,{.202f,.492f,z+.064f},.039f,.035f,teal,teal*.85f);
    plane(v,.279f,.381f,z-.031f,z-.012f,.489f,teal,teal);
    plane(v,.279f,.360f,z+.034f,z+.052f,.489f,teal*.68f,teal*.68f);
}

inline void memoryNotebook(std::vector<MeshVertex>& v, glm::vec3 center, glm::vec3 size,
                           Bookmark bookmark, float incline = 0.0f) {
    const auto first = v.size();
    constexpr glm::vec3 burgundy{.52f,.20f,.18f};
    constexpr glm::vec3 cream{.97f,.91f,.73f};
    constexpr glm::vec3 pages{.86f,.76f,.60f};
    constexpr glm::vec3 graphite{.28f,.25f,.26f};
    box(v,{0,-.408f,0},{1,.184f,1},burgundy);
    box(v,{0,-.133f,0},{.137f,.55f,.98f},burgundy*.88f);
    for (const float x : {-.244f,.244f}) {
        box(v,{x,.053f,0},{.466f,.751f,.921f},pages);
        box(v,{x,.429f,0},{.461f,.067f,.912f},cream);
        for (float y : {-.182f,-.021f,.161f,.328f})
            box(v,{x,y,-.462f},{.441f,.012f,.005f},pages*.81f);
        for (float z : {-.298f,-.151f,-.005f,.144f,.293f})
            plane(v,x-.201f,x+.201f,z-.003f,z+.003f,.464f,cream*.88f,cream*.88f);
    }
    box(v,{0,.420f,0},{.028f,.044f,.911f},pages*.78f);
    const std::array<glm::vec2,5> points{{
        {-.247f,-.253f},{-.089f,-.075f},{-.143f,.185f},{-.357f,.176f},{-.417f,-.058f},
    }};
    constexpr std::array<int,6> penPath{0,2,4,1,3,0};
    for (std::size_t i = 0; i + 1 < penPath.size(); ++i)
        notebookStroke(v,points[penPath[i]],points[penPath[i+1]],.470f,
                       i % 2 == 0 ? .019f : .014f,graphite);

    if (bookmark == Bookmark::Envelope || bookmark == Bookmark::Together)
        envelope(v,bookmark == Bookmark::Together ? -.170f : .030f);
    if (bookmark == Bookmark::Badge || bookmark == Bookmark::Together)
        employeeBadge(v,bookmark == Bookmark::Together ? .170f : .041f);
    if (bookmark != Bookmark::None) {
        // The inner edge passes back under the page lip.
        box(v,{.109f,.477f,0},{.070f,.033f,.863f},cream);
    }

    const float sine = std::sin(incline), cosine = std::cos(incline);
    for (auto i = first; i < v.size(); ++i) {
        const auto p = v[i].position * size;
        v[i].position = center + glm::vec3{p.x,p.y*cosine-p.z*sine,p.y*sine+p.z*cosine};
    }
}

inline void propArt(std::vector<MeshVertex>& vertices, const catalog::Entry& entry,
                    std::span<const MeshVertex> bedroomGeometry) {
    const auto first = vertices.size();
    if (const auto* team = std::get_if<catalog::Team>(&entry.model)) {
        home_team_props::append(vertices, *team, box);
    } else if (const auto* military = std::get_if<MilitaryModel>(&entry.model)) {
        appendMilitaryModel(vertices, *military);
    } else if (const auto* bedroom = std::get_if<catalog::Bedroom>(&entry.model)) {
        finale_bedroom::append(vertices, *bedroom, bedroomGeometry);
    } else {
        memoryNotebook(vertices, {0,0,0}, {1,1,1}, Bookmark::None);
    }

    if (entry.bookmark == Bookmark::Together) {
        memoryNotebook(vertices, {-.244f,.389f,-.17f}, {.32f,.026f,.36f}, Bookmark::Together, -.24f);
    } else if (const float thickness = entry.bookThickness(); thickness > 0.f) {
        const auto original = entry.modelSize();
        const float bookHeight = thickness / (original.y + thickness);
        for (auto i = first; i < vertices.size(); ++i) {
            auto& y = vertices[i].position.y;
            y = (y + .5f) * (1.f - bookHeight) - .5f;
        }
        memoryNotebook(vertices, {0,.5f-bookHeight*.5f,0},
                       {.73f,bookHeight,.72f}, entry.bookmark);
    }
}

struct VisualMesh {
    std::vector<MeshVertex> vertices;
    Range hall{}, door{}, spill{};
    std::array<Range,haloBands> halo{};
    std::array<Range,propCount> props{};
};

inline const VisualMesh& mesh(std::span<const MeshVertex> bedroomGeometry) {
    static const VisualMesh result = [bedroomGeometry] {
        VisualMesh visual;
        auto append = [&](const auto& assemble) {
            const auto first = visual.vertices.size();
            assemble(visual.vertices);
            return Range{static_cast<GLint>(first),static_cast<GLsizei>(visual.vertices.size()-first)};
        };
        visual.hall = append(architecture);
        visual.door = append([](auto& vertices) {
            box(vertices, {exitHalfWidth,exitDoorHeight*.5f,0},
                {2*exitHalfWidth-.08f,exitDoorHeight-.10f,.15f}, oak);
            box(vertices, {exitHalfWidth,exitDoorHeight*.61f,-.086f},
                {2*exitHalfWidth-.40f,exitDoorHeight*.51f,.025f}, sage*.94f);
            box(vertices, {2*exitHalfWidth-.33f,.99f,-.12f}, {.22f,.10f,.08f}, bronze);
            box(vertices, {exitHalfWidth,.12f,-.087f}, {2*exitHalfWidth-.22f,.135f,.032f}, bronze*.68f);
        });
        visual.spill = append(exitSpill);
        for (int band = 0; band < haloBands; ++band)
            visual.halo[band] = append([band](auto& vertices) { exitHalo(vertices, band); });
        for (std::size_t i = 0; i < catalog::entries.size(); ++i)
            visual.props[i] = append([&](auto& vertices) { propArt(vertices, catalog::entries[i], bedroomGeometry); });
        return visual;
    }();
    return result;
}
} // namespace visual_detail

inline std::span<const MeshVertex> visualVertices(std::span<const MeshVertex> bedroomGeometry) {
    return visual_detail::mesh(bedroomGeometry).vertices;
}

inline void draw(const BoxRenderer& renderer, GLint visualFirst, const Room& room,
                 std::span<const MeshVertex> bedroomGeometry) {
    using namespace visual_detail;
    constexpr glm::mat4 identity{1.0f};
    const auto& visual = mesh(bedroomGeometry);
    const auto part = [&](Range range, const glm::mat4& model, glm::vec3 tint = glm::vec3{1.0f}) {
        renderer.drawMovableMesh(visualFirst + range.first,range.count,model,tint);
    };
    part(visual.hall,identity);
    const auto hinge = glm::translate(identity,{hallCenterX-exitHalfWidth,exitHeight,backZ-.15f});
    part(visual.door,glm::rotate(hinge, -1.40f * room.doorProgress(),{0,1,0}));
    if (const float open = room.doorProgress(); open > 0.0f) {
        const auto toDoor = glm::translate(identity,{0,0,spillStartZ});
        part(visual.spill,glm::translate(glm::scale(toDoor,{1,1,open}),{0,0,-spillStartZ}));
        // Each band starts as the wall colour and brightens with the opening door.
        for (int band = 0; band < haloBands; ++band) {
            const auto bright = haloColor(band);
            part(visual.halo[band],identity,glm::mix(wall * .88f / bright,glm::vec3{1.0f},open));
        }
    }
    const auto held = room.heldIndex();
    for (std::size_t i = 0; i < room.props().size(); ++i) {
        const auto& prop = room.props()[i];
        const auto placement = glm::translate(identity,prop.center);
        const auto rotation = glm::rotate(placement,.5f*std::numbers::pi_v<float>*prop.turns,{0,1,0});
        part(visual.props[i],glm::scale(rotation,prop.baseSize*prop.scale),
            held == i && !room.placementReady() ? glm::vec3{.73f,.78f,.78f} : glm::vec3{1.0f});
    }
}
} // namespace home_finale
