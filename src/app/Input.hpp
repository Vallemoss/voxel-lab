// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_INPUT_HPP
#define VOXEL_LAB_INPUT_HPP

#include "player/BlockEditing.hpp"
#include "player/Hotbar.hpp"
#include "player/PlayerControls.hpp"
#include "render/Environment.hpp"
#include "terrain/ViewDistance.hpp"

struct GLFWwindow;
struct CameraState;

// Input settings and runtime state
struct InputState {
    Hotbar hotbar;
    bool toolHeld[4]{};
    bool toolPressed[4]{};
    bool barRequested=false,tabHeld=false;
    bool developer=false, studioFlight=false, invertY=false, toggleSprint=false;
    bool sprintLatched=false, shiftHeld=false;
    std::array<bool,9> slotKeys{};
    float mouseSensitivity = 0.10f; // Degrees per cursor unit.
    bool mouseCaptured = false;
    bool firstMouseSample = true;
    bool leftMouseWasDown = false;
    bool rightMouseWasDown = false;
    EditAction editAction = EditAction::None; // Reset and produced by each updateInput call
    BlockType placementType = BlockType::Grass;
    bool craftRequested=false,craftWasDown=false;
    int vegetationMode=2;bool vegetationWasDown=false;
    CollisionVector requestedVelocity{}; // Units/s; ground Y is zero, flight also permits vertical input
    double frameSeconds = 0.0; // Raw active time; the physics clock owns overload clamping
    SwimInput swim{};
    bool swimKeyWasDown = false;
    bool jumpRequested = false;
    bool jumpKeyWasDown = false;
    FlightTapState flightTap;
    bool flightEnabled=false,flightChanged=false;
    bool effectsEnabled=true,dayCycleEnabled=true,lightingEnabled=true,fogEnabled=true,skyEnabled=true;
    std::array<bool,5> visualKeys{};
    int viewDistance=DefaultViewChunks;
    bool viewDistanceWasDown=false;
    bool showChunkBorders=false,extendedStats=false,streamingStats=false,debugChordUsed=false;
    bool debugGWasDown=false,debugHWasDown=false,debugCWasDown=false,debugJWasDown=false;
    bool showStats = false;
    bool statsWasDown = false;
    bool largeStats = false;
    bool sizeWasDown = false;
    bool interpolationEnabled = true;
    bool interpolationKeyWasDown = false;
    bool resetRequested = false;
    bool resetKeyWasDown = false;
    bool focusLost = false;
    bool wasActive = false;
    double lastMouseX = 0.0;
    double lastMouseY = 0.0;
};

// Keep input alive at the same address until detachInput
void attachInput(GLFWwindow* window, InputState& input);
void detachInput(GLFWwindow* window, InputState& input);
// Returns false while this prototype should pause
bool updateInput(GLFWwindow* window, InputState& input, CameraState& camera,
                 double elapsedSeconds, int framebufferWidth, int framebufferHeight);

#endif
