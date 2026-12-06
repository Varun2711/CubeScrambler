/**
 * ScramblerAndMathTest.cpp
 * Standalone C++17 verification harness testing Scrambler invariants,
 * unbiased outer-layer distribution, 27-cubie scramble-then-inverse round-trips,
 * and Math3D edge-case safety.
 */

#include <cassert>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "CubieMesh.h"
#include "Math3D.h"
#include "Scrambler.h"

namespace {

constexpr float HALF_PI = 1.57079632679489661923f;

// Applies a single Move using the exact same grid-slot & snapped-rotation math as CubeRenderer.
void applyMoveToCubies(Cubie (&cubies)[27], const Move& m) {
    float angle = static_cast<float>(m.quarterTurns) * HALF_PI;
    Mat4 rot = getRotationMatrix(m.axis, angle);
    for (Cubie& c : cubies) {
        if (!isCubeInLayer(c, m.axis, m.layer)) continue;

        float oldX = static_cast<float>(c.x);
        float oldY = static_cast<float>(c.y);
        float oldZ = static_cast<float>(c.z);
        c.x = static_cast<int>(std::round(rot.m[0] * oldX + rot.m[4] * oldY + rot.m[8]  * oldZ));
        c.y = static_cast<int>(std::round(rot.m[1] * oldX + rot.m[5] * oldY + rot.m[9]  * oldZ));
        c.z = static_cast<int>(std::round(rot.m[2] * oldX + rot.m[6] * oldY + rot.m[10] * oldZ));

        c.rotation = rot * c.rotation;
        for (int col = 0; col < 3; ++col) {
            for (int row = 0; row < 3; ++row) {
                float& entry = c.rotation.m[col * 4 + row];
                entry = std::round(entry);
            }
        }
    }
}

void initSolvedCubies(Cubie (&cubies)[27]) {
    int idx = 0;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            for (int z = -1; z <= 1; ++z) {
                Cubie& c = cubies[idx++];
                c.x = x;
                c.y = y;
                c.z = z;
                c.rotation = Mat4::identity();
                c.hasSticker[0] = (x == 1);
                c.hasSticker[1] = (x == -1);
                c.hasSticker[2] = (y == 1);
                c.hasSticker[3] = (y == -1);
                c.hasSticker[4] = (z == 1);
                c.hasSticker[5] = (z == -1);
            }
        }
    }
}

void testEmptyScramblerSafety() {
    Scrambler s;
    assert(s.getCurrentStep() == 0);
    assert(s.getScrambleString().empty());

    Move dummy{};
    assert(!s.stepForward(dummy));
    assert(!s.stepBackward(dummy));
}

void testScrambleDistributionAndConstraints() {
    Scrambler s;
    int negLayerCount = 0;
    int posLayerCount = 0;
    constexpr int NUM_SCRAMBLES = 200;
    constexpr int MOVES_PER_SCRAMBLE = 20;

    for (int run = 0; run < NUM_SCRAMBLES; ++run) {
        s.generateMoves(MOVES_PER_SCRAMBLE);
        assert(s.getCurrentStep() == 0);

        int prevAxis = -1;
        int prevLayer = -2;
        int secondPrevAxis = -1;

        for (int i = 0; i < MOVES_PER_SCRAMBLE; ++i) {
            Move m{};
            assert(s.stepForward(m));
            assert(m.axis >= 0 && m.axis <= 2);
            assert(m.layer == -1 || m.layer == 1);
            int absQt = std::abs(m.quarterTurns);
            assert(absQt == 1 || absQt == 2);

            // Enforce WCA axial non-redundancy constraints
            assert(!(m.axis == prevAxis && m.layer == prevLayer));
            assert(!(m.axis == prevAxis && m.axis == secondPrevAxis));

            if (m.layer == -1) ++negLayerCount;
            else ++posLayerCount;

            secondPrevAxis = prevAxis;
            prevAxis = m.axis;
            prevLayer = m.layer;
        }

        Move extra{};
        assert(!s.stepForward(extra));
        assert(s.getCurrentStep() == MOVES_PER_SCRAMBLE);
    }

    int totalMoves = negLayerCount + posLayerCount;
    assert(totalMoves == NUM_SCRAMBLES * MOVES_PER_SCRAMBLE);
    double posRatio = static_cast<double>(posLayerCount) / static_cast<double>(totalMoves);
    assert(posRatio >= 0.42 && posRatio <= 0.58);
}

void testScrambleInverseRoundTrip() {
    Scrambler s;
    Cubie cubies[27];
    initSolvedCubies(cubies);

    s.generateMoves(20);
    Move m{};
    while (s.stepForward(m)) {
        applyMoveToCubies(cubies, m);
    }
    assert(s.getCurrentStep() == 20);

    while (s.stepBackward(m)) {
        applyMoveToCubies(cubies, m);
    }
    assert(s.getCurrentStep() == 0);

    // Every cubie must return to its original solved grid slot and identity orientation
    int idx = 0;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            for (int z = -1; z <= 1; ++z) {
                const Cubie& c = cubies[idx++];
                assert(c.x == x && c.y == y && c.z == z);
                for (int col = 0; col < 4; ++col) {
                    for (int row = 0; row < 4; ++row) {
                        float expected = (col == row) ? 1.0f : 0.0f;
                        assert(std::abs(c.rotation.m[col * 4 + row] - expected) < 1e-5f);
                    }
                }
            }
        }
    }
}

void testMath3DSafety() {
    Vec3 zeroNorm = Vec3::normalize(Vec3{0.0f, 0.0f, 0.0f});
    assert(std::isfinite(zeroNorm.x) && std::isfinite(zeroNorm.y) && std::isfinite(zeroNorm.z));
    assert(zeroNorm.x == 0.0f && zeroNorm.y == 0.0f && zeroNorm.z == 0.0f);

    Mat4 proj = Mat4::perspective(0.785398f, 1.5f, 0.1f, 100.0f);
    Mat4 view = Mat4::lookAt(Vec3{3.0f, 4.0f, 5.0f}, Vec3{0.0f, 0.0f, 0.0f}, Vec3{0.0f, 1.0f, 0.0f});
    for (float v : proj.m) assert(std::isfinite(v));
    for (float v : view.m) assert(std::isfinite(v));
    assert(proj.m[11] == -1.0f && proj.m[15] == 0.0f);
}

} // namespace

int main() {
    testEmptyScramblerSafety();
    testScrambleDistributionAndConstraints();
    testScrambleInverseRoundTrip();
    testMath3DSafety();
    std::cout << "All C++ Scrambler & Math3D verification tests passed." << std::endl;
    return 0;
}
