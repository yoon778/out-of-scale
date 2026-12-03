#pragma once

#include "../shared/BoxRenderer.h"

#include <cstddef>
#include <iterator>
#include <span>
#include <vector>

namespace finale_bedroom {
enum class Model { Shelf, Cushion, Nightstand, Tower, Desk };

namespace detail {
struct Slice {
    std::size_t first, count;
};

struct Source {
    glm::vec3 center, size;
    std::span<const Slice> slices;
};

#include "FinaleBedroomRanges.inc"
static_assert(std::size(sources) == static_cast<std::size_t>(Model::Desk) + 1);
} // namespace detail

constexpr glm::vec3 size(Model model) {
    return detail::sources[static_cast<std::size_t>(model)].size;
}

inline void append(std::vector<MeshVertex>& out, Model model, std::span<const MeshVertex> original) {
    const auto& source = detail::sources[static_cast<std::size_t>(model)];
    for (const auto part : source.slices) {
        for (auto vertex : original.subspan(part.first, part.count)) {
            // Bedroom fronts face +Z. Turn them towards the hall's central approach.
            vertex.position = (vertex.position - source.center) / source.size * glm::vec3{-1, 1, -1};
            out.push_back(vertex);
        }
    }
}
} // namespace finale_bedroom
