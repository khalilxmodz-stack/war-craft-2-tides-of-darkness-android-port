#include "engine/Game.h"
#include "engine/Diagnostics.h"

// SDLActivity resolves the exact exported symbol "SDL_main" from libmain.so.
// Force SDL's Android entry-point declarations even if the app target does not
// inherit SDL_PLATFORM_ANDROID from SDL's generated platform configuration.
#if defined(__ANDROID__)
#ifndef SDL_MAIN_NEEDED
#define SDL_MAIN_NEEDED
#endif
#ifndef SDL_MAIN_EXPORTED
#define SDL_MAIN_EXPORTED
#endif
#endif
#include <SDL3/SDL_main.h>
#include <string>
#include <cstdio>
#include <mutex>

#if defined(__ANDROID__)
#include <android/log.h>
#include <jni.h>
#include <SDL3/SDL_system.h>
#endif

void wc2Diagnostic(const char* message) {
    const char* safeMessage = message != nullptr ? message : "(null)";
#if defined(__ANDROID__)
    // Write to Android Logcat first. This works even when file access or the
    // SDL-to-Java callback is unavailable during native startup.
    __android_log_print(ANDROID_LOG_INFO, "Warcraft2Native", "%s", safeMessage);

    // Keep the direct shared-media file path as a fast persistent path.
    static std::mutex diagnosticMutex;
    {
        std::lock_guard<std::mutex> lock(diagnosticMutex);
        FILE* file = std::fopen(
            "/storage/emulated/0/Android/media/org.warcraft2.prototype/warcraft2_diagnostics.txt",
            "ab");
        if (file != nullptr) {
            std::fputs("NATIVE: ", file);
            std::fputs(safeMessage, file);
            std::fputc('\n', file);
            std::fflush(file);
            std::fclose(file);
            return;
        }
    }

    // If the shared path is unavailable, ask the live SDL Activity to append
    // the same message using its already-initialized Java diagnostics writer.
    JNIEnv* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    jobject activity = static_cast<jobject>(SDL_GetAndroidActivity());
    if (env == nullptr || activity == nullptr) {
        __android_log_print(ANDROID_LOG_ERROR, "Warcraft2Native",
            "Java diagnostics bridge unavailable: env=%p activity=%p",
            static_cast<void*>(env), static_cast<void*>(activity));
        return;
    }

    jclass activityClass = env->GetObjectClass(activity);
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        __android_log_print(ANDROID_LOG_ERROR, "Warcraft2Native",
            "GetObjectClass(Activity) raised a JNI exception.");
        activityClass = nullptr;
    }

    jmethodID logMethod = activityClass == nullptr
        ? nullptr
        : env->GetMethodID(activityClass, "logNativeFromSDL", "(Ljava/lang/String;)V");
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        __android_log_print(ANDROID_LOG_ERROR, "Warcraft2Native",
            "Could not resolve WarcraftSDLActivity.logNativeFromSDL(String).");
        logMethod = nullptr;
    }

    if (logMethod != nullptr) {
        jstring javaMessage = env->NewStringUTF(safeMessage);
        if (javaMessage == nullptr || env->ExceptionCheck()) {
            if (env->ExceptionCheck()) {
                env->ExceptionClear();
            }
            __android_log_print(ANDROID_LOG_ERROR, "Warcraft2Native",
                "Could not allocate Java diagnostic message.");
        } else {
            env->CallVoidMethod(activity, logMethod, javaMessage);
            if (env->ExceptionCheck()) {
                env->ExceptionClear();
                __android_log_print(ANDROID_LOG_ERROR, "Warcraft2Native",
                    "Java diagnostic callback threw an exception.");
            }
            env->DeleteLocalRef(javaMessage);
        }
    } else {
        __android_log_print(ANDROID_LOG_ERROR, "Warcraft2Native",
            "Java diagnostic callback method is unavailable.");
    }

    if (activityClass != nullptr) {
        env->DeleteLocalRef(activityClass);
    }
    env->DeleteLocalRef(activity);
#else
    SDL_Log("[Warcraft2] %s", safeMessage);
#endif
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    wc2Diagnostic("Exported SDL_main entered from Android SDLActivity.");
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
