#pragma once

#include "../shared/BoxRenderer.h"

#include <vector>

namespace home_finale {
enum class MilitaryModel { Bed, Locker, Television, Pack, Bedding };

// Full extents in metres after turning long furniture to face the memory hall.
constexpr glm::vec3 militaryModelSize(MilitaryModel model) {
    switch (model) {
    case MilitaryModel::Bed: return {2.0f, .828f, 1.05f};
    case MilitaryModel::Locker: return {1.10f, 2.446f, .548f};
    case MilitaryModel::Television: return {1.58f, 1.08f, .5205f};
    case MilitaryModel::Pack: return {1.20f, 1.45f, 1.f};
    case MilitaryModel::Bedding: return {1.54f, .56f, 1.05f};
    }
    return {};
}

// Appends the source room's triangle colors and geometry in a centered unit box.
void appendMilitaryModel(std::vector<MeshVertex>& vertices, MilitaryModel model);
} // namespace home_finale
