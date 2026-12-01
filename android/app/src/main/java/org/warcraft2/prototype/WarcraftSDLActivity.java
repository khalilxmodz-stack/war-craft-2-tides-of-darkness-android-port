package org.warcraft2.prototype;

import android.os.Bundle;
import android.os.SystemClock;

import org.libsdl.app.SDLActivity;

/**
 * Thin SDL activity wrapper that records native-library loading and lifecycle
 * milestones in the exportable diagnostics file.
 */
public final class WarcraftSDLActivity extends SDLActivity {
    private static final long MINIMUM_EXPECTED_RUN_MS = 12000L;
    private long activityCreatedAtMs;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        activityCreatedAtMs = SystemClock.elapsedRealtime();
        CrashDiagnostics.log("WarcraftSDLActivity.onCreate entered.");
        try {
            super.onCreate(savedInstanceState);
            CrashDiagnostics.log("SDL onCreate returned. mBrokenLibraries=" + mBrokenLibraries);
        } catch (RuntimeException exception) {
            CrashDiagnostics.logException("SDL activity onCreate failed", exception);
            throw exception;
        } catch (Error error) {
            CrashDiagnostics.logException("SDL activity onCreate failed with an Error", error);
            throw error;
        }
    }

    @Override
    public void loadLibraries() {
        CrashDiagnostics.log("SDL shared-library loading started.");
        try {
            super.loadLibraries();
            CrashDiagnostics.log("SDL shared-library loading completed successfully.");
        } catch (RuntimeException exception) {
            CrashDiagnostics.logException("SDL shared-library loading failed", exception);
            throw exception;
        } catch (Error error) {
            CrashDiagnostics.logException("SDL shared-library loading failed with an Error", error);
            throw error;
        }
    }

    @Override
    protected void main() {
        // Record the exact library and native symbol passed to SDL's dispatcher.
        // This distinguishes a missing/unresolved SDL_main symbol from an early
        // return inside the game engine's C++ main function.
        String mainLibrary = getMainSharedObject();
        String mainFunction = getMainFunction();
        CrashDiagnostics.log("SDL native dispatch configuration: library=" +
            String.valueOf(mainLibrary) + ", function=" + String.valueOf(mainFunction));
        CrashDiagnostics.log("SDL native main entrypoint entered.");
        try {
            super.main();
            CrashDiagnostics.log("SDL native main entrypoint returned normally.");
        } catch (RuntimeException exception) {
            CrashDiagnostics.logException("SDL native main entrypoint failed", exception);
            throw exception;
        } catch (Error error) {
            CrashDiagnostics.logException("SDL native main entrypoint failed with an Error", error);
            throw error;
        }
    }

    /**
     * Called from the SDL native thread to persist C++ startup diagnostics.
     * CrashDiagnostics performs synchronized file writes, so no UI-thread hop
     * is required here.
     */
    public void logNativeFromSDL(String message) {
        CrashDiagnostics.log("NATIVE: " + (message == null ? "(null)" : message));
    }

    @Override
    protected void onResume() {
        CrashDiagnostics.log("SDL activity onResume.");
        super.onResume();
    }

    @Override
    protected void onPause() {
        CrashDiagnostics.log("SDL activity onPause.");
        super.onPause();
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        long runDurationMs = activityCreatedAtMs == 0L
            ? -1L
            : SystemClock.elapsedRealtime() - activityCreatedAtMs;
        CrashDiagnostics.log("SDL activity onDestroy. mBrokenLibraries=" +
            mBrokenLibraries + ", runDurationMs=" + runDurationMs);

        // Keep the session marker when SDL exits almost immediately. That can
        // happen when native initialization fails but the process itself does
        // not crash, and the launcher must still show the exportable log.
        if (!mBrokenLibraries && runDurationMs >= MINIMUM_EXPECTED_RUN_MS) {
            CrashDiagnostics.setGameSessionActive(this, false);
        } else {
            CrashDiagnostics.log("Keeping the interrupted-session marker for diagnostics.");
        }
    }
}
