#include <algorithm>

#include "CubeRenderer.h"
#include "Shaders.h"

// ============================================================================
// Easing & Animation Speed Controls
// ============================================================================

// Standard cubic ease-in-out curve mapping normalized time t in [0, 1] -> [0, 1].
static inline float easeInOutCubic(float t) {
    return (t < 0.5f)
           ? (4.0f * t * t * t)
           : (1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f);
}

void CubeRenderer::setAnimSpeed(float multiplier) {
    speedMultiplier = std::clamp(multiplier, 0.5f, 2.5f);
}

void CubeRenderer::armAutoPlayDelay() {
    autoPlayDelayRemaining = BASE_AUTOPLAY_BEAT_SEC / speedMultiplier;
}

void CubeRenderer::clearAutoPlayDelay() {
    autoPlayDelayRemaining = 0.0f;
}

bool CubeRenderer::isBusy() const {
    return isAnimating || !moveQueue.empty() || autoPlayDelayRemaining > 0.0f;
}

bool CubeRenderer::needsRender() const {
    return isAnimating || !moveQueue.empty() || isResettingCamera || autoPlayDelayRemaining > 0.0f;
}

bool CubeRenderer::isCameraDefault() const {
    return std::abs(std::remainder(yaw - DEFAULT_YAW, TWO_PI)) < 0.01f
           && std::abs(pitch - DEFAULT_PITCH) < 0.01f;
}

// ============================================================================
// Per-Frame Animation Loop
// ============================================================================

void CubeRenderer::updateAnimation() {
    // Compute frame-rate-independent delta time (seconds)
    const auto now = std::chrono::steady_clock::now();
    float dt = 0.0f;
    if (!hasLastFrameTime) {
        hasLastFrameTime = true;
    } else {
        dt = std::chrono::duration<float>(now - lastFrameTime).count();
        dt = std::clamp(dt, 0.0f, MAX_DELTA_TIME_SEC);
    }
    lastFrameTime = now;

    // 1. Interpolate camera back to default (yaw, pitch) when recenter is active
    if (isResettingCamera) {
        camResetProgress += CAM_RESET_RATE * dt;
        if (camResetProgress >= 1.0f) {
            isResettingCamera = false;
            camResetProgress = 0.0f;
            yaw = DEFAULT_YAW;
            pitch = DEFAULT_PITCH;
        } else {
            float eased = easeInOutCubic(camResetProgress);
            yaw = startYaw + deltaYaw * eased;
            pitch = startPitch + (DEFAULT_PITCH - startPitch) * eased;
        }
    }

    // 2. Pop next queued move if idle
    if (!isAnimating && !moveQueue.empty()) {
        currentMove = moveQueue.front();
        moveQueue.pop();
        animProgress = 0.0f;
        currentAngle = 0.0f;
        targetAngle = static_cast<float>(currentMove.quarterTurns) * HALF_PI;
        isAnimating = true;
    }

    // 3. Advance active layer-turn animation; bake & snap transform when complete
    if (isAnimating) {
        // Slightly slower progress rate (0.74x) for 180-degree double turns so they remain readable
        float stepMultiplier = (std::abs(currentMove.quarterTurns) == 2) ? 0.74f : 1.0f;
        animProgress += BASE_TURN_RATE * speedMultiplier * stepMultiplier * dt;

        if (animProgress >= 1.0f) {
            Mat4 rot = getRotationMatrix(currentMove.axis, targetAngle);
            for (auto& c : cubies) {
                if (isCubeInLayer(c, currentMove.axis, currentMove.layer)) {
                    auto oldX = static_cast<float>(c.x);
                    auto oldY = static_cast<float>(c.y);
                    auto oldZ = static_cast<float>(c.z);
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

            animProgress = 0.0f;
            currentAngle = 0.0f;
            isAnimating = false;
        } else {
            currentAngle = targetAngle * easeInOutCubic(animProgress);
        }
    }

    // 4. Tick down inter-move auto-play beat only after the active move finishes
    if (!isAnimating && moveQueue.empty() && autoPlayDelayRemaining > 0.0f) {
        autoPlayDelayRemaining = std::max(0.0f, autoPlayDelayRemaining - dt);
    }

    // Reset dt anchor when idle so paused intervals never cause a jump on wake-up
    if (!needsRender()) {
        hasLastFrameTime = false;
    }
}

// ============================================================================
// Cube State Initialization & Reset
// ============================================================================

void CubeRenderer::resetCube() {
    while (!moveQueue.empty()) moveQueue.pop();
    isAnimating = false;
    animProgress = 0.0f;
    currentAngle = 0.0f;
    autoPlayDelayRemaining = 0.0f;

    // Populate all 27 cubies at solved grid positions {-1, 0, +1}^3 with outer stickers only
    int idx = 0;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            for (int z = -1; z <= 1; ++z) {
                Cubie& c = cubies[idx++];
                c.x = x;
                c.y = y;
                c.z = z;

                c.rotation = Mat4::identity();

                c.hasSticker[0] = (x ==  1);
                c.hasSticker[1] = (x == -1);
                c.hasSticker[2] = (y ==  1);
                c.hasSticker[3] = (y == -1);
                c.hasSticker[4] = (z ==  1);
                c.hasSticker[5] = (z == -1);

                c.colors[0] = c.hasSticker[0] ? FACE_COLORS[0] : PLASTIC_COLOR; // +X Right
                c.colors[1] = c.hasSticker[1] ? FACE_COLORS[1] : PLASTIC_COLOR; // -X Left
                c.colors[2] = c.hasSticker[2] ? FACE_COLORS[2] : PLASTIC_COLOR; // +Y Up
                c.colors[3] = c.hasSticker[3] ? FACE_COLORS[3] : PLASTIC_COLOR; // -Y Down
                c.colors[4] = c.hasSticker[4] ? FACE_COLORS[4] : PLASTIC_COLOR; // +Z Front
                c.colors[5] = c.hasSticker[5] ? FACE_COLORS[5] : PLASTIC_COLOR; // -Z Back
            }
        }
    }
}

// ============================================================================
// OpenGL ES Lifecycle (Init, Resize, Render)
// ============================================================================

void CubeRenderer::init() {
    glClearColor(bgR, bgG, bgB, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE); // All 6 cubie faces are CCW outward; skip back-facing triangles

    // Compile shaders and cache uniform locations
    shaderProgram = createShaderProgram(VERTEX_SHADER_SRC, FRAGMENT_SHADER_SRC);
    if (shaderProgram != 0) {
        uMVPLoc = glGetUniformLocation(shaderProgram, "uMVP");
        uModelLoc = glGetUniformLocation(shaderProgram, "uModel");
        uStickerColorLoc = glGetUniformLocation(shaderProgram, "uStickerColor");
        uHasStickerLoc = glGetUniformLocation(shaderProgram, "uHasSticker");
        uHalfSizeLoc = glGetUniformLocation(shaderProgram, "uHalfSize");
        uCameraPosLoc = glGetUniformLocation(shaderProgram, "uCameraPos");
        uDarkModeLoc = glGetUniformLocation(shaderProgram, "uDarkMode");
    }

    // Allocate shared unit-cubie VAO/VBO (drawn 27 times per frame)
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glBufferData(GL_ARRAY_BUFFER, sizeof(CUBIE_VERTICES), CUBIE_VERTICES, GL_STATIC_DRAW);

    constexpr GLsizei stride = 8 * sizeof(float);

    // location = 0: aPos (vec3)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(0);

    // location = 1: aNormal (vec3)
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3*sizeof(float)));
    glEnableVertexAttribArray(1);

    // location = 2: aUV (vec2)
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6*sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);

    // Reset the cube only on first initialization so cubies survive theme switches / EGL recreation
    if (!hasInitializedCube) {
        resetCube();
        hasInitializedCube = true;
    }
}

void CubeRenderer::resize(int width, int height) {
    glViewport(0, 0, width, height);

    // 45-degree vertical FOV (0.785398 rad) perspective projection
    float aspect = (height > 0) ? (static_cast<float>(width) / static_cast<float>(height)) : 1.0f;
    projectionMatrix = Mat4::perspective(0.785398f, aspect, 0.1f, 100.0f);
}

void CubeRenderer::render() {
    updateAnimation();

    // Clear frame with current theme backdrop
    glClearColor(bgR, bgG, bgB, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (shaderProgram == 0) return;

    glUseProgram(shaderProgram);
    glUniform1f(uDarkModeLoc, darkModeFactor);
    glUniform1f(uHalfSizeLoc, S);
    glBindVertexArray(vao);

    // Convert spherical (yaw, pitch) camera orbit angles at fixed radius into world eye position
    const float radius = 13.5f;
    Vec3 eye = {
            radius * std::cos(pitch) * std::sin(yaw),
            radius * std::sin(pitch),
            radius * std::cos(pitch) * std::cos(yaw)
    };

    viewMatrix = Mat4::lookAt(eye, Vec3{0.0f, 0.0f, 0.0f}, Vec3{0.0f, 1.0f, 0.0f});
    glUniform3f(uCameraPosLoc, eye.x, eye.y, eye.z);

    // Draw each of the 26 visible cubies (skip invisible center core at origin),
    // pre-multiplying any in-flight layer rotation around origin
    for (int i = 0; i < 27; ++i) {
        const Cubie& cubie = cubies[i];
        if (cubie.x == 0 && cubie.y == 0 && cubie.z == 0) continue;

        Mat4 model = Mat4::translate(
                static_cast<float>(cubie.x),
                static_cast<float>(cubie.y),
                static_cast<float>(cubie.z)
        ) * cubie.rotation;
        if (isAnimating && isCubeInLayer(cubie, currentMove.axis, currentMove.layer)) {
            model = getRotationMatrix(currentMove.axis, currentAngle) * model;
        }
        Mat4 mvp = projectionMatrix * viewMatrix * model;

        glUniformMatrix4fv(uMVPLoc, 1, GL_FALSE, mvp.m);
        glUniformMatrix4fv(uModelLoc, 1, GL_FALSE, model.m);

        // Render each of the 6 cubie faces with its assigned sticker or plastic color
        for (int face = 0; face < 6; ++face) {
            const Vec3& c = cubie.colors[face];
            glUniform3f(uStickerColorLoc, c.x, c.y, c.z);
            glUniform1f(uHasStickerLoc, cubie.hasSticker[face] ? 1.0f : 0.0f);
            glDrawArrays(GL_TRIANGLES, face*6, 6);
        }
    }
    glBindVertexArray(0);
}

// ============================================================================
// Touch Orbit & Move/Theme Configuration
// ============================================================================

void CubeRenderer::onTouchDrag(float dx, float dy) {
    // Cancel any active camera recenter animation as soon as the user drags
    isResettingCamera = false;

    yaw -= dx * SENSITIVITY;
    pitch += dy * SENSITIVITY;

    // Clamp pitch to [-1.4, +1.4] rad (~80 deg) to prevent gimbal flip over the poles
    if (pitch > 1.4f) pitch = 1.4f;
    if (pitch < -1.4f) pitch = -1.4f;
}


void CubeRenderer::enqueueMove(int axis, int layer, int quarterTurns) {
    moveQueue.push(Move{axis, layer, quarterTurns});
}

void CubeRenderer::setTheme(float r, float g, float b, bool darkMode) {
    bgR = r;
    bgG = g;
    bgB = b;
    darkModeFactor = darkMode ? 1.0f : 0.0f;
}

void CubeRenderer::resetCamera() {
    isResettingCamera = true;
    camResetProgress = 0.0f;
    startYaw = yaw;
    startPitch = pitch;
    // Wrap angular difference into [-pi, pi] so the camera always spins the shortest way back
    deltaYaw = std::remainder(DEFAULT_YAW - startYaw, TWO_PI);
}



