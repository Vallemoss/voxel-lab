// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Camera.hpp"

#include <cmath>

// Reset pose: keep this position aligned with CameraState::position
void resetCameraPose(CameraState& camera) {
    camera.position = glm::vec3(6.0f, 5.0f, 8.0f);
    const glm::vec3 direction = glm::normalize(-camera.position);
    camera.yawDegrees = glm::degrees(std::atan2(direction.z, direction.x));
    camera.pitchDegrees = glm::degrees(std::asin(direction.y));
}

// Viewing direction
glm::vec3 cameraForward(const CameraState& camera) {
    const float yaw = glm::radians(camera.yawDegrees);
    const float pitch = glm::radians(camera.pitchDegrees);
    const glm::vec3 direction(
        std::cos(yaw) * std::cos(pitch),
        std::sin(pitch),
        std::sin(yaw) * std::cos(pitch));
    return glm::normalize(direction);
}

// Camera timing: cap interruptions to avoid large steps
float cameraDeltaTime(double elapsedSeconds) {
    return static_cast<float>(glm::clamp(elapsedSeconds, 0.0, 0.1));
}

// Normalized movement
void moveCamera(CameraState& camera, const glm::vec3& movement, float deltaTime) {
    const float length = glm::length(movement);
    if (length > 0.0f) {
        camera.position += (movement / length) * camera.moveSpeed * deltaTime;
    }
}

// Orientation: wrap yaw and limit pitch
void rotateCamera(CameraState& camera, float yawDeltaDegrees, float pitchDeltaDegrees) {
    camera.yawDegrees = std::remainder(camera.yawDegrees + yawDeltaDegrees, 360.0f);
    camera.pitchDegrees = glm::clamp(camera.pitchDegrees + pitchDeltaDegrees, -89.0f, 89.0f);
}
