#pragma once

/**
 * Math3D.h
 * Lightweight 3D vector and 4x4 matrix math primitives for the OpenGL ES renderer.
 * Uses OpenGL's right-handed coordinate system and column-major matrix storage
 * (m[col * 4 + row]).
 */

#include <cmath>

// ============================================================================
// 3D Vector
// ============================================================================

struct Vec3 {
    float x;
    float y;
    float z;

    Vec3 operator+ (const Vec3& other) const {
        return Vec3{this->x + other.x, this->y + other.y, this->z + other.z};
    }

    Vec3 operator- (const Vec3& other) const {
        return Vec3{this->x - other.x, this->y - other.y, this->z - other.z};
    }

    Vec3 operator- () const {
        return Vec3{-this->x, -this->y, -this->z};
    }

    static float dot(const Vec3& a, const Vec3& b) {
        return a.x*b.x + a.y*b.y + a.z*b.z;
    }

    static Vec3 cross(const Vec3& a, const Vec3& b) {
        float cross_x = a.y*b.z - b.y*a.z;
        float cross_y = a.z*b.x - b.z*a.x;
        float cross_z = a.x*b.y - b.x*a.y;

        return Vec3{cross_x, cross_y, cross_z};
    }

    // Returns unit-length vector in the same direction as v (or zero vector if degenerate).
    static Vec3 normalize(const Vec3& v) {
        float magnitude = std::sqrt(dot(v, v));
        if (magnitude <= 1e-6f) {
            return Vec3{0.0f, 0.0f, 0.0f};
        }
        return Vec3{v.x / magnitude, v.y / magnitude, v.z / magnitude};
    }
};

// ============================================================================
// 4x4 Column-Major Matrix
// ============================================================================

struct Mat4 {
    // Stored in column-major order: column c, row r resides at m[c * 4 + r].
    float m[16];

    // Matrix product (this * rhs); applies rhs transform first, then this.
    Mat4 operator* (const Mat4& rhs) const {
        Mat4 res{};
        for (size_t col = 0; col < 4; ++col) {
            for (size_t row = 0; row < 4; ++row) {
                res.m[col * 4 + row] =m[0 * 4 + row] * rhs.m[col * 4 + 0] +
                                  m[1 * 4 + row] * rhs.m[col * 4 + 1] +
                                  m[2 * 4 + row] * rhs.m[col * 4 + 2] +
                                  m[3 * 4 + row] * rhs.m[col * 4 + 3];

            }
        }
        return res;
    }

    static Mat4 identity() {
        Mat4 res = {};
        res.m[0] = res.m[5] = res.m[10] = res.m[15] = 1.0f;
        return res;
    }

    static Mat4 translate(float tx, float ty, float tz) {
        Mat4 res = identity();

        res.m[12] = tx;
        res.m[13] = ty;
        res.m[14] = tz;

        return res;
    }

    // ------------------------------------------------------------------------
    // Axis Rotations (right-handed counter-clockwise when looking toward origin)
    // ------------------------------------------------------------------------

    static Mat4 rotateX(float radians) {
        Mat4 res = identity();
        float c = std::cos(radians);
        float s = std::sin(radians);

        res.m[5] = c;
        res.m[9] = -s;
        res.m[6] = s;
        res.m[10] = c;

        return res;
    }

    static Mat4 rotateY(float radians) {
        Mat4 res = identity();
        float c = std::cos(radians);
        float s = std::sin(radians);

        res.m[0] = c;
        res.m[8] = s;
        res.m[2] = -s;
        res.m[10] = c;

        return res;
    }

    static Mat4 rotateZ(float radians) {
        Mat4 res = identity();
        float c = std::cos(radians);
        float s = std::sin(radians);

        res.m[0] = c;
        res.m[4] = -s;
        res.m[1] = s;
        res.m[5] = c;

        return res;
    }

    // ------------------------------------------------------------------------
    // Camera Projection & View Matrices
    // ------------------------------------------------------------------------

    // Perspective projection mapping view frustum [nearZ, farZ] into NDC [-1, 1]^3.
    static Mat4 perspective(float fovYRadians, float aspect, float nearZ, float farZ) {
        Mat4 res = identity();

        // Scale factors for X, Y, and non-linear Z mapping (compute tan once)
        float halfFovTan = std::tan(fovYRadians * 0.5f);
        float vsf = 1.0f / halfFovTan;
        float hsf = vsf / aspect;
        float dsf = -1.0f * (farZ + nearZ) / (farZ - nearZ);
        float dtf = (-2.0f * farZ * nearZ) / (farZ - nearZ);

        // Zero w-row self-term and encode -z into clip w for perspective divide
        res.m[15] = 0.0f;
        res.m[11] = -1.0f;

        res.m[0] = hsf;
        res.m[5] = vsf;
        res.m[10] = dsf;
        res.m[14] = dtf;

        return res;
    }

    // Builds an orthonormal view matrix from camera position (eye) toward target (center).
    static Mat4 lookAt(const Vec3& eye, const Vec3& center, const Vec3& up) {
        Vec3 forward_vec = Vec3::normalize(center-eye);
        Vec3 side_vec = Vec3::normalize(Vec3::cross(forward_vec, up));
        Vec3 true_up = Vec3::cross(side_vec, forward_vec);

        Mat4 res = {};

        // Basis X (camera right) + translated eye projection
        res.m[0] = side_vec.x;
        res.m[4] = side_vec.y;
        res.m[8] = side_vec.z;
        res.m[12] = Vec3::dot(-side_vec, eye);

        // Basis Y (camera up)
        res.m[1] = true_up.x;
        res.m[5] = true_up.y;
        res.m[9] = true_up.z;
        res.m[13] = Vec3::dot(-true_up, eye);

        // Basis -Z (OpenGL camera looks down -Z)
        res.m[2] = -(forward_vec.x);
        res.m[6] = -(forward_vec.y);
        res.m[10] = -(forward_vec.z);
        res.m[14] = Vec3::dot(forward_vec, eye);

        res.m[15] = 1;

        return res;
    }

};