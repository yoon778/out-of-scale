#pragma once

#include <GL/glm/glm.hpp>

struct GLFWwindow;

class Player {
public:
    static constexpr float eyeHeight = 1.65f;

    Player();
    Player(const glm::vec3& spawnEye, float spawnYaw);

    Player(const glm::vec3& spawnEye, float spawnYaw, float spawnPitch);

    void look(double x, double y);
    void resetMouseSample();
    glm::vec3 walkingVelocity() const { return horizontalVelocity; }
    void continueWalking(glm::vec3 velocity) { horizontalVelocity={velocity.x,0.f,velocity.z}; }
    void resetLookSample() { hasMouseSample = false; }
    void jump();
    void update(GLFWwindow* window, float elapsed, float floorHalfSize, bool roomControlsHeight = false);
    void setHorizontalPosition(const glm::vec3& position);
    void setRoomPosition(const glm::vec3& position, bool roomGrounded);
    glm::vec3 eyePosition() const;
    bool isGrounded() const { return grounded; }
    glm::vec3 viewDirection() const;
    glm::mat4 view() const;

private:
    glm::vec3 forwardOnFloor() const;
    void move(GLFWwindow* window, float elapsed, float floorHalfSize);
    void updateJump(float elapsed, bool roomControlsHeight);

    glm::vec3 eye;
    glm::vec3 horizontalVelocity{0.0f};
    float yaw;
    float pitch;
    float verticalSpeed = 0.0f;
    bool grounded = true;
    double lastMouseX = 0.0;
    double lastMouseY = 0.0;
    bool hasMouseSample = false;
};
