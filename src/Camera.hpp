// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_CAMERA_HPP
#define VOXEL_LAB_CAMERA_HPP

#include <glm/glm.hpp>

// Camera pose and movement settings
struct CameraState {
    glm::vec3 position{2.0f, 1.5f, 3.0f};
    glm::vec3 worldUp{0.0f, 1.0f, 0.0f};
    float yawDegrees = 0.0f;
    float pitchDegrees = 0.0f;
    float moveSpeed = 3.0f; // World units per second.
};

void resetCameraPose(CameraState& camera);
glm::vec3 cameraForward(const CameraState& camera);
float cameraDeltaTime(double elapsedSeconds);
void moveCamera(CameraState& camera, const glm::vec3& movement, float deltaTime);
void rotateCamera(CameraState& camera, float yawDeltaDegrees, float pitchDeltaDegrees);

#endif
