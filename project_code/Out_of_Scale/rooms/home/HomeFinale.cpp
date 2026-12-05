#include "FinaleDecor.h"

#include "../shared/PerspectiveCarry.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <span>

namespace home_finale {
namespace {
constexpr float eyeHeight = 1.65f;
constexpr float playerRadius = .25f;
constexpr float headClearance = .14f;
constexpr float stepHeight = .26f;
constexpr float portalHeight = 2.70f;
constexpr float reach = 28.0f;
constexpr float minScale = .32f;
constexpr float maxScale = 5.7f;
constexpr float clearance = .014f;
constexpr float depthInset = .025f;
constexpr Box floor{{hallCenterX, -.15f, (frontZ + backZ) * .5f}, {right - left, .30f, backZ - frontZ}};
constexpr Box exitDoor{{hallCenterX, exitHeight + exitDoorHeight * .5f, backZ},
                      {2 * exitHalfWidth, exitDoorHeight, .16f}};
constexpr std::array levelSurfaces{rests[0], rests[1], rests[2], exitLanding, exitSill};
// Everything fixed in the hall: the climbing surfaces and the exhibits along the walls.
constexpr auto solids = [] {
    std::array<Box, levelSurfaces.size() + decor::solids.size()> result{};
    std::size_t index = 0;
    for (const auto& surface : levelSurfaces) result[index++] = surface;
    for (const auto& piece : decor::solids) result[index++] = piece;
    return result;
}();

float top(Box box) { return box.center.y + box.size.y * .5f; }
float bottom(Box box) { return box.center.y - box.size.y * .5f; }
Box bounds(const Prop& prop) { return {prop.center, prop.size()}; }

constexpr Box corners(glm::vec3 low, glm::vec3 high) {
    return {(low + high) * .5f, high - low};
}

// The visual mesh uses centered unit coordinates. The chair collider uses the
// same component boxes as the F1/F3 models, including the space above the seat.
constexpr std::size_t chairPartCount(home_team_props::Model model) {
    std::size_t result = 0;
    home_team_props::detail::parts(model, [&](glm::vec3, glm::vec3, glm::vec3) { ++result; });
    return result;
}

template<home_team_props::Model model>
constexpr auto chairBoxes() {
    const auto extent = home_team_props::detail::bounds(model);
    const auto origin = (extent.low + extent.high) * .5f;
    const auto dimensions = extent.high - extent.low;
    std::array<Box, chairPartCount(model)> boxes{};
    std::size_t index = 0;
    home_team_props::detail::parts(model, [&](glm::vec3 center, glm::vec3 size, glm::vec3) {
        boxes[index++] = {(center-origin)/dimensions, size/dimensions};
    });
    return boxes;
}

constexpr auto schoolChair = chairBoxes<home_team_props::Model::SchoolChair>();
constexpr auto officeChair = chairBoxes<home_team_props::Model::OfficeChair>();
// North bed 1 in the F2 export, after the memory model's quarter turn.
constexpr std::array bedBoxes{
    corners({-.5f,-.1135f,-.5f}, {.5f,.0314f,.5f}),                // frame
    corners({-.485f,-.0072f,-.4714f}, {.485f,.1534f,.4714f}),      // mattress
    corners({-.2875f,.1268f,-.4571f}, {.4675f,.25f,.4571f}),       // blanket
    corners({-.3015f,.1932f,-.4467f}, {-.2135f,.279f,.4467f}),     // blanket fold
    corners({-.4585f,.1377f,-.3381f}, {-.2795f,.3019f,.3381f}),    // pillow
    corners({-.4955f,.3309f,-.4857f}, {-.4655f,.5f,.4857f}),       // headboard
    corners({-.491f,.3164f,-.3095f}, {-.46f,.3865f,.3095f}),       // inset rail
    corners({.4605f,-.0809f,-.5f}, {.4975f,.064f,.5f}),            // foot bar
    corners({.4565f,-.5f,-.4924f}, {.4935f,.3696f,-.4219f}),
    corners({-.4935f,-.5f,-.4924f}, {-.4565f,.3696f,-.4219f}),
    corners({.4565f,-.5f,.4219f}, {.4935f,.3696f,.4924f}),
    corners({-.4935f,-.5f,.4219f}, {-.4565f,.3696f,.4924f}),
};

template<class Visit>
void visitParts(const Prop& prop, Visit visit) {
    std::span<const Box> local;
    switch (prop.support) {
    case SupportShape::Block: visit(bounds(prop)); return;
    case SupportShape::SchoolChair: local = schoolChair; break;
    case SupportShape::OfficeChair: local = officeChair; break;
    case SupportShape::Bed: local = bedBoxes; break;
    }
    const auto extent = prop.baseSize * prop.scale;
    for (auto part : local) {
        auto offset = part.center * extent;
        auto size = part.size * extent;
        if (prop.turns % 2) {
            offset = {offset.z,offset.y,-offset.x};
            std::swap(size.x,size.z);
        }
        if (prop.turns >= 2) { offset.x = -offset.x; offset.z = -offset.z; }
        visit(Box{prop.center + offset, size});
    }
}

bool overlap(Box a, Box b) {
    const auto delta = glm::abs(a.center - b.center);
    const auto extent = (a.size + b.size) * .5f - glm::vec3{.003f};
    return glm::all(glm::lessThan(delta, extent));
}

bool overFootprint(glm::vec3 point, Box box, float radius = playerRadius) {
    const auto half = box.size * .5f;
    const float dx = point.x - std::clamp(point.x, box.center.x - half.x, box.center.x + half.x);
    const float dz = point.z - std::clamp(point.z, box.center.z - half.z, box.center.z + half.z);
    return dx * dx + dz * dz < radius * radius;
}

bool stableOn(Box item, Box support) {
    return std::abs(item.center.x - support.center.x) <= support.size.x * .5f - .017f &&
           std::abs(item.center.z - support.center.z) <= support.size.z * .5f - .017f;
}

bool horizontallyOverlaps(Box a, Box b) {
    return std::abs(a.center.x - b.center.x) < (a.size.x + b.size.x) * .5f - .003f &&
           std::abs(a.center.z - b.center.z) < (a.size.z + b.size.z) * .5f - .003f;
}

Box playerBody(glm::vec3 eye) {
    const float bodyHeight = eyeHeight + headClearance;
    return {{eye.x, eye.y - eyeHeight + bodyHeight * .5f, eye.z},
            {2 * playerRadius, bodyHeight, 2 * playerRadius}};
}
} // namespace

Room::Room() {
    for (std::size_t i = 0; i < catalog::entries.size(); ++i) {
        const auto& entry = catalog::entries[i];
        auto size = entry.modelSize();
        size.y += entry.bookThickness();
        props_[i] = {entry.region, entry.support, size,
                     {entry.floorPosition.x, size.y * .5f, entry.floorPosition.y},
                     1.0f, entry.bookmark == catalog::Bookmark::Together ? 1 : 0};
    }
    for (std::size_t i = 0; i < decor::pieces.size(); ++i)
        props_[puzzlePropCount + i] = decor::startingProp(decor::pieces[i]);
}

Room::SightHit Room::sight(glm::vec3 eye, glm::vec3 direction, float limit) const {
    SightHit hit{limit, std::nullopt, std::nullopt};
    const auto check = [&](Box box, std::optional<std::size_t> index = std::nullopt) {
        const auto distance = perspective::rayBoxDistance(eye, direction, box.center, box.size * .5f);
        if (distance && *distance > .025f && *distance < hit.distance) {
            hit = {*distance, index, box};
        }
    };
    check(floor);
    for (const auto& surface : solids) check(surface);
    if (doorProgress_ < .99f) check(exitDoor);
    for (std::size_t i = 0; i < props_.size(); ++i) {
        if (held_ != i) visitParts(props_[i], [&](Box part) { check(part, i); });
    }

    // Solid wall and ceiling planes limit the reach of a held object.
    const auto wall = [&](int axis, float edge) {
        if (std::abs(direction[axis]) < .0001f) return;
        const float distance = (edge - eye[axis]) / direction[axis];
        if (distance > .025f && distance < hit.distance) hit = {distance, std::nullopt, std::nullopt};
    };
    wall(0, direction.x > 0.0f ? right : left);
    wall(2, direction.z > 0.0f ? backZ : frontZ);
    if (direction.y > 0.0f) wall(1, ceiling);
    return hit;
}

bool Room::placeable(const Prop& prop, glm::vec3 eye) const {
    const auto box = bounds(prop);
    const auto half = box.size * .5f;
    if (box.center.x - half.x < left + depthInset || box.center.x + half.x > right - depthInset ||
        box.center.z - half.z < frontZ + depthInset || box.center.z + half.z > backZ - depthInset ||
        bottom(box) < -.001f || top(box) >= ceiling - depthInset) {
        return false;
    }
    const auto intersects = [&](Box obstacle) {
        if (!overlap(box, obstacle)) return false;
        bool hit = false;
        visitParts(prop, [&](Box part) { hit |= overlap(part, obstacle); });
        return hit;
    };
    if (intersects(playerBody(eye)) || std::any_of(solids.begin(), solids.end(), intersects)) return false;
    for (std::size_t i = 0; i < props_.size(); ++i) {
        if (held_ == i || !overlap(box, bounds(props_[i]))) continue;
        bool hit = false;
        visitParts(props_[i], [&](Box part) { hit |= intersects(part); });
        if (hit) return false;
    }
    return true;
}

std::optional<Prop> Room::placement(glm::vec3 eye, glm::vec3 direction) const {
    if (!held_ || eye.z < frontZ) return std::nullopt;
    const auto hit = sight(eye, direction, reach);
    const auto point = eye + direction * hit.distance;
    Prop prop = props_[*held_];
    const auto scaleAt = [&](float distance) {
        return std::clamp(carryRatio_ * wheelScale_ * distance, minScale, maxScale);
    };
    if (hit.box && direction.y < -.005f && eye.y > top(*hit.box) + .015f &&
        std::abs(point.y - top(*hit.box)) < .035f) {
        prop.scale = scaleAt(hit.distance);
        prop.center = {point.x, 0, point.z};
        float contact = std::numeric_limits<float>::infinity();
        visitParts(prop, [&](Box part) {
            if (horizontallyOverlaps(part, *hit.box)) contact = std::min(contact, bottom(part));
        });
        if (std::isfinite(contact)) {
            prop.center.y = top(*hit.box) - contact + clearance;
            if (stableOn(bounds(prop), *hit.box) && placeable(prop, eye)) return prop;
        }
    }

    // Between surfaces, find the furthest clear center the player can release along the ray.
    const float far = std::min(hit.distance, reach);
    const float step = std::max(.14f, far / 48.f);
    for (float distance = far; distance >= .65f; distance -= step) {
        prop.scale = scaleAt(distance);
        prop.center = eye + direction * distance;
        prop.center.y = std::max(prop.center.y, prop.size().y * .5f + clearance);
        if (placeable(prop, eye)) return prop;
    }
    return std::nullopt;
}

Room::Action Room::target(glm::vec3 eye, glm::vec3 direction, float maxDistance,std::size_t& index) const {
    if (escaped_ || eye.z < entranceZ || !std::isfinite(maxDistance) || maxDistance <= .025f) return Action::None;
    if (eye.z < frontZ) {
        if (held_ || direction.z <= .0001f ||
            std::abs(eye.x - hallCenterX) + playerRadius > entranceHalfWidth ||
            eye.y - eyeHeight < -.025f || eye.y + headClearance > portalHeight) return Action::None;
        const auto throughEntrance = eye + direction * ((frontZ - eye.z) / direction.z);
        if (std::abs(throughEntrance.x - hallCenterX) > entranceHalfWidth ||
            throughEntrance.y < depthInset || throughEntrance.y > portalHeight - depthInset) return Action::None;
    }
    if (held_) return Action::Place;
    const auto hit = sight(eye, direction, std::min(reach, maxDistance));
    if (!exitOpen_ && hit.box && !hit.prop && hit.box->center.z == backZ &&
        hit.box->center.y == exitDoor.center.y &&
        hit.distance < 2.65f && eye.y - eyeHeight >= exitHeight - .05f &&
        eye.z > exitLanding.center.z - exitLanding.size.z * .5f &&
        std::abs(eye.x - hallCenterX) < exitHalfWidth) {
        return Action::Door;
    }
    if (!hit.prop) return Action::None;
    index=*hit.prop;
    return Action::Grab;
}

Room::Memory Room::memoryInView(glm::vec3 eye, glm::vec3 direction) const {
    std::size_t index{};
    if (held_) index = *held_;
    else if (target(eye, direction, 5.f, index) != Action::Grab) return Memory::None;
    if (index >= catalog::entries.size()) return Memory::None;
    const auto& entry = catalog::entries[index];
    if (std::holds_alternative<catalog::Notebook>(entry.model)) return Memory::Notebook;
    switch (entry.bookmark) {
    case catalog::Bookmark::Envelope: return Memory::Letter;
    case catalog::Bookmark::Badge: return Memory::Badge;
    case catalog::Bookmark::Together: return Memory::Together;
    default: return Memory::None;
    }
}

const wchar_t* Room::interactionLabel(glm::vec3 eye,glm::vec3 direction,float maxDistance) const {
    std::size_t index{};
    switch(target(eye,direction,maxDistance,index)) {
    case Action::Door: return L"E · 문 열기";
    case Action::Grab: return L"E · 집기";
    case Action::Place: return placement(eye,direction) ? L"E · 놓기    휠 · 크기    R · 회전" : L"! 이대로는 자리가 안 나오네.";
    default: return L"";
    }
}

bool Room::interact(glm::vec3 eye, glm::vec3 direction, float maxDistance) {
    std::size_t index{};
    const auto action=target(eye,direction,maxDistance,index);
    if (action==Action::Door) { exitOpen_=true; return true; }
    if (action==Action::Place) {
        // Re-evaluate at the exact cursor and player pose of the click.
        if (const auto pose = placement(eye, direction)) {
            props_[*held_] = *pose;
            verticalSpeeds_[*held_] = 0.0f;
            held_.reset();
            placement_.reset();
            return true;
        }
        return false;
    }

    if (action!=Action::Grab) return false;
    held_ = index;
    const auto& prop = props_[*held_];
    const float largest = std::max({prop.baseSize.x, prop.baseSize.y, prop.baseSize.z});
    carryRatio_ = perspective::grabRatio(eye, direction, prop.center, prop.scale, largest);
    wheelScale_ = 1.0f;
    verticalSpeeds_[*held_] = 0.0f;
    placement_.reset();
    return true;
}

void Room::scroll(double yOffset) {
    if (!held_ || !std::isfinite(yOffset)) return;
    wheelScale_ = std::clamp(wheelScale_ * std::exp(-.17f * static_cast<float>(std::clamp(yOffset, -8.0, 8.0))),
                             .055f, 18.0f);
}

void Room::rotate() {
    if (held_) props_[*held_].turns = (props_[*held_].turns + 1) % 4;
}

void Room::update(float elapsed, glm::vec3 eye, glm::vec3 direction) {
    if (!std::isfinite(elapsed) || elapsed <= 0.0f) return;
    const float dt = std::min(elapsed, .05f);
    if (exitOpen_) doorProgress_ = std::min(1.0f, doorProgress_ + dt / .85f);

    // Resolve lower props first so a newly placed stack can settle consistently.
    std::array<std::size_t, propCount> order{};
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        return bottom(bounds(props_[a])) < bottom(bounds(props_[b]));
    });
    for (const auto i : order) {
        if (held_ == i) continue;
        auto& prop = props_[i];
        const auto box = bounds(prop);
        float dropAvailable = bottom(box);
        const auto consider = [&](Box under) {
            if (!horizontallyOverlaps(box, under)) return;
            visitParts(prop, [&](Box moving) {
                const float gap = bottom(moving) - top(under);
                if (gap >= -.025f && horizontallyOverlaps(moving, under))
                    dropAvailable = std::min(dropAvailable, gap);
            });
        };
        for (const auto& rest : solids) consider(rest);
        for (std::size_t j = 0; j < props_.size(); ++j) {
            if (j != i && held_ != j && horizontallyOverlaps(box, bounds(props_[j])))
                visitParts(props_[j], consider);
        }
        if (overFootprint(eye, box))
            visitParts(prop, [&](Box moving) {
                const float gap = bottom(moving) - (eye.y + headClearance + .012f);
                if (gap > -.022f && overFootprint(eye, moving)) dropAvailable = std::min(dropAvailable, gap);
            });
        auto& speed = verticalSpeeds_[i];
        speed = std::max(speed - 9.8f * dt, -19.0f);
        const float drop = -speed * dt;
        if (drop >= dropAvailable) {
            prop.center.y -= dropAvailable;
            speed = 0.0f;
        } else {
            prop.center.y -= drop;
        }
    }

    if (held_) {
        placement_ = placement(eye, direction);
        if (placement_) {
            props_[*held_] = *placement_;
        } else {
            auto& prop = props_[*held_];
            prop.center = eye + direction * 1.2f;
            prop.scale = std::clamp(carryRatio_ * wheelScale_ * 1.2f, .18f, 1.3f);
        }
    }
}

glm::vec3 Room::resolveMovement(glm::vec3 previous, glm::vec3 desired, bool* grounded) {
    const float previousFeet = previous.y - eyeHeight;
    const float previousHead = previous.y + headClearance;
    const bool descending = desired.y <= previous.y;
    const auto forEachSolid = [&](const auto& handle) {
        for (const auto& surface : solids) handle(surface);
        for (std::size_t i = 0; i < props_.size(); ++i) {
            if (held_ != i) visitParts(props_[i], handle);
        }
    };
    const auto inside = [&](glm::vec3 position) {
        if (position.x < left + playerRadius || position.x > right - playerRadius ||
            position.z < entranceZ) return false;
        const float side = std::abs(position.x - hallCenterX) + playerRadius;
        if (position.z < frontZ + playerRadius &&
            (side > entranceHalfWidth || position.y + headClearance > portalHeight)) return false;
        if (position.z > backZ - playerRadius) {
            return doorProgress_ >= .99f && side <= exitHalfWidth &&
                   position.y - eyeHeight >= exitHeight - .09f &&
                   position.y + headClearance <= exitHeight + exitDoorHeight &&
                   position.z <= exitSill.center.z + exitSill.size.z * .5f - .04f;
        }
        return true;
    };
    const auto blocked = [&](glm::vec3 candidate) {
        if (descending) {
            forEachSolid([&](Box obstacle) {
                if (overFootprint(candidate, obstacle) && previousFeet >= top(obstacle) - stepHeight) {
                    candidate.y = std::max(candidate.y, top(obstacle) + eyeHeight);
                }
            });
        }
        // Check the raised body before allowing a step beneath another prop or a doorway.
        if (!inside(candidate)) return true;
        bool collides = false;
        const float feet = candidate.y - eyeHeight;
        const float head = candidate.y + headClearance;
        forEachSolid([&](Box obstacle) {
            if (!overFootprint(candidate, obstacle) || head <= bottom(obstacle) + .002f ||
                feet >= top(obstacle) - .012f) return;
            const float heightAllowance = descending ? stepHeight : .016f;
            if (previousFeet >= top(obstacle) - heightAllowance) return;
            collides = true;
        });
        return collides;
    };

    glm::vec3 position{previous.x, desired.y, previous.z};
    if (const glm::vec3 tryX{desired.x, desired.y, position.z}; !blocked(tryX)) position.x = desired.x;
    if (const glm::vec3 tryZ{position.x, desired.y, desired.z}; !blocked(tryZ)) position.z = desired.z;

    float floorHeight = 0.0f;
    float ceilingHeight = position.z < frontZ + playerRadius ? portalHeight : ceiling;
    forEachSolid([&](Box obstacle) {
        if (!overFootprint(position, obstacle)) return;
        if (descending && previousFeet >= top(obstacle) - stepHeight) {
            floorHeight = std::max(floorHeight, top(obstacle));
        }
        if (!descending && previousHead <= bottom(obstacle) + .015f) {
            ceilingHeight = std::min(ceilingHeight, bottom(obstacle));
        }
    });
    const bool landed = descending && position.y - eyeHeight <= floorHeight + .001f;
    if (landed) position.y = floorHeight + eyeHeight;
    position.y = std::min(position.y, ceilingHeight - headClearance);
    if (grounded) *grounded = landed;
    if (doorProgress_ >= .99f && position.z >= exitZ &&
        std::abs(position.x - hallCenterX) + playerRadius <= exitHalfWidth &&
        position.y >= exitHeight + eyeHeight - .08f) {
        escaped_ = true;
    }
    return position;
}
} // namespace home_finale
