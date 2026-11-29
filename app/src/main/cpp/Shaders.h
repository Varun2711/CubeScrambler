#pragma once

/**
 * Shaders.h
 * OpenGL ES 3.00 GLSL shader sources (procedural beveled cubies, rounded-rect stickers,
 * symmetric dual-light shading, dark-mode calibration) and shader compilation helpers.
 */

#include <GLES3/gl3.h>
#include <android/log.h>

// ============================================================================
// Vertex Shader (GLSL ES 3.00)
// ============================================================================

const char* VERTEX_SHADER_SRC = R"(#version 300 es
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;

uniform mat4 uMVP;   // Combined Model-View-Projection matrix
uniform mat4 uModel; // Per-cubie world transform (translation + accumulated & active rotation)

out vec3 vNormal;    // World-space face normal
out vec3 vWorldPos;  // World-space fragment position for view vector calculation
out vec2 vUV;        // Face-local UVs in [-1, 1] for procedural bevels and stickers

void main() {
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    gl_Position = uMVP * vec4(aPos, 1.0);

    // Rotate normal by the upper-left 3x3 of uModel (safe since uModel has no non-uniform scale)
    vNormal = mat3(uModel) * aNormal;
    vWorldPos = worldPos.xyz;
    vUV = aUV;
}
)";

// ============================================================================
// Fragment Shader (GLSL ES 3.00)
// ============================================================================

const char* FRAGMENT_SHADER_SRC = R"(#version 300 es
precision highp float;

in vec3 vNormal;
in vec3 vWorldPos;
in vec2 vUV;

uniform vec3 uStickerColor; // Face RGB (or PLASTIC_COLOR for internal faces)
uniform vec3 uCameraPos;    // World-space eye position for specular highlights
uniform float uDarkMode;    // 0.0 = light theme, 1.0 = dark theme (softens glare & luminance)

out vec4 fragColor;

void main() {
    vec3 N_face = normalize(vNormal);

    // Build an orthonormal tangent basis on the face to bend normals along beveled edges
    vec3 upRef = (abs(N_face.y) < 0.99) ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
    vec3 T = normalize(cross(upRef, N_face));
    vec3 B = cross(N_face, T);

    // 1. Procedural 3D Cubie Edge Bevel (outer 12% of the cubie face)
    vec2 bevelZone = max(abs(vUV) - vec2(0.88, 0.88), 0.0) / 0.12;
    vec2 bevelSlope = sign(vUV) * bevelZone * bevelZone * 0.45;
    vec3 N_beveled = normalize(N_face + T * bevelSlope.x + B * bevelSlope.y);

    // 2. Detect whether this face is an outer sticker face or an inner black-plastic face
    float isOuterFace = step(0.10, max(uStickerColor.r, max(uStickerColor.g, uStickerColor.b)));

    // 3. Procedural Rounded Sticker SDF (covers inner 87% with corner radius 0.08)
    vec2 d = abs(vUV) - vec2(0.79, 0.79);
    float stickerDist = length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - 0.08;
    float isSticker = (1.0 - smoothstep(-0.015, 0.015, stickerDist)) * isOuterFace;

    // Subtle sticker edge bevel highlight right along the sticker boundary
    float stickerRim = exp(-abs(stickerDist) * 45.0) * isOuterFace;

    // Deep charcoal plastic core + recessed seam darkening at the very edge of the cubie
    float edgeGroove = smoothstep(0.94, 1.0, max(abs(vUV.x), abs(vUV.y)));
    vec3 plasticColor = mix(vec3(0.06, 0.065, 0.075), vec3(0.02, 0.02, 0.025), edgeGroove);

    vec3 baseColor = mix(plasticColor, uStickerColor, isSticker);
    vec3 N = mix(N_beveled, N_face, isSticker * 0.85);

    // 4. Symmetric Dual Studio Lights (Equal front & back key lights so colors never dull)
    vec3 V = normalize(uCameraPos - vWorldPos);
    vec3 L1 = normalize(vec3(0.55, 0.80, 0.65));
    vec3 L2 = -L1; // Equal-strength secondary light source on the opposite side

    float diff1 = max(dot(N, L1), 0.0);
    float diff2 = max(dot(N, L2), 0.0);
    // High base brightness (0.80) + equal 0.24 directional boost on both front and back hemispheres
    float diffuse = 0.80 + 0.24 * (diff1 + diff2);

    // Blinn-Phong specular: sharper & brighter on glossy stickers than matte plastic
    vec3 H1 = normalize(L1 + V);
    vec3 H2 = normalize(L2 + V);
    float shininess = mix(14.0, 56.0, isSticker);
    float specStrength = mix(0.10, 0.30, isSticker);
    float spec1 = pow(max(dot(N, H1), 0.0), shininess);
    float spec2 = pow(max(dot(N, H2), 0.0), shininess);
    float spec = (spec1 + spec2) * specStrength + stickerRim * 0.06;

    // 5. Dark-mode calibration: gently attenuate sticker intensity & specular glare on dark backdrops
    float lumScale = mix(1.0, 0.90, uDarkMode);
    float specScale = mix(1.0, 0.78, uDarkMode);
    vec3 litColor = baseColor * (diffuse * lumScale) + vec3(spec * specScale);
    fragColor = vec4(litColor, 1.0);
}
)";

// ============================================================================
// Shader Compilation & Linking Helpers
// ============================================================================

// Compiles a GLSL shader stage and logs diagnostics to logcat on failure.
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

// Links vertex + fragment shaders into a GL program and frees intermediate shader objects.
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


