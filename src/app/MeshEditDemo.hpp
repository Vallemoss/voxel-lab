// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_MESH_EDIT_DEMO_HPP
#define VOXEL_LAB_MESH_EDIT_DEMO_HPP

struct GLFWwindow;
struct World;

// Optional development-only key edges; no renderer ownership or gameplay selection
struct MeshEditDemoState {
    bool previous[4] = {};
};

void updateMeshEditDemo(GLFWwindow* window, MeshEditDemoState& demo, World& world);

#endif