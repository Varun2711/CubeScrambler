#pragma once

#include <GLES3/gl3.h>
#include <android/log.h>

const char* VERTEX_SHADER_SRC = R"(
#version 300 es
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;

uniform mat4 uMVP;
uniform mat4 uModel;

out vec3 vNormal;
out vec2 vUV;

void main() {
    gl_Position = uMVP * vec4(aPos, 1.0);

    // rotate normal by the upper left 3x3 of the model matrix
    vNormal = mat3(uModel) * aNormal;
    vUV = aUV;
}
)";

const char* FRAGMENT_SHADER_SRC = R"(
#version 300 es

precision mediump float;

in vec3 vNormal;
in vec3 vUV;

uniform vec3 uStickerColor;

out vec4 fragColor;

void main() {
    // Procedural Rounded Sticker SDF (Signed Distance Field)
    // vUV is in [-1, 1]. Sticker covers inner 82% with corner radius 0.12
    vec2 d = abs(vUV) - vec2(0.70, 0.70);
    float dist = length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - 0.12;

    // smooth anti-aliased edge between sticker
    float isSticker = 1.0 - smoothstep(-0.02, 0.02, dist);

    vec3 plasticColor = vec3(0.08, 0.08, 0.09);
    vec3 baseColor = mix(plasticColor, uStickerColor, isSticker);

    // studio lighting (directional light from the top)
    vec3 N = normalize(vNormal);
    vec3 L = normalize(vec3(0.5, 0.8, 0.6));
    float diff = max(dot(N, L), 0.0);

    // ambient + diffuse
    vec3 litColor = baseColor * (0.35 + 0.65 * diff);

    fragColor = vec4(litColor, 1.0);
}
)";

inline GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        __android_log_print(ANDROID_LOG_ERROR, "CubeScrambler", "Shader compile error: %s", infoLog);
    }

    return shader;
}

inline GLuint createShaderProgram(const char* vsSource, const char* fsSource) {
    GLuint vs = compileShader(GL_VERTEX_SHADER, vsSource);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fsSource);

    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    GLint success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(program, 512, nullptr, infoLog);
        __android_log_print(ANDROID_LOG_ERROR, "CubeScrambler", "Program Link Error: %s", infoLog);
    }

    glDeleteShader(vs);
    glDeleteShader(fs);
    return program;
}


