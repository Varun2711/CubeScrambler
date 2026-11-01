#pragma once
#include "Math3D.h"

// Half-size of a single cubie (0.48 leaves a nice gap when spaced 1.0 unit apart)
constexpr float S = 0.48f;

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
        {0.85f, 0.12f, 0.12f}, // +X Right:  Red
        {1.00f, 0.45f, 0.00f}, // -X Left:   Orange
        {0.95f, 0.95f, 0.95f}, // +Y Up:     White
        {0.98f, 0.85f, 0.05f}, // -Y Down:   Yellow
        {0.05f, 0.72f, 0.25f}, // +Z Front:  Green
        {0.08f, 0.35f, 0.90f}  // -Z Back:   Blue
};