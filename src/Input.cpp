// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Input.hpp"
#include "Camera.hpp"

#include <GLFW/glfw3.h>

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
void applyControls(GLFWwindow* window, InputState& input, CameraState& camera, float deltaTime) {
    const bool leftMouseDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    const bool rightMouseDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    const bool leftPressed = leftMouseDown && !input.leftMouseWasDown;
    const bool rightPressed = rightMouseDown && !input.rightMouseWasDown;
    const bool captureWasActive = input.mouseCaptured;
    const bool escapeDown = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
    const bool resetDown = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;

    const bool resetPressed = resetDown && !input.resetKeyWasDown;

    if (escapeDown) {
        setMouseCapture(window, input, false);
    } else if (leftPressed) {
        setMouseCapture(window, input, true);
    }
    input.leftMouseWasDown = leftMouseDown;
    input.rightMouseWasDown = rightMouseDown;
    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) input.placementType = BlockType::Grass;
    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) input.placementType = BlockType::Dirt;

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

    // View-relative movement and world-vertical Space/Shift
    const glm::vec3 forward = cameraForward(camera);
    const glm::vec3 right = glm::normalize(glm::cross(forward, camera.worldUp));
    glm::vec3 movement(0.0f);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) movement += forward;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) movement -= forward;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) movement += right;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) movement -= right;
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) movement += camera.worldUp;
    const bool shiftDown = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
    if (shiftDown) movement -= camera.worldUp;
    const float length = glm::length(movement);
    if (length > 0.0f) {
        const glm::vec3 displacement = (movement / length) * camera.moveSpeed * deltaTime;
        input.requestedMove = {displacement.x, displacement.y, displacement.z};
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
    input.requestedMove = {};
    input.resetRequested = false;
    glfwSetWindowFocusCallback(window, nullptr);
    glfwSetWindowUserPointer(window, nullptr);
}

// Activity and frame input
bool updateInput(GLFWwindow* window, InputState& input, CameraState& camera, double elapsedSeconds, int framebufferWidth, int framebufferHeight) {
    input.editAction = EditAction::None;
    input.requestedMove = {};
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
    }
    input.wasActive = true;
    if (elapsedSeconds > 0.1) {
        input.firstMouseSample = true;
    }
    applyControls(window, input, camera, cameraDeltaTime(elapsedSeconds));
    return true;
}