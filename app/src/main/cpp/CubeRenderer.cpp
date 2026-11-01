#include "CubeRenderer.h"
#include "Shaders.h"
#include "CubieMesh.h"

void CubeRenderer::init() {
    glClearColor(0.12f, 0.13f, 0.16f, 1.0f);
    glEnable(GL_DEPTH_TEST);

    // compile shaders and create the program
    // and then extract locations of uniform objects
    shaderProgram = createShaderProgram(VERTEX_SHADER_SRC, FRAGMENT_SHADER_SRC);
    uMVPLoc = glGetUniformLocation(shaderProgram, "uMVP");
    uModelLoc = glGetUniformLocation(shaderProgram, "uModel");
    uStickerColorLoc = glGetUniformLocation(shaderProgram, "uStickerColor");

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

}

void CubeRenderer::resize(int height, int width) {
    // get viewport dimensions
    glViewport(0, 0, width, height);

    // compute aspect ratio and generate project matrix
    float aspect = (height > 0) ? (static_cast<float>(width) / static_cast<float>(height)) : 1.0f;
    projectionMatrix = Mat4::perspective(0.785398f, aspect, 0.1f, 100.0f);
}

void CubeRenderer::render() {
    // clear frame
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);


    glUseProgram(shaderProgram);
    glBindVertexArray(vao);

    const float radius = 4.5f;
    Vec3 eye = {
            radius * cos(pitch) * sin(yaw),
            radius * sin(pitch),
            radius * cos(pitch) * cos(yaw)
    };

    Mat4: viewMatrix = Mat4::lookAt(eye, Vec3{0.0f, 0.0f, 0.0f}, Vec3{0.0f, 1.0f, 0.0f});
    Mat4 model = Mat4::identity();
    Mat4 mvp = projectionMatrix * viewMatrix * model;

    glUniformMatrix4fv(uMVPLoc, 1, GL_FALSE, mvp.m);
    glUniformMatrix4fv(uModelLoc, 1, GL_FALSE, model.m);

    for (int face = 0; face < 6; ++face) {
        const Vec3& c = FACE_COLORS[face];
        glUniform3f(uStickerColorLoc, c.x, c.y, c.z);
        glDrawArrays(GL_TRIANGLES, face*6, 6);
    }

    glBindVertexArray(0);
}

void CubeRenderer::onTouchDrag(float dx, float dy) {
    yaw -= dx * sensitivity;
    pitch += dy * sensitivity;

    if (pitch > 1.4f) pitch = 1.4f;
    if (pitch < -1.4f) pitch = -1.4f;
}

