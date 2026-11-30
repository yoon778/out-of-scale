#pragma once

#include <GL/glm/glm.hpp>

#include <algorithm>
#include <limits>
#include <vector>

#include "FinalePropBox.h"

namespace home_team_props {
enum class Model {
    SchoolDesk, SchoolChair, SchoolLectern,
    OfficeDesk, OfficeChair, OfficePrinter, OfficeFiles, OfficeCabinet
};

namespace detail {
template<class Emit>
constexpr void parts(Model model, Emit box) {
    const auto add = [&](glm::vec3 low, glm::vec3 high, glm::vec3 color) {
        box((low + high) * .5f, high - low, color);
    };
#include "design/team_props.inc"
}

struct Bounds {
    glm::vec3 low{std::numeric_limits<float>::max()};
    glm::vec3 high{std::numeric_limits<float>::lowest()};
};

constexpr Bounds bounds(Model model) {
    Bounds result;
    parts(model, [&](glm::vec3 center, glm::vec3 dimensions, glm::vec3) {
        const auto half = dimensions * .5f;
        for (int axis = 0; axis < 3; ++axis) {
            result.low[axis] = std::min(result.low[axis], center[axis] - half[axis]);
            result.high[axis] = std::max(result.high[axis], center[axis] + half[axis]);
        }
    });
    return result;
}

} // namespace detail

constexpr glm::vec3 size(Model model) {
    const auto bounds = detail::bounds(model);
    return bounds.high - bounds.low;
}

// F4's stacking transform scales a mesh with centered unit bounds to its physical size.
template<class EmitBox>
void append(std::vector<MeshVertex>& vertices, Model model, EmitBox emitBox) {
    const auto bounds = detail::bounds(model);
    const auto origin = (bounds.low + bounds.high) * .5f;
    const auto extent = bounds.high - bounds.low;
    detail::parts(model, [&](glm::vec3 center, glm::vec3 dimensions, glm::vec3 color) {
        if (model >= Model::OfficeDesk)
            home_finale::appendOutlinedBox(vertices, (center - origin) / extent, dimensions / extent, color);
        else
            emitBox(vertices, (center - origin) / extent, dimensions / extent, color);
    });
}
} // namespace home_team_props
