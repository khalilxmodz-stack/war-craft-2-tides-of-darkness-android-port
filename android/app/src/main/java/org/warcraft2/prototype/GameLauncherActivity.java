package org.warcraft2.prototype;

import android.app.Activity;
import android.content.Intent;
import android.content.res.ColorStateList;
import android.database.Cursor;
import android.graphics.Color;
import android.net.Uri;
import android.os.Bundle;
import android.provider.DocumentsContract;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.HashSet;
import java.util.Locale;
import java.util.Set;

/**
 * First-run setup screen for selecting Warcraft II graphics.
 *
 * Android's Storage Access Framework returns content:// URIs, which SDL's
 * native file loader cannot open as regular paths. This activity imports
 * W2SP files into the app's public media directory before starting SDL.
 */
public final class GameLauncherActivity extends Activity {
    private static final int REQUEST_WARCRAFT_FOLDER = 2401;
    private static final int REQUEST_EXPORT_DIAGNOSTICS = 2402;
    private static final String STAGING_DIRECTORY = ".warcraft2-import-staging";
    private static final String BACKUP_DIRECTORY = ".warcraft2-import-previous";

    private TextView statusText;
    private Button selectFolderButton;
    private Button exportLogButton;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        CrashDiagnostics.initialize(this);
        CrashDiagnostics.capturePreviousExit(this);

        boolean interruptedSession = CrashDiagnostics.wasGameSessionActive(this);
        if (interruptedSession) {
            CrashDiagnostics.log("Detected a previous game session that did not shut down cleanly.");
            CrashDiagnostics.setGameSessionActive(this, false);
        }

        boolean folderWasSelected = getSharedPreferences("warcraft2_setup", MODE_PRIVATE)
            .getBoolean("folder_selected", false);
        if (!interruptedSession && folderWasSelected && hasUsableAssets()) {
            launchGame();
            return;
        }

        showSetupScreen(interruptedSession);
    }

    private void showSetupScreen(final boolean interruptedSession) {
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setGravity(Gravity.CENTER);
        root.setPadding(dp(28), dp(24), dp(28), dp(24));
        root.setBackgroundColor(Color.rgb(22, 29, 40));

        TextView title = new TextView(this);
        title.setText("WARCRAFT II");
        title.setTextColor(Color.WHITE);
        title.setTextSize(28);
        title.setGravity(Gravity.CENTER);
        title.setLetterSpacing(0.08f);

        TextView subtitle = new TextView(this);
        subtitle.setText("GAME DATA SETUP");
        subtitle.setTextColor(Color.rgb(224, 185, 85));
        subtitle.setTextSize(13);
        subtitle.setGravity(Gravity.CENTER);
        subtitle.setPadding(0, dp(8), 0, dp(20));

        TextView explanation = new TextView(this);
        explanation.setText(interruptedSession
            ? "The previous game session ended unexpectedly. Export the diagnostic log and send it so the crash can be identified."
            : "Select the Warcraft II folder that contains these two folders:\n\n" +
              "sprites/\n" +
              "tiles/\n\n" +
              "The game will copy W2SP graphics and WAV audio, then remember this setup on your device."
        );
        explanation.setTextColor(Color.rgb(220, 226, 235));
        explanation.setTextSize(16);
        explanation.setGravity(Gravity.CENTER);
        explanation.setLineSpacing(dp(3), 1.0f);
        explanation.setPadding(0, 0, 0, dp(24));

        selectFolderButton = new Button(this);
        selectFolderButton.setText(interruptedSession ? "TRY AGAIN" : "SELECT FOLDER");
        selectFolderButton.setTextSize(16);
        selectFolderButton.setAllCaps(false);
        selectFolderButton.setTextColor(Color.WHITE);
        selectFolderButton.setBackgroundTintList(
            ColorStateList.valueOf(Color.rgb(145, 91, 42))
        );
        selectFolderButton.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View view) {
                if (interruptedSession && hasUsableAssets()) {
                    launchGame();
                } else {
                    openFolderPicker();
                }
            }
        });

        exportLogButton = new Button(this);
        exportLogButton.setText("EXPORT DIAGNOSTIC LOG");
        exportLogButton.setTextSize(14);
        exportLogButton.setAllCaps(false);
        exportLogButton.setTextColor(Color.WHITE);
        exportLogButton.setBackgroundTintList(
            ColorStateList.valueOf(Color.rgb(67, 88, 112))
        );
        exportLogButton.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View view) {
                exportDiagnosticLog();
            }
        });

        statusText = new TextView(this);
        statusText.setText(interruptedSession
            ? "A previous launch did not finish normally. Export the log before trying again."
            : "Choose your game data folder to continue.");
        statusText.setTextColor(Color.rgb(175, 190, 208));
        statusText.setTextSize(13);
        statusText.setGravity(Gravity.CENTER);
        statusText.setPadding(0, dp(18), 0, 0);

        root.addView(title, new LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT
        ));
        root.addView(subtitle, new LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT
        ));
        root.addView(explanation, new LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT
        ));
        root.addView(selectFolderButton, new LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, dp(54)
        ));
        LinearLayout.LayoutParams exportParams = new LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, dp(50)
        );
        exportParams.topMargin = dp(10);
        root.addView(exportLogButton, exportParams);
        root.addView(statusText, new LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT
        ));

        setContentView(root);
    }

    private void openFolderPicker() {
        CrashDiagnostics.log("Opening Android game-data folder picker.");
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
        intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        intent.addFlags(Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);
        try {
            startActivityForResult(intent, REQUEST_WARCRAFT_FOLDER);
        } catch (Exception exception) {
            showError("Android could not open the folder picker: " + exception.getMessage());
        }
    }

    private void exportDiagnosticLog() {
        Intent intent = new Intent(Intent.ACTION_CREATE_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("text/plain");
        intent.putExtra(Intent.EXTRA_TITLE, "warcraft2_diagnostics.txt");
        try {
            startActivityForResult(intent, REQUEST_EXPORT_DIAGNOSTICS);
        } catch (Exception exception) {
            CrashDiagnostics.logException("Could not open the diagnostic export picker", exception);
            statusText.setText("Could not open the save dialog: " + exception.getMessage());
        }
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);

        if (requestCode == REQUEST_EXPORT_DIAGNOSTICS) {
            if (resultCode != RESULT_OK || data == null || data.getData() == null) {
                statusText.setText("Diagnostic export was cancelled.");
                return;
            }
            try {
                CrashDiagnostics.exportTo(this, data.getData());
                statusText.setText("Diagnostic log saved. Attach warcraft2_diagnostics.txt in ChatGPT.");
                CrashDiagnostics.log("Diagnostic log exported by the user.");
            } catch (IOException exception) {
                CrashDiagnostics.logException("Diagnostic log export failed", exception);
                statusText.setText("Could not save the diagnostic log: " + exception.getMessage());
            }
            return;
        }

        if (requestCode != REQUEST_WARCRAFT_FOLDER) {
            return;
        }

        if (resultCode != RESULT_OK || data == null || data.getData() == null) {
            showError("No folder was selected. Select the folder containing sprites and tiles.");
            return;
        }

        Uri treeUri = data.getData();
        CrashDiagnostics.log("Game data folder selected. Starting asset import.");
        int grantFlags = data.getFlags() &
            (Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_WRITE_URI_PERMISSION);

        try {
            getContentResolver().takePersistableUriPermission(treeUri, grantFlags);
        } catch (SecurityException ignored) {
            // The temporary picker grant is still usable for this import session.
        }

        importFolder(treeUri);
    }

    private void importFolder(final Uri treeUri) {
        selectFolderButton.setEnabled(false);
        statusText.setText("Reading the selected folder...");

        Thread importThread = new Thread(new Runnable() {
            @Override
            public void run() {
                try {
                    CrashDiagnostics.log("Asset import worker started.");
                    File mediaBase = getMediaBaseDirectory();
                    File staging = new File(mediaBase, STAGING_DIRECTORY);
                    File target = new File(mediaBase, "Warcraft2");
                    File backup = new File(mediaBase, BACKUP_DIRECTORY);

                    deleteRecursively(staging);
                    if (!staging.mkdirs() && !staging.isDirectory()) {
                        throw new IOException("Could not create the temporary import folder.");
                    }

                    String rootDocumentId = DocumentsContract.getTreeDocumentId(treeUri);
                    ImportStats stats = new ImportStats();
                    copyChildren(
                        treeUri,
                        rootDocumentId,
                        staging,
                        0,
                        new HashSet<String>(),
                        stats
                    );

                    File sprites = new File(staging, "sprites");
                    File tiles = new File(staging, "tiles");
                    if (!sprites.isDirectory() || !tiles.isDirectory()) {
                        throw new IOException(
                            "The selected folder must directly contain both sprites and tiles folders."
                        );
                    }
                    if (stats.w2spFiles == 0) {
                        throw new IOException("No .w2sp graphics files were found in the selected folder.");
                    }

                    deleteRecursively(backup);
                    if (target.exists() && !target.renameTo(backup)) {
                        throw new IOException("Could not replace the previous Warcraft2 graphics folder.");
                    }

                    if (!staging.renameTo(target)) {
                        if (backup.exists()) {
                            backup.renameTo(target);
                        }
                        throw new IOException("Could not install the selected graphics folder.");
                    }

                    deleteRecursively(backup);
                    getSharedPreferences("warcraft2_setup", MODE_PRIVATE)
                        .edit()
                        .putBoolean("folder_selected", true)
                        .apply();
                    CrashDiagnostics.log("Asset import completed. W2SP files copied: " + stats.w2spFiles + ", WAV files copied: " + stats.wavFiles);

                    runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            statusText.setText("Graphics imported successfully. Starting Warcraft II...");
                            launchGame();
                        }
                    });
                } catch (final Exception exception) {
                    CrashDiagnostics.logException("Asset import failed", exception);
                    runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            selectFolderButton.setEnabled(true);
                            showError(exception.getMessage() == null
                                ? "Could not read the selected folder."
                                : exception.getMessage());
                        }
                    });
                }
            }
        }, "Warcraft2-Asset-Import");
        importThread.start();
    }

    private void copyChildren(
        Uri treeUri,
        String parentDocumentId,
        File destination,
        int depth,
        Set<String> visited,
        ImportStats stats
    ) throws IOException {
        if (depth > 24) {
            throw new IOException("The selected folder is nested too deeply.");
        }
        if (!visited.add(parentDocumentId)) {
            throw new IOException("A repeated folder reference was found while reading the selected folder.");
        }
        if (!destination.exists() && !destination.mkdirs()) {
            throw new IOException("Could not create an output folder.");
        }

        Uri childrenUri = DocumentsContract.buildChildDocumentsUriUsingTree(
            treeUri,
            parentDocumentId
        );
        String[] projection = new String[] {
            DocumentsContract.Document.COLUMN_DOCUMENT_ID,
            DocumentsContract.Document.COLUMN_DISPLAY_NAME,
            DocumentsContract.Document.COLUMN_MIME_TYPE
        };

        try (Cursor cursor = getContentResolver().query(
            childrenUri, projection, null, null, null
        )) {
            if (cursor == null) {
                throw new IOException("Android could not read the selected folder.");
            }

            int idColumn = cursor.getColumnIndexOrThrow(
                DocumentsContract.Document.COLUMN_DOCUMENT_ID
            );
            int nameColumn = cursor.getColumnIndexOrThrow(
                DocumentsContract.Document.COLUMN_DISPLAY_NAME
            );
            int mimeColumn = cursor.getColumnIndexOrThrow(
                DocumentsContract.Document.COLUMN_MIME_TYPE
            );

            while (cursor.moveToNext()) {
                String documentId = cursor.getString(idColumn);
                String displayName = safeName(cursor.getString(nameColumn));
                String mimeType = cursor.getString(mimeColumn);

                if (displayName == null || documentId == null) {
                    continue;
                }

                // Ignore our own staging/backup folders if the user selected
                // the app's media parent instead of the Warcraft2 folder.
                if (STAGING_DIRECTORY.equals(displayName) ||
                    BACKUP_DIRECTORY.equals(displayName)) {
                    continue;
                }

                File output = new File(destination, displayName);

                if (DocumentsContract.Document.MIME_TYPE_DIR.equals(mimeType)) {
                    if (!output.exists() && !output.mkdirs()) {
                        throw new IOException("Could not create folder: " + displayName);
                    }
                    copyChildren(
                        treeUri,
                        documentId,
                        output,
                        depth + 1,
                        visited,
                        stats
                    );
                    continue;
                }

                String lowerName = displayName.toLowerCase(Locale.ROOT);
                boolean isW2sp = lowerName.endsWith(".w2sp");
                boolean isAudio = lowerName.endsWith(".wav");
                boolean isManifest = "asset_manifest.json".equals(lowerName);
                if (!isW2sp && !isAudio && !isManifest) {
                    continue;
                }

                Uri documentUri = DocumentsContract.buildDocumentUriUsingTree(
                    treeUri,
                    documentId
                );
                File parent = output.getParentFile();
                if (parent != null && !parent.exists() && !parent.mkdirs()) {
                    throw new IOException("Could not prepare folder for " + displayName);
                }

                try (InputStream input = getContentResolver().openInputStream(documentUri);
                     OutputStream outputStream = new FileOutputStream(output)) {
                    if (input == null) {
                        throw new IOException("Could not open file: " + displayName);
                    }
                    byte[] buffer = new byte[16 * 1024];
                    int bytesRead;
                    while ((bytesRead = input.read(buffer)) != -1) {
                        outputStream.write(buffer, 0, bytesRead);
                    }
                }

                if (isW2sp) {
                    stats.w2spFiles++;
                } else if (isAudio) {
                    stats.wavFiles++;
                }
            }
        } catch (SecurityException exception) {
            throw new IOException("Android denied access to the selected folder.", exception);
        }
    }

    private static String safeName(String name) {
        if (name == null || name.length() == 0 ||
            ".".equals(name) || "..".equals(name) ||
            name.contains("/") || name.contains("\\")) {
            return null;
        }
        return name;
    }

    private File getMediaBaseDirectory() throws IOException {
        File[] mediaDirectories = getExternalMediaDirs();
        if (mediaDirectories != null) {
            for (File directory : mediaDirectories) {
                if (directory != null &&
                    (directory.isDirectory() || directory.mkdirs())) {
                    return directory;
                }
            }
        }
        throw new IOException("Android could not access the app's media directory.");
    }

    private boolean hasUsableAssets() {
        try {
            File root = new File(getMediaBaseDirectory(), "Warcraft2");
            File sprites = new File(root, "sprites");
            File tiles = new File(root, "tiles");
            return sprites.isDirectory() &&
                tiles.isDirectory() &&
                countW2spFiles(root, 0) > 0;
        } catch (IOException ignored) {
            return false;
        }
    }

    private static int countW2spFiles(File directory, int depth) {
        if (depth > 24 || directory == null || !directory.isDirectory()) {
            return 0;
        }
        File[] children = directory.listFiles();
        if (children == null) {
            return 0;
        }
        int count = 0;
        for (File child : children) {
            if (child.isDirectory()) {
                count += countW2spFiles(child, depth + 1);
            } else if (child.getName().toLowerCase(Locale.ROOT).endsWith(".w2sp")) {
                count++;
            }
        }
        return count;
    }

    private static void deleteRecursively(File file) throws IOException {
        if (file == null || !file.exists()) {
            return;
        }
        if (file.isDirectory()) {
            File[] children = file.listFiles();
            if (children != null) {
                for (File child : children) {
                    deleteRecursively(child);
                }
            }
        }
        if (!file.delete() && file.exists()) {
            throw new IOException("Could not remove temporary folder: " + file.getName());
        }
    }

    private void showError(String message) {
        CrashDiagnostics.log("Launcher error: " + message);
        if (statusText == null) {
            showSetupScreen(true);
        }
        statusText.setText(message + "\n\nCheck that the selected folder contains sprites/ and tiles/, then try again.");
    }

    private void launchGame() {
        if (!hasUsableAssets()) {
            showError("The imported game graphics are missing or incomplete.");
            return;
        }

        CrashDiagnostics.log("Launching SDL game activity.");
        CrashDiagnostics.setGameSessionActive(this, true);
        try {
            startActivity(new Intent(this, WarcraftSDLActivity.class));
            finish();
        } catch (RuntimeException exception) {
            CrashDiagnostics.setGameSessionActive(this, false);
            CrashDiagnostics.logException("Could not start the SDL game activity", exception);
            showError("Could not start Warcraft II: " + exception.getMessage());
        }
    }

    private int dp(int value) {
        return Math.round(value * getResources().getDisplayMetrics().density);
    }

    private static final class ImportStats {
        int w2spFiles;
        int wavFiles;
    }
}
