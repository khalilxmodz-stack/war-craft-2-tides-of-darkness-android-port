package org.warcraft2.prototype;

import android.app.ActivityManager;
import android.app.ApplicationExitInfo;
import android.content.Context;
import android.net.Uri;
import android.os.Build;
import android.util.Base64;
import android.util.Log;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.io.PrintWriter;
import java.io.StringWriter;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.List;
import java.util.Locale;
import java.util.TimeZone;

/**
 * Persistent, user-exportable diagnostics for Android and SDL startup.
 *
 * The log is kept in Android/media so the launcher can export it through the
 * Storage Access Framework without asking for broad storage permissions.
 */
public final class CrashDiagnostics {
    private static final String TAG = "Warcraft2Diagnostics";
    private static final String PREFS = "warcraft2_setup";
    private static final String SESSION_ACTIVE_KEY = "game_session_active";
    private static final long MAX_LOG_BYTES = 2L * 1024L * 1024L;
    private static final int MAX_TRACE_BYTES = 256 * 1024;

    private static final Object LOCK = new Object();
    private static File logFile;
    private static Context appContext;
    private static boolean initialized;
    private static Thread.UncaughtExceptionHandler previousHandler;

    private CrashDiagnostics() {
    }

    public static void initialize(Context context) {
        synchronized (LOCK) {
            if (initialized) {
                return;
            }

            appContext = context.getApplicationContext();
            File directory = null;
            File[] mediaDirectories = appContext.getExternalMediaDirs();
            if (mediaDirectories != null) {
                for (File candidate : mediaDirectories) {
                    if (candidate != null &&
                        (candidate.isDirectory() || candidate.mkdirs())) {
                        directory = candidate;
                        break;
                    }
                }
            }

            if (directory == null) {
                directory = appContext.getExternalFilesDir(null);
            }
            if (directory == null) {
                directory = appContext.getFilesDir();
            }

            logFile = new File(directory, "warcraft2_diagnostics.txt");
            initialized = true;

            previousHandler = Thread.getDefaultUncaughtExceptionHandler();
            Thread.setDefaultUncaughtExceptionHandler(new Thread.UncaughtExceptionHandler() {
                @Override
                public void uncaughtException(Thread thread, Throwable throwable) {
                    logException("FATAL: uncaught Java exception on thread " +
                        thread.getName(), throwable);
                    if (previousHandler != null) {
                        previousHandler.uncaughtException(thread, throwable);
                    }
                }
            });

            log("==================================================");
            log("Warcraft II diagnostic session started");
            log("Device: " + Build.MANUFACTURER + " " + Build.MODEL +
                " (" + Build.DEVICE + ")");
            log("Android: " + Build.VERSION.RELEASE +
                ", API " + Build.VERSION.SDK_INT);
            log("Supported ABIs: " + join(Build.SUPPORTED_ABIS));
            log("Package: " + appContext.getPackageName());
            log("Log file: " + logFile.getAbsolutePath());
        }
    }

    public static void logNative(String message) {
        log("NATIVE: " + (message == null ? "(null)" : message));
    }

    public static void log(String message) {
        String line = timestamp() + "  " + message + "\n";
        Log.i(TAG, message);
        synchronized (LOCK) {
            if (!initialized || logFile == null) {
                return;
            }
            try {
                File parent = logFile.getParentFile();
                if (parent != null && !parent.exists() && !parent.mkdirs()) {
                    Log.e(TAG, "Could not create diagnostics directory: " + parent);
                    return;
                }

                if (logFile.exists() && logFile.length() > MAX_LOG_BYTES) {
                    File previous = new File(parent, "warcraft2_diagnostics_previous.txt");
                    if (previous.exists()) {
                        previous.delete();
                    }
                    if (!logFile.renameTo(previous)) {
                        logFile.delete();
                    }
                }

                try (FileOutputStream output = new FileOutputStream(logFile, true)) {
                    output.write(line.getBytes(StandardCharsets.UTF_8));
                    output.flush();
                }
            } catch (IOException exception) {
                Log.e(TAG, "Could not write diagnostic log", exception);
            }
        }
    }

    public static void logException(String title, Throwable throwable) {
        StringWriter buffer = new StringWriter();
        PrintWriter writer = new PrintWriter(buffer);
        if (throwable != null) {
            throwable.printStackTrace(writer);
        } else {
            writer.println("No exception details were provided.");
        }
        writer.flush();
        log(title + "\n" + buffer);
    }

    public static boolean wasGameSessionActive(Context context) {
        return context.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
            .getBoolean(SESSION_ACTIVE_KEY, false);
    }

    public static void setGameSessionActive(Context context, boolean active) {
        boolean saved = context.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
            .edit()
            .putBoolean(SESSION_ACTIVE_KEY, active)
            .commit();
        log("Game session marker updated: active=" + active + ", saved=" + saved);
    }

    /**
     * Reads the OS-maintained exit history from the previous process. Android
     * can identify native crashes even though Java exception handlers cannot
     * catch SIGSEGV or SIGABRT.
     */
    public static void capturePreviousExit(Context context) {
        if (Build.VERSION.SDK_INT < 30) {
            log("Previous-process exit history is unavailable on this Android version.");
            return;
        }

        try {
            ActivityManager manager =
                (ActivityManager) context.getSystemService(Context.ACTIVITY_SERVICE);
            if (manager == null) {
                log("ActivityManager is unavailable; previous exit details were skipped.");
                return;
            }

            List<ApplicationExitInfo> exits =
                manager.getHistoricalProcessExitReasons(context.getPackageName(), 0, 5);
            if (exits == null || exits.isEmpty()) {
                log("Android did not report a previous process exit.");
                return;
            }

            long lastRecorded = context.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
                .getLong("diagnostics_last_exit_timestamp", 0L);
            long newestRecorded = lastRecorded;

            for (ApplicationExitInfo exit : exits) {
                long timestamp = exit.getTimestamp();
                if (timestamp <= lastRecorded) {
                    continue;
                }

                log("PREVIOUS PROCESS EXIT: reason=" + reasonName(exit.getReason()) +
                    " (" + exit.getReason() + "), status=" + exit.getStatus() +
                    ", importance=" + exit.getImportance() +
                    ", timestamp=" + timestamp +
                    ", description=" + safe(exit.getDescription()));
                newestRecorded = Math.max(newestRecorded, timestamp);

                appendExitTrace(exit);
            }

            if (newestRecorded > lastRecorded) {
                context.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
                    .edit()
                    .putLong("diagnostics_last_exit_timestamp", newestRecorded)
                    .apply();
            }
        } catch (RuntimeException exception) {
            logException("Could not read Android previous-process exit information", exception);
        }
    }

    private static void appendExitTrace(ApplicationExitInfo exit) {
        try (InputStream input = exit.getTraceInputStream()) {
            if (input == null) {
                log("Android did not provide an exit trace for this process.");
                return;
            }

            ByteArrayOutputStream buffer = new ByteArrayOutputStream();
            byte[] chunk = new byte[8192];
            int total = 0;
            int count;
            while (total < MAX_TRACE_BYTES &&
                   (count = input.read(chunk, 0,
                       Math.min(chunk.length, MAX_TRACE_BYTES - total))) != -1) {
                buffer.write(chunk, 0, count);
                total += count;
            }

            boolean truncated = total >= MAX_TRACE_BYTES;
            if (exit.getReason() == ApplicationExitInfo.REASON_CRASH_NATIVE) {
                String encoded = Base64.encodeToString(buffer.toByteArray(), Base64.NO_WRAP);
                log("ANDROID NATIVE CRASH TOMBSTONE (Base64)" +
                    (truncated ? " (truncated)" : "") +
                    "\n" + encoded + "\nEND NATIVE CRASH TOMBSTONE");
            } else {
                String trace = new String(buffer.toByteArray(), StandardCharsets.UTF_8);
                log("ANDROID EXIT TRACE" +
                    (truncated ? " (truncated)" : "") +
                    "\n" + trace + "\nEND ANDROID EXIT TRACE");
            }
        } catch (IOException | RuntimeException exception) {
            logException("Could not read the Android exit trace", exception);
        }
    }

    public static void exportTo(Context context, Uri destination) throws IOException {
        if (destination == null) {
            throw new IOException("No destination was selected.");
        }

        synchronized (LOCK) {
            if (logFile == null || !logFile.isFile()) {
                throw new IOException("The diagnostic log has not been created.");
            }

            OutputStream output =
                context.getContentResolver().openOutputStream(destination, "wt");
            if (output == null) {
                throw new IOException("Android could not open the selected save location.");
            }

            try (InputStream input = new FileInputStream(logFile);
                 OutputStream target = output) {
                byte[] buffer = new byte[8192];
                int count;
                while ((count = input.read(buffer)) != -1) {
                    target.write(buffer, 0, count);
                }
                target.flush();
            }
        }
    }

    private static String timestamp() {
        SimpleDateFormat format =
            new SimpleDateFormat("yyyy-MM-dd HH:mm:ss.SSS", Locale.US);
        format.setTimeZone(TimeZone.getDefault());
        return format.format(new Date());
    }

    private static String join(String[] values) {
        if (values == null || values.length == 0) {
            return "unknown";
        }
        StringBuilder result = new StringBuilder();
        for (String value : values) {
            if (result.length() > 0) {
                result.append(", ");
            }
            result.append(value);
        }
        return result.toString();
    }

    private static String safe(String value) {
        return value == null || value.length() == 0 ? "none" : value;
    }

    private static String reasonName(int reason) {
        switch (reason) {
            case ApplicationExitInfo.REASON_EXIT_SELF:
                return "EXIT_SELF";
            case ApplicationExitInfo.REASON_SIGNALED:
                return "SIGNALED";
            case ApplicationExitInfo.REASON_LOW_MEMORY:
                return "LOW_MEMORY";
            case ApplicationExitInfo.REASON_CRASH:
                return "CRASH";
            case ApplicationExitInfo.REASON_CRASH_NATIVE:
                return "CRASH_NATIVE";
            case ApplicationExitInfo.REASON_ANR:
                return "ANR";
            case ApplicationExitInfo.REASON_INITIALIZATION_FAILURE:
                return "INITIALIZATION_FAILURE";
            case ApplicationExitInfo.REASON_PERMISSION_CHANGE:
                return "PERMISSION_CHANGE";
            case ApplicationExitInfo.REASON_EXCESSIVE_RESOURCE_USAGE:
                return "EXCESSIVE_RESOURCE_USAGE";
            case ApplicationExitInfo.REASON_USER_REQUESTED:
                return "USER_REQUESTED";
            case ApplicationExitInfo.REASON_USER_STOPPED:
                return "USER_STOPPED";
            default:
                return "OTHER_OR_UNKNOWN";
        }
    }
}
