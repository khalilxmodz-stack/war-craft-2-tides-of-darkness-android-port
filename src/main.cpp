#include "engine/Game.h"
#include "engine/Diagnostics.h"
#include <SDL3/SDL_main.h>
#include <string>
#include <cstdio>
#include <mutex>

#if defined(__ANDROID__)
#include <jni.h>
#include <SDL3/SDL_system.h>
#endif

void wc2Diagnostic(const char* message) {
#if defined(__ANDROID__)
    // Persist native messages without relying on SDL's JNI bridge.
    static std::mutex diagnosticMutex;
    {
        std::lock_guard<std::mutex> lock(diagnosticMutex);
        FILE* file = std::fopen(
            "/storage/emulated/0/Android/media/org.warcraft2.prototype/warcraft2_diagnostics.txt",
            "ab");
        if (file != nullptr) {
            std::fputs("NATIVE: ", file);
            std::fputs(message != nullptr ? message : "(null)", file);
            std::fputc('\n', file);
            std::fflush(file);
            std::fclose(file);
            return;
        }
    }

    // Use the live SDL Activity instead of JNI_OnLoad/class-loader caching.
    // SDL owns the current Activity and exposes it after WarcraftSDLActivity starts.
    JNIEnv* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    jobject activity = static_cast<jobject>(SDL_GetAndroidActivity());
    if (env == nullptr || activity == nullptr) {
        SDL_Log("[Warcraft2] Native diagnostic bridge unavailable: env/activity is null. %s",
            message != nullptr ? message : "(null)");
        return;
    }

    jclass activityClass = env->GetObjectClass(activity);
    jmethodID logMethod = activityClass == nullptr
        ? nullptr
        : env->GetMethodID(activityClass, "logNativeFromSDL", "(Ljava/lang/String;)V");

    if (env->ExceptionCheck()) {
        env->ExceptionClear();
    }

    if (logMethod != nullptr) {
        jstring javaMessage = env->NewStringUTF(message != nullptr ? message : "(null)");
        if (javaMessage != nullptr) {
            env->CallVoidMethod(activity, logMethod, javaMessage);
            if (env->ExceptionCheck()) {
                env->ExceptionClear();
                SDL_Log("[Warcraft2] Java diagnostic callback failed.");
            }
            env->DeleteLocalRef(javaMessage);
        }
    } else {
        SDL_Log("[Warcraft2] Native diagnostic callback method was not found. %s",
            message != nullptr ? message : "(null)");
    }

    if (activityClass != nullptr) {
        env->DeleteLocalRef(activityClass);
    }
    env->DeleteLocalRef(activity);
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
            (error != nullptr && error[0] != '\0' ? error : "(empty)")).c_str());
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
