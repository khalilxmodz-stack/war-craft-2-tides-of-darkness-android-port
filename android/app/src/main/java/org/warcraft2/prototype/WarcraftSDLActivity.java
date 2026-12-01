package org.warcraft2.prototype;

import android.os.Bundle;

import org.libsdl.app.SDLActivity;

/**
 * Thin SDL activity wrapper that records native-library loading and lifecycle
 * milestones in the exportable diagnostics file.
 */
public final class WarcraftSDLActivity extends SDLActivity {
    @Override
    protected void onCreate(Bundle savedInstanceState) {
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
        CrashDiagnostics.log("SDL activity onDestroy. mBrokenLibraries=" + mBrokenLibraries);
        if (!mBrokenLibraries) {
            CrashDiagnostics.setGameSessionActive(this, false);
        }
    }
}
