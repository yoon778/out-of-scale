#pragma once

#include "PerspectiveCarry.h"

namespace perspective {

// School and office use the same camera-depth projection for held models.
inline glm::mat3 viewAxes(glm::vec3 forward) {
    const glm::vec3 up = std::abs(forward.y) < .9999f ? glm::vec3(0, 1, 0) : glm::vec3(0, 0, 1);
    const auto right = glm::normalize(glm::cross(forward, up));
    return {right, glm::cross(right, forward), -forward};
}

inline glm::vec3 rotatedHalfSize(const glm::mat3& axes, glm::vec3 half) {
    return glm::abs(axes[0]) * half.x + glm::abs(axes[1]) * half.y + glm::abs(axes[2]) * half.z;
}

// Each side of the growing box is linear in camera depth. Clip that depth
// against the first solid without changing the scale-to-depth ratio.
template<class Boxes>
std::optional<Pose> heldView(glm::vec3 eye, glm::vec3 forward, float ratio, float limit,
                             glm::vec3 halfPerScale, float forwardHalfPerScale, const Boxes& solids) {
    if (ratio <= 0 || limit <= 0)
        return std::nullopt;
    struct Depth {
        float first, last;
        bool below(float origin, float slope, float bound) {
            if (slope > 0)
                last = std::min(last, (bound - origin) / slope);
            else if (slope < 0)
                first = std::max(first, (bound - origin) / slope);
            else if (origin > bound)
                return false;
            return first <= last;
        }
    };
    constexpr float clearance = .004f;
    const auto lowSlope = forward - ratio * halfPerScale;
    const auto highSlope = forward + ratio * halfPerScale;
    float depth = limit;
    for (const auto& solid : solids) {
        Depth contact{0, depth};
        bool hit = true;
        for (int axis = 0; axis < 3 && hit; ++axis)
            hit = contact.below(eye[axis], lowSlope[axis], solid.max[axis] + clearance) &&
                  contact.below(-eye[axis], -highSlope[axis], -solid.min[axis] + clearance);
        if (hit)
            depth = contact.first;
    }
    if (depth * (1.f - ratio * forwardHalfPerScale) <= .055f)
        return std::nullopt;
    return Pose{eye + forward * depth, ratio * depth};
}

inline float displayDepth(const Pose& placement, glm::vec3 eye, glm::vec3 forward, float ratio) {
    return std::min(glm::dot(placement.center - eye, forward), placement.scale / ratio);
}

} // namespace perspective
