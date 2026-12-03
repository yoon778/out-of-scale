// Exercise the actual map loops using fixed input in a hidden window.
// Puzzle setup uses arrival/aim fixtures and the rooms' public interactions.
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
void testSwap(GLFWwindow*);

#define glfwPollEvents testPoll
#define glfwGetTime testTime
#define glfwGetKey testKey
#define glfwGetWindowAttrib testAttrib
#define glfwGetPrimaryMonitor testPrimaryMonitor
#define glfwSetWindowTitle testTitle
#define glfwSwapBuffers testSwap
#define main teamMain
#include "../main.cpp"
#undef main
#include "../rooms/school/SchoolPreview.cpp"
#include "../src/core/Player.cpp"
#undef glfwPollEvents
#undef glfwGetTime
#undef glfwGetKey
#undef glfwGetWindowAttrib
#undef glfwGetPrimaryMonitor
#undef glfwSetWindowTitle
#undef glfwSwapBuffers

namespace {
GLFWwindow* testWindow = nullptr;
int frames = 0, phaseFrames = 0, schoolVisits = 0, militaryVisits = 0;
int checks = 0, failures = 0;
bool walking = false, standalone = false, stairShortcut = false;
bool entranceTest = false;
bool fitDisplayTest = false;
bool remoteInputTest = false, remoteOfficeTest = false;
int entranceFinishedFrame = 0;
bool militaryTransfer = false, summitShortcut = false, summitEscaped = false, creditsCaptured = false;
int escapeFrame = 0;
std::string capturePending;
enum class Phase { none, school, military, office, home } phase = Phase::none;
glm::vec3 stoppedSchool{}, stoppedMilitary{}, lastMilitary{};
int officeFirst = -1, officeHalfway = -1, officeRevealed = -1;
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
    camera.feet = {23.55f, .6f, -20.12f};
    camera.face({23.55f, 2.25f, -22.4f});
    camera.resetMotion();
}

void prepareShadowBridge(MilitaryRoom& room) {
    auto aim = [&](glm::vec3 eye, glm::vec3 target) {
        room.interact(eye, glm::normalize(target - eye));
    };
    auto settle = [&] {
        for (int i = 0; i < 120; ++i) room.update(1.f / 60, MilitaryRoom::spawnEye);
    };
    aim({8.9f,1.65f,-4.05f}, {8.9f,.04f,-4.05f}); // plate across both pads
    aim({11.1f,1.65f,-3.05f}, {11.1f,.20f,-6.55f});
    settle();
    auto putAway = [&](glm::vec3 pickEye, glm::vec3 item, float lockerX, float shelfY) {
        aim(pickEye, item);
        aim({lockerX,shelfY+.04f,-1.45f}, {lockerX,shelfY,-1.075f});
        settle();
    };
    putAway(MilitaryRoom::spawnEye, {4.8f,.725f,-5.95f}, 11.625f, 2.0862f);
    putAway({2.8f,1.65f,-4.4f}, {7.3f,.28f,-4.45f}, 11.90f, 2.451f);
    putAway({15.55f,.6f,-5.94f}, {15.55f,.4912f,-8.94f}, 12.16f, .456f);
    check(room.exitState() == MilitaryRoom::ExitState::Open, "returning the three items enables the TV");
    aim({13.4f,1.65f,-5.2f}, {14.7f,.54f,-5.2f});
    aim({8.5f,1.65f,-5.2f}, {14.f,1.6f,-5.2f});
    settle();
    auto clearing = room.resolveMovement({11.7f,1.65f,-5.2f}, {11.9f,1.65f,-5.2f}, {1,0,0});
    check(room.exitState() == MilitaryRoom::ExitState::OutpostReached, "walking into the TV enters the clearing");
    aim(clearing, {159.673f,33.334f,136.524f});
    aim({10.5f,1.65f,4.f}, {10.5f,2.65f,1.f});
    check(room.exitState() == MilitaryRoom::ExitState::BridgeReady, "placing the moon creates a crossing");
    const glm::vec3 besideShadow{8.8f,1.65f,10.f};
    const auto falling = room.resolveMovement(besideShadow, besideShadow - glm::vec3{0,.05f,0});
    check(falling.y < besideShadow.y && room.exitState() == MilitaryRoom::ExitState::BridgeReady,
          "falling beside the shadow leaves the military exit pending");
    const glm::vec3 atClosedDoor{10.5f,1.65f,15.0f};
    const auto blocked = room.resolveMovement(atClosedDoor, {10.5f,1.65f,15.52f});
    check(blocked.z == atClosedDoor.z && room.exitState() == MilitaryRoom::ExitState::BridgeReady,
          "the closed discharge door blocks entry before a grounded landing on the far bank");
}

void walkToOffice() {
    static int officeFrame = 0;
    static bool crossedMidpoint = false;
    static bool walkedAcrossBank = false;
    static glm::vec3 savedOffice{};
    if (frames == 1 && phase == Phase::military) {
        auto& state = sceneFor<MilitaryRoom>(testWindow);
        prepareShadowBridge(state.room);
        state.player = Player{{10.5f,1.65f,7.45f}, glm::radians(180.f)};
        walking = true;
        press(GLFW_KEY_ESCAPE);
        return;
    }
    if (officeFrame == 0 && phase == Phase::military) {
        const auto& state = sceneFor<MilitaryRoom>(testWindow);
        if (frames == 5) {
            check(state.pause->isPaused() && std::abs(state.player.eyePosition().z - 7.45f) < .001f,
                  "the military route stays paused until resumed");
            press(GLFW_KEY_ESCAPE);
        }
        if (state.player.eyePosition().z > 10.f && state.player.eyePosition().z < 11.f)
            crossedMidpoint = state.player.isGrounded();
        if(state.player.eyePosition().z>14.91f && state.player.eyePosition().z<14.98f) {
            school::Renderer capture;
            check(capture.saveFrame((output/"discharge-door.ppm").string(),1280,800),"capture the opening gate");
        }
        if (state.player.eyePosition().z > 14.4f && state.player.isGrounded())
            walkedAcrossBank = true;
        if (state.room.exitState() == MilitaryRoom::ExitState::Escaped) {
            check(false, "walking through the open discharge door must switch to Office");
            glfwSetWindowShouldClose(testWindow, GLFW_TRUE);
        }
        return;
    }
    if (phase == Phase::office) {
        auto& state = sceneFor<OfficeRoom>(testWindow);
        ++officeFrame;
        if (officeFrame == 1) {
            walking = false;
            check(crossedMidpoint, "the player walks on the projected shadow across the trench");
            check(walkedAcrossBank, "the player reaches the far bank and walks up to the door before transfer");
            check(state.room.phase() == OfficeRoom::Phase::Day &&
                  state.room.arriving && glm::distance(state.player.eyePosition(), passage::walkway) < .09f,
                  "discharge gate leads onto the office walkway");
            check(!state.pause->isPaused(), "the destination accepts normal movement");
            check(state.player.walkingVelocity().z < -3.9f,"discharge gate preserves walking momentum");
            walking = true;
        }
        if (officeFrame == 6) {
            check(state.player.eyePosition().z < passage::walkway.z-.05f, "the office player can move");
        }
        if (officeFrame == 30) {
            school::Renderer capture;
            check(capture.saveFrame((output/"office-walkway.ppm").string(),1280,800),"capture the covered walkway");
        }
        if (officeFrame == 100) {
            walking=false;
            check(!state.room.arriving && state.player.eyePosition().z<OfficeRoom::spawnEye.z,
                  "a continuous walk reaches the office through the entry");

            savedOffice = state.player.eyePosition();
            check(officeFirst < 250 && officeHalfway < 250 && officeRevealed >= 0, "the walkway is visible immediately without white frames");
            press(GLFW_KEY_F2);
        }
        if (officeFrame == 101) {
            check(glm::distance(state.player.eyePosition(), savedOffice) < .001f,
                  "manual F3 retains the existing office position");
            glfwSetWindowShouldClose(testWindow, GLFW_TRUE);
        }
    } else if (phase == Phase::military && phaseFrames == 5) {
        const auto& state = sceneFor<MilitaryRoom>(testWindow);
        check(state.room.exitState() == MilitaryRoom::ExitState::Open &&
              glm::distance(state.player.eyePosition(), MilitaryRoom::spawnEye) < .001f,
              "F2 keeps the solved barracks playable without repeating the handoff");
        press(GLFW_KEY_F3);
    }
}
}

double testTime() { return frames / 60.0; }
void testSwap(GLFWwindow* window) {
    const auto brightness = [] {
        GLubyte pixel[4]{};
        glReadPixels(80, 60, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
        return (int(pixel[0]) + pixel[1] + pixel[2]) / 3;
    };
    if (!capturePending.empty()) {
        school::Renderer capture;
        check(capture.saveFrame((output / capturePending).string(), 1280, 800), "capture the requested frame");
        capturePending.clear();
    }
    if (militaryTransfer && phase == Phase::office) {
        if (phaseFrames == 1) officeFirst = brightness();
        if (phaseFrames == 28) officeHalfway = brightness();
        if (phaseFrames == 58) officeRevealed = brightness();
    } else if (stairShortcut && phase == Phase::office && phaseFrames == 1) {
        check(brightness() < 250, "F9 enters the office stairs without an arrival fade");
    } else if (!standalone && !stairShortcut && !militaryTransfer &&
               phase == Phase::military && phaseFrames == 1) {
        if (militaryVisits == 1)
            check(brightness() < 250, "school exit keeps the barracks visible");
        else
            check(brightness() < 250, "shortcut to the barracks bypasses the white arrival");
    }
    glfwSwapBuffers(window);
}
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
    } else if (value.find("| Home") != std::string::npos) {
        if (phase != Phase::home) phaseFrames = 0;
        phase = Phase::home;
    } else if (militaryTransfer && phase == Phase::office && value.find("| TV on |") != std::string::npos) {
        phase = Phase::military;
        phaseFrames = 0;
    }
}
void testPoll() {
    ++frames;
    ++phaseFrames;
    if (frames > (summitShortcut ? 2400 : 320)) {
        check(false, "game loop reaches the expected room without timing out");
        glfwSetWindowShouldClose(testWindow, GLFW_TRUE);
        return;
    }
    if (militaryTransfer) {
        walkToOffice();
        return;
    }
    if (summitShortcut) {
        if (frames == 1) press(GLFW_KEY_F5);
        if (frames < 2) return;
        if (phase != Phase::home) {
            check(false, "F5 routes school to the home summit");
            glfwSetWindowShouldClose(testWindow, GLFW_TRUE);
            return;
        }
        auto& state = sceneFor<HomeRoom>(testWindow);
        const glm::vec3 eye = state.player.eyePosition();
        if (phaseFrames == 2) {
            check(std::abs(eye.y - (home_finale::exitHeight + HomeRoom::spawnEye.y)) < .01f &&
                  std::abs(eye.x - home_finale::hallCenterX) < .01f && state.player.isGrounded(),
                  "F5 stands on the 15 m exit landing");
            const glm::vec3 view = state.player.viewDirection();
            check(view.z / std::hypot(view.x, view.z) > .999f, "F5 faces the final exit door");
            check(state.room.exitState() == HomeRoom::ExitState::Explore && !state.pause->isPaused(),
                  "F5 leaves the exit closed and accepts input");
        }
        if (phaseFrames == 5) press(GLFW_KEY_ESCAPE);
        if (phaseFrames == 6) {
            check(state.pause->isPaused(), "Esc opens the pause menu in the home summit");
            capturePending = "pause-menu.ppm";
        }
        if (phaseFrames == 7) {
            press(GLFW_KEY_DOWN);  // 이어하기 -> 조작법
            press(GLFW_KEY_ENTER);
            capturePending = "pause-controls.ppm";
        }
        if (phaseFrames == 8) {
            press(GLFW_KEY_ESCAPE);  // controls page back to the menu
            check(state.pause->isPaused(), "Esc on the controls page returns to the pause menu");
        }
        if (phaseFrames == 9) {
            press(GLFW_KEY_ENTER);  // 조작법 stays selected after leaving its page
            check(state.pause->isPaused(), "Enter on 조작법 reopens the controls page");
            press(GLFW_KEY_ESCAPE);
            press(GLFW_KEY_UP);
            press(GLFW_KEY_ENTER);
            check(!state.pause->isPaused(), "selecting 이어하기 resumes the game");
        }
        if (phaseFrames == 10) {
            school::Renderer capture;
            check(capture.saveFrame((output / "home-summit-arrival.ppm").string(), 1280, 800),
                  "capture the F5 arrival view");
            press(GLFW_KEY_E);
        }
        if (phaseFrames == 11)
            check(state.room.exitState() == HomeRoom::ExitState::ExitOpen, "E opens the exit right after F5");
        if (phaseFrames == 70) walking = true;
        if (state.room.exitState() == HomeRoom::ExitState::Escaped) {
            if (!summitEscaped) {
                summitEscaped = true;
                escapeFrame = frames;
            }
            walking = false;
            // Two seconds after escape the title of the credits is already on screen.
            if (frames == escapeFrame + 120) {
                check(state.room.creditsProgress() > 0.0f && state.room.endingFade() >= 1.0f,
                      "credits start at once and the view is dark within two seconds of escape");
                capturePending = "credits-start.ppm";
            }
            if (state.room.creditsProgress() >= .4f && !creditsCaptured) {
                creditsCaptured = true;
                capturePending = "credits.ppm";
            } else if (creditsCaptured && capturePending.empty()) {
                glfwSetWindowShouldClose(testWindow, GLFW_TRUE);
            }
        }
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
            if (phaseFrames == 17 && !standalone) {
                school::Renderer capture;
                check(capture.saveFrame((output/"school-doorway.ppm").string(),1280,800),"capture the school doorway");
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
                check(state.player.walkingVelocity().x > 3.9f,"school exit turns velocity with the doorway");
                check(glm::distance(state.player.eyePosition(), MilitaryRoom::spawnEye) < .001f,
                      "school exit arrives at the barracks spawn");
                check(glm::dot(state.player.viewDirection(), glm::vec3(1,0,0)) > .999f,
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
    glfwSetWindowShouldClose(testWindow, GLFW_FALSE);
    frames = phaseFrames = 0;
    stairShortcut = walking = false;
    militaryTransfer = true;
    check(runGame(testWindow, Map::Military) == 0, "military-to-office route exits cleanly");
    check(glGetError() == GL_NO_ERROR, "military-to-office route renders without OpenGL errors");
    glfwSetWindowShouldClose(testWindow, GLFW_FALSE);
    frames = phaseFrames = 0;
    militaryTransfer = walking = false;
    phase = Phase::none;
    summitShortcut = true;
    check(runGame(testWindow, Map::School) == 0, "F5 summit shortcut flow completes");
    check(summitEscaped, "walking through the opened exit after F5 escapes home");
    check(creditsCaptured, "credits keep rolling after the escape");
    check(glGetError() == GL_NO_ERROR, "F5 summit entry renders without OpenGL errors");
    summitShortcut = false;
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
