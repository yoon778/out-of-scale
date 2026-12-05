#pragma once

#include <GL/glm/glm.hpp>

#include <array>
#include <cstddef>
#include <optional>

namespace home_finale {
inline constexpr float hallCenterX = 3.75f;
inline constexpr float left = -10.25f;
inline constexpr float right = 17.75f;
inline constexpr float entranceZ = 6.60f;
inline constexpr float frontZ = 8.65f;
inline constexpr float backZ = 34.65f;
inline constexpr float entranceHalfWidth = 2.05f;
inline constexpr float ceiling = 22.0f;
inline constexpr float exitHeight = 15.0f;
inline constexpr float exitHalfWidth = 1.45f;
inline constexpr float exitZ = 35.35f;
inline constexpr float exitDoorHeight = 2.65f;

struct Box {
    glm::vec3 center;
    glm::vec3 size;
};

inline constexpr std::array rests{
    Box{{-.90f, 3.32f, 31.65f}, {4.10f, .36f, 4.20f}},
    Box{{3.75f, 7.22f, 31.65f}, {4.10f, .36f, 4.20f}},
    Box{{8.40f, 11.02f, 31.65f}, {4.10f, .36f, 4.20f}},
};
inline constexpr Box exitLanding{{hallCenterX, exitHeight - .20f, 32.90f}, {4.65f, .40f, 3.50f}};
inline constexpr Box exitSill{{hallCenterX, exitHeight - .18f, 35.325f}, {2 * exitHalfWidth, .36f, 1.35f}};

enum class Region { School, Military, Office, Home };
enum class SupportShape { Block, SchoolChair, OfficeChair, Bed };
// The memory puzzle's own props come first, then the exhibits from the earlier rooms.
inline constexpr std::size_t puzzlePropCount = 20;
inline constexpr std::size_t exhibitCount = 25;
inline constexpr std::size_t propCount = puzzlePropCount + exhibitCount;

struct Prop {
    Region region;
    SupportShape support;
    glm::vec3 baseSize;
    glm::vec3 center;
    float scale = 1.0f;
    int turns = 0;

    glm::vec3 size() const {
        if (turns % 2 != 0) return glm::vec3{baseSize.z, baseSize.y, baseSize.x} * scale;
        return baseSize * scale;
    }
};

class Room {
public:
    Room();
    const wchar_t* interactionLabel(glm::vec3 eye, glm::vec3 direction, float maxDistance = 28.f) const;
    bool interact(glm::vec3 eye, glm::vec3 direction, float maxDistance = 28.0f);
    void scroll(double yOffset);
    void rotate();
    void update(float elapsed, glm::vec3 eye, glm::vec3 direction);
    glm::vec3 resolveMovement(glm::vec3 previous, glm::vec3 desired, bool* grounded);

    enum class Memory { None, Notebook, Letter, Badge, Together };
    Memory memoryInView(glm::vec3 eye, glm::vec3 direction) const;
    bool isCarrying() const { return held_.has_value(); }
    bool exitOpen() const { return exitOpen_; }
    bool escaped() const { return escaped_; }
    float doorProgress() const { return doorProgress_; }
    bool placementReady() const { return placement_.has_value(); }
    std::optional<std::size_t> heldIndex() const { return held_; }
    const std::array<Prop, propCount>& props() const { return props_; }

private:
    struct SightHit {
        float distance;
        std::optional<std::size_t> prop;
        std::optional<Box> box;
    };

    enum class Action { None, Door, Grab, Place };
    Action target(glm::vec3 eye, glm::vec3 direction, float maxDistance, std::size_t& index) const;
    SightHit sight(glm::vec3 eye, glm::vec3 direction, float limit) const;
    std::optional<Prop> placement(glm::vec3 eye, glm::vec3 direction) const;
    bool placeable(const Prop& prop, glm::vec3 eye) const;

    std::array<Prop, propCount> props_{};
    std::array<float, propCount> verticalSpeeds_{};
    std::optional<std::size_t> held_;
    std::optional<Prop> placement_;
    float carryRatio_ = 1.0f;
    float wheelScale_ = 1.0f;
    bool exitOpen_ = false;
    bool escaped_ = false;
    float doorProgress_ = 0.0f;
};
} // namespace home_finale
