// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Input.hpp"
#include "Camera.hpp"
#include "player/PlayerControls.hpp"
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
    if(!captured)input.sprintLatched=false;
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
    rotateCamera(camera, dx * input.mouseSensitivity, dy * input.mouseSensitivity * (input.invertY?-1.f:1.f));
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

    const bool resetPressed = input.developer && resetDown && !input.resetKeyWasDown;
    const bool jumpDown = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
    const bool ctrlDown=glfwGetKey(window,GLFW_KEY_LEFT_CONTROL)==GLFW_PRESS ||
                        glfwGetKey(window,GLFW_KEY_RIGHT_CONTROL)==GLFW_PRESS;
    const bool swimPressed=ctrlDown && !input.swimKeyWasDown;
    input.swimKeyWasDown=ctrlDown;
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
    const bool g=glfwGetKey(window,GLFW_KEY_G)==GLFW_PRESS,h=glfwGetKey(window,GLFW_KEY_H)==GLFW_PRESS,c=glfwGetKey(window,GLFW_KEY_C)==GLFW_PRESS,j=glfwGetKey(window,GLFW_KEY_J)==GLFW_PRESS;
    if(statsDown&&g&&!input.debugGWasDown){input.showChunkBorders=!input.showChunkBorders;input.debugChordUsed=true;}
    if(statsDown&&h&&!input.debugHWasDown){input.extendedStats=!input.extendedStats;input.showStats=true;input.debugChordUsed=true;}
    if(statsDown&&j&&!input.debugJWasDown){input.streamingStats=!input.streamingStats;input.showStats=true;input.debugChordUsed=true;}
    if(statsDown&&c&&!input.debugCWasDown){
        auto world=renderToWorldPoint({camera.position.x,camera.position.y,camera.position.z});auto forward=cameraForward(camera);
        auto text="Camera "+formatDebugView(inspectDebugView(world,{forward.x,forward.y,forward.z},camera.pitchDegrees));
        glfwSetClipboardString(window,text.c_str());input.debugChordUsed=true;
    }
    if(!statsDown&&input.statsWasDown&&!input.debugChordUsed)input.showStats=!input.showStats;
    input.debugGWasDown=g;input.debugHWasDown=h;input.debugCWasDown=c;input.debugJWasDown=j;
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
    for(unsigned i=0;i<9;++i) {
        const bool down=glfwGetKey(window,GLFW_KEY_1+int(i))==GLFW_PRESS;
        if(down&&!input.slotKeys[i]&&input.mouseCaptured&&captureWasActive)input.hotbar.select(i);
        input.slotKeys[i]=down;
    }
    input.placementType=input.hotbar.block();
    const bool craftDown=glfwGetKey(window,GLFW_KEY_P)==GLFW_PRESS;
    constexpr int toolKeys[]{GLFW_KEY_T,GLFW_KEY_V,GLFW_KEY_K,GLFW_KEY_B};
    for(int k=0;k<4;++k){
        const bool down=glfwGetKey(window,toolKeys[k])==GLFW_PRESS;
        input.toolPressed[k]=down&&!input.toolHeld[k]&&captureWasActive&&input.mouseCaptured;
        input.toolHeld[k]=down;
    }
    const bool tab=glfwGetKey(window,GLFW_KEY_TAB)==GLFW_PRESS;
    input.barRequested=tab&&!input.tabHeld&&captureWasActive&&input.mouseCaptured;
    input.tabHeld=tab;
    input.craftRequested=captureWasActive&&input.mouseCaptured&&craftDown&&!input.craftWasDown;input.craftWasDown=craftDown;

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
        input.flightTap={};
        return;
    }
    if(input.developer && !input.studioFlight && flightDoubleTap(input.flightTap,jumpPressed,input.frameSeconds,captureWasActive&&!resetPressed)) {
        input.flightEnabled=!input.flightEnabled;input.flightChanged=true;
    }

    double mouseX = 0.0;
    double mouseY = 0.0;
    glfwGetCursorPos(window, &mouseX, &mouseY);
    applyMouseLook(input, camera, mouseX, mouseY);

    // Captured movement, jump edges and double-tap flight controls
    input.jumpRequested = captureWasActive && input.mouseCaptured && !resetPressed && jumpPressed && !input.flightChanged && !input.flightEnabled;
    const bool shiftDown=glfwGetKey(window,GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS||glfwGetKey(window,GLFW_KEY_RIGHT_SHIFT)==GLFW_PRESS;
    const int forward=(glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS)-(glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS);
    const int strafe=(glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS)-(glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS);
    if(captureWasActive && !resetPressed && !input.flightChanged && !input.flightEnabled)
        input.swim={swimPressed,glm::radians(double(camera.pitchDegrees)),forward};
    if(input.toggleSprint && captureWasActive && shiftDown && !input.shiftHeld && !viewDown && !input.flightEnabled)
        input.sprintLatched=!input.sprintLatched;
    input.shiftHeld=shiftDown;
    if(input.flightEnabled)input.sprintLatched=false;
    const bool sprint=input.toggleSprint?input.sprintLatched:shiftDown&&!viewDown;
    input.requestedVelocity=input.flightEnabled
        ? flightMovement(glm::radians(double(camera.yawDegrees)),forward,strafe,int(jumpDown)-int(shiftDown&&!viewDown))
        : horizontalMovement(glm::radians(double(camera.yawDegrees)),forward,strafe,sprint);
    if(input.studioFlight)for(auto& v:input.requestedVelocity)v*=2;

}

} // namespace

// Window association: the application owns InputState
void attachInput(GLFWwindow* window, InputState& input) {
    glfwSetWindowUserPointer(window, &input);
    glfwSetWindowFocusCallback(window, onWindowFocus);
    glfwSetScrollCallback(window,[](GLFWwindow* w,double,double y){
        auto* state=static_cast<InputState*>(glfwGetWindowUserPointer(w));
        if(state&&state->mouseCaptured&&glfwGetWindowAttrib(w,GLFW_FOCUSED)==GLFW_TRUE) {
            state->hotbar.scroll(y);state->placementType=state->hotbar.block();
        }
    });
}

// Release capture and detach window callbacks
void detachInput(GLFWwindow* window, InputState& input) {
    setMouseCapture(window, input, false);
    for(auto& key:input.toolPressed)key=false;
    input.barRequested=input.craftRequested=false;
    input.editAction = EditAction::None;
    input.requestedVelocity = {};
    input.frameSeconds = 0.0;
    input.swim={};
    input.jumpRequested = false;
    input.flightChanged=false;
    input.resetRequested = false;
    glfwSetScrollCallback(window,nullptr);
    glfwSetWindowFocusCallback(window, nullptr);
    glfwSetWindowUserPointer(window, nullptr);
}

// Activity and frame input
bool updateInput(GLFWwindow* window, InputState& input, CameraState& camera, double elapsedSeconds, int framebufferWidth, int framebufferHeight) {
    for(auto& key:input.toolPressed)key=false;
    input.barRequested=input.craftRequested=false;
    input.editAction = EditAction::None;
    input.requestedVelocity = {};
    input.frameSeconds = 0.0;
    input.swim={};
    input.jumpRequested = false;
    input.flightChanged=false;
    input.resetRequested = false;
    if (input.focusLost) {
        setMouseCapture(window, input, false);
        input.focusLost = false;
        input.wasActive = false;
        input.flightTap={};
    }
    const bool hasFocus = glfwGetWindowAttrib(window, GLFW_FOCUSED) == GLFW_TRUE;
    const bool minimized = glfwGetWindowAttrib(window, GLFW_ICONIFIED) == GLFW_TRUE;
    if (!hasFocus || minimized || framebufferWidth <= 0 || framebufferHeight <= 0) {
        setMouseCapture(window, input, false);
        input.firstMouseSample = true;
        input.wasActive = false;
        input.flightTap={};
        return false;
    }
    // Restart sampling and absorb activation input on resume
    if (!input.wasActive) {
        elapsedSeconds = 0.0;
        input.firstMouseSample = true;
        input.leftMouseWasDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        input.rightMouseWasDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
        input.resetKeyWasDown = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
        input.swimKeyWasDown=glfwGetKey(window,GLFW_KEY_LEFT_CONTROL)==GLFW_PRESS ||
                             glfwGetKey(window,GLFW_KEY_RIGHT_CONTROL)==GLFW_PRESS;
        input.jumpKeyWasDown = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
        for(unsigned i=0;i<9;++i)input.slotKeys[i]=glfwGetKey(window,GLFW_KEY_1+int(i))==GLFW_PRESS;
        input.viewDistanceWasDown=glfwGetKey(window,GLFW_KEY_F12)==GLFW_PRESS;
        input.statsWasDown = glfwGetKey(window, GLFW_KEY_F3) == GLFW_PRESS;
        input.sizeWasDown = glfwGetKey(window, GLFW_KEY_F4) == GLFW_PRESS;
        input.interpolationKeyWasDown = glfwGetKey(window, GLFW_KEY_F10) == GLFW_PRESS;
    }
    input.wasActive = true;
    if (elapsedSeconds > 0.1) {
        input.firstMouseSample = true;
    }
    input.hotbar.advance(elapsedSeconds);
    input.frameSeconds = elapsedSeconds;
    applyControls(window, input, camera);
    return true;
}
