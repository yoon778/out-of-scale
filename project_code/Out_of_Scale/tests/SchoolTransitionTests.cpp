// Exercise the real team and school loops with a hidden window and fixed input.
// Only the final school doorway is used as a fixture; the 474 school checks cover
// the preceding puzzle route. No puzzle completion flag is written by this test.
#include <GL/glew.h>
#include <GL/glfw3.h>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>

void testPoll();
double testTime();
int testKey(GLFWwindow*, int);
int testAttrib(GLFWwindow*, int);
GLFWmonitor* testPrimaryMonitor();
void testTitle(GLFWwindow*, const char*);

#define glfwPollEvents testPoll
#define glfwGetTime testTime
#define glfwGetKey testKey
#define glfwGetWindowAttrib testAttrib
#define glfwGetPrimaryMonitor testPrimaryMonitor
#define glfwSetWindowTitle testTitle
#define main teamMain
#include "../main.cpp"
#undef main
#include "../../../rooms/school/SchoolPreview.cpp"
#include "../src/core/Player.cpp"
#undef glfwPollEvents
#undef glfwGetTime
#undef glfwGetKey
#undef glfwGetWindowAttrib
#undef glfwGetPrimaryMonitor
#undef glfwSetWindowTitle

namespace {
GLFWwindow* testWindow = nullptr;
int frames = 0, phaseFrames = 0, schoolVisits = 0, militaryVisits = 0;
int checks = 0, failures = 0;
bool walking = false, standalone = false, stairShortcut = false;
bool entranceTest = false;
bool fitDisplayTest = false;
bool remoteInputTest = false, remoteOfficeTest = false;
int entranceFinishedFrame = 0;
enum class Phase { none, school, military, office } phase = Phase::none;
glm::vec3 stoppedSchool{}, stoppedMilitary{}, lastMilitary{};
std::filesystem::path output;

void check(bool condition, const char* message) {
    ++checks;
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << message << '\n';
    }
}
void press(int key) {
    auto callback = glfwSetKeyCallback(testWindow, nullptr);
    glfwSetKeyCallback(testWindow, callback);
    if (callback)
        callback(testWindow, key, 0, GLFW_PRESS, 0);
}
void dragLook() {
    auto mouse = glfwSetMouseButtonCallback(testWindow, nullptr);
    glfwSetMouseButtonCallback(testWindow, mouse);
    auto motion = glfwSetCursorPosCallback(testWindow, nullptr);
    glfwSetCursorPosCallback(testWindow, motion);
    mouse(testWindow, GLFW_MOUSE_BUTTON_LEFT, GLFW_PRESS, 0);
    motion(testWindow, 200, 200);
    motion(testWindow, 320, 215);
    mouse(testWindow, GLFW_MOUSE_BUTTON_LEFT, GLFW_RELEASE, 0);
}
void movePointer() {
    auto motion = glfwSetCursorPosCallback(testWindow, nullptr);
    glfwSetCursorPosCallback(testWindow, motion);
    motion(testWindow, 400, 240);
    motion(testWindow, 500, 240);
}
void approachExit(school::Camera& camera) {
    camera = school::Camera();
    camera.feet = {23.55f, .6f, -21.05f};
    camera.face({23.55f, 2.25f, -22.4f});
    camera.resetMotion();
}
}

double testTime() { return frames / 60.0; }
int testKey(GLFWwindow*, int key) { return walking && key == GLFW_KEY_W ? GLFW_PRESS : GLFW_RELEASE; }
int testAttrib(GLFWwindow* window, int attribute) {
    if (attribute == GLFW_FOCUSED)
        return entranceTest && phaseFrames < 200 ? GLFW_FALSE : GLFW_TRUE;
    return glfwGetWindowAttrib(window, attribute);
}
GLFWmonitor* testPrimaryMonitor() { return fitDisplayTest ? glfwGetPrimaryMonitor() : nullptr; }
void testTitle(GLFWwindow*, const char* title) {
    const std::string value(title);
    if (value == "Out of Scale | School") {
        phase = Phase::school;
        ++schoolVisits;
        phaseFrames = 0;
    } else if (value.find("| Office |") != std::string::npos) {
        phase = Phase::office;phaseFrames = 0;
    } else if (value.find("Barracks") != std::string::npos) {
        phase = Phase::military;
        ++militaryVisits;
        phaseFrames = 0;
    }
}
void testPoll() {
    ++frames;
    ++phaseFrames;
    if (frames > 220) {
        check(false, "game loop reaches the expected room without timing out");
        glfwSetWindowShouldClose(testWindow, GLFW_TRUE);
        return;
    }
    if (entranceTest) {
        if (phaseFrames == 195) {
            check(glfwGetWindowUserPointer(testWindow) && app(testWindow).paused &&
                  glfwGetInputMode(testWindow, GLFW_CURSOR) == GLFW_CURSOR_NORMAL,
                  "school reached without focus stays paused with the cursor available");
        }
        if (phaseFrames == 201) {
            check(entranceFinishedFrame > 0 && entranceFinishedFrame < 200,
                  "accepted title start reaches school before window focus returns");
            if (glfwGetWindowUserPointer(testWindow)) {
                press(GLFW_KEY_ESCAPE);
                check(!app(testWindow).paused &&
                      glfwGetInputMode(testWindow, GLFW_CURSOR) ==
                          (remoteInputTest ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED),
                      "Escape resumes play and restores the configured cursor mode");
            }
            if (!remoteInputTest) glfwSetWindowShouldClose(testWindow, GLFW_TRUE);
        }
        if (remoteInputTest && phaseFrames == 213) {
            auto& state = app(testWindow);
            check(glfwGetInputMode(testWindow, GLFW_CURSOR) == GLFW_CURSOR_NORMAL,
                  "remote school leaves the cursor in normal mode");
            const float before = state.camera.yaw;
            movePointer();
            check(state.camera.yaw == before, "remote school ignores pointer motion outside a drag");
            dragLook();
            const float after = state.camera.yaw;
            movePointer();
            check(after > before && state.camera.yaw == after,
                  "remote school turns during drag and stops turning after release");
            glfwSetWindowShouldClose(testWindow, GLFW_TRUE);
        }
        return;
    }
    if (remoteOfficeTest) {
        auto& scene = sceneFor<OfficeRoom>(testWindow);
        check(glfwGetInputMode(testWindow, GLFW_CURSOR) == GLFW_CURSOR_NORMAL,
              "remote office leaves the cursor in normal mode");
        const auto before = scene.player.viewDirection();
        movePointer();
        check(scene.player.viewDirection() == before, "remote office ignores pointer motion outside a drag");
        dragLook();
        const auto after = scene.player.viewDirection();
        movePointer();
        check(after != before && scene.player.viewDirection() == after,
              "remote office turns during drag and stops turning after release");
        glfwSetWindowShouldClose(testWindow, GLFW_TRUE);
        return;
    }
    if (stairShortcut) {
        if (frames == 1) press(GLFW_KEY_F9);
        if (frames == 2 || frames == 4 || frames == 6) {
            check(phase == Phase::office,"F9 routes school, stairs and military to office");
            if(phase != Phase::office) { glfwSetWindowShouldClose(testWindow,true);return; }
            auto& state=sceneFor<OfficeRoom>(testWindow);
            check(state.room.phase()==OfficeRoom::Phase::Corridor &&
                  glm::distance(state.player.eyePosition(),OfficeCorridor::point(6))<.001f,
                  "F9 starts directly at stair landing");
            check(!state.pause->isPaused() && !state.room.inspectingWindow() && !state.room.escaped(),
                  "F9 restores active movement without completing the puzzle");
            check(state.room.corridor().loops()==0 && !state.room.corridor().roomUnlocked() &&
                  !state.room.corridor().holdingLamp(),
                  "F9 resets lap, lock and lamp state");
            if(frames==2) {
                state.player=Player{OfficeCorridor::point(25),1};
                auto callback=glfwSetKeyCallback(testWindow,nullptr);
                glfwSetKeyCallback(testWindow,callback);
                callback(testWindow,GLFW_KEY_F9,0,GLFW_REPEAT,0);
            }
            if(frames==4) press(GLFW_KEY_F2);
            if(frames==6) glfwSetWindowShouldClose(testWindow,true);
        }
        if(frames==3) {
            auto& state=sceneFor<OfficeRoom>(testWindow);
            check(glm::distance(state.player.eyePosition(),OfficeCorridor::point(25))<.001f,
                  "held F9 repeat does not restart stairs");
            press(GLFW_KEY_ESCAPE);press(GLFW_KEY_F9);
        }
        if(frames==5) press(GLFW_KEY_F9);
        return;
    }
    if (standalone) {
        auto& state = app(testWindow);
        if (phaseFrames == 1) {
            approachExit(state.camera);
            walking = true;
        }
        if (phaseFrames == 35) {
            check(state.room.escaped(), "standalone can still complete school");
            check(!glfwWindowShouldClose(testWindow), "standalone completion keeps its window open");
            glfwSetWindowShouldClose(testWindow, GLFW_TRUE);
        }
        return;
    }
    if (phase == Phase::school) {
        auto& state = app(testWindow);
        if (schoolVisits == 1) {
            if (phaseFrames == 1) {
                approachExit(state.camera);
                check(!state.room.escaped(), "arrival fixture does not set the completion flag");
                walking = true;
                press(GLFW_KEY_ESCAPE);
                stoppedSchool = state.camera.feet;
            }
            if (phaseFrames == 5) {
                check(state.paused && state.camera.feet == stoppedSchool && !state.room.escaped(),
                      "pause stops walking through the school exit");
                press(GLFW_KEY_ESCAPE);
            }
        } else if (schoolVisits == 2) {
            walking = false;
            if (phaseFrames == 1) {
                check(state.room.escaped(), "F1 preserves completed school state");
                check(state.camera.movement == glm::vec3(0) && state.camera.focusTime == 0,
                      "school handoff cleared movement and camera focus");
            }
            if (phaseFrames == 6) {
                check(militaryVisits == 1, "completed school revisit does not immediately transition again");
                press(GLFW_KEY_F2);
            }
        }
    } else if (phase == Phase::military) {
        auto& state = sceneFor<MilitaryRoom>(testWindow);
        if (militaryVisits == 1) {
            if (phaseFrames == 1) {
                check(schoolVisits == 1, "walking out of school reaches the military room without F2");
                check(glm::distance(state.player.eyePosition(), MilitaryRoom::spawnEye) < .001f,
                      "school exit arrives at the barracks spawn");
                check(glm::dot(state.player.viewDirection(), Player{MilitaryRoom::spawnEye, MilitaryRoom::spawnYaw}.viewDirection()) > .999f,
                      "arrival faces the intended barracks direction");
                check(!state.pause->isPaused() && state.initialized, "arrival uses initialized military input and pause state");
            }
            if (phaseFrames == 6) {
                check(glm::distance(state.player.eyePosition(), MilitaryRoom::spawnEye) > .05f,
                      "held movement continues in the military room");
                press(GLFW_KEY_ESCAPE);
                stoppedMilitary = state.player.eyePosition();
            }
            if (phaseFrames == 10) {
                check(state.pause->isPaused() && state.player.eyePosition() == stoppedMilitary,
                      "shared pause still freezes the destination room");
                walking = false;
                press(GLFW_KEY_ESCAPE);
            }
            if (phaseFrames == 12) {
                school::Renderer capture;
                check(capture.saveFrame((output / "military-arrival.ppm").string(), 1280, 800),
                      "capture the military room after automatic arrival");
                lastMilitary = state.player.eyePosition();
                press(GLFW_KEY_F1);
            }
        } else if (militaryVisits == 2) {
            check(glm::distance(state.player.eyePosition(), lastMilitary) < .001f,
                  "manual F2 revisits the existing military position");
            glfwSetWindowShouldClose(testWindow, GLFW_TRUE);
        }
    }
}

int main(int argc, char** argv) {
    output = argc > 1 ? argv[1] : "build/school-transition-tests";
    std::filesystem::create_directories(output);
    if (!glfwInit()) return 2;
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    testWindow = glfwCreateWindow(1280, 800, "School transition checks", nullptr, nullptr);
    if (!testWindow) return 3;
    glfwMakeContextCurrent(testWindow);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) return 4;
    while (glGetError() != GL_NO_ERROR) {}
    glfwSwapInterval(0);
    check(runGame(testWindow, Map::School) == 0, "actual team game loop exits successfully");
    check(schoolVisits == 2 && militaryVisits == 2, "automatic exit and both manual revisits complete");
    check(glfwGetWindowUserPointer(testWindow) == nullptr, "destination loop clears its input context");
    check(glGetError() == GL_NO_ERROR, "team transition renders without OpenGL errors");
    glfwSetWindowShouldClose(testWindow, GLFW_FALSE);
    frames = phaseFrames = 0;
    walking = false;
    standalone = true;
    {
        school::PreviewState preview;
        check(school::runPreview(testWindow, preview) == 0 && phaseFrames == 35,
              "standalone completion does not return into an unavailable destination");
    }
    check(glGetError() == GL_NO_ERROR, "standalone completion renders without OpenGL errors");
    glfwSetWindowShouldClose(testWindow, GLFW_FALSE);
    frames = phaseFrames = 0;standalone=false;stairShortcut=true;walking=false;
    check(runGame(testWindow, Map::School)==0,"F9 shortcut callback flow completes");
    check(glGetError()==GL_NO_ERROR,"F9 stair entry renders without OpenGL errors");
    entranceTest = true;
    for (bool remote : {false, true}) {
        glfwSetWindowShouldClose(testWindow, GLFW_FALSE);
        frames = phaseFrames = entranceFinishedFrame = 0;
        remoteInputTest = remote;
        glfwSetInputMode(testWindow, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        school::PreviewState preview;
        school::PreviewNavigation navigation;
        navigation.remotePlay = remote;
        navigation.drawEntrance = [](int, int, float progress) {
            if (progress < 1.f) return false;
            entranceFinishedFrame = phaseFrames;
            return true;
        };
        check(school::runPreview(testWindow, preview, {}, &navigation) == 0,
              "school entrance loop exits after the focus interruption");
    }
    glfwSetWindowShouldClose(testWindow, GLFW_FALSE);
    entranceTest = false;
    remoteOfficeTest = true;
    frames = phaseFrames = 0;
    check(runGame(testWindow, Map::Office, false, true) == 0, "remote office callback flow completes");
    check(glGetError() == GL_NO_ERROR, "remote input checks render without OpenGL errors");
    if (GLFWmonitor* monitor = glfwGetPrimaryMonitor()) {
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);
        if (mode) {
            fitDisplayTest = true;
            glfwSetWindowSize(testWindow, 640, 400);
            frames += 60;
            check(!fitGameWindow(testWindow), "decorated remote window retains the chosen window size");
            glfwSetWindowAttrib(testWindow, GLFW_DECORATED, GLFW_FALSE);
            check(fitGameWindow(testWindow), "borderless game window follows the primary monitor");
            int monitorX, monitorY, x, y, width, height;
            glfwGetMonitorPos(monitor, &monitorX, &monitorY);
            glfwGetWindowPos(testWindow, &x, &y);
            glfwGetWindowSize(testWindow, &width, &height);
            check(!glfwGetWindowMonitor(testWindow) && x == monitorX && y == monitorY &&
                  width == mode->width && height == mode->height,
                  "window fills the primary monitor without switching to exclusive fullscreen");
        }
    }
    glfwDestroyWindow(testWindow);
    glfwTerminate();
    std::cout << checks << " checks, " << failures << " failures\n";
    return failures ? 1 : 0;
}
