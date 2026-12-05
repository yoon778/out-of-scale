#pragma once

#include "FinalePropCatalog.h"

#include <array>
#include <utility>
#include <variant>

// Fixed exhibits from the earlier rooms that make the memory hall feel lived in.
// Nothing here can be picked up; floor pieces collide like the rests.
// They stay along the walls, away from the rests and the puzzle props' starting spots.
namespace home_finale::decor {
struct Car {
    glm::vec3 paint;
    float length = 0, height = 0; // street cars from the office drive
    bool own = false;             // the player's own car keeps its office model
};
enum class Extra { WorkFence, WorkLamp, Bed };
using Model = std::variant<catalog::Team, MilitaryModel, Car, Extra>;

struct Piece {
    Model model;
    glm::vec2 floor;
    int turns = 0;
};

inline constexpr glm::vec3 ownCarSize{2.04f, 2.80f, 4.28f};

constexpr glm::vec3 modelSize(const Model& model) {
    if (const auto* team = std::get_if<catalog::Team>(&model)) return home_team_props::size(*team);
    if (const auto* military = std::get_if<MilitaryModel>(&model)) return militaryModelSize(*military);
    if (const auto* car = std::get_if<Car>(&model))
        return car->own ? ownCarSize : glm::vec3{2.08f, car->height, car->length + .08f};
    switch (std::get<Extra>(model)) {
    case Extra::WorkFence: return {3.0f, 1.73f, .5f};
    case Extra::WorkLamp: return {.88f, 1.65f, .56f};
    case Extra::Bed: return {2.1f, .9f, 1.5f};
    }
    return {};
}

// Low display platforms under each group. Their height stays below a step, so they can be walked on.
struct Plinth {
    glm::vec2 low, high;
};
inline constexpr float plinthHeight = .12f;
inline constexpr std::array plinths{
    Plinth{{-4.00f, 9.75f}, {.75f, 16.05f}},     // classroom
    Plinth{{-10.15f, 24.35f}, {-7.85f, 31.55f}}, // barracks
    Plinth{{6.45f, 24.30f}, {12.68f, 34.35f}},   // car park
};

using catalog::Team;
inline constexpr std::array pieces{
    // Classroom: two columns of desks facing the blackboard on the left wall.
    Piece{Team::SchoolDesk, {-3.15f, 10.75f}, 1}, Piece{Team::SchoolChair, {-2.53f, 10.75f}, 1},
    Piece{Team::SchoolDesk, {-3.15f, 12.90f}, 1}, Piece{Team::SchoolChair, {-2.53f, 12.90f}, 1},
    Piece{Team::SchoolDesk, {-3.15f, 15.05f}, 1}, Piece{Team::SchoolChair, {-2.53f, 15.05f}, 1},
    Piece{Team::SchoolDesk, {-.80f, 10.75f}, 1}, Piece{Team::SchoolChair, {-.18f, 10.75f}, 1},
    Piece{Team::SchoolDesk, {-.80f, 12.90f}, 1}, Piece{Team::SchoolChair, {-.18f, 12.90f}, 1},
    Piece{Team::SchoolDesk, {-.80f, 15.05f}, 1}, Piece{Team::SchoolChair, {-.18f, 15.05f}, 1},
    // Barracks: lockers and bunks along the left wall.
    Piece{MilitaryModel::Locker, {-9.83f, 25.05f}, 3},
    Piece{MilitaryModel::Locker, {-9.83f, 26.20f}, 3},
    Piece{MilitaryModel::Locker, {-9.83f, 27.35f}, 3},
    Piece{MilitaryModel::Bed, {-9.10f, 28.85f}},
    Piece{MilitaryModel::Bed, {-9.10f, 30.55f}},
    // Car park: the player's own car among the cars from the drive home, noses to the aisle.
    Piece{Car{{.14f, .24f, .30f}, 0, 0, true}, {7.75f, 26.75f}, 2},
    Piece{Car{{.44f, .18f, .16f}, 4.1f, 1.40f}, {10.65f, 26.60f}},
    Piece{Car{{.64f, .42f, .25f}, 4.9f, 1.93f}, {7.95f, 31.75f}},
    Piece{Car{{.53f, .58f, .58f}, 4.6f, 1.65f}, {11.0f, 31.60f}},
    Piece{Extra::WorkFence, {12.40f, 26.50f}, 1},
    Piece{Extra::WorkLamp, {12.30f, 28.85f}},
    // Home: the last car parked by the bedroom.
    Piece{Car{{.25f, .38f, .41f}, 4.8f, 1.85f}, {16.40f, 16.60f}},
    Piece{Extra::Bed, {16.55f, 10.0f}, 2},
};

constexpr glm::vec3 footprint(const Piece& piece) {
    auto size = modelSize(piece.model);
    if (piece.turns % 2) std::swap(size.x, size.z);
    return size;
}

constexpr float base(const Piece& piece) {
    for (const auto& plinth : plinths) {
        if (piece.floor.x > plinth.low.x && piece.floor.x < plinth.high.x &&
            piece.floor.y > plinth.low.y && piece.floor.y < plinth.high.y) return plinthHeight;
    }
    return 0.0f;
}

constexpr Box plinthBox(const Plinth& plinth) {
    const auto middle = (plinth.low + plinth.high) * .5f;
    const auto extent = plinth.high - plinth.low;
    return {{middle.x, plinthHeight * .5f, middle.y}, {extent.x, plinthHeight, extent.y}};
}

// Each piece collides as its whole bounding box, down to the floor under its plinth.
inline constexpr auto solids = [] {
    std::array<Box, plinths.size() + pieces.size()> result{};
    std::size_t index = 0;
    for (const auto& plinth : plinths) result[index++] = plinthBox(plinth);
    for (const auto& piece : pieces) {
        const auto size = footprint(piece);
        const float height = base(piece) + size.y;
        result[index++] = {{piece.floor.x, height * .5f, piece.floor.y}, {size.x, height, size.z}};
    }
    return result;
}();
} // namespace home_finale::decor
