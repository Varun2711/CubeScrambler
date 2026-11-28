#pragma once

#include <GLES3/gl3.h>
#include <queue>
#include "Math3D.h"
#include "CubieMesh.h"

class CubeRenderer {
public:
    void init();
    void resize(int height, int width);
    void render();
    void resetCamera();
    void onTouchDrag(float dx, float dy);
    void resetCube();
    void enqueueMove(int axis, int layer, int quarterTurns);
    void setTheme(float r, float g, float b, bool darkMode);
    void setAnimSpeed(float multiplier);
    bool isBusy();

private:
    GLuint shaderProgram;
    GLuint vao;
    GLuint vbo;

    GLint uMVPLoc = -1;
    GLint uModelLoc = -1;
    GLint uStickerColorLoc = -1;
    GLint uCameraPosLoc = -1;
    GLint uDarkModeLoc = -1;

    float bgR = 0.094f;
    float bgG = 0.094f;
    float bgB = 0.106f;
    float darkModeFactor = 1.0f;
    bool hasInitializedCube = false;


    Mat4 projectionMatrix = Mat4::identity();
    Mat4 viewMatrix = Mat4::identity();

    const float DEFAULT_YAW = 0.65f;
    const float DEFAULT_PITCH = 0.45f;
    bool isResettingCamera = false;
    float camResetProgress = 0.0;
    float camResetSpeed = 0.06f;
    float startYaw;
    float startPitch;
    float deltaYaw;

    float yaw = 0.65f;
    float pitch = 0.45f;
    const float sensitivity = 0.005;

    Cubie cubies[27];

    std::queue<Move> moveQueue;
    const float BASE_ANIM_SPEED = 0.065f;
    bool isAnimating = false;
    Move currentMove{0, 1, 0};
    float animProgress = 0.0f;
    float currentAngle = 0.0f;
    float targetAngle = 0.0f;
    float animSpeed = BASE_ANIM_SPEED;
    void updateAnimation();
};







