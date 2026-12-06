/**
 * ScramblerAndMathTest.cpp
 * Standalone C++17 verification harness testing Scrambler invariants,
 * unbiased outer-layer distribution, WCA turn directionality & cyclic order,
 * 27-cubie scramble-then-inverse round-trips via shared `applyMoveToCubies`,
 * notation formatting, and Math3D edge-case safety.
 */

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "CubieMesh.h"
#include "Math3D.h"
#include "Scrambler.h"

// Always-on assertion macro (never stripped under -DNDEBUG)
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << "CHECK FAILED at " << __FILE__ << ":" << __LINE__       \
                      << " -> " << #cond << std::endl;                           \
            std::abort();                                                        \
        }                                                                        \
    } while (false)

namespace {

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

int findCubieBySlot(const Cubie (&cubies)[27], int x, int y, int z) {
    for (int i = 0; i < 27; ++i) {
        if (cubies[i].x == x && cubies[i].y == y && cubies[i].z == z) {
            return i;
        }
    }
    return -1;
}

Vec3 transformNormal(const Mat4& rot, const Vec3& n) {
    return Vec3{
        rot.m[0] * n.x + rot.m[4] * n.y + rot.m[8]  * n.z,
        rot.m[1] * n.x + rot.m[5] * n.y + rot.m[9]  * n.z,
        rot.m[2] * n.x + rot.m[6] * n.y + rot.m[10] * n.z
    };
}

void checkSolvedIdentity(const Cubie (&cubies)[27]) {
    int idx = 0;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            for (int z = -1; z <= 1; ++z) {
                const Cubie& c = cubies[idx++];
                CHECK(c.x == x && c.y == y && c.z == z);
                for (int col = 0; col < 4; ++col) {
                    for (int row = 0; row < 4; ++row) {
                        float expected = (col == row) ? 1.0f : 0.0f;
                        CHECK(std::abs(c.rotation.m[col * 4 + row] - expected) < 1e-5f);
                    }
                }
            }
        }
    }
}

void testEmptyScramblerSafety() {
    Scrambler s;
    CHECK(s.getCurrentStep() == 0);
    CHECK(s.getScrambleString().empty());

    Move dummy{};
    CHECK(!s.stepForward(dummy));
    CHECK(!s.stepBackward(dummy));
}

void testScrambleDistributionAndConstraints() {
    Scrambler s;
    int negLayerCount = 0;
    int posLayerCount = 0;
    constexpr int NUM_SCRAMBLES = 200;
    constexpr int MOVES_PER_SCRAMBLE = 20;

    for (int run = 0; run < NUM_SCRAMBLES; ++run) {
        s.generateMoves(MOVES_PER_SCRAMBLE);
        CHECK(s.getCurrentStep() == 0);

        int prevAxis = -1;
        int prevLayer = -2;
        int secondPrevAxis = -1;

        for (int i = 0; i < MOVES_PER_SCRAMBLE; ++i) {
            Move m{};
            const bool stepped = s.stepForward(m);
            CHECK(stepped);
            CHECK(m.axis >= 0 && m.axis <= 2);
            CHECK(m.layer == -1 || m.layer == 1);
            int absQt = std::abs(m.quarterTurns);
            CHECK(absQt == 1 || absQt == 2);

            // Enforce WCA axial non-redundancy constraints
            CHECK(!(m.axis == prevAxis && m.layer == prevLayer));
            CHECK(!(m.axis == prevAxis && m.axis == secondPrevAxis));

            if (m.layer == -1) ++negLayerCount;
            else ++posLayerCount;

            secondPrevAxis = prevAxis;
            prevAxis = m.axis;
            prevLayer = m.layer;
        }

        Move extra{};
        CHECK(!s.stepForward(extra));
        CHECK(s.getCurrentStep() == MOVES_PER_SCRAMBLE);
    }

    int totalMoves = negLayerCount + posLayerCount;
    CHECK(totalMoves == NUM_SCRAMBLES * MOVES_PER_SCRAMBLE);
    double posRatio = static_cast<double>(posLayerCount) / static_cast<double>(totalMoves);
    CHECK(posRatio >= 0.42 && posRatio <= 0.58);
}

void testTurnDirectionAndOrder() {
    Cubie cubies[27];

    // 1. Verify clockwise R (axis=0, layer=+1, quarterTurns=-1):
    //    UFR (1, 1, 1) must move to UBR (1, 1, -1), with Front (+Z) -> Up (+Y) and Up (+Y) -> Back (-Z).
    initSolvedCubies(cubies);
    const int ufrIdx = findCubieBySlot(cubies, 1, 1, 1);
    CHECK(ufrIdx >= 0);

    const Move moveR{0, 1, -1};
    applyMoveToCubies(cubies, moveR);
    CHECK(cubies[ufrIdx].x == 1 && cubies[ufrIdx].y == 1 && cubies[ufrIdx].z == -1);

    Vec3 frontAfterR = transformNormal(cubies[ufrIdx].rotation, Vec3{0.0f, 0.0f, 1.0f});
    Vec3 upAfterR    = transformNormal(cubies[ufrIdx].rotation, Vec3{0.0f, 1.0f, 0.0f});
    CHECK(std::abs(frontAfterR.x) < 1e-5f && std::abs(frontAfterR.y - 1.0f) < 1e-5f && std::abs(frontAfterR.z) < 1e-5f);
    CHECK(std::abs(upAfterR.x) < 1e-5f && std::abs(upAfterR.y) < 1e-5f && std::abs(upAfterR.z + 1.0f) < 1e-5f);

    // 2. Verify R^4 == identity
    applyMoveToCubies(cubies, moveR);
    applyMoveToCubies(cubies, moveR);
    applyMoveToCubies(cubies, moveR);
    checkSolvedIdentity(cubies);

    // 3. Verify R2 * R2 == identity
    const Move moveR2{0, 1, -2};
    applyMoveToCubies(cubies, moveR2);
    applyMoveToCubies(cubies, moveR2);
    checkSolvedIdentity(cubies);

    // 4. Verify clockwise U (axis=1, layer=+1, quarterTurns=-1): UFR (1, 1, 1) -> UFL (-1, 1, 1)
    initSolvedCubies(cubies);
    applyMoveToCubies(cubies, Move{1, 1, -1});
    CHECK(cubies[ufrIdx].x == -1 && cubies[ufrIdx].y == 1 && cubies[ufrIdx].z == 1);

    // 5. Verify clockwise F (axis=2, layer=+1, quarterTurns=-1): UFR (1, 1, 1) -> DFR (1, -1, 1)
    initSolvedCubies(cubies);
    applyMoveToCubies(cubies, Move{2, 1, -1});
    CHECK(cubies[ufrIdx].x == 1 && cubies[ufrIdx].y == -1 && cubies[ufrIdx].z == 1);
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
    CHECK(s.getCurrentStep() == 20);

    while (s.stepBackward(m)) {
        applyMoveToCubies(cubies, m);
    }
    CHECK(s.getCurrentStep() == 0);

    checkSolvedIdentity(cubies);
}

void testNotationFormatting() {
    Scrambler s;
    s.generateMoves(20);
    std::string str = s.getScrambleString();
    CHECK(!str.empty());
    CHECK(str.front() != ' ' && str.back() != ' ');

    std::istringstream iss(str);
    std::string token;
    int count = 0;
    while (iss >> token) {
        ++count;
        CHECK(token.size() == 1 || token.size() == 2);
        const char face = token[0];
        CHECK(face == 'R' || face == 'L' || face == 'U' || face == 'D' || face == 'F' || face == 'B');
        if (token.size() == 2) {
            CHECK(token[1] == '\'' || token[1] == '2');
        }
    }
    CHECK(count == 20);
}

void testMath3DSafety() {
    Vec3 zeroNorm = Vec3::normalize(Vec3{0.0f, 0.0f, 0.0f});
    CHECK(std::isfinite(zeroNorm.x) && std::isfinite(zeroNorm.y) && std::isfinite(zeroNorm.z));
    CHECK(zeroNorm.x == 0.0f && zeroNorm.y == 0.0f && zeroNorm.z == 0.0f);

    Mat4 proj = Mat4::perspective(0.785398f, 1.5f, 0.1f, 100.0f);
    Mat4 view = Mat4::lookAt(Vec3{3.0f, 4.0f, 5.0f}, Vec3{0.0f, 0.0f, 0.0f}, Vec3{0.0f, 1.0f, 0.0f});
    for (float v : proj.m) CHECK(std::isfinite(v));
    for (float v : view.m) CHECK(std::isfinite(v));
    CHECK(proj.m[11] == -1.0f && proj.m[15] == 0.0f);
}

} // namespace

int main() {
    testEmptyScramblerSafety();
    testScrambleDistributionAndConstraints();
    testTurnDirectionAndOrder();
    testScrambleInverseRoundTrip();
    testNotationFormatting();
    testMath3DSafety();
    std::cout << "All C++ Scrambler & Math3D verification tests passed." << std::endl;
    return 0;
}
