#pragma once

#include <algorithm>

class HomeEnding {
public:
    void update(float elapsed, bool escaped) {
        if (escaped && elapsed > 0.0f) {
            elapsed_ = std::min(duration + creditsDuration, elapsed_ + elapsed);
        }
    }

    float fade() const {
        const float progress = std::clamp((elapsed_ - daylightHold) / fadeDuration, 0.0f, 1.0f);
        return progress * progress * (3.0f - 2.0f * progress);
    }

    // 0 until the screen is fully dark, then 0..1 while the credits roll.
    float creditsProgress() const {
        return std::clamp((elapsed_ - duration) / creditsDuration, 0.0f, 1.0f);
    }

    static constexpr float daylightHold = 1.1f;
    static constexpr float fadeDuration = 2.2f;
    static constexpr float duration = daylightHold + fadeDuration;
    static constexpr float creditsDuration = 30.0f;

private:
    float elapsed_ = 0.0f;
};
