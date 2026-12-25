// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Input.hpp"
#include "Camera.hpp"
#include "diagnostics/DebugView.hpp"
#include "render/SceneSpace.hpp"

#include <GLFW/glfw3.h>
#include <cmath>

namespace {

// Cursor capture
void setMouseCapture(GLFWwindow* window, InputState& input, bool captured) {
    if (input.mouseCaptured == captured) {
        return;
    }
    input.mouseCaptured = captured;
    input.firstMouseSample = true;
    glfwSetInputMode(window, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    if (glfwRawMouseMotionSupported() == GLFW_TRUE) {
        glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, captured ? GLFW_TRUE : GLFW_FALSE);
    }
}

// Focus-loss tracking
void onWindowFocus(GLFWwindow* window, int focused) {
    auto* input = static_cast<InputState*>(glfwGetWindowUserPointer(window));
    if (input != nullptr && focused == GLFW_FALSE) {
        input->focusLost = true;
    }
}

// Mouse look
void applyMouseLook(InputState& input, CameraState& camera, double x, double y) {
    if (!input.mouseCaptured) {
        return;
    }
    if (input.firstMouseSample) {
        input.lastMouseX = x;
        input.lastMouseY = y;
        input.firstMouseSample = false;
        return;
    }
    const float dx = static_cast<float>(x - input.lastMouseX);
    const float dy = static_cast<float>(input.lastMouseY - y);
    input.lastMouseX = x;
    input.lastMouseY = y;
    rotateCamera(camera, dx * input.mouseSensitivity, dy * input.mouseSensitivity);
}

// Capture, reset and movement controls
void applyControls(GLFWwindow* window, InputState& input, CameraState& camera) {
    const bool leftMouseDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    const bool rightMouseDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    const bool leftPressed = leftMouseDown && !input.leftMouseWasDown;
    const bool rightPressed = rightMouseDown && !input.rightMouseWasDown;
    const bool captureWasActive = input.mouseCaptured;
    const bool escapeDown = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
    const bool resetDown = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;

    const bool resetPressed = resetDown && !input.resetKeyWasDown;
    const bool jumpDown = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
    const bool jumpPressed = jumpDown && !input.jumpKeyWasDown;
    input.jumpKeyWasDown = jumpDown;
    const std::array<int,5> visualCodes{GLFW_KEY_F5,GLFW_KEY_F6,GLFW_KEY_F7,GLFW_KEY_F8,GLFW_KEY_F11};
    std::array<bool*,5> visualValues{&input.effectsEnabled,&input.dayCycleEnabled,&input.lightingEnabled,&input.fogEnabled,&input.skyEnabled};
    for(std::size_t i=0;i<visualCodes.size();++i){
        const bool down=glfwGetKey(window,visualCodes[i])==GLFW_PRESS;
        if(down && !input.visualKeys[i])*visualValues[i]=!*visualValues[i];
        input.visualKeys[i]=down;
    }
    const bool vegetationDown=glfwGetKey(window,GLFW_KEY_F2)==GLFW_PRESS;
    if(vegetationDown&&!input.vegetationWasDown)input.vegetationMode=(input.vegetationMode+1)%3;
    input.vegetationWasDown=vegetationDown;
    const bool viewDown=glfwGetKey(window,GLFW_KEY_F12)==GLFW_PRESS;
    if(viewDown&&!input.viewDistanceWasDown)input.viewDistance=nextViewDistance(input.viewDistance,glfwGetKey(window,GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS||glfwGetKey(window,GLFW_KEY_RIGHT_SHIFT)==GLFW_PRESS);
    input.viewDistanceWasDown=viewDown;
    const bool statsDown = glfwGetKey(window, GLFW_KEY_F3) == GLFW_PRESS;
    if(statsDown&&!input.statsWasDown)input.debugChordUsed=false;
    const bool g=glfwGetKey(window,GLFW_KEY_G)==GLFW_PRESS,h=glfwGetKey(window,GLFW_KEY_H)==GLFW_PRESS,c=glfwGetKey(window,GLFW_KEY_C)==GLFW_PRESS;
    if(statsDown&&g&&!input.debugGWasDown){input.showChunkBorders=!input.showChunkBorders;input.debugChordUsed=true;}
    if(statsDown&&h&&!input.debugHWasDown){input.extendedStats=!input.extendedStats;input.showStats=true;input.debugChordUsed=true;}
    if(statsDown&&c&&!input.debugCWasDown){
        auto world=renderToWorldPoint({camera.position.x,camera.position.y,camera.position.z});auto forward=cameraForward(camera);
        auto text="Camera "+formatDebugView(inspectDebugView(world,{forward.x,forward.y,forward.z},camera.pitchDegrees));
        glfwSetClipboardString(window,text.c_str());input.debugChordUsed=true;
    }
    if(!statsDown&&input.statsWasDown&&!input.debugChordUsed)input.showStats=!input.showStats;
    input.debugGWasDown=g;input.debugHWasDown=h;input.debugCWasDown=c;
    input.statsWasDown = statsDown;
    const bool sizeDown = glfwGetKey(window, GLFW_KEY_F4) == GLFW_PRESS;
    if (sizeDown && !input.sizeWasDown) {
        input.largeStats = !input.largeStats;
        input.showStats = true;
    }
    input.sizeWasDown = sizeDown;
    const bool interpolationDown = glfwGetKey(window, GLFW_KEY_F10) == GLFW_PRESS;
    if (interpolationDown && !input.interpolationKeyWasDown) input.interpolationEnabled = !input.interpolationEnabled;
    input.interpolationKeyWasDown = interpolationDown;

    if (escapeDown) {
        setMouseCapture(window, input, false);
    } else if (leftPressed) {
        setMouseCapture(window, input, true);
    }
    input.leftMouseWasDown = leftMouseDown;
    input.rightMouseWasDown = rightMouseDown;
    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) input.placementType = BlockType::Grass;
    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) input.placementType = BlockType::Dirt;

    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) input.placementType = BlockType::Stone;
    constexpr std::array<BlockType,5> materials{BlockType::Cobblestone,BlockType::OakPlanks,BlockType::OakLog,BlockType::Sand,BlockType::Gravel};
    for(int i=0;i<5;++i)if(glfwGetKey(window,GLFW_KEY_4+i)==GLFW_PRESS)input.placementType=materials[i];
    const bool craftDown=glfwGetKey(window,GLFW_KEY_P)==GLFW_PRESS;
    input.craftRequested=craftDown&&!input.craftWasDown;input.craftWasDown=craftDown;

    // Capture/escape/reset transitions and two-button chords never request a world edit
    if (captureWasActive && input.mouseCaptured && !resetPressed && !(leftMouseDown && rightMouseDown)) {
        if (leftPressed) input.editAction = EditAction::Break;
        else if (rightPressed) input.editAction = EditAction::Place;
    }

    if (resetPressed) {
        input.resetRequested = true;
        input.firstMouseSample = true;
    }
    input.resetKeyWasDown = resetDown;
    if (!input.mouseCaptured) {
        return;
    }

    double mouseX = 0.0;
    double mouseY = 0.0;
    glfwGetCursorPos(window, &mouseX, &mouseY);
    applyMouseLook(input, camera, mouseX, mouseY);

    // Ground-plane movement ignores pitch; only a fresh captured Space press requests a jump
    input.jumpRequested = captureWasActive && input.mouseCaptured && !resetPressed && jumpPressed;
    const float yaw = glm::radians(camera.yawDegrees);
    const glm::vec3 forward(std::cos(yaw), 0.0f, std::sin(yaw));
    const glm::vec3 right = glm::normalize(glm::cross(forward, camera.worldUp));
    glm::vec3 movement(0.0f);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) movement += forward;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) movement -= forward;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) movement += right;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) movement -= right;
    const float length = glm::length(movement);
    if (length > 0.0f) {
        const glm::vec3 velocity = (movement / length) * static_cast<float>(PlayerWalkSpeed);
        input.requestedVelocity = {velocity.x, 0.0, velocity.z};
    }
}

} // namespace

// Window association: the application owns InputState
void attachInput(GLFWwindow* window, InputState& input) {
    glfwSetWindowUserPointer(window, &input);
    glfwSetWindowFocusCallback(window, onWindowFocus);
}

// Release capture and detach window callbacks
void detachInput(GLFWwindow* window, InputState& input) {
    setMouseCapture(window, input, false);
    input.editAction = EditAction::None;
    input.requestedVelocity = {};
    input.frameSeconds = 0.0;
    input.jumpRequested = false;
    input.resetRequested = false;
    glfwSetWindowFocusCallback(window, nullptr);
    glfwSetWindowUserPointer(window, nullptr);
}

// Activity and frame input
bool updateInput(GLFWwindow* window, InputState& input, CameraState& camera, double elapsedSeconds, int framebufferWidth, int framebufferHeight) {
    input.editAction = EditAction::None;
    input.requestedVelocity = {};
    input.frameSeconds = 0.0;
    input.jumpRequested = false;
    input.resetRequested = false;
    if (input.focusLost) {
        setMouseCapture(window, input, false);
        input.focusLost = false;
        input.wasActive = false;
    }
    const bool hasFocus = glfwGetWindowAttrib(window, GLFW_FOCUSED) == GLFW_TRUE;
    const bool minimized = glfwGetWindowAttrib(window, GLFW_ICONIFIED) == GLFW_TRUE;
    if (!hasFocus || minimized || framebufferWidth <= 0 || framebufferHeight <= 0) {
        setMouseCapture(window, input, false);
        input.firstMouseSample = true;
        input.wasActive = false;
        return false;
    }
    // Restart sampling and absorb activation input on resume
    if (!input.wasActive) {
        elapsedSeconds = 0.0;
        input.firstMouseSample = true;
        input.leftMouseWasDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        input.rightMouseWasDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
        input.resetKeyWasDown = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
        input.jumpKeyWasDown = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
        input.viewDistanceWasDown=glfwGetKey(window,GLFW_KEY_F12)==GLFW_PRESS;
        input.statsWasDown = glfwGetKey(window, GLFW_KEY_F3) == GLFW_PRESS;
        input.sizeWasDown = glfwGetKey(window, GLFW_KEY_F4) == GLFW_PRESS;
        input.interpolationKeyWasDown = glfwGetKey(window, GLFW_KEY_F10) == GLFW_PRESS;
    }
    input.wasActive = true;
    if (elapsedSeconds > 0.1) {
        input.firstMouseSample = true;
    }
    input.frameSeconds = elapsedSeconds;
    applyControls(window, input, camera);
    return true;
}
