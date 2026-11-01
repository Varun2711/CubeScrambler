#pragma once
#include "Math3D.h"

// Half-size of a single cubie (0.48 leaves a nice gap when spaced 1.0 unit apart)
constexpr float S = 0.498f;

// 6 faces * 6 vertices per face * 8 floats per vertex (x, y, z, nx, ny, nz, u, v)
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

// Standard WCA Colors for the 6 faces: Right(Red), Left(Orange), Up(White), Down(Yellow), Front(Green), Back(Blue)
const Vec3 FACE_COLORS[6] = {
        {0.902f, 0.157f, 0.137f}, // +X Right: Red    (#E62823)
        {1.000f, 0.412f, 0.057f}, // -X Left:  Orange (#FF690F)
        {0.961f, 0.961f, 0.961f}, // +Y Up:    White  (#F5F5F5)
        {1.000f, 0.843f, 0.039f}, // -Y Down:  Yellow (#FFD70A)
        {0.294f, 0.843f, 0.196f}, // +Z Front: Green  (#4BD732)
        {0.059f, 0.588f, 0.961f}  // -Z Back:  Blue   (#0F96F5)
};

const Vec3 PLASTIC_COLOR = {0.00f, 0.08f, 0.09f};

struct Cubie {
    int x, y, z;
    Mat4 rotation;
    Vec3 colors[6];
};

struct Move {
    int axis;
    int layer;
    int quarterTurns; // NOTE: sign signifies direction: "+" is clockwise and "-" is counterclockwise
};

inline Mat4 getRotationMatrix(int axis, float radians) {
    return (axis == 0) ? Mat4::rotateX(radians) : (axis == 1) ? Mat4::rotateY(radians) : Mat4::rotateZ(radians);
}

inline bool isCubeInLayer(const Cubie& c, int axis, int layer) {
    return (axis == 0) ? c.x == layer : (axis == 1) ? c.y == layer : c.z == layer;
}




