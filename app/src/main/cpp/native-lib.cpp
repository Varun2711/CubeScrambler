#include <jni.h>
#include <string>
#include "CubeRenderer.h"


static CubeRenderer renderer;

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

