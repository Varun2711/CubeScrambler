#include <GLES3/gl3.h>
#include "CubeRenderer.h"

void CubeRenderer::init() {
    glClearColor(0.12f, 0.13f, 0.16f, 1.0f);
    glEnable(GL_DEPTH_TEST);
}

void CubeRenderer::resize(int height, int width) {
    glViewport(0, 0, width, height);
}

void CubeRenderer::render() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

