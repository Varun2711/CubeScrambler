#pragma once

/**
 * CubeRenderer.h
 * OpenGL ES 3.0 renderer for the 3x3x3 Rubik's Cube. Manages shader/mesh resources,
 * spherical orbit camera and smooth recentering, theme-synchronized backdrop/lighting,
 * and queued layer-turn animations. Methods are invoked on the GLSurfaceView render thread.
 */

#include <GLES3/gl3.h>
#include <chrono>
#include <queue>
#include "Math3D.h"
#include "CubieMesh.h"

class CubeRenderer {
public:
    // ------------------------------------------------------------------------
    // OpenGL Lifecycle & Frame Rendering
    // ------------------------------------------------------------------------

    void init();
    void resize(int width, int height);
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
    void armAutoPlayDelay();
    void clearAutoPlayDelay();
    bool isBusy() const;
    bool needsRender() const;
    bool isCameraDefault() const;

private:
    // ------------------------------------------------------------------------
    // OpenGL Handles & Shader Uniform Locations
    // ------------------------------------------------------------------------

    GLuint shaderProgram = 0;
    GLuint vao = 0;
    GLuint vbo = 0;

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
    float darkModeFactor = 1.0f;     // 1.0 = dark theme, 0.0 = light theme
    bool hasInitializedCube = false; // Preserves cubie state across EGL context recreations

    // ------------------------------------------------------------------------
    // Projection, View & Spherical Orbit Camera
    // ------------------------------------------------------------------------

    Mat4 projectionMatrix = Mat4::identity();
    Mat4 viewMatrix = Mat4::identity();

    static constexpr float PI = 3.14159265358979323846f;
    static constexpr float HALF_PI = 1.57079632679489661923f;
    static constexpr float TWO_PI = 6.28318530717958647692f;

    static constexpr float DEFAULT_YAW = 0.65f;
    static constexpr float DEFAULT_PITCH = 0.45f;
    static constexpr float SENSITIVITY = 0.005f;
    static constexpr float CAM_RESET_RATE = 3.6f; // Progress/sec (~0.28s recenter)

    bool isResettingCamera = false;
    float camResetProgress = 0.0f;
    float startYaw = 0.0f;
    float startPitch = 0.0f;
    float deltaYaw = 0.0f; // Shortest-path angular delta computed via std::remainder

    float yaw = DEFAULT_YAW;
    float pitch = DEFAULT_PITCH;

    // ------------------------------------------------------------------------
    // Cube Grid & Delta-Time Layer-Turn Animation Queue
    // ------------------------------------------------------------------------

    static constexpr float BASE_TURN_RATE = 3.9f;     // Progress/sec (~0.26s per 90-deg turn at 1.0x)
    static constexpr float BASE_AUTOPLAY_BEAT_SEC = 0.10f; // Inter-move pause at 1.0x speed
    static constexpr float MAX_DELTA_TIME_SEC = 0.05f; // Clamp frame dt to prevent large jumps on resume

    Cubie cubies[27];

    std::queue<Move> moveQueue;
    bool isAnimating = false;
    Move currentMove{0, 1, 0};
    float animProgress = 0.0f;         // Normalized [0, 1] progress for currentMove
    float currentAngle = 0.0f;         // Eased angle in radians applied to active slice
    float targetAngle = 0.0f;          // Total target rotation in radians (quarterTurns * pi/2)
    float speedMultiplier = 1.0f;      // User speed multiplier [0.5x, 2.5x]
    float autoPlayDelayRemaining = 0.0f; // Remaining inter-move beat timer (seconds)

    std::chrono::steady_clock::time_point lastFrameTime{};
    bool hasLastFrameTime = false;

    void updateAnimation();
};







