#pragma once

/**
 * CubieMesh.h
 * Shared unit-cubie vertex geometry, standard WCA sticker colors, and core
 * Rubik's Cube domain structs (Cubie, Move) shared between the scrambler and renderer.
 */

#include "Math3D.h"

// ============================================================================
// Geometry & Vertex Data
// ============================================================================

// Half-size of a single cubie (0.498 leaves a hairline 0.004 seam between unit-spaced cubies)
constexpr float S = 0.498f;

// 6 faces * 6 vertices per face * 8 floats per vertex: (x, y, z, nx, ny, nz, u, v).
// Each face's UV coordinates span [-1, 1] x [-1, 1] from the face center so the fragment
// shader can evaluate procedural edge bevels and rounded-rectangle sticker SDFs symmetrically.
const float CUBIE_VERTICES[] = {
        // 0: Right face (+X) - Normal (1, 0, 0)
        S, -S,  S,   1, 0, 0,  -1, -1,
        S, -S, -S,   1, 0, 0,   1, -1,
        S,  S, -S,   1, 0, 0,   1,  1,
        S, -S,  S,   1, 0, 0,  -1, -1,
        S,  S, -S,   1, 0, 0,   1,  1,
        S,  S,  S,   1, 0, 0,  -1,  1,

        // 1: Left face (-X) - Normal (-1, 0, 0)
        -S, -S, -S,  -1, 0, 0,  -1, -1,
        -S, -S,  S,  -1, 0, 0,   1, -1,
        -S,  S,  S,  -1, 0, 0,   1,  1,
        -S, -S, -S,  -1, 0, 0,  -1, -1,
        -S,  S,  S,  -1, 0, 0,   1,  1,
        -S,  S, -S,  -1, 0, 0,  -1,  1,

        // 2: Up / Top face (+Y) - Normal (0, 1, 0)
        -S,  S,  S,   0, 1, 0,  -1, -1,
        S,  S,  S,   0, 1, 0,   1, -1,
        S,  S, -S,   0, 1, 0,   1,  1,
        -S,  S,  S,   0, 1, 0,  -1, -1,
        S,  S, -S,   0, 1, 0,   1,  1,
        -S,  S, -S,   0, 1, 0,  -1,  1,

        // 3: Down / Bottom face (-Y) - Normal (0, -1, 0)
        -S, -S, -S,   0, -1, 0, -1, -1,
        S, -S, -S,   0, -1, 0,  1, -1,
        S, -S,  S,   0, -1, 0,  1,  1,
        -S, -S, -S,   0, -1, 0, -1, -1,
        S, -S,  S,   0, -1, 0,  1,  1,
        -S, -S,  S,   0, -1, 0, -1,  1,

        // 4: Front face (+Z) - Normal (0, 0, 1)
        -S, -S,  S,   0, 0, 1,  -1, -1,
        S, -S,  S,   0, 0, 1,   1, -1,
        S,  S,  S,   0, 0, 1,   1,  1,
        -S, -S,  S,   0, 0, 1,  -1, -1,
        S,  S,  S,   0, 0, 1,   1,  1,
        -S,  S,  S,   0, 0, 1,  -1,  1,

        // 5: Back face (-Z) - Normal (0, 0, -1)
        S, -S, -S,   0, 0, -1, -1, -1,
        -S, -S, -S,   0, 0, -1,  1, -1,
        -S,  S, -S,   0, 0, -1,  1,  1,
        S, -S, -S,   0, 0, -1, -1, -1,
        -S,  S, -S,   0, 0, -1,  1,  1,
        S,  S, -S,   0, 0, -1, -1,  1,
};

// ============================================================================
// Sticker & Plastic Palette
// ============================================================================

// Standard WCA colors indexed by face [0..5]:
// 0:+X Right(Red), 1:-X Left(Orange), 2:+Y Up(White), 3:-Y Down(Yellow), 4:+Z Front(Green), 5:-Z Back(Blue)
const Vec3 FACE_COLORS[6] = {
        {0.902f, 0.157f, 0.137f}, // +X Right: Red    (#E62823)
        {1.000f, 0.412f, 0.057f}, // -X Left:  Orange (#FF690F)
        {0.961f, 0.961f, 0.961f}, // +Y Up:    White  (#F5F5F5)
        {1.000f, 0.843f, 0.039f}, // -Y Down:  Yellow (#FFD70A)
        {0.294f, 0.843f, 0.196f}, // +Z Front: Green  (#4BD732)
        {0.059f, 0.588f, 0.961f}  // -Z Back:  Blue   (#0F96F5)
};

// Internal/un-stickered cubie core color
const Vec3 PLASTIC_COLOR = {0.05f, 0.05f, 0.06f};

// ============================================================================
// Cube State & Move Primitives
// ============================================================================

// Represents one of the 27 cubies in the 3x3x3 cube.
struct Cubie {
    int x, y, z;        // Discrete grid coordinates in {-1, 0, +1}
    Mat4 rotation;      // Accumulated 3D orientation from all completed moves
    Vec3 colors[6];     // Face colors indexed [0..5] matching CUBIE_VERTICES face order
    bool hasSticker[6]; // Explicit outer sticker flag per face [0..5]
};

// Represents a single outer-layer twist on the 3x3x3 cube.
struct Move {
    int axis;         // 0 = X (R/L), 1 = Y (U/D), 2 = Z (F/B)
    int layer;        // +1 for R/U/F, -1 for L/D/B
    int quarterTurns; // Signed 90-degree increments via right-hand rule around +axis (e.g. -1, +1, -2, +2)
};

// Returns a rotation matrix around the given axis (0=X, 1=Y, 2=Z) by `radians`.
inline Mat4 getRotationMatrix(int axis, float radians) {
    return (axis == 0) ? Mat4::rotateX(radians) : (axis == 1) ? Mat4::rotateY(radians) : Mat4::rotateZ(radians);
}

// Returns true if cubie `c` currently lies in slice `layer` along `axis`.
inline bool isCubeInLayer(const Cubie& c, int axis, int layer) {
    return (axis == 0) ? c.x == layer : (axis == 1) ? c.y == layer : c.z == layer;
}

// Applies a completed Move to all matching cubies in `cubies`, updating their discrete
// {-1, 0, +1}^3 grid slots and baking snapped {-1, 0, +1} 3x3 orientation matrices.
inline void applyMoveToCubies(Cubie (&cubies)[27], const Move& move) {
    constexpr float HALF_PI = 1.57079632679489661923f;
    const Mat4 rot = getRotationMatrix(move.axis, static_cast<float>(move.quarterTurns) * HALF_PI);

    for (Cubie& c : cubies) {
        if (!isCubeInLayer(c, move.axis, move.layer)) continue;

        const float oldX = static_cast<float>(c.x);
        const float oldY = static_cast<float>(c.y);
        const float oldZ = static_cast<float>(c.z);

        // Rotate the cubie's (x, y, z) grid coordinates to its new {-1, 0, +1} slot
        c.x = static_cast<int>(std::round(rot.m[0] * oldX + rot.m[4] * oldY + rot.m[8]  * oldZ));
        c.y = static_cast<int>(std::round(rot.m[1] * oldX + rot.m[5] * oldY + rot.m[9]  * oldZ));
        c.z = static_cast<int>(std::round(rot.m[2] * oldX + rot.m[6] * oldY + rot.m[10] * oldZ));

        // Bake the completed 90/180-deg turn and snap rotation entries to exact {-1, 0, +1}
        // so floating-point cos(pi/2) residuals never accumulate over long sessions.
        c.rotation = rot * c.rotation;
        for (int col = 0; col < 3; ++col) {
            for (int row = 0; row < 3; ++row) {
                float& entry = c.rotation.m[col * 4 + row];
                entry = std::round(entry);
            }
        }
    }
}




