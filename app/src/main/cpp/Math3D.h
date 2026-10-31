#pragma once

#include <cmath>

struct Vec3 {
    // element fields
    float x;
    float y;
    float z;

    // overload addition and subtraction operators for Vec3 class
    Vec3 operator+ (const Vec3& other) const {
        return Vec3{this->x + other.x, this->y + other.y, this->z + other.z};
    }

    Vec3 operator- (const Vec3& other) const {
        return Vec3{this->x - other.x, this->y - other.y, this->z - other.z};
    }

    Vec3 operator- () const {
        return Vec3{-this->x, -this->y, -this->z};
    }

    // return dot product of 2 vectors
    static float dot(const Vec3& a, const Vec3& b) {
        return a.x*b.x + a.y*b.y + a.z*b.z;
    }

    // return cross product of 2 vectors
    static Vec3 cross(const Vec3& a, const Vec3& b) {
        float cross_x = a.y*b.z - b.y*a.z;
        float cross_y = a.z*b.x - b.z*a.x;
        float cross_z = a.x*b.y - b.x*a.y;

        return Vec3{cross_x, cross_y, cross_z};
    }

    // return unit-vector
    static Vec3 normalize(const Vec3& v) {
        float magnitude = sqrt(dot(v, v));

        return Vec3{v.x/magnitude, v.y/magnitude, v.z/magnitude};
    }
};

struct Mat4 {
    float m[16];

    // overload * operator to allow matrix multiplication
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

    // create an identity matrix
    static Mat4 identity() {
        Mat4 res = {};
        res.m[0] = res.m[5] = res.m[10] = res.m[15] = 1.0f;
        return res;
    }

    // create a translation matrix
    static Mat4 translate(float tx, float ty, float tz) {
        Mat4 res = identity();

        res.m[12] = tx;
        res.m[13] = ty;
        res.m[14] = tz;

        return res;
    }

    // create rotations matrices

    static Mat4 rotateX(float radians) {
        Mat4 res = identity();

        res.m[5] = cos(radians);
        res.m[9] = -sin(radians);
        res.m[6] = sin(radians);
        res.m[10] = cos(radians);

        return res;
    }

    static Mat4 rotateY(float radians) {
        Mat4 res = identity();

        res.m[0] = cos(radians);
        res.m[8] = sin(radians);
        res.m[2] = -sin(radians);
        res.m[10] = cos(radians);

        return res;
    }

    static Mat4 rotateZ(float radians) {
        Mat4 res = identity();

        res.m[0] = cos(radians);
        res.m[4] = -sin(radians);
        res.m[1] = sin(radians);
        res.m[5] = cos(radians);

        return res;
    }

    // create a perspective matrix
    // this is a projection matrix which takes the items and projects them onto
    // the display's normalized coordinates
    static Mat4 perspective(float fovYRadians, float aspect, float nearZ, float farZ) {
        Mat4 res = identity();

        // components of the perspective matrix
        float hsf = 1 / (aspect * tanf(fovYRadians/2));
        float vsf = 1 / tan(fovYRadians/2);
        float dsf = -1*(farZ + nearZ)/(farZ - nearZ);
        float dtf = (-2 * farZ * nearZ)/(farZ - nearZ);

        // zero out the last element
        res.m[15] = 0;

        // set perspective factor
        res.m[11] = -1;

        // assign components
        res.m[0] = hsf;
        res.m[5] = vsf;
        res.m[10] = dsf;
        res.m[14] = dtf;

        return res;
    }

    // create a look at matrix
    // this is the view matrix
    static Mat4 lookAt(const Vec3& eye, const Vec3& center, const Vec3& up) {
        Vec3 forward_vec = Vec3::normalize(center-eye);
        Vec3 side_vec = Vec3::normalize(Vec3::cross(forward_vec, up));
        Vec3 true_up = Vec3::cross(side_vec, forward_vec);

        Mat4 res = {};

        // first row
        res.m[0] = side_vec.x;
        res.m[4] = side_vec.y;
        res.m[8] = side_vec.z;
        res.m[12] = Vec3::dot(-side_vec, eye);

        // second row
        res.m[1] = true_up.x;
        res.m[5] = true_up.y;
        res.m[9] = true_up.z;
        res.m[13] = Vec3::dot(-true_up, eye);

        // third row
        res.m[2] = -(forward_vec.x);
        res.m[6] = -(forward_vec.y);
        res.m[10] = -(forward_vec.z);
        res.m[14] = Vec3::dot(forward_vec, eye);

        // fourth row
        res.m[15] = 1;

        return res;
    }

};