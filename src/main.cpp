#include "engine/Game.h"
#include "engine/Diagnostics.h"
#include <SDL3/SDL_main.h>
#include <string>

#if defined(__ANDROID__)
#include <jni.h>

namespace {
JavaVM* diagnosticVm = nullptr;
jclass diagnosticClass = nullptr;
jmethodID diagnosticMethod = nullptr;
}

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void*) {
    JNIEnv* env = nullptr;
    if (vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) {
        return JNI_ERR;
    }

    jclass localClass = env->FindClass("org/warcraft2/prototype/CrashDiagnostics");
    if (localClass == nullptr) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        return JNI_ERR;
    }

    jmethodID method = env->GetStaticMethodID(
        localClass, "logNative", "(Ljava/lang/String;)V");
    if (method == nullptr) {
        env->DeleteLocalRef(localClass);
        if (env->ExceptionCheck()) env->ExceptionClear();
        return JNI_ERR;
    }

    diagnosticClass = static_cast<jclass>(env->NewGlobalRef(localClass));
    env->DeleteLocalRef(localClass);
    if (diagnosticClass == nullptr) return JNI_ERR;

    diagnosticVm = vm;
    diagnosticMethod = method;
    return JNI_VERSION_1_6;
}
#endif

void wc2Diagnostic(const char* message) {
#if defined(__ANDROID__)
    if (diagnosticVm == nullptr || diagnosticClass == nullptr || diagnosticMethod == nullptr) {
        return;
    }

    JNIEnv* env = nullptr;
    bool attachedHere = false;
    jint status = diagnosticVm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6);
    if (status == JNI_EDETACHED) {
        if (diagnosticVm->AttachCurrentThread(&env, nullptr) != JNI_OK) return;
        attachedHere = true;
    } else if (status != JNI_OK) {
        return;
    }

    jstring text = env->NewStringUTF(message != nullptr ? message : "(null)");
    if (text != nullptr) {
        env->CallStaticVoidMethod(diagnosticClass, diagnosticMethod, text);
        env->DeleteLocalRef(text);
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (attachedHere) diagnosticVm->DetachCurrentThread();
#else
    SDL_Log("[Warcraft2] %s", message != nullptr ? message : "(null)");
#endif
}

int main() {
    wc2Diagnostic("C++ main entered.");
    wc2::Game game;

    wc2Diagnostic("Calling Game::initialize().");
    if (!game.initialize()) {
        const char* error = SDL_GetError();
        wc2Diagnostic((std::string("Game::initialize FAILED. SDL_GetError: ") +
            (error != nullptr && error[0] != '\\0' ? error : "(empty)")).c_str());
        game.shutdown();
        wc2Diagnostic("Game shutdown completed after initialization failure.");
        return 1;
    }

    wc2Diagnostic("Game::initialize succeeded. Entering Game::run().");
    game.run();
    wc2Diagnostic("Game::run returned. Shutting down.");
    game.shutdown();
    wc2Diagnostic("C++ main finished normally.");
    return 0;
}
