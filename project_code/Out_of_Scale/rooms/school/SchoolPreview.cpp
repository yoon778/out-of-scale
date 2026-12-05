#include "SchoolPreview.h"
#include "../shared/FirstPerson.h"
#include "../shared/DemoKeys.h"
#include "../shared/InteractionHud.h"
#include "SchoolRenderer.h"
#include "../shared/TitleEntranceAudio.h"
#include <GL/glfw3.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>

namespace {
struct Application {
    school::SchoolRoom& room;
    school::Camera& camera;
    school::PreviewNavigation* navigation;
    const school::PreviewPause* sharedPause;
    bool paused = false, jump = false, sample = false;
    bool dragging = false;
    double mouseX = 0, mouseY = 0, mouseResumeAt = 0;
    bool remotePlay() const { return navigation && navigation->remotePlay; }
};
Application& app(GLFWwindow* window) {
    return *static_cast<Application*>(glfwGetWindowUserPointer(window));
}
void pause(GLFWwindow* window, bool paused) {
    auto& state = app(window);
    state.paused = paused;
    if (paused) {
        state.room.stopAdjustingProjector();
        state.room.stopAdjustingMirror();
        state.camera.movement = {};
        state.camera.focusTime = 0;
    }
    state.sample = false;
    state.dragging = false;
    state.jump = false;
    state.mouseResumeAt = glfwGetTime() + 0.12;
    glfwSetInputMode(window, GLFW_CURSOR, paused || state.remotePlay() ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
    glfwGetCursorPos(window, &state.mouseX, &state.mouseY);
}
void syncPause(GLFWwindow* window, const school::PreviewPause& sharedPause) {
    const bool paused = sharedPause.isPaused(sharedPause.context);
    if (app(window).paused != paused)
        pause(window, paused);
}
void drawPauseMenu(school::Renderer& r, int width, int height) {
    const float scale = std::min(width / 1280.f, height / 800.f);
    const float x = width / 2.f - 230 * scale, y = height / 2.f - 108 * scale;
    r.overlay(width, height);
    r.panel(x, y, 460 * scale, 216 * scale, {.10f, .19f, .15f});
    r.text(L"잠시 쉬는 시간", x + 38 * scale, y + 20 * scale, 44 * scale);
    r.text(L"Esc   계속하기", x + 38 * scale, y + 82 * scale, 31 * scale);
    r.text(L"R      학교 처음부터", x + 38 * scale, y + 125 * scale, 31 * scale);
    r.text(L"Q      종료", x + 38 * scale, y + 168 * scale, 31 * scale);
}
void drawSchoolControls(school::Renderer& r, int width, int height, bool remotePlay = false) {
    interactionHud::controls(r,width,height,remotePlay,interactionHud::Area::School);
}
void settle(Application& state, float seconds = 1.5f) {
    for (int i = 0; i < static_cast<int>(std::ceil(seconds * 120)); ++i)
        state.room.update(state.camera, {}, 1.0f / 120);
}
void materializeCapture(Application& state, float recognition, float formation) {
    settle(state, recognition + .01f);
    if (!state.room.materialize(state.camera))
        throw std::runtime_error("Capture could not confirm materialization with E");
    settle(state, formation);
}
void stageMirrorCapture(Application& state, const std::string& stage) {
    state.camera.feet = {-4.83f, 0.f, 3.80f};
    state.camera.face(state.room.notebookCenter());
    if (!state.room.toggleNotebook(state.camera))
        throw std::runtime_error("Capture could not pick up the notebook");
    const auto stand = school::SchoolRoom::notebookRest;
    state.camera.face(stand);
    if (stage == "notebook-at-stand")
        return;
    state.room.toggleNotebook(state.camera);
    state.camera.feet = {-5.64f, 0.f, 2.61f};
    const auto mirror = school::SchoolRoom::mirrorCenter;
    state.camera.face(school::SchoolRoom::mirrorAim);
    if (stage == "mirror-unaligned")
        return;
    if (!state.room.toggleMirror(state.camera))
        throw std::runtime_error("Capture could not adjust the mirror");
    auto horizontal = [](glm::vec3 v) { return glm::normalize(glm::vec2(v.x, v.z)); };
    const auto bisector = horizontal(state.camera.eye() - mirror) + horizontal(state.room.notebookCenter() - mirror);
    const auto normal = state.room.mirrorNormal();
    const float turn = std::atan2(bisector.x, bisector.y) - std::atan2(normal.x, normal.z);
    state.room.rotateMirror(stage == "mirror-rotating" ? turn * .76f : turn);
    if (stage == "mirror-rotating")
        return;
    state.room.toggleMirror(state.camera);
    state.camera.face(school::Renderer::reflectPoint(
        state.room.notebookCenter(), mirror, state.room.mirrorNormal()));
}
void changeBoards(Application& state, bool solve, int uniformStop = -1) {
    std::vector<int> presses;
    for (int index = 0; index < 4; ++index) {
        const int target = uniformStop < 0 ? school::SchoolRoom::boardGoal[index] : uniformStop;
        const int steps = (target - school::SchoolRoom::boardStart[index] +
                          school::SchoolRoom::boardStopCount) % school::SchoolRoom::boardStopCount;
        for (int step = 0; step < steps; ++step)
            presses.push_back(index);
    }
    const size_t count = solve ? presses.size() : 1;
    for (size_t i = 0; i < count; ++i) {
        int index = presses[i];
        state.camera.feet = {school::SchoolRoom::boardX[index], 0, -2.18f};
        state.camera.resetMotion();
        state.camera.face(state.room.boardHandle(index) + glm::vec3(0, .55f, 0));
        if (!state.room.moveBoard(state.camera))
            throw std::runtime_error("Capture could not move the chalkboard");
        for (int frame = 0; frame < 36; ++frame)
            state.room.update(state.camera, {}, 1.f / 120);
    }
    if (solve && uniformStop < 0 && !state.room.boardsReady())
        throw std::runtime_error("Capture did not align the chalkboards");
}
void turnProjectorTowardsPaper(school::SchoolRoom& room, float fraction) {
    const auto start = glm::normalize(school::SchoolRoom::projectorStartAim - school::SchoolRoom::projectorOrigin);
    const auto target = glm::normalize(school::SchoolRoom::projectorPaper - school::SchoolRoom::projectorOrigin);
    room.rotateProjector((std::atan2(target.x, -target.z) - std::atan2(start.x, -start.z)) * fraction,
                         (std::asin(target.y) - std::asin(start.y)) * fraction);
}
void aimProjector(Application& state, float fraction = 1) {
    changeBoards(state, true);
    state.camera.feet = {4.8f, 0, 6.4f};
    state.camera.face(school::SchoolRoom::projectorOrigin);
    if (!state.room.toggleProjector(state.camera))
        throw std::runtime_error("Capture could not operate the projector");
    turnProjectorTowardsPaper(state.room, fraction);
    state.room.toggleProjector(state.camera);
    state.camera.face({0.0f, 1.9f, -4.0f});
    state.room.update(state.camera, {}, 1.0f / 120);
}
// Demo shortcuts: number keys restart the school at a puzzle with the earlier ones solved.
// 1 projector, 2 notebook and mirror, 3 stair viewpoint, 4 corridor key, 5 cupboard door, 6 stairwell grating.
void stageDemo(Application& state, int point) {
    state.room.reset();
    state.camera = school::Camera();
    state.jump = false;
    if (point == 2) {
        state.camera.feet = {-4.83f, 0.f, 3.80f};
        state.camera.face(state.room.notebookCenter());
    } else if (point >= 3) {
        aimProjector(state);
        state.camera.feet = school::SchoolRoom::alignmentEye - glm::vec3(0, 1.65f, 0);
        if (point == 3) {
            // A step behind the viewpoint, so walking forward lines the picture up.
            state.camera.feet.z += 1.2f;
            state.camera.face(school::SchoolRoom::alignmentFocus);
        } else {
            state.camera.face(school::SchoolRoom::alignmentFocus);
            materializeCapture(state, school::SchoolRoom::recognitionDuration, school::SchoolRoom::formationDuration + .05f);
            if (point == 4) {
                state.camera.feet = {8.78f, 1.8f, -10.65f};
                state.camera.face(school::SchoolCorridor::classroomKeySpot);
            } else {
                state.camera.feet = {17.0f, 1.8f, -10.9f};
                state.camera.face(school::SchoolCorridor::hinge + glm::vec3(-.8f, 1.2f, 0));
                if (point == 6) {
                    state.room.toggleCupboard(state.camera);
                    settle(state, 2.f);
                    state.camera.feet = school::SchoolCorridor::illusionEye - glm::vec3(0, 1.65f, 0);
                    state.camera.resetMotion();
                    state.camera.face(school::SchoolCorridor::illusionFocus);
                    materializeCapture(state, school::SchoolCorridor::recognitionDuration, school::SchoolCorridor::formationDuration +
                                      school::SchoolCorridor::openingDuration + .05f);
                    state.camera.feet = school::SchoolCorridor::bridgeEye - glm::vec3(1.2f, 1.65f, 0);
                    state.camera.face(school::SchoolCorridor::bridgeFocus);
                }
            }
        }
    }
    state.camera.resetMotion();
}

void stageCapture(Application& state, const std::string& stage) {
    if (stage.rfind("focus-", 0) == 0) {
        const bool mirror = stage.find("mirror") != std::string::npos;
        if (mirror) {
            state.camera.feet = {-4.83f, 0.f, 2.50f};
            state.camera.face(school::SchoolRoom::mirrorCenter + glm::vec3(.35f, -.5f, 0));
            if (!state.room.toggleMirror(state.camera))
                throw std::runtime_error("Capture could not start mirror focus");
            state.camera.focusOn(school::SchoolRoom::mirrorAim);
        } else {
            state.camera.face(school::SchoolRoom::projectorOrigin);
            if (!state.room.toggleProjector(state.camera))
                throw std::runtime_error("Capture could not start projector focus");
            state.camera.focusOn({0, 1.9f, -4.f});
        }
        const int frames = stage.ends_with("end") ? 26 : stage.ends_with("middle") ? 12 : 0;
        for (int i = 0; i < frames; ++i)
            state.room.update(state.camera, {}, 1.f / 120);
        return;
    }
    if (stage.rfind("corridor-", 0) == 0) {
        aimProjector(state);
        state.camera.feet = school::SchoolRoom::alignmentEye - glm::vec3(0, 1.65f, 0);
        state.camera.face(school::SchoolRoom::alignmentFocus);
        materializeCapture(state, school::SchoolRoom::recognitionDuration, school::SchoolRoom::formationDuration + .05f);
        if (stage == "corridor-connection") {
            state.camera.feet = {2.9f, 1.8f, -6.1f};
            state.camera.face({3.1f, 3.4f, -9.8f});
        } else if (stage == "corridor-class-sign") {
            state.camera.feet = {4.8f, 1.8f, -9.15f};
            state.camera.face({6.25f, 3.70f, -11.48f});
        } else if (stage == "corridor-window-a") {
            state.camera.feet = {9.8f, 1.8f, -12.55f};
            state.camera.face({10.0f, 2.5f, -9.5f});
        } else if (stage == "corridor-window-a-side" || stage == "corridor-window-a-high") {
            state.camera.feet = {8.1f, stage == "corridor-window-a-high" ? 2.55f : 1.8f, -12.05f};
            state.camera.face({11.8f, 3.4f, -9.4f});
        } else if (stage == "corridor-window-b") {
            state.camera.feet = {16.5f, 1.8f, -12.4f};
            state.camera.face({18.1f, 2.8f, -10.85f});
        } else if (stage == "corridor-cupboard-context") {
            state.camera.feet = {15.7f, 1.8f, -9.4f};
            state.camera.face({18.65f, 2.95f, -11.48f});
        } else if (stage == "corridor-door-closed") {
            state.camera.feet = {18.7f, 1.8f, -10.1f};
            state.camera.face(school::SchoolCorridor::hinge + glm::vec3(-.8f, 1.2f, 0));
        } else if (stage == "corridor-false-close") {
            state.camera.feet = {9.0f, 1.8f, -10.65f};
            state.camera.face({9.55f, 3.25f, -9.9f});
        } else if (stage == "corridor-class-key" || stage == "corridor-class-exit" ||
                   stage == "corridor-class-unlocked" || stage.rfind("corridor-key-", 0) == 0) {
            const bool unlocking = stage == "corridor-class-unlocked" || stage.rfind("corridor-key-unlock-", 0) == 0;
            state.camera.feet = {8.78f, 1.8f, -10.65f};
            state.camera.face(school::SchoolCorridor::classroomKeySpot);
            if (stage != "corridor-class-key") {
                if (stage != "corridor-class-exit" && !state.room.interactCorridor(state.camera))
                    throw std::runtime_error("Capture could not find the classroom key");
                state.camera.feet = {11.60f, 1.8f, -13.0f};
                state.camera.face(school::SchoolCorridor::classroomLock);
                if (stage == "corridor-key-held") {
                    state.camera.feet = {9.8f, 1.8f, -11.86f};
                    state.camera.face({9.8f, 3.45f, -10.f});
                } else if (stage == "corridor-key-far-pickup" || stage == "corridor-key-floor-preview" ||
                           stage == "corridor-key-foot-preview") {
                    state.camera.feet = {11.5f, 1.8f, -15.4f};
                    state.camera.face({11.5f, 3.45f, -16.6f});
                    if (!state.room.interactCorridor(state.camera))
                        throw std::runtime_error("Capture could not release the key for distant pickup");
                    state.camera.resetMotion();
                    settle(state, 1.f);
                    state.camera.feet = {11.5f, 1.8f, -12.9f};
                    state.camera.face(state.room.classroomKeyCenter());
                    if (stage != "corridor-key-far-pickup") {
                        if (!state.room.interactCorridor(state.camera))
                            throw std::runtime_error("Capture could not pick up the key from a distance");
                        state.camera.pitch = glm::radians(stage == "corridor-key-foot-preview" ? -85.f : -75.f);
                    }
                } else if (stage == "corridor-key-fit" || unlocking ||
                           stage == "corridor-key-small" || stage.rfind("corridor-key-drop", 0) == 0 ||
                           stage == "corridor-key-falling" || stage == "corridor-key-enlarged") {
                    state.camera.feet = {12.05f, 1.8f, -12.28f};
                    state.camera.face(school::SchoolCorridor::classroomLock);
                    if (stage == "corridor-key-enlarged") {
                        state.camera.feet = {11.5f, 1.8f, -12.5f};
                        state.camera.face({11.5f, 3.45f, -16.6f});
                    }
                    state.camera.resetMotion();
                    if (stage != "corridor-key-drop-preview") {
                        if (!state.room.interactCorridor(state.camera))
                            throw std::runtime_error("Capture could not release the key");
                        settle(state, stage == "corridor-key-falling" ? .20f : 1.f);
                        if (stage == "corridor-key-small") {
                            state.camera.feet = {11.5f, 1.8f, -15.6f};
                            state.camera.face(state.room.classroomKeyCenter());
                            if (!state.room.interactCorridor(state.camera))
                                throw std::runtime_error("Capture could not recover the key for further shrinking");
                            state.camera.pitch = glm::radians(-85.f);
                            if (!state.room.interactCorridor(state.camera))
                                throw std::runtime_error("Capture could not release the undersized key");
                            state.camera.resetMotion();
                            settle(state, 1.f);
                        }
                        state.camera.face(state.room.classroomKeyCenter());
                        if (stage == "corridor-key-fit" || stage == "corridor-key-small" || unlocking) {
                            if (!state.room.interactCorridor(state.camera))
                                throw std::runtime_error("Capture could not recover the released key");
                            if (stage == "corridor-key-small")
                                state.camera.feet = {12.05f, 1.8f, -12.28f};
                            state.camera.face(school::SchoolCorridor::classroomLock);
                        }
                    }
                }
                state.camera.resetMotion();
                if (unlocking) {
                    if (!state.room.interactCorridor(state.camera))
                        throw std::runtime_error("Capture could not unlock the classroom rear door");
                    settle(state, stage == "corridor-key-unlock-insert" ? .08f :
                                  stage == "corridor-key-unlock-turn" ? .34f :
                                  stage == "corridor-key-unlock-release" ? .66f : 1.5f);
                }
            }
        } else if (stage.rfind("corridor-door-", 0) == 0 || stage.rfind("corridor-illusion-", 0) == 0 ||
                   stage.rfind("corridor-bridge-", 0) == 0 || stage.rfind("corridor-stairwell", 0) == 0) {
            state.camera.feet = {17.0f, 1.8f, -10.9f};
            state.camera.face(school::SchoolCorridor::hinge + glm::vec3(-.8f, 1.2f, 0));
            if (!state.room.toggleCupboard(state.camera))
                throw std::runtime_error("Capture cannot open cupboard");
            settle(state, stage == "corridor-door-half-open" ? .45f : 2.f);
            if (stage == "corridor-door-open" || stage == "corridor-door-half-open") {
                state.camera.feet = {17.0f, 1.8f, -9.9f};
                state.camera.face(school::SchoolCorridor::hinge + glm::vec3(-.3f, 1.2f, .6f));
            } else if (stage == "corridor-door-open-exterior") {
                state.camera.feet = {20.0f, 1.8f, -9.2f};
                state.camera.face(school::SchoolCorridor::hinge + glm::vec3(0, 1.2f, .6f));
            } else {
                state.camera.feet = school::SchoolCorridor::illusionEye - glm::vec3(0, 1.65f, 0);
                state.camera.resetMotion();
                if (stage == "corridor-illusion-wrong")
                    state.camera.feet.z += 1.1f;
                else if (stage == "corridor-illusion-partial")
                    state.camera.feet.z += .75f;
                else if (stage == "corridor-illusion-at-handle")
                    state.camera.feet = {18.6f, 1.8f, -10.9f};
                else if (stage == "corridor-illusion-return")
                    state.camera.feet += glm::vec3(.8f, 0, .3f);
                state.camera.face(school::SchoolCorridor::illusionFocus);
                if (stage == "corridor-illusion-aligned")
                    settle(state, school::SchoolCorridor::recognitionDuration + .01f);
                if (stage == "corridor-illusion-forming") {
                    materializeCapture(state, school::SchoolCorridor::recognitionDuration, school::SchoolCorridor::formationDuration * .5f);
                } else if (stage == "corridor-illusion-formed") {
                    materializeCapture(state, school::SchoolCorridor::recognitionDuration, 0);
                    const int frames = static_cast<int>(std::ceil((school::SchoolCorridor::formationDuration + .05f) * 120));
                    for (int frame = 0; frame < frames && state.room.corridorDoorFormation() < 1; ++frame)
                        state.room.update(state.camera, {}, 1.0f / 120);
                    if (state.room.corridorDoorFormation() < 1)
                        throw std::runtime_error("Capture could not form the sliding door");
                } else if (stage != "corridor-illusion-wrong" && stage != "corridor-illusion-partial" &&
                           stage != "corridor-illusion-aligned" && stage != "corridor-illusion-at-handle" &&
                           stage != "corridor-illusion-return") {
                    materializeCapture(state, school::SchoolCorridor::recognitionDuration, school::SchoolCorridor::formationDuration +
                                      school::SchoolCorridor::openingDuration + .05f);
                    if (!state.room.corridorDoorReady())
                        throw std::runtime_error("Capture could not wait for the sliding door to open");
                    if (stage == "corridor-illusion-through") {
                        state.camera.feet = {21.8f, 1.8f, -9.8f};
                        state.camera.face({18.8f, 3.1f, -10.4f});
                    } else if (stage.rfind("corridor-bridge-", 0) == 0 || stage.rfind("corridor-stairwell", 0) == 0) {
                        state.camera.feet = school::SchoolCorridor::bridgeEye - glm::vec3(0, 1.65f, 0);
                        state.camera.resetMotion();
                        if (stage == "corridor-bridge-wrong")
                            state.camera.feet.x -= 1.20f;
                        state.camera.face(school::SchoolCorridor::bridgeFocus);
                        if (stage == "corridor-bridge-aligned")
                            settle(state, school::SchoolCorridor::bridgeRecognitionDuration + .01f);
                        if (stage == "corridor-bridge-forming") {
                            materializeCapture(state, school::SchoolCorridor::bridgeRecognitionDuration, school::SchoolCorridor::formationDuration * .5f);
                            state.camera.feet.x -= .5f;
                            state.camera.face(school::SchoolCorridor::bridgeFocus);
                        }
                        if (stage == "corridor-bridge-complete" || stage.rfind("corridor-stairwell", 0) == 0) {
                            materializeCapture(state, school::SchoolCorridor::bridgeRecognitionDuration, school::SchoolCorridor::formationDuration + .05f);
                            if (!state.room.corridorBridgeReady())
                                throw std::runtime_error("Capture could not form the landing grating");
                        }
                        if (stage == "corridor-stairwell") {
                            state.camera.feet = {23.55f, 1.8f, -16.05f};
                            state.camera.face({23.55f, 1.65f, -20.1f});
                        } else if (stage.rfind("corridor-stairwell-return", 0) == 0) {
                            state.camera.feet = {23.55f, .6f, school::SchoolCorridor::exitZ};
                            state.room.update(state.camera, {}, 1.f / 120);
                            state.camera.feet = {stage.ends_with("left") ? 22.22f : 24.87f, 1.f, -18.5f};
                            state.camera.resetMotion();
                            state.camera.face({23.6f, 2.4f, -12.f});
                        }
                    } else if (stage == "corridor-illusion-complete") {
                        state.camera.feet = {17.2f, 1.8f, -9.9f};
                        state.camera.face(school::SchoolCorridor::illusionFocus);
                    }
                }
            }
        } else {
            state.camera.feet = {4.8f, 1.8f, -9.9f};
            state.camera.face({22.5f, 3.3f, -9.9f});
        }
    } else if (stage == "rear-cabinet-landing" || stage == "rear-cabinet-recovered") {
        state.camera.feet = {-4.f, stage == "rear-cabinet-landing" ? 1.5f : 0.f, 8.005f};
        state.camera.grounded = false;
        state.camera.verticalSpeed = -1.f;
        for (int frame = 0; frame < 120; ++frame)
            state.room.update(state.camera, {stage == "rear-cabinet-recovered" ? 1.f : 0.f, 0, false}, 1.f / 120);
        state.camera.face({-4.4f, .9f, 8.6f});
    } else if (stage == "notebook-blocked-wall" || stage == "notebook-blocked-rear") {
        state.camera.feet = {-5.4f, 0, 3.8f};
        state.camera.face(state.room.notebookCenter());
        if (!state.room.toggleNotebook(state.camera))
            throw std::runtime_error("Capture could not pick up the notebook near its stand");
        state.camera.feet = {-6.1f, 0, 8.75f};
        state.camera.yaw = glm::radians(stage == "notebook-blocked-wall" ? -90.f : -180.f);
        state.camera.pitch = 0;
        state.room.update(state.camera, {}, 1.f / 120);
    } else if (stage == "notebook-ceiling-aim" || stage == "notebook-ceiling-drop" ||
               stage == "notebook-ceiling-steep-aim" || stage == "notebook-ceiling-steep-release" ||
               stage == "notebook-ceiling-recovered") {
        state.camera.feet = {-4.83f, 0, 3.8f};
        state.camera.face(state.room.notebookCenter());
        if (!state.room.toggleNotebook(state.camera))
            throw std::runtime_error("Capture could not pick up the notebook for an upward release");
        state.camera.feet = {4.8f, 0, 2.4f};
        state.camera.yaw = 0;
        state.camera.pitch = .65f;
        if (stage == "notebook-ceiling-steep-aim" || stage == "notebook-ceiling-steep-release" ||
            stage == "notebook-ceiling-recovered") {
            state.camera.feet.x = 3.8f;
            state.camera.pitch = 1.45f;
            if (stage != "notebook-ceiling-steep-aim") {
                state.room.toggleNotebook(state.camera);
                settle(state, .25f);
            }
            if (stage == "notebook-ceiling-recovered") {
                state.camera.face({3.8f, 0, 1.1f});
                state.room.toggleNotebook(state.camera);
                settle(state);
                state.camera.face(state.room.notebookCenter());
            }
        }
        if (stage == "notebook-ceiling-drop") {
            state.room.toggleNotebook(state.camera);
            settle(state);
            state.camera.face(state.room.notebookCenter());
        }
    } else if (stage == "notebook-start") {
        state.camera.feet = {-4.83f, 0, 3.80f};
        state.camera.face(state.room.notebookCenter());
    } else if (stage == "notebook-on-desk") {
        state.camera.feet = {-4.83f, 0, 3.80f};
        state.camera.face(state.room.notebookCenter());
        if (!state.room.toggleNotebook(state.camera))
            throw std::runtime_error("Capture could not pick up the notebook for the desk");
        state.camera.feet = {3.10f, 0, 1.86f};
        state.camera.face({1.15f, .78f, .65f});
        state.room.toggleNotebook(state.camera);
        settle(state);
        state.camera.face(state.room.notebookCenter());
    } else if (stage.rfind("mirror-", 0) == 0 || stage == "notebook-at-stand") {
        stageMirrorCapture(state, stage);
        if (stage == "mirror-guide" && !state.room.inspectMirror(state.camera))
            throw std::runtime_error("Capture could not read the enlarged notebook in the mirror");
    } else if (stage == "boards-moving" || stage == "boards-aligned" || stage == "boards-low" || stage == "boards-high") {
        const int stop = stage == "boards-low" ? 0 : stage == "boards-high" ? school::SchoolRoom::boardStopCount - 1 : -1;
        changeBoards(state, stage != "boards-moving", stop);
        state.camera.feet = {-.8f, 0, -.95f};
        state.camera.face({-.85f, 2.1f, -4.60f});
    } else if (stage == "projector-first-turn") {
        state.camera.face(school::SchoolRoom::projectorOrigin);
        if (!state.room.toggleProjector(state.camera))
            throw std::runtime_error("Capture could not operate the initial projector");
        turnProjectorTowardsPaper(state.room, .5f);
        state.camera.face({0.0f, 1.9f, -4.0f});
    } else if (stage == "projector") {
        changeBoards(state, true);
        state.camera.feet = {4.8f, 0, 6.4f};
        state.camera.face(school::SchoolRoom::projectorOrigin);
        state.room.toggleProjector(state.camera);
        state.camera.face({0.0f, 1.9f, -4.0f});
    } else if (stage == "turning" || stage == "positioned") {
        aimProjector(state, stage == "turning" ? 0.5f : 1.0f);
        state.camera.feet = school::Camera().feet;
        state.camera.face({-0.6f, 1.7f, -3.0f});
    } else if (stage == "approximate-view" || stage == "approximate-complete") {
        aimProjector(state);
        state.camera.face(school::SchoolRoom::projectorOrigin);
        if (!state.room.toggleProjector(state.camera))
            throw std::runtime_error("Capture could not adjust the approximate projection");
        state.room.rotateProjector(glm::radians(2.f), glm::radians(1.f));
        state.room.toggleProjector(state.camera);
        state.camera.feet = {4.25f, 0, 2.8f};
        state.camera.face(school::SchoolRoom::alignmentFocus);
        state.room.update(state.camera, {}, 1.f / 120);
        if (!state.room.projectorAligned())
            throw std::runtime_error("Capture did not accept the approximate projection");
        if (stage == "approximate-complete") {
            materializeCapture(state, school::SchoolRoom::recognitionDuration, school::SchoolRoom::formationDuration + .05f);
            if (!state.room.stairsReady())
                throw std::runtime_error("Capture did not create stairs from the approximate view");
        }
    } else if (stage == "aligned" || stage == "complete" || stage == "overview" || stage == "recognizing" ||
               stage.rfind("forming-", 0) == 0) {
        aimProjector(state);
        state.camera.feet = school::SchoolRoom::alignmentEye - glm::vec3(0, 1.65f, 0);
        state.camera.face(school::SchoolRoom::alignmentFocus);
        if (stage == "aligned") {
            settle(state, school::SchoolRoom::recognitionDuration + .01f);
        } else if (stage == "recognizing") {
            settle(state, school::SchoolRoom::recognitionDuration * .5f);
        } else {
            const float formation = stage == "forming-start" ? .06f :
                                    stage == "forming-middle" ? school::SchoolRoom::formationDuration * .5f :
                                                               school::SchoolRoom::formationDuration + .05f;
            materializeCapture(state, school::SchoolRoom::recognitionDuration, formation);
        }
        if (stage == "overview") {
            state.camera.feet = {5.2f, 0, 7.5f};
            state.camera.face({-0.3f, 1.6f, -2.8f});
        }
    } else if (stage == "rear") {
        state.camera.feet = {-4.0f, 0, 3.4f};
        state.camera.face({1.0f, 1.8f, 8.4f});
    } else if (stage == "details") {
        state.camera.feet = {3.8f, 0, 4.5f};
        state.camera.face({6.0f, 1.7f, 4.7f});
    } else if (stage != "entrance") {
        state.camera.feet = school::Camera().feet;
        state.camera.face({-0.6f, 1.7f, -3.0f});
    }
}
} // namespace

int school::runPreview(GLFWwindow* window, PreviewState& preview, const std::string& captureFolder,
                       PreviewNavigation* navigation) {
    const auto* sharedPause = navigation ? navigation->pause : nullptr;
    Application state{preview.room, preview.camera, navigation, sharedPause};
    school::Renderer renderer;
    if (!renderer.initialize())
        return 2;
    if (navigation && navigation->demoStop > 0) {
        try {
            stageDemo(state, navigation->demoStop);
        } catch (const std::exception& error) {
            std::cerr << "Demo stop failed: " << error.what() << '\n';
        }
    }
    if (navigation && navigation->drawEntrance) {
        if (navigation->handleWindowShortcut) {
            glfwSetWindowUserPointer(window, &state);
            glfwSetKeyCallback(window, [](GLFWwindow* w, int key, int, int action, int) {
                if (action != GLFW_PRESS || !glfwGetWindowAttrib(w, GLFW_FOCUSED)) return;
                auto& navigation = *app(w).navigation;
                navigation.handleWindowShortcut(w, key, navigation.remotePlay);
            });
        }
        TitleEntranceAudio entranceAudio;
        double elapsed = 0.0;
        double previous = glfwGetTime();
        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();
            if (glfwWindowShouldClose(window)) break;
            if (navigation->restoreFullscreen) navigation->restoreFullscreen(window);
            int width, height;
            glfwGetFramebufferSize(window, &width, &height);
            if (width <= 0 || height <= 0) {
                entranceAudio.pause();
                glfwWaitEventsTimeout(0.05);
                previous = glfwGetTime();
                continue;
            }
            constexpr double entranceDuration = 3.1;
            const float progress = static_cast<float>(std::min(elapsed / entranceDuration, 1.0));
            const float remaining = 1.0f - glm::smoothstep(0.44f, 1.0f, progress);
            Camera entranceCamera = state.camera;
            const glm::vec3 direction = state.camera.direction();
            entranceCamera.feet -= 0.85f * remaining * glm::normalize(glm::vec3(direction.x, 0, direction.z));
            entranceCamera.pitch += 0.055f * remaining;
            state.room.draw(renderer, entranceCamera, width, height, false);
            const bool finished = navigation->drawEntrance(width, height, progress);
            if (!finished && glfwGetWindowAttrib(window, GLFW_FOCUSED))
                entranceAudio.follow(elapsed);
            else
                entranceAudio.pause();
            glfwSwapBuffers(window);
            if (finished) break;
            const double now = glfwGetTime();
            elapsed += std::min(now - previous, 0.10);
            previous = now;
        }
        if (glfwWindowShouldClose(window)) {
            if (navigation->handleWindowShortcut) {
                glfwSetKeyCallback(window, nullptr);
                glfwSetWindowUserPointer(window, nullptr);
            }
            return 0;
        }
    }
    glfwSetWindowUserPointer(window, &state);
    glfwSetCursorPosCallback(window, [](GLFWwindow* w, double x, double y) {
        auto& a = app(w);
        if (a.paused || !glfwGetWindowAttrib(w, GLFW_FOCUSED) || (a.remotePlay() && !a.dragging)) {
            a.sample = false;
            return;
        }
        if (a.sample && glfwGetTime() >= a.mouseResumeAt) {
            if (a.room.adjustingProjector())
                a.room.rotateProjector(float(x - a.mouseX) * 0.0014f, -float(y - a.mouseY) * 0.0014f);
            else if (a.room.adjustingMirror())
                a.room.rotateMirror(float(x - a.mouseX) * 0.003f);
            else {
                a.camera.focusTime = 0;
                a.camera.yaw += float(x - a.mouseX) * firstPerson::sensitivity;
                a.camera.pitch = std::clamp(a.camera.pitch - float(y - a.mouseY) * firstPerson::sensitivity, -firstPerson::pitchLimit, firstPerson::pitchLimit);
            }
        }
        a.mouseX = x;
        a.mouseY = y;
        a.sample = true;
    });
    glfwSetWindowFocusCallback(window, [](GLFWwindow* w, int focused) {
        auto& a = app(w);
        if (!focused) {
            if (a.sharedPause)
                a.sharedPause->setPaused(a.sharedPause->context, true);
            pause(w, true);
        }
        a.sample = false;
    });
    glfwSetKeyCallback(window, [](GLFWwindow* w, int key, int, int action, int) {
        if (action != GLFW_PRESS || !glfwGetWindowAttrib(w, GLFW_FOCUSED))
            return;
        auto& a = app(w);
        if (a.navigation && a.navigation->handleWindowShortcut &&
            a.navigation->handleWindowShortcut(w, key, a.navigation->remotePlay)) {
            pause(w, a.paused);
            return;
        }
        const auto* sharedPause = a.sharedPause;
        if (sharedPause) {
            const bool consumed = sharedPause->keyPressed(sharedPause->context, w, key);
            syncPause(w, *sharedPause);
            if (consumed)
                return;
        }
        if (a.navigation && ((key >= GLFW_KEY_F2 && key <= GLFW_KEY_F6) || key == GLFW_KEY_F9)) {
            a.navigation->requestedKey = key;
            return;
        }
        // PageUp/PageDown leave for the game loop, which may continue in the next room.
        if (a.navigation && demo::stepForKey(key)) {
            a.navigation->requestedKey = key;
            return;
        }
        if (const int point = demo::pointForKey(key); a.navigation && point > 0 && point <= demo::schoolStops) {
            a.navigation->demoStop = point;
            try {
                stageDemo(a, point);
            } catch (const std::exception& error) {
                std::cerr << "Demo stop failed: " << error.what() << '\n';
                a.room.reset();
                a.camera = school::Camera();
            }
            if (sharedPause)
                sharedPause->setPaused(sharedPause->context, false);
            pause(w, false);
            return;
        }
        if (!sharedPause && key == GLFW_KEY_ESCAPE) {
            pause(w, !a.paused);
            return;
        }
        if (a.paused) {
            if (!sharedPause && key == GLFW_KEY_Q)
                glfwSetWindowShouldClose(w, true);
            if (key == GLFW_KEY_R) {
                a.room.reset();
                a.camera = school::Camera();
                a.jump = false;
                if (sharedPause)
                    sharedPause->setPaused(sharedPause->context, false);
                pause(w, false);
            }
            return;
        }
        if (key == GLFW_KEY_SPACE)
            a.jump = true;
        if (key != GLFW_KEY_E)
            return;
        if (a.room.materialize(a.camera))
            return;
        if (a.room.toggleProjector(a.camera)) {
            if (a.room.adjustingProjector())
                a.camera.focusOn({0.0f, 1.9f, -4.0f});
        } else {
            if (a.room.toggleNotebook(a.camera) || a.room.inspectMirror(a.camera))
                return;
            if (!a.room.toggleMirror(a.camera)) {
                if (!a.room.moveBoard(a.camera))
                    a.room.interactCorridor(a.camera);
                return;
            }
            if (a.room.adjustingMirror())
                a.camera.focusOn(school::SchoolRoom::mirrorAim);
        }
        a.sample = false;
        a.mouseResumeAt = glfwGetTime();
    });
    if (captureFolder.empty()) {
        if (sharedPause || state.remotePlay()) {
            glfwSetMouseButtonCallback(window, [](GLFWwindow* w, int button, int action, int) {
                auto& a = app(w);
                if (button != GLFW_MOUSE_BUTTON_LEFT || !glfwGetWindowAttrib(w, GLFW_FOCUSED)) return;
                if (a.remotePlay()) {
                    a.dragging = !a.paused && action == GLFW_PRESS;
                    a.sample = false;
                }
                if (a.sharedPause && a.paused && action == GLFW_PRESS) {
                    a.sharedPause->click(a.sharedPause->context, w);
                    syncPause(w, *a.sharedPause);
                }
            });
        }
        const bool focused = glfwGetWindowAttrib(window, GLFW_FOCUSED);
        if (!focused && sharedPause) sharedPause->setPaused(sharedPause->context, true);
        pause(window, !focused || (sharedPause && sharedPause->isPaused(sharedPause->context)));
    }
    if (!captureFolder.empty()) {
        std::filesystem::create_directories(captureFolder);
        for (const std::string stage : {"entrance",
                                        "focus-projector-start",
                                        "focus-projector-middle",
                                        "focus-projector-end",
                                        "focus-mirror-start",
                                        "focus-mirror-middle",
                                        "focus-mirror-end",
                                        "projector-first-turn",
                                        "notebook-start",
                                        "rear-cabinet-landing",
                                        "rear-cabinet-recovered",
                                        "notebook-blocked-wall",
                                        "notebook-blocked-rear",
                                        "notebook-ceiling-aim",
                                        "notebook-ceiling-drop",
                                        "notebook-ceiling-steep-aim",
                                        "notebook-ceiling-steep-release",
                                        "notebook-ceiling-recovered",
                                        "notebook-on-desk",
                                        "pause-controls",
                                        "notebook-at-stand",
                                        "mirror-unaligned",
                                        "mirror-rotating",
                                        "mirror-notebook",
                                        "mirror-guide",
                                        "boards-moving",
                                        "boards-aligned",
                                        "boards-low",
                                        "boards-high",
                                        "projector",
                                        "turning",
                                        "positioned",
                                        "approximate-view",
                                        "approximate-complete",
                                        "aligned",
                                        "recognizing",
                                        "forming-start",
                                        "forming-middle",
                                        "forming-end",
                                        "complete",
                                        "overview",
                                        "rear",
                                        "details",
                                        "corridor-connection",
                                        "corridor-entrance",
                                        "corridor-class-sign",
                                        "corridor-false-close",
                                        "corridor-class-key",
                                        "corridor-class-exit",
                                        "corridor-class-unlocked",
                                        "corridor-key-unlock-insert",
                                        "corridor-key-unlock-turn",
                                        "corridor-key-unlock-release",
                                        "corridor-key-held",
                                        "corridor-key-large",
                                        "corridor-key-fit",
                                        "corridor-key-small",
                                        "corridor-key-drop-preview",
                                        "corridor-key-falling",
                                        "corridor-key-dropped",
                                        "corridor-key-enlarged",
                                        "corridor-key-far-pickup",
                                        "corridor-key-floor-preview",
                                        "corridor-key-foot-preview",
                                        "corridor-window-a",
                                        "corridor-window-a-side",
                                        "corridor-window-a-high",
                                        "corridor-window-b",
                                        "corridor-door-open",
                                        "corridor-door-half-open",
                                        "corridor-door-open-exterior",
                                        "corridor-door-closed",
                                        "corridor-cupboard-context",
                                        "corridor-illusion-at-handle",
                                        "corridor-illusion-return",
                                        "corridor-stairwell",
                                        "corridor-illusion-wrong",
                                        "corridor-illusion-partial",
                                        "corridor-illusion-aligned",
                                        "corridor-illusion-forming",
                                        "corridor-illusion-complete",
                                        "corridor-illusion-through",
                                        "corridor-illusion-formed",
                                        "corridor-bridge-wrong",
                                        "corridor-bridge-aligned",
                                        "corridor-bridge-forming",
                                        "corridor-bridge-complete",
                                        "corridor-stairwell-return-left",
                                        "corridor-stairwell-return-right"}) {
            state.room.reset();
            state.camera = school::Camera();
            if (stage != "entrance")
                for (int i = 0; i < 11; ++i)
                    settle(state);
            stageCapture(state, stage);
            state.room.draw(renderer, state.camera, 1280, 800);
            if (stage == "pause-controls") {
                drawPauseMenu(renderer, 1280, 800);
                drawSchoolControls(renderer, 1280, 800);
            }
            glFinish();
            if (!renderer.saveFrame(captureFolder + "/" + stage + ".ppm", 1280, 800))
                return 3;
            GLenum error = glGetError();
            if (error != GL_NO_ERROR) {
                std::cerr << "OpenGL error: " << error << '\n';
                return 4;
            }
            std::cout << stage << " projector=" << state.room.projectorAligned()
                      << " board-visible=" << state.room.boardVisibility()
                      << " stairs=" << state.room.stairsReady()
                      << " formation=" << state.room.stairFormation();
            if (stage.rfind("corridor-", 0) == 0)
                std::cout << " corridor-alignment=" << state.room.corridorAlignment(state.camera)
                          << " corridor-door=" << state.room.corridorDoorReady()
                          << " bridge-alignment=" << state.room.corridorBridgeAlignment(state.camera)
                          << " bridge=" << state.room.corridorBridgeReady();
            std::cout << '\n';
        }
        glfwSetWindowUserPointer(window, nullptr);
        return 0;
    }
    double previous = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        if (navigation && navigation->requestedKey)
            break;
        if (sharedPause && glfwWindowShouldClose(window))
            break;
        if (navigation && navigation->restoreFullscreen && navigation->restoreFullscreen(window))
            pause(window, state.paused);
        double now = glfwGetTime();
        float dt = float(std::min(now - previous, 0.05));
        previous = now;
        if (!state.paused && glfwGetWindowAttrib(window, GLFW_FOCUSED)) {
            const bool hadEscaped = state.room.escaped();
            school::Input input;
            input.forward = float(glfwGetKey(window, GLFW_KEY_W) - glfwGetKey(window, GLFW_KEY_S));
            input.right = float(glfwGetKey(window, GLFW_KEY_D) - glfwGetKey(window, GLFW_KEY_A));
            input.jump = state.jump;
            state.jump = false;
            state.room.update(state.camera, input, dt);
            // Hand the new completion back to the team loop. A completed room revisited
            // with F1 remains inspectable, and the standalone preview stays in school.
            if (navigation && !hadEscaped && state.room.escaped()) {
                navigation->exitVelocity=state.camera.movement;
                break;
            }
        }
        if (navigation && navigation->afterUpdate)
            navigation->afterUpdate(navigation->frameContext, window);
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width <= 0 || height <= 0) {
            glfwWaitEventsTimeout(0.05);
            continue;
        }
        state.room.draw(renderer, state.camera, width, height);
        if (navigation && navigation->finishScene) navigation->finishScene(renderer,width,height);
        if (state.paused && sharedPause)
            sharedPause->draw(sharedPause->context, window, width, height);
        else if (state.paused)
            drawPauseMenu(renderer, width, height);
        if (state.paused && (!sharedPause || !sharedPause->showingControls || sharedPause->showingControls(sharedPause->context)))
            drawSchoolControls(renderer, width, height, state.remotePlay());
        glfwSwapBuffers(window);
    }
    state.room.stopAdjustingProjector();
    state.room.stopAdjustingMirror();
    state.camera.movement = {};
    state.camera.focusTime = 0;
    glEnable(GL_DEPTH_TEST);
    glfwSetCursorPosCallback(window, nullptr);
    glfwSetKeyCallback(window, nullptr);
    glfwSetWindowFocusCallback(window, nullptr);
    if (sharedPause || state.remotePlay())
        glfwSetMouseButtonCallback(window, nullptr);
    glfwSetWindowUserPointer(window, nullptr);
    if (navigation && !state.remotePlay())
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    return 0;
}
