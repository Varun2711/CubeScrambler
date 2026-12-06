/**
 * native-lib.cpp
 * JNI bridge exposing CubeRenderer and Scrambler to MainActivity.
 * The file-static singletons (`renderer`, `scrambler`, `hasScramble`) live in native
 * process memory across Activity recreations (e.g., theme changes and screen rotations).
 * Callers dispatch GL/cube-state methods via `glSurfaceView.queueEvent` on the GL thread.
 */

#include <jni.h>
#include <string>
#include "CubeRenderer.h"
#include "Scrambler.h"

// Persistent native singletons surviving Activity configuration changes
static CubeRenderer renderer;
static Scrambler scrambler;
static bool hasScramble = false;

// ============================================================================
// OpenGL Lifecycle
// ============================================================================

extern "C" JNIEXPORT void JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeInit(JNIEnv* /* env */, jobject /* this */) {
    renderer.init();
}

extern "C" JNIEXPORT void JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeResize(JNIEnv* /* env */, jobject /* this */, jint width, jint height) {
    renderer.resize(width, height);
}

extern "C" JNIEXPORT void JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeRender(JNIEnv* /* env */, jobject /* this */) {
    renderer.render();
}

// ============================================================================
// Touch Input
// ============================================================================

extern "C" JNIEXPORT void JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeOnTouchDrag(JNIEnv* /* env */, jobject /* this */, jfloat dx, jfloat dy) {
    renderer.onTouchDrag(dx, dy);
}

// ============================================================================
// Scramble Generation & Stepping
// ============================================================================

extern "C" JNIEXPORT jstring JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeNewScramble(JNIEnv* env, jobject /* this */) {
    renderer.resetCube();
    scrambler.generateMoves(20);
    hasScramble = true;
    std::string scrambleStr = scrambler.getScrambleString();
    return env->NewStringUTF(scrambleStr.c_str());
}

extern "C" JNIEXPORT void JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeReset(JNIEnv* /* env */, jobject /* this */) {
    renderer.resetCube();
    scrambler.resetSteps();
}

extern "C" JNIEXPORT jint JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeNextStep(JNIEnv* /* env */, jobject /* this */) {
    Move m{};
    if (scrambler.stepForward(m)) {
        renderer.enqueueMove(m.axis, m.layer, m.quarterTurns);
    }

    return scrambler.getCurrentStep();
}

extern "C" JNIEXPORT jint JNICALL
Java_com_varun_cubescrambler_MainActivity_nativePrevStep(JNIEnv* /* env */, jobject /* this */) {
    Move m{};
    if (scrambler.stepBackward(m)) {
        renderer.enqueueMove(m.axis, m.layer, m.quarterTurns);
    }

    return scrambler.getCurrentStep();
}

// ============================================================================
// Theme, State Queries & Playback Controls
// ============================================================================

extern "C" JNIEXPORT void JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeSetTheme(JNIEnv* /* env */, jobject /* this */, jfloat r, jfloat g, jfloat b, jboolean isDark) {
    renderer.setTheme(r, g, b, isDark == JNI_TRUE);
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeGetScramble(JNIEnv* env, jobject /* this */) {
    // Return empty string before first scramble so Activity knows to generate an initial one
    if (!hasScramble) {
        return env->NewStringUTF("");
    }
    std::string scrambleStr = scrambler.getScrambleString();
    return env->NewStringUTF(scrambleStr.c_str());
}

extern "C" JNIEXPORT jint JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeGetCurrentStep(JNIEnv* /* env */, jobject /* this */) {
    return scrambler.getCurrentStep();
}

extern "C" JNIEXPORT void JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeResetCamera(JNIEnv* /* env */, jobject /* this */) {
    renderer.resetCamera();
}

extern "C" JNIEXPORT void JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeSetAnimSpeed(JNIEnv* /* env */, jobject /* this */, jfloat multiplier) {
    renderer.setAnimSpeed(multiplier);
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeIsBusy(JNIEnv* /* env */, jobject /* this */) {
    return renderer.isBusy() ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeNeedsRender(JNIEnv* /* env */, jobject /* this */) {
    return renderer.needsRender() ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeIsCameraDefault(JNIEnv* /* env */, jobject /* this */) {
    return renderer.isCameraDefault() ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT void JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeArmAutoPlayDelay(JNIEnv* /* env */, jobject /* this */) {
    renderer.armAutoPlayDelay();
}

extern "C" JNIEXPORT void JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeClearAutoPlayDelay(JNIEnv* /* env */, jobject /* this */) {
    renderer.clearAutoPlayDelay();
}
