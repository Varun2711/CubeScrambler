#include <algorithm>

#include "CubeRenderer.h"
#include "Shaders.h"


static inline float easeInOutCubic(float t) {
    return (t < 0.5f)
           ? (4.0f * t * t * t)
           : (1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f);
}

void CubeRenderer::setAnimSpeed(float multiplier) {
    multiplier = std::clamp(multiplier, 0.5f, 2.5f);
    animSpeed = BASE_ANIM_SPEED * multiplier;
}

bool CubeRenderer::isBusy() {
    return isAnimating || !moveQueue.empty();
}

void CubeRenderer::updateAnimation() {

    if (isResettingCamera) {
        camResetProgress += camResetSpeed;
        float eased = easeInOutCubic(camResetProgress);
        yaw = startYaw + deltaYaw*eased;
        pitch = startPitch + (DEFAULT_PITCH - startPitch)*eased;

        if (camResetProgress >= 1.0f) {
            isResettingCamera = false;
            yaw = DEFAULT_YAW;
            pitch = DEFAULT_PITCH;
        }
    }

    if (!isAnimating && !moveQueue.empty()) {
        currentMove = moveQueue.front();
        moveQueue.pop();
        animProgress = 0.0f;
        currentAngle = 0.0f;
        targetAngle = static_cast<float>(currentMove.quarterTurns) * static_cast<float>(M_PI_2);
        isAnimating = true;
    }

    if (isAnimating) {
        float stepMultiplier = (std::abs(currentMove.quarterTurns) == 2) ? 0.74f : 1.0f;
        animProgress += animSpeed * stepMultiplier;

        if (animProgress >= 1.0f) {
            Mat4 rot = getRotationMatrix(currentMove.axis, targetAngle);
            for (auto & c : cubies) {
                if (isCubeInLayer(c, currentMove.axis, currentMove.layer)) {
                    auto oldX = static_cast<float>(c.x);
                    auto oldY = static_cast<float>(c.y);
                    auto oldZ = static_cast<float>(c.z);
                    // Rotate the cubie's (x, y, z) grid coordinates to its new {-1, 0, +1} slot
                    c.x = static_cast<int>(std::round(rot.m[0] * oldX + rot.m[4] * oldY + rot.m[8]  * oldZ));
                    c.y = static_cast<int>(std::round(rot.m[1] * oldX + rot.m[5] * oldY + rot.m[9]  * oldZ));
                    c.z = static_cast<int>(std::round(rot.m[2] * oldX + rot.m[6] * oldY + rot.m[10] * oldZ));
                    // Bake the completed 90/180-deg turn into the cubie's orientation
                    c.rotation = rot * c.rotation;
                }
            }

            animProgress = 0.0f;
            currentAngle = 0.0f;
            isAnimating = false;
        } else {
            currentAngle = targetAngle * easeInOutCubic(animProgress);
        }
    }
}

void CubeRenderer::resetCube() {
    while (!moveQueue.empty()) moveQueue.pop();
    isAnimating = false;
    animProgress = 0.0f;
    currentAngle = 0.0f;

    int idx = 0;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            for (int z = -1; z <= 1; ++z) {
                Cubie& c = cubies[idx++];
                c.x = x;
                c.y = y;
                c.z = z;

                c.rotation = Mat4::identity();

                c.colors[0] = (x ==  1) ? FACE_COLORS[0] : PLASTIC_COLOR; // +X Right
                c.colors[1] = (x == -1) ? FACE_COLORS[1] : PLASTIC_COLOR; // -X Left
                c.colors[2] = (y ==  1) ? FACE_COLORS[2] : PLASTIC_COLOR; // +Y Up
                c.colors[3] = (y == -1) ? FACE_COLORS[3] : PLASTIC_COLOR; // -Y Down
                c.colors[4] = (z ==  1) ? FACE_COLORS[4] : PLASTIC_COLOR; // +Z Front
                c.colors[5] = (z == -1) ? FACE_COLORS[5] : PLASTIC_COLOR; // -Z Back
            }
        }
    }
}

void CubeRenderer::init() {
    glClearColor(bgR, bgG, bgB, 1.0f);
    glEnable(GL_DEPTH_TEST);

    // compile shaders and create the program
    // and then extract locations of uniform objects
    shaderProgram = createShaderProgram(VERTEX_SHADER_SRC, FRAGMENT_SHADER_SRC);
    uMVPLoc = glGetUniformLocation(shaderProgram, "uMVP");
    uModelLoc = glGetUniformLocation(shaderProgram, "uModel");
    uStickerColorLoc = glGetUniformLocation(shaderProgram, "uStickerColor");
    uCameraPosLoc = glGetUniformLocation(shaderProgram, "uCameraPos");
    uDarkModeLoc = glGetUniformLocation(shaderProgram, "uDarkMode");

    // create vertex array object and vertex buffer object
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    // bind array and buffers
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    // load data onto the buffer
    glBufferData(GL_ARRAY_BUFFER, sizeof(CUBIE_VERTICES), CUBIE_VERTICES, GL_STATIC_DRAW);

    constexpr GLsizei stride = 8 * sizeof(float);

    // location = 0; aPos
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(0);

    // location = 1; aNormal
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3*sizeof(float)));
    glEnableVertexAttribArray(1);

    // location = 2; aUV
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6*sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);

    // initialize view matrix
    viewMatrix = Mat4::lookAt(
            Vec3{2.5f, 2.2f, 3.2f},
            Vec3{0.0f, 0.0f, 0.0f},
            Vec3{0.0f, 1.0f, 0.0f}
            );

    // reset the cube only on first initialization to preserve state across theme switches
    if (!hasInitializedCube) {
        resetCube();
        hasInitializedCube = true;
    }
}

void CubeRenderer::resize(int height, int width) {
    // get viewport dimensions
    glViewport(0, 0, width, height);

    // compute aspect ratio and generate project matrix
    float aspect = (height > 0) ? (static_cast<float>(width) / static_cast<float>(height)) : 1.0f;
    projectionMatrix = Mat4::perspective(0.785398f, aspect, 0.1f, 100.0f);
}

void CubeRenderer::render() {
    updateAnimation();
    // clear frame with current theme backdrop
    glClearColor(bgR, bgG, bgB, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);


    glUseProgram(shaderProgram);
    glUniform1f(uDarkModeLoc, darkModeFactor);
    glBindVertexArray(vao);

    const float radius = 13.5f;
     //for a single cubie
    Vec3 eye = {
            radius * cos(pitch) * sin(yaw),
            radius * sin(pitch),
            radius * cos(pitch) * cos(yaw)
    };

    viewMatrix = Mat4::lookAt(eye, Vec3{0.0f, 0.0f, 0.0f}, Vec3{0.0f, 1.0f, 0.0f});
    glUniform3f(uCameraPosLoc, eye.x, eye.y, eye.z);

    for (int i = 0; i < 27; ++i) {
        const Cubie& cubie = cubies[i];
        Mat4 model = Mat4::translate(cubie.x, cubie.y, cubie.z) * cubie.rotation;
        if (isAnimating && isCubeInLayer(cubie, currentMove.axis, currentMove.layer)) {
            model = getRotationMatrix(currentMove.axis, currentAngle) * model;
        }
        Mat4 mvp = projectionMatrix * viewMatrix * model;

        // load model and mvp matrices
        glUniformMatrix4fv(uMVPLoc, 1, GL_FALSE, mvp.m);
        glUniformMatrix4fv(uModelLoc, 1, GL_FALSE, model.m);

        // color the cubie
        for (int face = 0; face < 6; ++face) {
            const Vec3& c = cubie.colors[face];
            glUniform3f(uStickerColorLoc, c.x, c.y, c.z);
            glDrawArrays(GL_TRIANGLES, face*6, 6);
        }
    }
    glBindVertexArray(0);
}

void CubeRenderer::onTouchDrag(float dx, float dy) {
    isResettingCamera = false;

    yaw -= dx * sensitivity;
    pitch += dy * sensitivity;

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
    deltaYaw = std::remainder(DEFAULT_YAW - startYaw, 2.0f * M_PI);
}



