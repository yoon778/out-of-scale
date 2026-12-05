#pragma once
// Demo keys shared by every room: 1~9 and 0 jump to a puzzle stop in the current room,
// PageDown or ] goes to the next stop and PageUp or [ to the previous one, across rooms.
#include <GL/glfw3.h>

namespace demo {
inline constexpr int schoolStops = 6, militaryStops = 3, officeStops = 10, homeStops = 4;

// 1~9 then 0 for the tenth stop; nothing for other keys.
inline int pointForKey(int key) {
    if (key >= GLFW_KEY_1 && key <= GLFW_KEY_9) return key - GLFW_KEY_0;
    return key == GLFW_KEY_0 ? 10 : 0;
}

inline int stepForKey(int key) {
    if (key == GLFW_KEY_PAGE_DOWN || key == GLFW_KEY_RIGHT_BRACKET) return 1;
    if (key == GLFW_KEY_PAGE_UP || key == GLFW_KEY_LEFT_BRACKET) return -1;
    return 0;
}
} // namespace demo
