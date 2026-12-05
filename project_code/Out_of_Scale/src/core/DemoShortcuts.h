#pragma once
// Demo shortcuts: number keys restart a room at one of its puzzles with the earlier ones
// already solved. Each stage drives the room's own interactions on a fresh room, so the
// puzzle that follows plays exactly as in a full run.
#include "../../rooms/home/HomePicture.h"
#include "../../rooms/home/HomeRoom.h"
#include "../../rooms/military/MilitaryRoom.h"
#include "../../rooms/office/OfficeRoom.h"
#include "../../rooms/school/SchoolRoom.h"
#include "../../rooms/shared/DemoKeys.h"

#include <cmath>
#include <optional>

namespace demo {
// The default pitch matches a fresh spawn, slightly below the horizon.
struct Pose { glm::vec3 eye; float yaw = 0, pitch = -0.2094395f; };

inline Pose facing(glm::vec3 eye, glm::vec3 target) {
    const auto d = glm::normalize(target - eye);
    return {eye, std::atan2(d.x, -d.z), std::asin(glm::clamp(d.y, -1.f, 1.f))};
}

// How many stops each room offers; other rooms ignore the number keys.
template<class Room> inline constexpr int stops = 0;
template<> inline constexpr int stops<MilitaryRoom> = militaryStops;
template<> inline constexpr int stops<OfficeRoom> = officeStops;
template<> inline constexpr int stops<HomeRoom> = homeStops;

// The furthest stop the room's state has already reached, so PageDown after playing a puzzle
// through goes on from there instead of back to the room's first stop.
inline int reached(const school::SchoolRoom& room) {
    if (room.corridorDoorReady() || room.corridorBridgeReady()) return 6;
    if (room.cupboardOpen()) return 5;
    if (room.stairsReady()) return 4;
    return room.projectorAligned() ? 3 : 1;
}
inline int reached(const MilitaryRoom& room) {
    const auto state = room.exitState();
    return state == MilitaryRoom::ExitState::Locked ? 1 : state == MilitaryRoom::ExitState::Open ? 2 : 3;
}
inline int reached(const OfficeRoom& room) {
    using Road = OfficeRoadPuzzles::Stage;
    const auto& corridor = room.corridor();
    const auto& road = corridor.roadPuzzles();
    if (road.started) return road.stage >= Road::Desk ? 10 : road.stage >= Road::Billboard ? 9 : 8;
    if (corridor.busy()) return 7;
    if (corridor.guardViewed() || corridor.exitAngle() > 0) return 6;
    if (corridor.holdingLamp() || corridor.lampOnFloor()) return 5;
    if (corridor.roomUnlocked()) return 4;
    if (room.phase() == OfficeRoom::Phase::Corridor) return 3;
    return room.actionCount() >= OfficeRoom::approachSteps - 1 ? 2 : 1;
}
inline int reached(const HomeRoom& room) {
    if (room.exitState() != HomeRoom::ExitState::Explore) return 4;
    if (room.hallOpen()) return 3;
    return room.keyTaken() ? 2 : 1;
}

// 1 lockers, 2 television, 3 moon-shadow bridge.
inline std::optional<Pose> military(MilitaryRoom& room, int point) {
    if (point < 1 || point > militaryStops) return std::nullopt;
    auto aim = [&](glm::vec3 eye, glm::vec3 target) { room.interact(eye, glm::normalize(target - eye)); };
    auto settle = [&] { for (int i = 0; i < 120; ++i) room.update(1.f / 60, MilitaryRoom::spawnEye); };
    settle();
    if (point == 1) return Pose{MilitaryRoom::spawnEye, MilitaryRoom::spawnYaw};
    // The steel plate on the pressure pads opens the equipment cabinet holding the gas mask.
    aim({8.9f, 1.65f, -4.05f}, {8.9f, .04f, -4.05f});
    aim({11.1f, 1.65f, -3.05f}, {11.1f, .20f, -6.55f});
    settle();
    auto putAway = [&](glm::vec3 pickEye, glm::vec3 item, float lockerX, float shelfY) {
        aim(pickEye, item);
        aim({lockerX, shelfY + .04f, -1.45f}, {lockerX, shelfY, -1.075f});
        settle();
    };
    putAway(MilitaryRoom::spawnEye, {4.8f, .725f, -5.95f}, 11.625f, 2.0862f);
    putAway({2.8f, 1.65f, -4.4f}, {7.3f, .28f, -4.45f}, 11.90f, 2.451f);
    putAway({15.55f, .6f, -5.94f}, {15.55f, .4912f, -8.94f}, 12.16f, .456f);
    const glm::vec3 television{14.7f, .54f, -5.2f};
    if (point == 2) return facing({11.2f, 1.65f, -5.2f}, television);
    // Enlarge the television and walk into the screen.
    aim({13.4f, 1.65f, -5.2f}, television);
    aim({8.5f, 1.65f, -5.2f}, {14.f, 1.6f, -5.2f});
    settle();
    const auto clearing = room.resolveMovement({11.7f, 1.65f, -5.2f}, {11.9f, 1.65f, -5.2f}, {1, 0, 0});
    return facing(clearing, {159.673f, 33.334f, 136.524f});
}

namespace office_steps {
inline void tick(OfficeRoom& room, float seconds, glm::vec3 eye = {}, glm::vec3 direction = {0, 0, -1}) {
    bool grounded = false;
    for (int i = 0; i < int(seconds * 60) + 1; ++i) {
        room.update(1.f / 60, eye, direction);
        if (eye == glm::vec3{}) room.resolveMovement(eye, eye, &grounded);
    }
}
// Walk on the floor towards a waypoint as the player would.
inline glm::vec3 walk(OfficeRoom& room, glm::vec3 eye, glm::vec3 target) {
    bool grounded = false;
    for (int frame = 0; frame < 2400 && glm::length(glm::vec2(target.x - eye.x, target.z - eye.z)) > .05f; ++frame) {
        const auto offset = target - eye;
        auto delta = glm::normalize(glm::vec3(offset.x, 0, offset.z)) *
                     std::min(4.f / 60, glm::length(glm::vec2(offset.x, offset.z)));
        delta.y = -4.9f / 3600;
        eye = room.resolveMovement(eye, eye + delta, &grounded);
        room.update(1.f / 60, eye, glm::normalize(glm::vec3(offset.x, 0, offset.z)));
    }
    return eye;
}
} // namespace office_steps

// 1 office, 2 last task before the twin room, 3 stairwell, 4 facility moon, 5 work lamp,
// 6 CCTV wall, 7 rear-view mirror, 8 broken bridge, 9 billboard, 10 desk and front door.
inline std::optional<Pose> office(OfficeRoom& room, int point) {
    using namespace office_steps;
    if (point < 1 || point > officeStops) return std::nullopt;
    if (point == 1) return Pose{OfficeRoom::spawnEye, OfficeRoom::spawnYaw};
    if (point == 2) {
        // The ten office tasks in order: chair, monitor, lamp, printer, files, coffee, stamp, shredder, calendar, board.
        const glm::vec3 eyes[]{{0, 1.65f, 5.1f}, {1.8f, 1.65f, 3.3f}, {.95f, 1.65f, .45f}, {-3.5f, 1.65f, 1.6f},
                               {-3.4f, 1.65f, 3.6f}, {3.3f, 1.65f, 3.5f}, {-1.85f, 1.65f, 3.35f},
                               {-3.55f, 1.65f, 5.62f}, {-2.7f, 1.65f, 6.2f}, {4.12f, 1.65f, .92f}};
        const glm::vec3 targets[]{{0, .7f, 3.4f}, {0, 1.15f, 2.09f}, {.95f, 1.2f, 1.9f}, {-5.05f, 1.4f, 1.6f},
                                  {-4.8f, 1.3f, 3.6f}, {4.8f, 1.1f, 3.5f}, {-.88f, .88f, 2.43f},
                                  {-5.04f, 1.73f, 5.62f}, {-2.7f, 1.85f, 7.82f}, {5.83f, 1.72f, .92f}};
        for (int i = 0; i < 9; ++i) {
            room.interact(eyes[i], glm::normalize(targets[i] - eyes[i]));
            tick(room, i == 0 ? 6.6f : i == 5 ? 6.f : 2.4f);
        }
        return facing(eyes[9], targets[9]);
    }
    if (point >= 7) {
        const auto eye = room.startDriveTest(point - 7);
        return Pose{eye, OfficeRoom::spawnYaw};
    }
    auto eye = room.startStairTest();
    if (point == 3) return Pose{eye, OfficeRoom::spawnYaw};
    // One full loop of the stairwell unlocks the facility room.
    for (float station : {36.f, 72.f, 108.f, 114.2f}) eye = walk(room, eye, OfficeCorridor::point(station));
    if (point == 4) return facing(eye, OfficeCorridor::doorHandle(eye));
    eye = walk(room, eye, OfficeCorridor::point(118.5f));
    eye = walk(room, eye, OfficeCorridor::point(OfficeCorridor::routeLength + OfficeCorridor::lampStation - .9f, -.45f));
    if (point == 5) return facing(eye, OfficeCorridor::ceilingLamp(eye));
    // Carry the lamp to the hidden exit, light it up, open it and enter the guard room.
    room.interact(eye, glm::normalize(OfficeCorridor::ceilingLamp(eye) - eye));
    eye = walk(room, eye, {officeStairSpace::exitX, eye.y, -35.25f});
    const auto exitAim = glm::normalize(OfficeCorridor::exitTarget(eye) - eye);
    tick(room, 2.f, eye, exitAim);
    room.interact(eye, exitAim);
    tick(room, 2.5f, eye, exitAim);
    for (const auto& to : {glm::vec3{officeStairSpace::exitX, 0, -38.1f},
                           glm::vec3{officeStairSpace::exitX, 0, officeOverlook::guardEntryZ},
                           glm::vec3{officeOverlook::guardCenter, 0, officeOverlook::guardEntryZ},
                           glm::vec3{officeOverlook::guardCenter, 0, officeOverlook::guardExitZ}})
        eye = walk(room, eye, {to.x, eye.y, to.z});
    return Pose{eye, glm::pi<float>(), 0}; // Facing the CCTV wall above the desk.
}

// 1 bedroom, 2 owl keyhole, 3 memory hall, 4 final exit.
inline std::optional<Pose> home(HomeRoom& room, int point) {
    if (point == 1) return Pose{HomeRoom::spawnEye, HomeRoom::spawnYaw};
    if (point == 2) return facing(room.startKeyholeDemo(), home_picture::canvasCenter);
    if (point == 3) return Pose{room.startHallDemo(), glm::pi<float>()};
    if (point == 4) return Pose{room.startFinaleSummitTest(), HomeRoom::finaleSummitYaw};
    return std::nullopt;
}
} // namespace demo
