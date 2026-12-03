#pragma once

#include <algorithm>

// Walking through the last door starts the credits at once; the screen darkens underneath
// them while the first lines rise from the bottom edge.
class HomeEnding {
public:
    void update(float elapsed, bool escaped) {
        if (escaped && elapsed > 0.0f) {
            elapsed_ = std::min(creditsDuration, elapsed_ + elapsed);
        }
    }

    float fade() const {
        const float progress = std::clamp(elapsed_ / fadeDuration, 0.0f, 1.0f);
        return progress * progress * (3.0f - 2.0f * progress);
    }

    // 0..1 over the credit roll, counted from the moment of escape.
    float creditsProgress() const {
        return std::clamp(elapsed_ / creditsDuration, 0.0f, 1.0f);
    }

    static constexpr float fadeDuration = 1.2f;
    static constexpr float creditsDuration = 30.0f;

private:
    float elapsed_ = 0.0f;
};
