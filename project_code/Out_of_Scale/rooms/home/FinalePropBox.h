#pragma once

#include "../shared/BoxRenderer.h"

#include <array>
#include <cstddef>
#include <vector>

namespace home_finale {
// BoxRenderer::drawBox draws a 3% dark edge band. Split each face into an
// inner quad and four rim quads so the original finish survives mesh batching.
inline void appendOutlinedBox(std::vector<MeshVertex>& vertices, glm::vec3 center, glm::vec3 dimensions, glm::vec3 tint) {
    const auto quad = [&](glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, glm::vec3 color) {
        vertices.insert(vertices.end(), {{a,color},{b,color},{c,color},{a,color},{c,color},{d,color}});
    };
    const auto half = dimensions * .5f;
    constexpr std::array light{.80f,1.f,.64f};
    for (int axis = 0; axis < 3; ++axis) {
        const int u = (axis + 1) % 3, v = (axis + 2) % 3;
        const auto color = tint * light[axis];
        for (float sign : {-1.f,1.f}) {
            auto face = center;
            face[axis] += sign * half[axis];
            glm::vec3 across{0}, up{0};
            across[u] = sign * half[u];
            up[v] = half[v];
            const std::array corners{face-across-up,face+across-up,face+across+up,face-across+up};
            std::array<glm::vec3, 4> inner;
            for (std::size_t i = 0; i < inner.size(); ++i)
                inner[i] = face + (corners[i] - face) * .94f;
            quad(inner[0],inner[1],inner[2],inner[3],color);
            for (std::size_t i = 0; i < corners.size(); ++i) {
                const auto j = (i + 1) % corners.size();
                quad(corners[i],corners[j],inner[j],inner[i],color*.45f);
            }
        }
    }
}
} // namespace home_finale
