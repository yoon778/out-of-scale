#include "src/core/Audio.h"
#include "src/core/DemoShortcuts.h"
#include "src/core/MovementAudio.h"
#include "src/core/Player.h"
#include "src/core/PauseMenu.h"
#include "rooms/home/HomeRoom.h"
#include "rooms/military/MilitaryRoom.h"
#include "rooms/office/OfficeRoom.h"
#include "rooms/school/SchoolPreview.h"
#include "rooms/test/TestRoom.h"
#include "rooms/shared/RoomPassage.h"
#include "rooms/shared/Monologue.h"

#include <GL/glew.h>
#include <GL/glfw3.h>
#include <GL/glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <iostream>
#include <memory>
#include <optional>
#include <string_view>
#include <type_traits>
#include <utility>

namespace {
// White-door arrivals fade from white into the next room over this time.
constexpr float doorRevealSeconds = 0.9f;
constexpr char lockedTitle[] = "Out of Scale | Return the cube | E Grab/Place | WASD Move | Esc Pause";

enum class Map { School, Military, Office, Home, Test, OfficeStairs, OfficeRoad, HomeSummit };

std::optional<Map> mapForKey(int key) {
    switch (key) {
    case GLFW_KEY_F1: return Map::School;
    case GLFW_KEY_F2: return Map::Military;
    case GLFW_KEY_F3: return Map::Office;
    case GLFW_KEY_F4: return Map::Home;
    case GLFW_KEY_F5: return Map::HomeSummit;
    case GLFW_KEY_F6: return Map::OfficeRoad;
    case GLFW_KEY_F9: return Map::OfficeStairs;
    default: return std::nullopt;
    }
}

RoomMusic musicForMap(Map map) {
    switch (map) {
    case Map::School: return RoomMusic::School;
    case Map::Military: return RoomMusic::Military;
    case Map::Office:
    case Map::OfficeRoad:
    case Map::OfficeStairs: return RoomMusic::Office;
    case Map::Home:
    case Map::HomeSummit: return RoomMusic::Home;
    case Map::Test: return RoomMusic::None;
    }
    return RoomMusic::None;
}

bool fitBorderlessWindow(GLFWwindow* window) {
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = monitor ? glfwGetVideoMode(monitor) : nullptr;
    if (!mode) return false;

    int monitorX, monitorY, windowX, windowY, width, height;
    glfwGetMonitorPos(monitor, &monitorX, &monitorY);
    glfwGetWindowPos(window, &windowX, &windowY);
    glfwGetWindowSize(window, &width, &height);
    if (windowX == monitorX && windowY == monitorY &&
        width == mode->width && height == mode->height) return false;

    // Cover the monitor in windowed mode so desktop capture keeps receiving frames.
    glfwSetWindowMonitor(window, nullptr, monitorX, monitorY, mode->width, mode->height, GLFW_DONT_CARE);
    return true;
}

bool fitGameWindow(GLFWwindow* window) {
    if (glfwGetWindowAttrib(window, GLFW_DECORATED)) return false;
    // Display changes can resize or replace the primary monitor.
    static double lastCheck = -1.0;
    const double now = glfwGetTime();
    if (now >= lastCheck && now - lastCheck < 0.25) return false;
    lastCheck = now;
    return !glfwGetWindowAttrib(window, GLFW_ICONIFIED) && fitBorderlessWindow(window);
}

void fitRemoteWindow(GLFWwindow* window) {
    int x = 0, y = 0, workWidth = 1280, workHeight = 800;
    if (GLFWmonitor* monitor = glfwGetPrimaryMonitor())
        glfwGetMonitorWorkarea(monitor, &x, &y, &workWidth, &workHeight);
    const int width = std::clamp(workWidth * 4 / 5, 1, 1280);
    const int height = std::clamp(workHeight * 4 / 5, 1, 720);
    glfwSetWindowMonitor(window, nullptr, x + (workWidth - width) / 2, y + (workHeight - height) / 2,
                         width, height, GLFW_DONT_CARE);
}

bool handlePlayModeShortcut(GLFWwindow* window, int key, bool& remotePlay) {
    if (key != GLFW_KEY_F8) return false;
    remotePlay = !remotePlay;
    glfwSetWindowAttrib(window, GLFW_DECORATED, remotePlay ? GLFW_TRUE : GLFW_FALSE);
    if (remotePlay) fitRemoteWindow(window);
    else fitBorderlessWindow(window);
    return true;
}

bool updateAudioAndFitWindow(GLFWwindow* window) {
    const double now = glfwGetTime();
    static double previous = now;
    const auto elapsed = static_cast<float>(std::clamp(now - previous, 0.0, 0.10));
    previous = now;
    Audio::instance().update(elapsed);
    return fitGameWindow(window);
}

void playMovement(MovementAudio::Cue cue) {
    if (cue == MovementAudio::Cue::Step) {
        Audio::instance().playEffect(SoundEffect::Footstep, 0.7f);
    } else if (cue == MovementAudio::Cue::Land) {
        Audio::instance().playEffect(SoundEffect::Land, 0.9f);
    }
}

void playCarryChange(bool before, bool after) {
    if (before != after) {
        Audio::instance().playEffect(after ? SoundEffect::Grab : SoundEffect::Place);
    }
}

struct SchoolAudio {
    PauseMenu& pause;
    const school::PreviewState& scene;
    MovementAudio movement;
    std::optional<bool> carryingBeforeE;
    unsigned formed=0;
    unsigned formations() const {
        const auto& r=scene.room;
        return unsigned(r.stairsReady())+unsigned(r.corridorDoorReady())+unsigned(r.corridorBridgeReady());
    }

    void flushCarry() {
        if (carryingBeforeE.has_value()) {
            playCarryChange(*carryingBeforeE, scene.room.isCarrying());
            carryingBeforeE.reset();
        }
    }

    bool keyPressed(GLFWwindow* window, int key) {
        flushCarry();
        const bool consumed = pause.keyPressed(window, key);
        if (!consumed && key == GLFW_KEY_E && !pause.isPaused()) {
            carryingBeforeE = scene.room.isCarrying();
        }
        return consumed;
    }

    void reset() {
        carryingBeforeE.reset();
        formed=formations();
        movement.reset(scene.camera.feet, scene.camera.grounded);
    }

    void frame(GLFWwindow* window) {
        if (pause.isPaused() || !glfwGetWindowAttrib(window, GLFW_FOCUSED)) {
            reset();
        } else {
            flushCarry();
            if(formations()>formed) Audio::instance().playDoorFitClick();
            formed=formations();
            playMovement(movement.sample(scene.camera.feet, scene.camera.grounded));
        }
    }
};

const char* windowTitle(TestRoom::ExitState state) {
    switch (state) {
    case TestRoom::ExitState::Open:
        return "Out of Scale | Exit open | Walk through the door | E Grab/Place | Esc Pause";
    case TestRoom::ExitState::Escaped:
        return "Out of Scale | Escaped | Esc Pause";
    case TestRoom::ExitState::Locked:
        return lockedTitle;
    }
    return lockedTitle;
}

const char* windowTitle(MilitaryRoom::ExitState state) {
    switch (state) {
    case MilitaryRoom::ExitState::Open:
        return "Out of Scale | TV on | E Grab/Place | Enlarge and walk into the screen";
    case MilitaryRoom::ExitState::OutpostReached:
        return "Out of Scale | E Grab moon | Scroll down to grow | E Place | Esc Pause";
    case MilitaryRoom::ExitState::BridgeReady:
        return "Out of Scale | Follow the shadow | E Move moon | Esc Pause";
    case MilitaryRoom::ExitState::Escaped:
        return "Out of Scale | Military escaped | Esc Pause";
    case MilitaryRoom::ExitState::Locked:
        return "Out of Scale | Barracks | E Grab/Place";
    }
    return "Out of Scale | Barracks";
}

const char* windowTitle(HomeRoom::ExitState state) {
    return state == HomeRoom::ExitState::Escaped
        ? "Out of Scale | Home escaped | Esc Pause"
        : "Out of Scale | Home | E Grab/Place | Wheel Scale | R Rotate | Esc Pause";
}

template<class Room>
struct Scene {
    Player player;
    Room room;
    bool initialized = false;
    std::optional<Map> destination;
    PauseMenu* pause = nullptr;
    double carMouseX=0,carMouseY=0;
    bool carMouseSample=false;
    bool remotePlay=false, dragging=false;
    glm::vec3 arrivalVelocity{};
    int checkpoint = 0; // A demo stop requested with a number key.
    int step = 0;       // PageDown (+1) or PageUp (-1) towards the next or previous stop.
};

// Rebuild a room so a demo stop starts from its untouched state.
template<class Room>
bool rebuild(Scene<Room>& scene) {
    std::destroy_at(&scene.room);
    std::construct_at(&scene.room);
    scene.initialized = scene.room.initialize();
    return scene.initialized;
}

template<class Room>
void place(Scene<Room>& scene, const demo::Pose& pose) {
    scene.player = Player{pose.eye, pose.yaw, pose.pitch};
    scene.arrivalVelocity = {};
}

template<class Room>
Scene<Room>& sceneFor(GLFWwindow* window) {
    return *static_cast<Scene<Room>*>(glfwGetWindowUserPointer(window));
}

template<class Room>
void updatePauseCursor(GLFWwindow* window, Scene<Room>& scene, bool wasPaused) {
    const bool pointer = scene.pause->isPaused();
    const int cursor = pointer || scene.remotePlay ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED;
    if (scene.pause->isPaused() != wasPaused || glfwGetInputMode(window,GLFW_CURSOR) != cursor) {
        scene.player.resetMouseSample();
        scene.carMouseSample=false;
        scene.dragging=false;
        if constexpr (std::is_same_v<Room, HomeRoom>) scene.room.computerClearInput();
        glfwSetInputMode(window, GLFW_CURSOR, cursor);
    }
}

template<class Room>
void drawFrame(const Player& player, const Room& room, int width, int height, bool showInteraction = true) {
    glViewport(0, 0, width, height);
    glClearColor(0.12f, 0.18f, 0.25f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    const glm::mat4 projection = glm::perspective(
        glm::radians(firstPerson::fov), static_cast<float>(width) / static_cast<float>(height), 0.05f, 600.0f);
    if constexpr (std::is_same_v<Room, OfficeRoom>) {
        room.draw(projection * player.view(), player.eyePosition(), player.viewDirection(),
                  showInteraction ? width : 0, height);
    } else {
        room.draw(projection * player.view(), player.eyePosition(), player.viewDirection());
    }
}

template<class Room>
int run(GLFWwindow* window, Scene<Room>& scene, Map& activeMap, PauseMenu& pause, bool& remotePlay, Monologue& story, Scene<HomeRoom>* nextHome = nullptr,
        const OfficeRoom* previousOffice = nullptr, Scene<OfficeRoom>* nextOffice = nullptr) {
    // The doorway behind the bedroom spawn exists only after walking in from the office desk.
    bool entranceVisible = previousOffice != nullptr && previousOffice->escaped();
    if (!scene.initialized) {
        if (!scene.room.initialize()) {
            return 1;
        }
        scene.initialized = true;
    }
    scene.destination.reset();
    scene.pause = &pause;
    scene.remotePlay = remotePlay;
    scene.dragging = false;
    scene.player.resetMouseSample();
    MovementAudio movement;
    movement.reset(scene.player.eyePosition(), scene.player.isGrounded());
    updatePauseCursor(window,scene,pause.isPaused());
    scene.player.continueWalking(std::exchange(scene.arrivalVelocity,glm::vec3{}));
    const auto titleForRoom = [&scene] {
        if constexpr (std::is_same_v<Room, OfficeRoom>) {
            return scene.room.title();
        } else {
            return windowTitle(scene.room.exitState());
        }
    };
    const char* title = titleForRoom();
    glfwSetWindowTitle(window, title);

    glfwSetWindowUserPointer(window, &scene);
    glfwSetCursorPosCallback(window, [](GLFWwindow* target, double x, double y) {
        auto& scene = sceneFor<Room>(target);
        if (scene.remotePlay && (!scene.dragging || !glfwGetWindowAttrib(target, GLFW_FOCUSED))) return;
        if constexpr (std::is_same_v<Room, OfficeRoom>) {
            if(scene.room.carControls()) {
                if(!scene.pause->isPaused() && scene.carMouseSample)
                    scene.room.carLook(float(x-scene.carMouseX),float(y-scene.carMouseY));
                scene.carMouseX=x;scene.carMouseY=y;scene.carMouseSample=!scene.pause->isPaused();return;
            }
            scene.carMouseSample=false;
            if (scene.room.inspectingWindow()) return;
        }
        if (!scene.pause->isPaused()) {
            scene.player.look(x, y);
        }
    });
    glfwSetWindowFocusCallback(window, [](GLFWwindow* target, int) {
        sceneFor<Room>(target).player.resetMouseSample();
        sceneFor<Room>(target).carMouseSample=false;
        sceneFor<Room>(target).dragging=false;
        if constexpr (std::is_same_v<Room, HomeRoom>) sceneFor<Room>(target).room.computerClearInput();
    });
    glfwSetKeyCallback(window, [](GLFWwindow* target, int key, int, int action, int mods) {
        if (glfwGetWindowAttrib(target, GLFW_FOCUSED) != GLFW_TRUE) {
            return;
        }
        auto& scene = sceneFor<Room>(target);
        if (action != GLFW_PRESS) {
            if constexpr (std::is_same_v<Room, HomeRoom>) {
                if (!scene.pause->isPaused()) scene.room.computerKey(key,action,mods);
            }
            return;
        }
        const bool wasPaused = scene.pause->isPaused();
        if (handlePlayModeShortcut(target, key, scene.remotePlay)) {
            updatePauseCursor(target, scene, wasPaused);
            return;
        }
        if (scene.pause->keyPressed(target, key)) {
            updatePauseCursor(target, scene, wasPaused);
            return;
        }
        if (const auto map = mapForKey(key)) {
            scene.destination = map;
            scene.checkpoint = 0;
            return;
        }
        if constexpr (demo::stops<Room> > 0) {
            bool typing = false;
            if constexpr (std::is_same_v<Room, HomeRoom>) typing = scene.room.usingComputer();
            const int point = demo::pointForKey(key), step = demo::stepForKey(key);
            if (!typing && ((point > 0 && point <= demo::stops<Room>) || step)) {
                scene.checkpoint = step ? 0 : point;
                scene.step = step;
                scene.destination.reset();
                return;
            }
        }
        if (scene.pause->isPaused()) {
            return;
        }
        if constexpr (std::is_same_v<Room, HomeRoom>) {
            scene.room.computerKey(key,action,mods);
        }
        if (key == GLFW_KEY_SPACE) {
            if constexpr (std::is_same_v<Room, OfficeRoom>) {
                // Out of the car on the road, the road's own walker takes the hop.
                if (scene.room.corridor().roadPuzzles().started) {
                    scene.room.footJump();
                    return;
                }
            }
            scene.player.jump();
        } else if (key == GLFW_KEY_E) {
            const bool wasCarrying = scene.room.isCarrying();
            scene.room.interact(scene.player.eyePosition(), scene.player.viewDirection());
            if constexpr (std::is_same_v<Room, OfficeRoom>) {
                if (scene.room.inspectingWindow()) scene.player.resetMouseSample();
            }
            playCarryChange(wasCarrying, scene.room.isCarrying());
        }
    });
    glfwSetMouseButtonCallback(window, [](GLFWwindow* target, int button, int action, int mods) {
        if (glfwGetWindowAttrib(target, GLFW_FOCUSED) != GLFW_TRUE) {
            return;
        }
        auto& scene = sceneFor<Room>(target);
        const bool wasPaused = scene.pause->isPaused();
        if (scene.remotePlay && button == GLFW_MOUSE_BUTTON_LEFT) {
            scene.dragging = !wasPaused && action == GLFW_PRESS;
            scene.player.resetLookSample();
            scene.carMouseSample = false;
        }
        if (wasPaused) {
            if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) scene.pause->click(target);
            updatePauseCursor(target, scene, wasPaused);
        }
    });
    if constexpr (std::is_same_v<Room, MilitaryRoom> || std::is_same_v<Room, HomeRoom>) {
        glfwSetScrollCallback(window, [](GLFWwindow* target, double, double yOffset) {
            auto& scene = sceneFor<Room>(target);
            if (!scene.pause->isPaused() && glfwGetWindowAttrib(target, GLFW_FOCUSED) == GLFW_TRUE) {
                scene.room.scroll(yOffset);
            }
        });
    }
    school::Renderer promptRenderer;
    if (!promptRenderer.initializeOverlay()) return 1;
    const auto formations=[&]() -> int {
        if constexpr (std::is_same_v<Room,OfficeRoom>) {
            const auto& c=scene.room.corridor();
            const auto& road=c.roadPuzzles();
            return int(c.traffic().formation>=1.f)+int(road.bridgeForm>=1.f)+int(road.roadForm>=1.f);
        } else if constexpr (std::is_same_v<Room,MilitaryRoom>) {
            return int(scene.room.exitState()==MilitaryRoom::ExitState::BridgeReady);
        } else if constexpr (std::is_same_v<Room,HomeRoom>) {
            return int(scene.room.repriseActive());
        }
        return 0;
    };
    int formed=formations();
    double previous = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        const bool wasPaused = pause.isPaused();
        glfwPollEvents();
        if (glfwWindowShouldClose(window)) {
            break;
        }
        if (updateAudioAndFitWindow(window)) {
            scene.player.resetMouseSample();
        }
        // F2 can return from the training ground within the military map.
        if (scene.checkpoint || scene.step || (scene.destination && (*scene.destination != activeMap || *scene.destination == Map::Military))) {
            if constexpr (std::is_same_v<Room, HomeRoom>) {
                scene.room.closeComputer();
            }
            scene.player.resetMouseSample();
            if (!scene.remotePlay) glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_DISABLED);
            if (scene.destination) activeMap = *scene.destination;
            break;
        }
        scene.destination.reset();

        const double now = glfwGetTime();
        const float elapsed = static_cast<float>(std::min(now - previous, 0.05));
        previous = now;
        const bool updating = !wasPaused && !pause.isPaused();
        if (updating) {
            const glm::vec3 previousEye = scene.player.eyePosition();
            scene.player.update(window, elapsed, Room::halfSize,
                                std::is_same_v<Room, MilitaryRoom> || std::is_same_v<Room, HomeRoom> || std::is_same_v<Room, OfficeRoom>);
            const glm::vec3 desiredEye = scene.player.eyePosition();
            if constexpr (std::is_same_v<Room, MilitaryRoom>) {
                const auto previousState = scene.room.exitState();
                scene.room.update(elapsed, previousEye);
                bool grounded = false;
                const glm::vec3 resolved = scene.room.resolveMovement(previousEye, desiredEye,
                                                                     scene.player.viewDirection(), &grounded);
                scene.player.setRoomPosition(resolved, grounded);
                if (previousState != MilitaryRoom::ExitState::Escaped &&
                    scene.room.exitState() == MilitaryRoom::ExitState::Escaped) {
                    activeMap = Map::Office;
                    break;
                }
            } else if constexpr (std::is_same_v<Room, OfficeRoom>) {
                const bool wasEscaped = scene.room.escaped();
                const bool wasInspecting = scene.room.inspectingWindow();
                scene.room.carDrive((glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS?1.f:0.f)-
                                    (glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS?1.f:0.f),
                                    (glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS?1.f:0.f)-(glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS?1.f:0.f));
                scene.room.update(elapsed, previousEye, scene.player.viewDirection());
                if (wasInspecting && !scene.room.inspectingWindow())
                    scene.player.resetMouseSample();
                bool grounded = false;
                const auto resolved = scene.room.resolveMovement(previousEye, desiredEye, &grounded);
                scene.player.setRoomPosition(resolved, grounded);
                if (!wasEscaped && scene.room.escaped()) { activeMap = Map::Home; break; }
            } else if constexpr (std::is_same_v<Room, HomeRoom>) {
                scene.room.update(elapsed, previousEye, scene.player.viewDirection());
                bool grounded = false;
                const glm::vec3 resolved = scene.room.resolveMovement(previousEye, desiredEye, &grounded);
                scene.player.setRoomPosition(resolved, grounded);
                auto& audio = Audio::instance();
                if (scene.room.repriseActive()) audio.selectMusic(RoomMusic::Finale);
                // The finale music keeps playing under the credits, settling a little quieter.
                audio.setSceneMusicGain(1.0f - 0.2f * scene.room.endingFade());
            } else if constexpr (std::is_same_v<Room, TestRoom>) {
                scene.player.setHorizontalPosition(scene.room.resolveMovement(previousEye, desiredEye));
            }
        }
        if(formations()>formed && updating) Audio::instance().playDoorFitClick();
        formed=formations();
        const bool playRoomAudio = updating && glfwGetWindowAttrib(window, GLFW_FOCUSED);
        if constexpr (std::is_same_v<Room,OfficeRoom>) {
            const auto& road=scene.room.corridor().roadPuzzles();
            if(scene.room.carControls()) {
                const auto feet=road.foot+glm::vec3(0,road.hop,0);
                if(playRoomAudio && road.onFoot && road.boarding<=0) playMovement(movement.sample(feet,road.hop<=0));
                else movement.reset(feet,road.hop<=0);
            } else if(playRoomAudio) playMovement(movement.sample(scene.player.eyePosition(),scene.player.isGrounded()));
            else movement.reset(scene.player.eyePosition(),scene.player.isGrounded());
        } else if (playRoomAudio) {
            playMovement(movement.sample(scene.player.eyePosition(), scene.player.isGrounded()));
        } else {
            movement.reset(scene.player.eyePosition(), scene.player.isGrounded());
        }

        if (const char* currentTitle = titleForRoom(); currentTitle != title) {
            title = currentTitle;
            glfwSetWindowTitle(window, title);
        }

        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(window, &width, &height);
        if (width > 0 && height > 0) {
            const auto eye=scene.player.eyePosition(), dir=scene.player.viewDirection();
            const bool showUI=!pause.isPaused() && glfwGetWindowAttrib(window,GLFW_FOCUSED);
            if constexpr (std::is_same_v<Room, OfficeRoom>) {
                if (scene.room.arriving) {
                    glViewport(0,0,width,height);
                    glClearColor(.59f,.70f,.75f,1);
                    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                    passage::commute(promptRenderer,scene.room,eye,dir,width,height);
                    if(showUI) interactionHud::draw(promptRenderer,width,height,L"");
                } else drawFrame(scene.player,scene.room,width,height,showUI);
            } else drawFrame(scene.player,scene.room,width,height,showUI);
            if constexpr (std::is_same_v<Room,MilitaryRoom>) {
                const float opening=glm::smoothstep(0.f,1.f,scene.room.gateProgress());
                if(nextOffice && opening>0 && !nextOffice->room.escaped() && nextOffice->room.phase()==OfficeRoom::Phase::Day &&
                   eye.z<passage::gate.z && eye.z>passage::gate.z-6.f && dir.z>-.1f) {
                    if(!nextOffice->initialized) {
                        if(!nextOffice->room.initialize()) return 1;
                        nextOffice->initialized=true;
                    }
                    const auto to=passage::walkway+passage::officeVector(eye-passage::gate);
                    passage::opening(promptRenderer,passage::view(eye,dir,width,height),eye,
                        {passage::gate.x,1.16f*opening,passage::gate.z+.03f},.705f,1.16f*opening,[&] {
                            passage::commute(promptRenderer,nextOffice->room,to,passage::officeVector(dir),width,height);
                        });
                }
            }
            if constexpr (std::is_same_v<Room, OfficeRoom>) {
                if (nextHome && scene.room.carControls() && scene.room.corridor().roadPuzzles().billboardOpen) {
                    if (!nextHome->initialized) {
                        if (!nextHome->room.initialize()) return 1;
                        nextHome->initialized = true;
                    }
                    if (scene.room.seesHomeEntrance()) scene.room.drawHomeEntrance(width, height, nextHome->room);
                    if (scene.room.corridor().roadPuzzles().stage == OfficeRoadPuzzles::Stage::Desk)
                        Audio::instance().selectMusic(RoomMusic::Home);
                }
            } else if constexpr (std::is_same_v<Room, HomeRoom>) {
                if (previousOffice && scene.room.exitState() != HomeRoom::ExitState::Escaped) {
                    const auto eye = scene.player.eyePosition();
                    if (eye.z < HomeRoom::spawnEye.z - 2.f && scene.player.viewDirection().z < 0)
                        entranceVisible = false;
                    const auto projection = glm::perspective(glm::radians(68.f), float(width)/height, .05f, 600.f);
                    previousOffice->drawDeskFromHome(projection * scene.player.view(), eye, HomeRoom::spawnEye, entranceVisible);
                }
            }
            pause.gradeScene(width,height);
            if constexpr (std::is_same_v<Room,HomeRoom>) {
                scene.room.drawEndingOverlay();
                pause.drawCredits(width, height, scene.room.creditsProgress());
            }
            if (!pause.isPaused() && glfwGetWindowAttrib(window,GLFW_FOCUSED)) {
                if constexpr (std::is_same_v<Room, TestRoom>) {
                    interactionHud::draw(promptRenderer,width,height,L"");
                } else {
                    const auto eye=scene.player.eyePosition(), dir=scene.player.viewDirection();
                    const wchar_t* label=nullptr;
                    if constexpr (std::is_same_v<Room,OfficeRoom>) {
                        const auto& c=scene.room.corridor();
                        if(scene.room.carControls()) {
                            const auto& road=c.roadPuzzles();
                            label=road.started?road.prompt():c.traffic().prompt(c.carTime());
                        } else if(!scene.room.arriving) label=scene.room.interactionLabel(eye,dir);
                    } else {
                        if(scene.room.exitState()!=Room::ExitState::Escaped) {
                            label=scene.room.interactionLabel(eye,dir);
                            interactionHud::draw(promptRenderer,width,height,label);
                        }
                    }
                    if(updating) {
                        story.observe(scene.room,eye,dir,elapsed);
                        story.guide(label,elapsed);
                    }
                    story.draw(promptRenderer,width,height);
                }
            }
            if (pause.isPaused()) {
                pause.draw(window, width, height);
            }
            if (pause.showingControls()) {
                using Area=interactionHud::Area;
                if constexpr (std::is_same_v<Room,OfficeRoom>)
                    interactionHud::controls(promptRenderer,width,height,scene.remotePlay,scene.room.carControls()?Area::Road:Area::Office);
                if constexpr (std::is_same_v<Room,MilitaryRoom> || std::is_same_v<Room,HomeRoom>)
                    interactionHud::controls(promptRenderer,width,height,scene.remotePlay,
                                             std::is_same_v<Room,HomeRoom>?Area::Home:Area::Military);
            }
            glfwSwapBuffers(window);
            if constexpr (std::is_same_v<Room, HomeRoom>) {
                if (!pause.isPaused() && scene.room.creditsProgress() >= 1.f) break;
            }
        } else {
            glfwWaitEventsTimeout(0.05);
        }
    }

    glfwSetCursorPosCallback(window, nullptr);
    glfwSetWindowFocusCallback(window, nullptr);
    glfwSetKeyCallback(window, nullptr);
    glfwSetMouseButtonCallback(window, nullptr);
    glfwSetScrollCallback(window, nullptr);
    glfwSetWindowUserPointer(window, nullptr);
    scene.pause = nullptr;
    remotePlay = scene.remotePlay;
    return 0;
}

// A return to the title destroys all four scenes before constructing a fresh game.
constexpr int backToTitle = 2;
int runSession(GLFWwindow* window, Map activeMap, bool showTitle, bool& remotePlay) {
    PauseMenu pause;
    if (!pause.initialize()) {
        return 1;
    }
    if (showTitle) {
        glfwSetWindowTitle(window, "Out of Scale");
        const auto selectRoom = [&](int key) {
            if (handlePlayModeShortcut(window, key, remotePlay)) return false;
            const auto destination = mapForKey(key);
            if (!destination) return false;
            activeMap = *destination;
            showTitle = false;
            return true;
        };
        Audio::instance().selectMusic(RoomMusic::Title);
        // Updating audio here lets the title theme fade in while the title waits for input.
        if (!pause.showTitle(window, updateAudioAndFitWindow, selectRoom)) return 1;
        if (glfwWindowShouldClose(window)) return 0;
    }
    school::PreviewState schoolState;
    SchoolAudio schoolAudio{pause, schoolState};
    const school::PreviewPause schoolPause{
        &schoolAudio,
        [](const void* context) { return static_cast<const SchoolAudio*>(context)->pause.isPaused(); },
        [](void* context, bool paused) {
            auto& adapter = *static_cast<SchoolAudio*>(context);
            adapter.pause.setPaused(paused);
            adapter.reset();
        },
        [](void* context, GLFWwindow* target, int key) { return static_cast<SchoolAudio*>(context)->keyPressed(target, key); },
        [](void* context, GLFWwindow* target) { static_cast<SchoolAudio*>(context)->pause.click(target); },
        [](void* context, GLFWwindow* target, int width, int height) {
            static_cast<SchoolAudio*>(context)->pause.draw(target, width, height);
        },
        [](const void* context) { return static_cast<const SchoolAudio*>(context)->pause.showingControls(); },
    };
    Monologue story;
    Scene<MilitaryRoom> military{Player{MilitaryRoom::spawnEye, MilitaryRoom::spawnYaw}, {}};
    Scene<OfficeRoom> office{Player{OfficeRoom::spawnEye, OfficeRoom::spawnYaw}, {}};
    Scene<HomeRoom> home{Player{HomeRoom::spawnEye, HomeRoom::spawnYaw}, {}};
    Scene<TestRoom> test{Player{}, {}};

    glEnable(GL_DEPTH_TEST);
    auto& audio = Audio::instance();
    bool officeVisited = false;
    int checkpoint = 0;
    // Demo cursor: the room and stop last opened, so PageUp/PageDown can continue across rooms.
    constexpr Map stopRooms[]{Map::School, Map::Military, Map::Office, Map::Home};
    constexpr int stopCounts[]{demo::schoolStops, demo::militaryStops, demo::officeStops, demo::homeStops};
    int cursorRoom = -1, cursorStop = 0;
    const auto roomIndex = [&](Map map) {
        for (int i = 0; i < 4; ++i) if (stopRooms[i] == map) return i;
        return -1;
    };
    const auto openStop = [&](int room, int stop) {
        cursorRoom = room;
        cursorStop = stop;
        activeMap = stopRooms[room];
        checkpoint = stop;
    };
    // `reached` is how far the room's own state has got, in case a puzzle was played through.
    const auto stepStop = [&](Map from, int step, int reached) {
        int room = roomIndex(from);
        if (room < 0) return;
        int stop = std::max(cursorRoom == room ? cursorStop : 0, reached) + step;
        if (stop > stopCounts[room]) {
            if (room == 3) stop = stopCounts[room];
            else { ++room; stop = 1; }
        } else if (stop < 1) {
            if (room == 0) stop = 1;
            else { --room; stop = stopCounts[room]; }
        }
        openStop(room, stop);
    };
    while (!glfwWindowShouldClose(window)) {
        // The title theme carries through the opening door; the school theme starts on entry.
        audio.selectMusic(showTitle && activeMap == Map::School ? RoomMusic::Title
            : activeMap == Map::Home && home.room.repriseActive() ? RoomMusic::Finale : musicForMap(activeMap));
        audio.setSceneMusicGain(activeMap == Map::Home ? 1.0f - 0.2f * home.room.endingFade() : 1.0f);
        int result = 0;
        story.changeRoom(activeMap==Map::Military,activeMap==Map::Office);
        switch (activeMap) {
        case Map::School: {
            glfwSetWindowTitle(window, "Out of Scale | School");
            schoolAudio.reset();
            school::PreviewNavigation navigation{
                0, updateAudioAndFitWindow, &schoolPause, &schoolAudio,
                [](void* context, GLFWwindow* target) { static_cast<SchoolAudio*>(context)->frame(target); }
            };
            bool previewError=false;
            double storyTime=glfwGetTime();
            navigation.finishScene=[&](school::Renderer& r,int w,int h) {
                const auto& camera=schoolState.camera;
                const auto eye=camera.eye(),dir=camera.direction();
                const auto offset=eye-passage::schoolExit;
                if(schoolState.room.lobbyOpening()>0 && offset.z>0 && offset.z<4.f &&
                   std::abs(offset.x)<3.f && dir.z<.1f && !schoolState.room.escaped()) {
                    if(!military.initialized) {
                        military.initialized=military.room.initialize();
                        if(!military.initialized) { previewError=true;glfwSetWindowShouldClose(window,GLFW_TRUE);return; }
                    }
                    if(const auto arrival=military.room.barracksArrivalEye()) {
                        const auto to=*arrival+passage::barracksVector(offset);
                        const auto forward=passage::barracksVector(dir);
                        passage::opening(r,passage::view(eye,dir,w,h,50.f),eye,
                            {23.55f,1.75f,-21.26f},.80f,1.15f,[&] {
                                const auto vp=passage::view(to,forward,w,h);
                                military.room.draw(passage::cut(vp,{1,0,0,-arrival->x}),to,forward);
                            });
                        interactionHud::draw(r,w,h,L"");
                    }
                }
                pause.gradeScene(w,h);
                const double now=glfwGetTime();
                if(!pause.isPaused() && glfwGetWindowAttrib(window,GLFW_FOCUSED) && !schoolState.room.readingNotebook(camera)) {
                    const float dt=float(std::clamp(now-storyTime,0.,.05));
                    story.classroom(schoolState.room,camera,dt);
                    story.guide(schoolState.room.thought(camera),dt);
                    story.draw(r,w,h);
                }
                storyTime=now;
            };
            navigation.remotePlay = remotePlay;
            navigation.handleWindowShortcut = handlePlayModeShortcut;
            navigation.demoStop = std::exchange(checkpoint, 0);
            if (showTitle) {
                // After crossing the title door, hold white and reveal the classroom like other doors.
                navigation.drawEntrance = [&, revealStart = -1.0](int width, int height, float progress) mutable {
                    if (progress < 1.0f) return pause.drawSchoolEntrance(window, width, height, progress);
                    if (revealStart < 0.0) {
                        pause.drawSchoolEntrance(window, width, height, progress);
                        audio.selectMusic(RoomMusic::School);
                        revealStart = glfwGetTime();
                    }
                    const float remaining = doorRevealSeconds - static_cast<float>(glfwGetTime() - revealStart);
                    if (remaining <= 0.0f) return true;
                    pause.drawDoorLight(glm::smoothstep(0.0f, doorRevealSeconds, remaining));
                    return false;
                };
                showTitle = false;
            }
            result = school::runPreview(window, schoolState, {}, &navigation);
            if(previewError) return 1;
            remotePlay = navigation.remotePlay;
            if (navigation.demoStop > 0) {
                cursorRoom = 0;
                cursorStop = navigation.demoStop;
            }
            if (const int step = demo::stepForKey(navigation.requestedKey)) {
                stepStop(Map::School, step, demo::reached(schoolState.room));
            } else if (const auto map = mapForKey(navigation.requestedKey)) {
                activeMap = *map;
            } else if (result == 0 && schoolState.room.escaped() && !glfwWindowShouldClose(window)) {
                // Walking out of school enters the existing barracks flow without a hotkey.
                // Reset only the arrival pose; keep the military puzzle state on revisits.
                if (const auto arrival = military.room.barracksArrivalEye()) {
                    military.room.returnToBarracks();
                    const auto& cam=schoolState.camera;
                    military.player = Player{*arrival,MilitaryRoom::spawnYaw+cam.yaw,cam.pitch};
                    military.arrivalVelocity=passage::barracksVector(navigation.exitVelocity);
                    activeMap = Map::Military;
                }
            }
            break;
        }
        case Map::Military:
            if (const int point = std::exchange(checkpoint, 0)) {
                if (!rebuild(military)) return 1;
                if (const auto pose = demo::military(military.room, point)) place(military, *pose);
            } else if (const auto arrival = military.room.barracksArrivalEye();
                arrival && military.room.returnToBarracks()) {
                military.player = Player{*arrival, MilitaryRoom::spawnYaw};
            }
            result = run(window, military, activeMap, pause, remotePlay, story, nullptr, nullptr, officeVisited?nullptr:&office);
            if(activeMap==Map::Office && !military.destination && !officeVisited) {
                const auto d=passage::officeVector(military.player.viewDirection());
                office.room.arriving=true;
                office.arrivalVelocity=passage::officeVector(military.player.walkingVelocity());
                office.player=Player{passage::walkway+passage::officeVector(military.player.eyePosition()-passage::gate),
                                     std::atan2(d.x,-d.z),std::asin(glm::clamp(d.y,-1.f,1.f))};
            }
            break;
        case Map::OfficeStairs:
        case Map::OfficeRoad:
            office.room.arriving=false;
            office.player = Player{activeMap == Map::OfficeRoad ? office.room.startRoadTest() : office.room.startStairTest(),
                                   OfficeRoom::spawnYaw};
            activeMap = Map::Office;
            [[fallthrough]];
        case Map::Office:
            if (const int point = std::exchange(checkpoint, 0)) {
                if (!rebuild(office)) return 1;
                if (const auto pose = demo::office(office.room, point)) place(office, *pose);
            }
            officeVisited=true;
            result = run(window, office, activeMap, pause, remotePlay, story, &home);
            if (activeMap == Map::Home && !office.destination && office.room.escaped()) {
                const auto& road = office.room.corridor().roadPuzzles();
                home.arrivalVelocity=road.footVelocity;
                home.player = Player{HomeRoom::spawnEye + (road.eye() - road.homeThreshold), road.lookYaw, road.lookPitch};
            }
            break;
        case Map::HomeSummit:
            if (!home.initialized) {
                if (!home.room.initialize()) return 1;
                home.initialized = true;
            }
            home.player = Player{home.room.startFinaleSummitTest(), HomeRoom::finaleSummitYaw};
            activeMap = Map::Home;
            [[fallthrough]];
        case Map::Home:
            if (const int point = std::exchange(checkpoint, 0)) {
                if (!rebuild(home)) return 1;
                if (const auto pose = demo::home(home.room, point)) place(home, *pose);
            }
            // F4 and F5 show the same desk keepsakes as the walk in from the office.
            if (!office.initialized) {
                if (!office.room.initialize()) return 1;
                office.initialized = true;
            }
            result = run(window, home, activeMap, pause, remotePlay, story, nullptr, &office.room);
            if (!result && !glfwWindowShouldClose(window) && activeMap == Map::Home && home.room.creditsProgress() >= 1.f) {
                audio.selectMusic(RoomMusic::None);
                if (!pause.showEnding(window, updateAudioAndFitWindow)) return 1;
                return backToTitle;
            }
            break;
        case Map::Test: result = run(window, test, activeMap, pause, remotePlay, story); break;
        }
        if (result != 0) {
            return result;
        }
        const auto collect = [&](auto& scene) {
            if (const int point = std::exchange(scene.checkpoint, 0)) openStop(roomIndex(activeMap), point);
            if (const int step = std::exchange(scene.step, 0)) stepStop(activeMap, step, demo::reached(scene.room));
        };
        collect(military);
        collect(office);
        collect(home);
        if (pause.isPaused() && !glfwWindowShouldClose(window)) {
            pause.setPaused(false);
            if (!remotePlay) glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        }
    }
    return 0;
}

int runGame(GLFWwindow* window, Map activeMap, bool showTitle = false, bool remotePlay = false) {
    for (;;) {
        const int result = runSession(window, activeMap, showTitle, remotePlay);
        if (result != backToTitle) return result;
        if (glfwWindowShouldClose(window)) return 0;
        activeMap = Map::School;
        showTitle = true;
    }
}
}

int main(int argc, char* argv[]) {
    const std::string_view modeArgument = argc > 1 ? argv[1] : "";
    const bool remotePlay = modeArgument == "--remote";
    const Map startMap = modeArgument == "--test-room" ? Map::Test : Map::School;
    glfwSetErrorCallback([](int, const char* message) { std::cerr << message << '\n'; });
    if (!glfwInit()) {
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DECORATED, remotePlay ? GLFW_TRUE : GLFW_FALSE);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    const char* initialTitle = remotePlay ? "Out of Scale | Remote play" :
        (startMap == Map::Test ? lockedTitle : "Out of Scale");
    GLFWwindow* window = glfwCreateWindow(1024, 640, initialTitle, nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glewExperimental = GL_TRUE;
    const GLenum status = glewInit();
    int result = 1;
    if (status == GLEW_OK) {
        auto& audio = Audio::instance();
        if (!audio.initialize()) {
            std::cerr << "Audio initialization failed; continuing without audio\n";
        }
        if (remotePlay) fitRemoteWindow(window);
        else fitBorderlessWindow(window);
        glfwShowWindow(window);
        result = runGame(window, startMap, startMap == Map::School, remotePlay);
        audio.shutdown();
    } else {
        std::cerr << glewGetErrorString(status) << '\n';
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return result;
}
