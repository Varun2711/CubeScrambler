#include <jni.h>
#include <string>
#include "CubeRenderer.h"
#include "Scrambler.h"


static CubeRenderer renderer;
static Scrambler scrambler;
static bool hasScramble = false;

extern "C" JNIEXPORT void JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeInit(JNIEnv* env, jobject /* this */) {
    renderer.init();
}

extern "C" JNIEXPORT void JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeResize(JNIEnv* env, jobject /* this */, jint width, jint height) {
    renderer.resize(height, width);
}

extern "C" JNIEXPORT void JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeRender(JNIEnv* env, jobject /* this */) {
    renderer.render();
}

extern "C" JNIEXPORT void JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeOnTouchDrag(JNIEnv* env, jobject /* this */, jfloat dx, jfloat dy) {
    renderer.onTouchDrag(dx, dy);
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeNewScramble(JNIEnv* env, jobject /* this */) {
    renderer.resetCube();
    scrambler.generateMoves(20);
    hasScramble = true;
    std::string scrambleStr = scrambler.getScrambleString();
    return env->NewStringUTF(scrambleStr.c_str());
}

extern "C" JNIEXPORT void JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeReset(JNIEnv* env, jobject /* this */) {
    renderer.resetCube();
    scrambler.resetSteps();
}

extern "C" JNIEXPORT jint JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeNextStep(JNIEnv* env, jobject /* this */) {
    Move m{};
    if (scrambler.stepForward(m)) {
        renderer.enqueueMove(m.axis, m.layer, m.quarterTurns);
    }

    return scrambler.getCurrentStep();
}

extern  "C" JNIEXPORT jint JNICALL
Java_com_varun_cubescrambler_MainActivity_nativePrevStep(JNIEnv* env, jobject /* this */) {
    Move m{};
    if (scrambler.stepBackward(m)) {
        renderer.enqueueMove(m.axis, m.layer, m.quarterTurns);
    }

    return scrambler.getCurrentStep();
}

extern "C" JNIEXPORT void JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeSetTheme(JNIEnv* env, jobject /* this */, jfloat r, jfloat g, jfloat b, jboolean isDark) {
    renderer.setTheme(r, g, b, isDark == JNI_TRUE);
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeGetScramble(JNIEnv* env, jobject /* this */) {
    if (!hasScramble) {
        return env->NewStringUTF("");
    }
    std::string scrambleStr = scrambler.getScrambleString();
    return env->NewStringUTF(scrambleStr.c_str());
}

extern "C" JNIEXPORT jint JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeGetCurrentStep(JNIEnv* env, jobject /* this */) {
    return scrambler.getCurrentStep();
}

extern "C" JNIEXPORT void JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeResetCamera(JNIEnv* env, jobject /* this */) {
    renderer.resetCamera();
}

extern "C" JNIEXPORT void JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeSetAnimSpeed(JNIEnv* env, jobject /* this */, jfloat multiplier) {
    renderer.setAnimSpeed(multiplier);
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_varun_cubescrambler_MainActivity_nativeIsBusy(JNIEnv* env, jobject /* this */) {
    return renderer.isBusy();
}
