// SPDX-License-Identifier: MPL-2.0
package com.aruthardt.openworld;

import android.content.ContentResolver;
import android.content.ContentValues;
import android.content.Context;
import android.database.Cursor;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.os.PowerManager;
import android.provider.MediaStore;
import android.util.Log;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;

import com.google.androidgamesdk.GameActivity;

import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;

public class MainActivity extends GameActivity {
    private static final String TAG = "OpenWorldEngine";
    private static final String LOG_RELATIVE_DIR = Environment.DIRECTORY_DOWNLOADS + "/OpenWorldEngine";
    private static final String LOG_FILE_NAME = "runtime.log";

    static {
        System.loadLibrary("openworld_engine");
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
            WindowManager.LayoutParams lp = getWindow().getAttributes();
            lp.layoutInDisplayCutoutMode =
                WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(lp);
        }
        hideSystemBars();
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) {
            hideSystemBars();
        }
    }

    @SuppressWarnings("deprecation")
    private void hideSystemBars() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            WindowInsetsController controller = getWindow().getInsetsController();
            if (controller != null) {
                controller.hide(WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars());
                controller.setSystemBarsBehavior(
                    WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
                );
            }
        } else {
            View decor = getWindow().getDecorView();
            decor.setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                    | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                    | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                    | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                    | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                    | View.SYSTEM_UI_FLAG_FULLSCREEN
            );
        }
    }

    // Called from native logger on pause/shutdown to export runtime diagnostics.
    public boolean exportRuntimeLog(String text) {
        byte[] bytes = text.getBytes(StandardCharsets.UTF_8);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
            try {
                ContentResolver resolver = getContentResolver();
                Uri existing = findExistingDownloadLog(resolver);
                Uri target = existing;
                if (target == null) {
                    ContentValues values = new ContentValues();
                    values.put(MediaStore.Downloads.DISPLAY_NAME, LOG_FILE_NAME);
                    values.put(MediaStore.Downloads.MIME_TYPE, "text/plain");
                    values.put(MediaStore.Downloads.RELATIVE_PATH, LOG_RELATIVE_DIR);
                    target = resolver.insert(MediaStore.Downloads.EXTERNAL_CONTENT_URI, values);
                }
                if (target != null) {
                    try (OutputStream os = resolver.openOutputStream(target, "wt")) {
                        if (os != null) {
                            os.write(bytes);
                            os.flush();
                            return true;
                        }
                    }
                }
            } catch (Exception e) {
                Log.w(TAG, "MediaStore runtime.log write failed, falling back to app files", e);
            }
        }

        try {
            File base = getExternalFilesDir(Environment.DIRECTORY_DOWNLOADS);
            if (base == null) {
                base = getFilesDir();
            }
            File dir = new File(base, "OpenWorldEngine");
            if (!dir.exists() && !dir.mkdirs()) {
                return false;
            }
            File out = new File(dir, LOG_FILE_NAME);
            try (FileOutputStream fos = new FileOutputStream(out, false)) {
                fos.write(bytes);
                fos.flush();
                return true;
            }
        } catch (Exception e) {
            Log.e(TAG, "Fallback runtime.log write failed", e);
            return false;
        }
    }

    private Uri findExistingDownloadLog(ContentResolver resolver) {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.Q) {
            return null;
        }
        String[] projection = { MediaStore.Downloads._ID };
        String selection = MediaStore.Downloads.DISPLAY_NAME + "=? AND "
            + MediaStore.Downloads.RELATIVE_PATH + "=?";
        String[] args = { LOG_FILE_NAME, LOG_RELATIVE_DIR + "/" };
        try (Cursor c = resolver.query(
            MediaStore.Downloads.EXTERNAL_CONTENT_URI, projection, selection, args, null
        )) {
            if (c != null && c.moveToFirst()) {
                long id = c.getLong(0);
                return Uri.withAppendedPath(MediaStore.Downloads.EXTERNAL_CONTENT_URI, String.valueOf(id));
            }
        }
        return null;
    }

    // Returns Android PowerManager thermal status (0=NONE .. 6=SHUTDOWN), or -1 if unavailable.
    public int queryThermalStatus() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
            PowerManager pm = (PowerManager) getSystemService(Context.POWER_SERVICE);
            if (pm != null) {
                return pm.getCurrentThermalStatus();
            }
        }
        return -1;
    }
}
