// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "BlockEditing.hpp"
#include "world/World.hpp"
#include "world/Torch.hpp"
#include "world/TorchSupport.hpp"
#include "PlayerView.hpp"
#include <limits>
#include <new>
#include <sstream>

namespace {

bool unitFace(const GridPosition& normal) {
    return ((normal.x == -1 || normal.x == 1) && normal.y == 0 && normal.z == 0)
        || ((normal.y == -1 || normal.y == 1) && normal.x == 0 && normal.z == 0)
        || ((normal.z == -1 || normal.z == 1) && normal.x == 0 && normal.y == 0);
}

bool editableMaterial(BlockType type) {
    return isOpaqueFullCube(type)||isTorch(type);
}

bool containsCamera(const GridPosition& block, const RayVector& camera) {
    const int center[3] = {block.x, block.y, block.z};
    for (int axis = 0; axis < 3; ++axis) {
        if (camera[axis] < static_cast<double>(center[axis]) - 0.5
            || camera[axis] > static_cast<double>(center[axis]) + 0.5) return false;
    }
    return true; // Include the boundary, not only the open interior
}

EditStatus selectionStatus(RaycastStatus status) {
    switch (status) {
        case RaycastStatus::Hit: return EditStatus::Applied;
        case RaycastStatus::NoHit: return EditStatus::NoTarget;
        case RaycastStatus::RegionMissing: return EditStatus::RegionMissing;
        case RaycastStatus::CoordinateOutOfRange: return EditStatus::CoordinateOutOfRange;
        case RaycastStatus::TraversalLimit: return EditStatus::TraversalLimit;
        default: return EditStatus::InvalidRay;
    }
}

const char* statusName(EditStatus status) {
    switch (status) {
        case EditStatus::NoAction: return "no action";
        case EditStatus::Applied: return "applied";
        case EditStatus::NoTarget: return "no target in reach";
        case EditStatus::RegionMissing: return "region data is missing";
        case EditStatus::InvalidRay: return "invalid ray or query parameters";
        case EditStatus::TraversalLimit: return "ray cell budget exhausted";
        case EditStatus::CoordinateOutOfRange: return "coordinate out of range";
        case EditStatus::InitialCellSolid: return "ray starts in a solid cell";
        case EditStatus::InvalidFace: return "no usable entry face";
        case EditStatus::Occupied: return "placement cell is occupied";
        case EditStatus::CameraOverlap: return "placement would contain or touch the camera";
        case EditStatus::PlayerOverlap: return "placement would overlap the player body";
        case EditStatus::ViewOverlap: return "placement would overlap the displayed player body";
        case EditStatus::InvalidPlayerView: return "player view is unavailable";
        case EditStatus::InvalidPlayerBody: return "invalid player body";
        case EditStatus::InvalidMaterial: return "material is not placeable";
        case EditStatus::InvalidAction: return "unknown action";
        case EditStatus::AllocationFailed: return "CPU allocation failed before the write";
        default: return "World rejected the write";
    }
}

} // namespace

bool adjacentBlockPosition(const GridPosition& block, const GridPosition& normal, GridPosition& result) {
    if (!unitFace(normal)) return false;
    const long long x = static_cast<long long>(block.x) + normal.x;
    const long long y = static_cast<long long>(block.y) + normal.y;
    const long long z = static_cast<long long>(block.z) + normal.z;
    const long long low = std::numeric_limits<int>::min(), high = std::numeric_limits<int>::max();
    if (x < low || x > high || y < low || y > high || z < low || z > high) return false;
    result = {static_cast<int>(x), static_cast<int>(y), static_cast<int>(z)};
    return true;
}

namespace {

EditResult applyEdit(World& world, EditAction action, const RayVector& origin, const RayVector& direction,
                     BlockType material, double reach, std::size_t maxCells, const Aabb* protectedBody, const Aabb* protectedView = nullptr) {
    EditResult result;
    result.action = action;
    if (action == EditAction::None) return result;
    if (action != EditAction::Break && action != EditAction::Place) {
        result.status = EditStatus::InvalidAction;
        return result;
    }
    if (action == EditAction::Place && !editableMaterial(material)) {
        result.status = EditStatus::InvalidMaterial;
        return result;
    }
    result.selection = castBlockRay(world, origin, direction, reach, maxCells);
    result.status = selectionStatus(result.selection.status);
    if (result.status != EditStatus::Applied) return result;
    if (result.selection.startedInBlock) {
        result.status = EditStatus::InitialCellSolid;
        return result;
    }
    if (!unitFace(result.selection.normal)) {
        result.status = EditStatus::InvalidFace;
        return result;
    }

    result.position = result.selection.block;
    result.before = result.selection.type;
    result.after = BlockType::Air;
    if (action == EditAction::Place) {
        if (!adjacentBlockPosition(result.selection.block, result.selection.normal, result.position)) {
            result.status = EditStatus::CoordinateOutOfRange;
            return result;
        }
        const BlockQuery cell = queryBlock(world, result.position.x, result.position.y, result.position.z);
        if (cell.status == BlockQueryStatus::RegionMissing) {
            result.status = EditStatus::RegionMissing;
            return result;
        }
        if (cell.type != BlockType::Air && !(isWater(cell.type)&&isOpaqueFullCube(material))) {
            result.status = EditStatus::Occupied;
            return result;
        }
        if (protectedBody != nullptr) {
            const auto p = result.position;
            const Aabb block{{p.x - 0.5, p.y - 0.5, p.z - 0.5}, {p.x + 0.5, p.y + 0.5, p.z + 0.5}};
            if (relateBoxes(block, *protectedBody) == BoxRelation::Overlapping) {
                result.status = EditStatus::PlayerOverlap;
                return result;
            }
        } else if (containsCamera(result.position, origin)) {
            result.status = EditStatus::CameraOverlap;
            return result;
        }
        if (protectedView != nullptr) {
            const auto p = result.position;
            const Aabb block{{p.x - 0.5, p.y - 0.5, p.z - 0.5}, {p.x + 0.5, p.y + 0.5, p.z + 0.5}};
            if (relateBoxes(block,*protectedView) == BoxRelation::Overlapping) {
                result.status = EditStatus::ViewOverlap;
                return result;
            }
        }
        result.before = cell.type;
        result.after = material;
        if(isTorch(material)) {
            result.after=mountedTorch(result.selection.normal);
            if(result.after==BlockType::Air||!isOpaqueFullCube(result.selection.type)) {
                result.status=EditStatus::InvalidFace;return result;
            }
        }
    }
    try {
        if (!setBlock(world, result.position.x, result.position.y, result.position.z, result.after)) {
            result.status = EditStatus::WriteRejected;
        } else {
            try {removeUnsupportedTorches(world,result.position);}
            catch(const std::bad_alloc&) {
                // Preserve the completed primary edit; pending changes remain conservative.
            }
        }
    } catch (const std::bad_alloc&) {
        // World marks before writing; a failed allocation can leave conservative pending keys
        result.status = EditStatus::AllocationFailed;
    }
    return result;
}

} // namespace

EditResult applyBlockEdit(World& world, EditAction action, const RayVector& origin, const RayVector& direction,
                         BlockType material, double reach, std::size_t maxCells) {
    return applyEdit(world, action, origin, direction, material, reach, maxCells, nullptr);
}

EditResult applyPlayerBlockEdit(World& world, const PlayerBody& player, EditAction action, const RayVector& direction,
                               BlockType material, double reach, std::size_t maxCells) {
    if (action == EditAction::None) return {};
    Aabb box;
    CollisionVector eye;
    if (!playerBounds(player, box) || !playerEyePosition(player, eye)) {
        EditResult result;result.action = action;result.status = EditStatus::InvalidPlayerBody;return result;
    }
    return applyEdit(world, action, eye, direction, material, reach, maxCells, &box);
}

EditResult applyPlayerViewEdit(World& world, const PlayerBody& player, const PlayerPhysicsState& physics,
    bool interpolate, EditAction action, const RayVector& direction, BlockType material,
    double reach, std::size_t maxCells) {
    if (action == EditAction::None) return {};
    Aabb physicalBox;
    CollisionVector physicalEye;
    if (!playerBounds(player,physicalBox) || !playerEyePosition(player,physicalEye)) {
        EditResult result;result.action=action;result.status=EditStatus::InvalidPlayerBody;return result;
    }
    const auto view = samplePlayerView(world,player,physics,interpolate);
    Aabb visualBox;
    if (view.status != PlayerViewStatus::Ready || !playerBounds(view.body,visualBox)) {
        EditResult result;result.action=action;result.status=EditStatus::InvalidPlayerView;return result;
    }
    return applyEdit(world,action,view.eye,direction,material,reach,maxCells,&physicalBox,&visualBox);
}

std::string formatEditResult(const EditResult& result) {
    const char* action = result.action == EditAction::Break ? "break" : (result.action == EditAction::Place ? "place" : "none");
    std::ostringstream text;
    text << "Edit " << action << ": " << statusName(result.status);
    if (result.status == EditStatus::Applied) {
        text << " at " << result.position.x << ',' << result.position.y << ',' << result.position.z
            << " (" << blockName(result.before) << " -> " << blockName(result.after) << ')';
        if(result.action==EditAction::Break)text<<" | drop: "<<blockName(brokenBlockDrop(result.before));
    }
    return text.str();
}
