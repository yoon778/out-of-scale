#pragma once

#include "SchoolRoom.h"
#include <functional>
#include <string>

struct GLFWwindow;

namespace school {
struct PreviewState {
    SchoolRoom room;
    Camera camera;
};

struct PreviewPause {
    void* context;
    bool (*isPaused)(const void*);
    void (*setPaused)(void*, bool);
    bool (*keyPressed)(void*, GLFWwindow*, int);
    void (*click)(void*, GLFWwindow*);
    void (*draw)(void*, GLFWwindow*, int, int);
    bool (*showingControls)(const void*) = nullptr;
};

struct PreviewNavigation {
    int requestedKey = 0;
    bool (*restoreFullscreen)(GLFWwindow*) = nullptr;
    const PreviewPause* pause = nullptr;
    void* frameContext = nullptr;
    void (*afterUpdate)(void*, GLFWwindow*) = nullptr;
    // Draw over the first classroom view until the opening finishes.
    std::function<bool(int, int, float)> drawEntrance;
    bool remotePlay = false;
    bool (*handleWindowShortcut)(GLFWwindow*, int, bool&) = nullptr;
    std::function<void(Renderer&,int,int)> finishScene;
    glm::vec3 exitVelocity{};
    // Demo stop to open with; afterwards the last stop chosen with a number key.
    int demoStop = 0;
};

int runPreview(GLFWwindow* window, PreviewState& preview, const std::string& captureFolder = {},
               PreviewNavigation* navigation = nullptr);
} // namespace school
