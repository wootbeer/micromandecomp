package io.github.wootbeer.microman;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.ActivityNotFoundException;
import android.content.DialogInterface;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.Typeface;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.Settings;
import android.text.InputType;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.View;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import java.io.File;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/** The first screen: the Descore asset picker (from Descent-GX). The game files are the player's
 *  own and do not come with the app: here the player picks their MicroMan zip, the files, or the
 *  folder they are in (or types the folder's path, on devices with no folder picker such as
 *  Android TV), and the MICRO1 files are copied into the app's storage with a progress bar. Once
 *  they are there the game starts straight away. Opened with EXTRA_PICK (the launcher icon's
 *  "Change game files" shortcut) it shows the picker even when the files are there. */
public class SetupActivity extends Activity {
    /** the files the game needs */
    static final String[] NEEDED = {
        "MICRO1.EXE", "MICRO1.IMG", "MICRO1.RMP", "MICRO1.PG1", "MICRO1.PG2",
        "MICRO1.M01", "MICRO1.M02", "MICRO1.M03", "MICRO1.M04", "MICRO1.WAV"
    };
    /** also copied when found: the timer DLL, the text, saved games, the settings */
    static final String[] OPTIONAL = {"MICRO1.DLL", "MICRO1.TXT", "MICRO1.GSF", "MICRO1.INI"};

    static final String EXTRA_PICK = "pick";
    static final int PICK_FILES = 1, PICK_FOLDER = 2;

    Button first;
    TextView progressText;
    ProgressBar progressBar;
    boolean busy;

    File gameDir() { return new File(getFilesDir(), "gamefiles"); }

    List<String> missing() {
        List<String> m = new ArrayList<>();
        for (String n : NEEDED)
            if (!new File(gameDir(), n).isFile())
                m.add(n);
        return m;
    }

    /** the name a file is kept under, or null if the game has no use for it */
    static final Importer.Wanted WANTED = new Importer.Wanted() {
        public String keep(String path) {
            String n = path.replace('\\', '/');
            n = n.substring(n.lastIndexOf('/') + 1).toUpperCase(Locale.ROOT);
            for (String w : NEEDED)
                if (w.equals(n))
                    return w;
            for (String w : OPTIONAL)
                if (w.equals(n))
                    return w;
            if (n.endsWith(".SF2"))
                return "soundfont.sf2";     /* played instead of the built-in OPL3 music */
            return null;
        }
    };

    /** Gamepads: A (or Start) presses the button the d-pad is on, B goes back. Most Android
     *  versions do this themselves; some handhelds' firmware does not. */
    @Override
    public boolean dispatchKeyEvent(KeyEvent e) {
        int k = e.getKeyCode();
        boolean press = k == KeyEvent.KEYCODE_BUTTON_A || k == KeyEvent.KEYCODE_BUTTON_START;
        if (!press && k != KeyEvent.KEYCODE_BUTTON_B)
            return super.dispatchKeyEvent(e);
        if (e.getAction() == KeyEvent.ACTION_UP && e.getRepeatCount() == 0) {
            if (k == KeyEvent.KEYCODE_BUTTON_B) {
                onBackPressed();
            } else if (!busy) {
                View v = getCurrentFocus();
                if (v == null && first != null)
                    v = first;
                if (v != null)
                    v.performClick();
            }
        }
        return true;
    }

    @Override
    public void onBackPressed() {
        if (!busy)
            super.onBackPressed();
    }

    @Override
    protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        Intent in = getIntent();
        boolean shared = Intent.ACTION_SEND.equals(in.getAction()) || Intent.ACTION_SEND_MULTIPLE.equals(in.getAction());
        if (missing().isEmpty() && !shared && !in.getBooleanExtra(EXTRA_PICK, false)) {
            startGame();
            return;
        }
        showPicker(null);

        /* the zip or the files shared to the app (Share > MicroMan) */
        if (shared) {
            List<Uri> uris = new ArrayList<>();
            if (Intent.ACTION_SEND.equals(in.getAction())) {
                Uri u = in.getParcelableExtra(Intent.EXTRA_STREAM);
                if (u == null)
                    u = in.getData();
                if (u != null)
                    uris.add(u);
            } else {
                List<Uri> l = in.getParcelableArrayListExtra(Intent.EXTRA_STREAM);
                if (l != null)
                    uris.addAll(l);
            }
            if (!uris.isEmpty())
                importDocuments(uris);
        }
    }

    int dp(float v) { return (int) (v * getResources().getDisplayMetrics().density); }

    // --- The picker screen ---------------------------------------------------------------------

    void showPicker(String error) {
        busy = false;
        int pad = dp(24);
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setPadding(pad, pad, pad, pad);
        box.setGravity(Gravity.CENTER_HORIZONTAL);

        TextView title = new TextView(this);
        title.setText("MicroMan game files");
        title.setTextSize(26);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        title.setGravity(Gravity.CENTER);
        box.addView(title);

        List<String> m = missing();
        TextView info = new TextView(this);
        info.setTextSize(16);
        info.setGravity(Gravity.CENTER);
        info.setPadding(0, pad / 2, 0, pad / 2);
        info.setText("The game files are not part of this app: use your own copy of MicroMan "
            + "(the Windows 3.1 game by Brian Goble).\n\n"
            + "Choose its zip, or the MICRO1 files themselves (MICRO1.EXE, .IMG, .RMP, .PG1, .PG2, "
            + ".M01 to .M04, .WAV), or the folder they are in: the folders under it and the zips "
            + "in it are searched too. They are copied into the app, and this is only needed once."
            + (m.isEmpty() ? "\n\nThe game files are already there: new ones replace them." : ""));
        box.addView(info);

        if (error != null) {
            TextView err = new TextView(this);
            err.setText(error);
            err.setTextSize(16);
            err.setTextColor(Color.rgb(255, 120, 120));
            err.setGravity(Gravity.CENTER);
            err.setPadding(0, 0, 0, pad / 2);
            box.addView(err);
        }

        first = null;
        if (Importer.hasFilePicker(this))
            addButton(box, "Choose the zip or the files", new View.OnClickListener() {
                public void onClick(View v) { openFilePicker(); }
            });
        addButton(box, "Choose a folder", new View.OnClickListener() {
            public void onClick(View v) { openFolderPicker(); }
        });
        /* always offered, in case the device's picker is missing or broken in a way that can't
           be told (it opens, but only shows an error) */
        addButton(box, "Type a folder's path", new View.OnClickListener() {
            public void onClick(View v) { showTypedFolderDialog(); }
        });
        if (m.isEmpty())
            addButton(box, "Play", new View.OnClickListener() {
                public void onClick(View v) { startGame(); }
            });

        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        scroll.addView(box);
        setContentView(scroll);
        /* a handheld (Retroid Pocket, Odin...) or a gamepad: the d-pad moves between the buttons */
        if (first != null)
            first.requestFocus();
    }

    void addButton(LinearLayout box, String text, View.OnClickListener l) {
        Button b = new Button(this);
        b.setText(text);
        b.setAllCaps(false);
        b.setOnClickListener(l);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(dp(320), LinearLayout.LayoutParams.WRAP_CONTENT);
        lp.topMargin = dp(4);
        box.addView(b, lp);
        if (first == null)
            first = b;
    }

    void showProgress() {
        busy = true;
        int pad = dp(48);
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setGravity(Gravity.CENTER);
        box.setPadding(pad, pad, pad, pad);

        progressBar = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        progressBar.setMax(1000);
        progressBar.setIndeterminate(true);
        box.addView(progressBar, new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT,
            LinearLayout.LayoutParams.WRAP_CONTENT));

        progressText = new TextView(this);
        progressText.setText("Looking for the game files...");
        progressText.setTextSize(16);
        progressText.setGravity(Gravity.CENTER);
        progressText.setPadding(0, dp(16), 0, 0);
        box.addView(progressText);
        setContentView(box);
    }

    void setProgress(final String text, final long done, final long total) {
        runOnUiThread(new Runnable() {
            public void run() {
                if (progressText != null && text != null)
                    progressText.setText(text);
                if (progressBar != null && total > 0) {
                    progressBar.setIndeterminate(false);
                    progressBar.setProgress((int) Math.min(1000, done * 1000 / total));
                }
            }
        });
    }

    void startGame() {
        startActivity(new Intent(this, MicroManActivity.class));
        finish();
    }

    // --- Pickers -------------------------------------------------------------------------------

    void openFilePicker() {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("*/*");
        i.putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true);
        try {
            startActivityForResult(i, PICK_FILES);
        } catch (ActivityNotFoundException e) {
            showTypedFolderDialog();
        }
    }

    void openFolderPicker() {
        if (!Importer.hasFolderPicker(this)) {
            showTypedFolderDialog();
            return;
        }
        try {
            startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE), PICK_FOLDER);
        } catch (ActivityNotFoundException e) {
            /* no system folder picker (Android TV): the path is typed instead */
            showTypedFolderDialog();
        }
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (result != RESULT_OK || data == null)
            return;     /* cancelled: the picker screen stays, to try again */
        if (request == PICK_FOLDER) {
            if (data.getData() != null) {
                final Importer.Source root = Importer.Source.fromTree(data.getData());
                run(new Finder() {
                    public void find(Importer.Job job) { job.addTree(SetupActivity.this, root, WANTED, 0); }
                });
            }
            return;
        }
        List<Uri> uris = new ArrayList<>();
        if (data.getClipData() != null) {
            for (int i = 0; i < data.getClipData().getItemCount(); i++)
                uris.add(data.getClipData().getItemAt(i).getUri());
        } else if (data.getData() != null) {
            uris.add(data.getData());
        }
        importDocuments(uris);
    }

    void importDocuments(final List<Uri> uris) {
        run(new Finder() {
            public void find(Importer.Job job) {
                for (Uri u : uris)
                    job.add(Importer.Source.fromDocument(SetupActivity.this, u), WANTED);
            }
        });
    }

    // --- A typed path, for devices with no folder picker (Android TV) --------------------------

    /** Asks for a folder's path. Most places need "All files access"; the app's own folder on
     *  the shared storage (where adb push can put files) needs nothing. */
    void showTypedFolderDialog() {
        final File appDir = getExternalFilesDir(null);
        final EditText input = new EditText(this);
        input.setSingleLine(true);
        input.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_URI);
        input.setText(Environment.getExternalStorageDirectory().getPath());
        input.setSelection(input.getText().length());

        String msg = "Type the path of the folder your MicroMan files (or their zip) are in.\n\n"
            + "Reading most folders needs \"All files access\" (the button below). Or copy the "
            + "files with adb to the app's own folder and use that:\n"
            + (appDir != null ? appDir.getPath() : "(unavailable)");

        AlertDialog.Builder b = new AlertDialog.Builder(this);
        b.setTitle("Folder path");
        b.setMessage(msg);
        b.setView(input);
        b.setPositiveButton("Copy", null);
        b.setNeutralButton("All files access", null);
        b.setNegativeButton("Cancel", null);
        final AlertDialog dialog = b.create();
        dialog.show();
        /* the listeners go on after show(), so the dialog stays open when the folder can't be read */
        dialog.getButton(DialogInterface.BUTTON_POSITIVE).setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                final File dir = new File(input.getText().toString().trim());
                if (!dir.isDirectory() || dir.listFiles() == null) {
                    Toast.makeText(SetupActivity.this, dir.isDirectory()
                        ? "Can't read that folder: allow \"All files access\" first."
                        : "That folder doesn't exist.", Toast.LENGTH_LONG).show();
                    return;
                }
                dialog.dismiss();
                run(new Finder() {
                    public void find(Importer.Job job) {
                        job.addTree(SetupActivity.this, Importer.Source.fromFile(dir), WANTED, 0);
                    }
                });
            }
        });
        dialog.getButton(DialogInterface.BUTTON_NEUTRAL).setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { requestAllFilesAccess(); }
        });
        dialog.getButton(DialogInterface.BUTTON_NEGATIVE).setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { dialog.dismiss(); }
        });
    }

    void requestAllFilesAccess() {
        if (Build.VERSION.SDK_INT >= 30) {
            if (Environment.isExternalStorageManager()) {
                Toast.makeText(this, "All files access is already allowed.", Toast.LENGTH_SHORT).show();
                return;
            }
            try {
                startActivity(new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,
                    Uri.parse("package:" + getPackageName())));
                return;
            } catch (RuntimeException e) {
                /* the general list instead */
            }
            try {
                startActivity(new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION));
                return;
            } catch (RuntimeException e) {
                /* below */
            }
            Toast.makeText(this, "Can't open the settings. Allow it with: adb shell appops set --uid "
                + getPackageName() + " MANAGE_EXTERNAL_STORAGE allow", Toast.LENGTH_LONG).show();
        } else if (Build.VERSION.SDK_INT >= 23) {
            requestPermissions(new String[] {"android.permission.READ_EXTERNAL_STORAGE"}, 3);
        }
    }

    // --- The import ----------------------------------------------------------------------------

    interface Finder {
        void find(Importer.Job job);
    }

    void run(final Finder finder) {
        showProgress();
        new Thread(new Runnable() {
            public void run() {
                String error;
                try {
                    Importer.Job job = new Importer.Job();
                    finder.find(job);
                    if (job.isEmpty()) {
                        error = "No MicroMan files or zips were found there.";
                    } else {
                        error = Importer.copy(SetupActivity.this, gameDir(), job, WANTED, new Importer.Progress() {
                            public void update(String text, long done, long total) { setProgress(text, done, total); }
                        });
                    }
                } catch (RuntimeException e) {
                    error = "Couldn't copy the game files: " + e;
                }
                final String result = error;
                runOnUiThread(new Runnable() {
                    public void run() { finished(result); }
                });
            }
        }).start();
    }

    void finished(String error) {
        List<String> m = missing();
        if (error == null && m.isEmpty()) {
            startGame();
            return;
        }
        String text = error != null ? error : "";
        if (!m.isEmpty())
            text += (text.isEmpty() ? "" : "\n\n") + "Still missing: " + android.text.TextUtils.join(", ", m)
                + "\n\nChoose them too (a second pick adds to the first).";
        showPicker(text);
    }
}
