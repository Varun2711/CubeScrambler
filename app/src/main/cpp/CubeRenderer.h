#pragma once

/**
 * CubeRenderer.h
 * OpenGL ES 3.0 renderer for the 3x3x3 Rubik's Cube. Manages shader/mesh resources,
 * spherical orbit camera and smooth recentering, theme-synchronized backdrop/lighting,
 * and queued layer-turn animations. Methods are invoked on the GLSurfaceView render thread.
 */

#include <GLES3/gl3.h>
#include <queue>
#include "Math3D.h"
#include "CubieMesh.h"

class CubeRenderer {
public:
    // ------------------------------------------------------------------------
    // OpenGL Lifecycle & Frame Rendering
    // ------------------------------------------------------------------------

    void init();
    // Note parameter order: (height, width) — native-lib swaps GLSurfaceView's (width, height).
    void resize(int height, int width);
    void render();

    // ------------------------------------------------------------------------
    // Camera & Cube Manipulation
    // ------------------------------------------------------------------------

    void resetCamera();
    void onTouchDrag(float dx, float dy);
    void resetCube();
    void enqueueMove(int axis, int layer, int quarterTurns);

    // ------------------------------------------------------------------------
    // Theme & Animation Configuration
    // ------------------------------------------------------------------------

    void setTheme(float r, float g, float b, bool darkMode);
    void setAnimSpeed(float multiplier);
    bool isBusy();

private:
    // ------------------------------------------------------------------------
    // OpenGL Handles & Shader Uniform Locations
    // ------------------------------------------------------------------------

    GLuint shaderProgram;
    GLuint vao;
    GLuint vbo;

    GLint uMVPLoc = -1;
    GLint uModelLoc = -1;
    GLint uStickerColorLoc = -1;
    GLint uHasStickerLoc = -1;
    GLint uCameraPosLoc = -1;
    GLint uDarkModeLoc = -1;

    // ------------------------------------------------------------------------
    // Theme & Scene Initialization State
    // ------------------------------------------------------------------------

    float bgR = 0.094f;
    float bgG = 0.094f;
    float bgB = 0.106f;
    float darkModeFactor = 1.0f; // 1.0 = dark theme, 0.0 = light theme
    bool hasInitializedCube = false; // Preserves cubie state across EGL context recreations

    // ------------------------------------------------------------------------
    // Projection, View & Spherical Orbit Camera
    // ------------------------------------------------------------------------

    Mat4 projectionMatrix = Mat4::identity();
    Mat4 viewMatrix = Mat4::identity();

    const float DEFAULT_YAW = 0.65f;
    const float DEFAULT_PITCH = 0.45f;
    bool isResettingCamera = false;
    float camResetProgress = 0.0;
    float camResetSpeed = 0.06f;
    float startYaw;
    float startPitch;
    float deltaYaw; // Shortest-path angular delta computed via std::remainder

    float yaw = 0.65f;
    float pitch = 0.45f;
    const float sensitivity = 0.005;

    // ------------------------------------------------------------------------
    // Cube Grid & Layer-Turn Animation Queue
    // ------------------------------------------------------------------------

    Cubie cubies[27];

    std::queue<Move> moveQueue;
    const float BASE_ANIM_SPEED = 0.065f;
    bool isAnimating = false;
    Move currentMove{0, 1, 0};
    float animProgress = 0.0f; // Normalized [0, 1] progress for currentMove
    float currentAngle = 0.0f; // Eased angle in radians applied to active slice
    float targetAngle = 0.0f;  // Total target rotation in radians (quarterTurns * pi/2)
    float animSpeed = BASE_ANIM_SPEED;
    void updateAnimation();
};







