#pragma once

#include <GLES3/gl3.h>
#include "Math3D.h"

class CubeRenderer {
public:
    void init();
    void resize(int height, int width);
    void render();
    void onTouchDrag(float dx, float dy);

private:
    GLuint shaderProgram;
    GLuint vao;
    GLuint vbo;

    GLint uMVPLoc = -1;
    GLint uModelLoc = -1;
    GLint uStickerColorLoc = -1;


    Mat4 projectionMatrix = Mat4::identity();
    Mat4 viewMatrix = Mat4::identity();

    float yaw = 0.65f;
    float pitch = 0.45f;
    const float sensitivity = 0.005;
};







