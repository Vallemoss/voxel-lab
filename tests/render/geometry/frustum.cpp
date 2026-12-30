// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/geometry/Frustum.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>
namespace voxel_tests::frustum {
#ifdef NDEBUG
#error "Frustum tests require active assertions"
#endif

namespace {
ClipMatrix identity() {
    ClipMatrix matrix{};
    for (int axis = 0; axis < 4; ++axis) matrix[axis * 4 + axis] = 1.0;
    return matrix;
}
ClipMatrix perspective(double aspect = 1.0) {
    // 90 degree vertical FOV; right-handed eye space, OpenGL near=1 and far=10
    ClipMatrix matrix{};
    matrix[0] = 1.0 / aspect;
    matrix[5] = 1.0;
    matrix[10] = -11.0 / 9.0;
    matrix[11] = -1.0;
    matrix[14] = -20.0 / 9.0;
    return matrix;
}
Bounds3 point(double x, double y, double z) { return {{x,y,z},{x,y,z},true}; }

// Separate oracle: transform every corner and evaluate homogeneous clip inequalities
bool cornerOracleKeeps(const ClipMatrix& matrix, const Bounds3& box, double slack = 0.0) {
    std::array<bool,6> allOutside{true,true,true,true,true,true};
    for (int corner = 0; corner < 8; ++corner) {
        const double p[4] = {corner & 1 ? box.max[0] : box.min[0],
            corner & 2 ? box.max[1] : box.min[1], corner & 4 ? box.max[2] : box.min[2], 1.0};
        double clip[4]{};
        for (int row = 0; row < 4; ++row)
            for (int column = 0; column < 4; ++column) clip[row] += matrix[column*4+row] * p[column];
        for (int axis = 0; axis < 3; ++axis) {
            if (clip[3] + clip[axis] >= -slack) allOutside[axis*2] = false;
            if (clip[3] - clip[axis] >= -slack) allOutside[axis*2+1] = false;
        }
    }
    for (bool outside : allOutside) if (outside) return false;
    return true;
}

void planesAndBoundaries() {
    const auto frustum = extractFrustum(identity());
    assert(frustum.valid);
    assert(mayIntersectFrustum(frustum, point(0,0,0)));
    assert(mayIntersectFrustum(frustum, {{-10,-10,-10},{10,10,10},true}));
    assert(mayIntersectFrustum(frustum, {{-2,-0.5,-0.5},{2,0.5,0.5},true}));
    for (int axis = 0; axis < 3; ++axis) for (double sign : {-1.0,1.0}) {
        auto contact = point(0,0,0); contact.min[axis] = contact.max[axis] = sign;
        assert(mayIntersectFrustum(frustum, contact));
        auto outside = contact; outside.min[axis] = outside.max[axis] = 2.0 * sign;
        assert(!mayIntersectFrustum(frustum, outside));
        auto borderline = contact; borderline.min[axis] = borderline.max[axis] = sign * 1.000001;
        assert(mayIntersectFrustum(frustum, borderline));
    }
    assert(mayIntersectFrustum(frustum, {{-0.5,1,-0.5},{0.5,1,0.5},true})); // Flat contact
    assert(!mayIntersectFrustum(frustum, {{-0.5,2,-0.5},{0.5,2,0.5},true}));
    auto translated = identity(); translated[12] = -5.0;
    assert(mayIntersectFrustum(extractFrustum(translated), point(5,0,0)));
    assert(!mayIntersectFrustum(extractFrustum(translated), point(0,0,0)));
    Bounds3 negative;
    assert(translateBounds(point(15.5,0,15.5), {-16,0,-16}, negative));
    assert(mayIntersectFrustum(frustum, negative));
}

void perspectiveCases() {
    const auto frustum = extractFrustum(perspective());
    assert(frustum.valid);
    assert(mayIntersectFrustum(frustum, point(0,0,-2)));
    assert(!mayIntersectFrustum(frustum, point(0,0,2))); // Behind the eye
    assert(!mayIntersectFrustum(frustum, point(0,0,-0.5))); // Before near
    assert(!mayIntersectFrustum(frustum, point(0,0,-11))); // Beyond far
    assert(mayIntersectFrustum(frustum, point(0,0,-1)));
    assert(mayIntersectFrustum(frustum, point(0,0,-10)));
    assert(mayIntersectFrustum(frustum, {{-0.2,-0.2,-2},{0.2,0.2,0.5},true})); // Crosses eye/near
    assert(!mayIntersectFrustum(frustum, point(3,0,-2)));
    assert(mayIntersectFrustum(extractFrustum(perspective(2.0)), point(3,0,-2)));
    const auto original = perspective();
    for (double scale : {1e-100,1e100}) {
        auto matrix = original; for (double& value : matrix) value *= scale;
        const auto scaled = extractFrustum(matrix); assert(scaled.valid);
        assert(mayIntersectFrustum(scaled, point(0,0,-2)));
        assert(!mayIntersectFrustum(scaled, point(0,0,2)));
    }
}

void invalidDataKeepsGeometry() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const auto outside = point(5,5,5); const auto valid = extractFrustum(identity());
    assert(mayIntersectFrustum({}, outside));
    assert(!extractFrustum({}).valid);
    for (double value : {nan,inf}) {
        auto bad = identity(); bad[0] = value; assert(!extractFrustum(bad).valid);
        assert(mayIntersectFrustum(extractFrustum(bad), outside));
    }
    assert(mayIntersectFrustum(valid, {}));
    assert(mayIntersectFrustum(valid, {{1,0,0},{0,0,0},true}));
    assert(mayIntersectFrustum(valid, {{nan,0,0},{5,5,5},true}));
    assert(mayIntersectFrustum(valid, outside, -1.0));
    assert(mayIntersectFrustum(valid, outside, nan));
    assert(mayIntersectFrustum(valid, outside, inf));
    auto damaged = valid; damaged.planes[5].offset = nan;
    assert(mayIntersectFrustum(damaged, outside)); // Validate all planes before rejecting
    damaged = valid; damaged.planes[5].normal = {};
    assert(mayIntersectFrustum(damaged, outside));
    auto huge = identity(); huge[0] = huge[3] = std::numeric_limits<double>::max();
    assert(!extractFrustum(huge).valid);
}

void independentCornerComparisons() {
    std::mt19937 random(327);
    std::uniform_real_distribution<double> entries(-2.0,2.0), centers(-25.0,25.0), extent(0.0,5.0);
    std::size_t rejected = 0;
    for (int iteration = 0; iteration < 2000; ++iteration) {
        ClipMatrix matrix{};for (double& value : matrix) value = entries(random);
        Bounds3 box; box.present = true;
        for (int axis = 0; axis < 3; ++axis) {
            const double center = centers(random), half = extent(random);
            box.min[axis] = center-half;box.max[axis] = center+half;
        }
        const auto frustum = extractFrustum(matrix); assert(frustum.valid);
        const bool keep = mayIntersectFrustum(frustum,box);
        if (cornerOracleKeeps(matrix,box)) assert(keep); // No false negative against all-corner oracle
        if (!cornerOracleKeeps(matrix,box,0.1)) assert(!keep); // Clearly separated cases must reject
        if (!keep) ++rejected;
    }
    assert(rejected > 100);
}
} // namespace

int run() {
    planesAndBoundaries();perspectiveCases();invalidDataKeepsGeometry();independentCornerComparisons();
    std::cout << "Frustum tests passed; six planes, contact/flat bounds, perspective, invalid fallback and 2000 corner-oracle comparisons" << '\n';
return 0;
}
const bool registered=test_harness::add("frustum",run);
}
