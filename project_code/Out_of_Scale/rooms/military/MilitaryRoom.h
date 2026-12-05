#pragma once

#include "../shared/BoxRenderer.h"
#include "../shared/PerspectiveCarry.h"

#include <array>
#include <optional>
#include <vector>

class MilitaryRoom {
public:
    enum class ExitState { Locked, Open, OutpostReached, BridgeReady, Escaped };

    MilitaryRoom();
    bool initialize();
    float gateProgress() const { return dischargeDoorProgress_; }
    const wchar_t* interactionLabel(const glm::vec3& eye, const glm::vec3& direction) const;
    void interact(const glm::vec3& eye, const glm::vec3& direction);
    void update(float elapsed, const glm::vec3& playerEye);
    void scroll(double yOffset);
    std::optional<glm::vec3> barracksArrivalEye() const;
    bool returnToBarracks();
    bool seesMoon(glm::vec3 eye, glm::vec3 direction) const {
        return !inBarracks() && !placedMoon_ && !moonHeld_ && moonTarget(eye,direction);
    }
    bool handlingMoon() const { return moonHeld_ || placedMoon_.has_value(); }
    bool shadowReachesBank() const;
    const wchar_t* nextThought(glm::vec3 eye) const;
    glm::vec3 resolveMovement(const glm::vec3& previous, const glm::vec3& desired,
                              const glm::vec3& facing = {1.0f, 0.0f, 0.0f}, bool* grounded = nullptr);
    ExitState exitState() const;
    bool isCarrying() const { return heldObject_.has_value() || moonHeld_; }
    void draw(const glm::mat4& viewProjection, const glm::vec3& eye, const glm::vec3& direction) const;

    static constexpr float halfSize = 36.0f;
    static constexpr glm::vec3 spawnEye{1.30f, 1.65f, -5.20f};
    static constexpr float spawnYaw = 1.5707963268f;

private:
    enum class Support { Free, Shelf, Hook };

    struct Placement {
        perspective::Pose pose;
        Support support = Support::Free;
    };

    static constexpr std::size_t belongingsCount = 3;
    static constexpr std::size_t televisionIndex = belongingsCount;
    static constexpr std::size_t steelPlateIndex = televisionIndex + 1;
    static constexpr std::size_t objectCount = steelPlateIndex + 1;
    static constexpr float initialMoonScale = 0.10f;
    bool inBarracks() const;
    bool pressesPad(const glm::vec3& padCenter) const;
    std::optional<Placement> placement(const glm::vec3& eye, const glm::vec3& direction) const;
    bool canEnterTelevision(const glm::vec3& previous, const glm::vec3& desired,
                            const glm::vec3& facing) const;
    void drawBarracks(const glm::vec3& eye, const glm::vec3& direction) const;
    void drawEquipmentPuzzle() const;
    void drawObject(std::size_t index, const perspective::Pose& pose, const glm::vec3& tint) const;
    std::optional<std::size_t> pickupTarget(const glm::vec3&, const glm::vec3&) const;
    bool moonTarget(const glm::vec3&, const glm::vec3&) const;
    void interactMoon(const glm::vec3& eye, const glm::vec3& direction);
    perspective::Pose carriedMoonPose(const glm::vec3& eye, const glm::vec3& direction) const;
    bool canPlaceMoon(const perspective::Pose& pose) const;
    ExitState outpostState() const;
    bool supports(const glm::vec2& point) const;
    glm::vec3 resolveOutpostMovement(const glm::vec3& previous, const glm::vec3& desired,
                                    const glm::vec3& facing, bool* grounded);

    BoxRenderer renderer_;
    std::array<perspective::Pose, objectCount> objects_;
    std::array<float, objectCount> verticalSpeeds_{};
    std::array<float, objectCount> fallGrowthRates_{};
    std::array<bool, belongingsCount> returned_{};
    bool equipmentCabinetOpen_ = false;
    std::optional<std::size_t> heldObject_;
    float heldRatio_ = 0.0f;
    ExitState exitState_ = ExitState::Locked;
    std::optional<glm::vec3> placedMoon_;
    float moonScale_ = initialMoonScale;
    bool moonHeld_ = false;
    std::vector<glm::vec2> bridge_;
    bool climbing_ = false;
    float frameSeconds_ = 0.0f; // this frame's time, for the ladder climb
    float dischargeDoorProgress_ = 0.0f;
};
