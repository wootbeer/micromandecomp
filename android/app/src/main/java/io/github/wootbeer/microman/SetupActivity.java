package io.github.wootbeer.microman;

import android.app.Activity;
import android.content.ContentResolver;
import android.content.Intent;
import android.database.Cursor;
import android.graphics.Typeface;
import android.net.Uri;
import android.os.Bundle;
import android.provider.DocumentsContract;
import android.provider.OpenableColumns;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.View;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/** The first screen. The game files are the player's own and do not come with the app: here the
 *  player picks their MicroMan zip, the files, or the folder they are in, and the MICRO1 files are
 *  copied into the app's storage. Once they are there the game starts straight away. */
public class SetupActivity extends Activity {
    /** the files the game needs */
    static final String[] NEEDED = {
        "MICRO1.EXE", "MICRO1.IMG", "MICRO1.RMP", "MICRO1.PG1", "MICRO1.PG2",
        "MICRO1.M01", "MICRO1.M02", "MICRO1.M03", "MICRO1.M04", "MICRO1.WAV"
    };
    /** also copied when found: the timer DLL, the text, saved games, a SoundFont */
    static final String[] OPTIONAL = {"MICRO1.DLL", "MICRO1.TXT", "MICRO1.GSF", "MICRO1.INI"};

    static final int PICK_FILES = 1, PICK_FOLDER = 2;

    TextView status;
    Button first;

    File gameDir() { return new File(getFilesDir(), "gamefiles"); }

    List<String> missing() {
        List<String> m = new ArrayList<>();
        for (String n : NEEDED)
            if (!new File(gameDir(), n).isFile())
                m.add(n);
        return m;
    }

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
            } else {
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
    protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        if (missing().isEmpty()) {
            startGame();
            return;
        }
        int pad = (int) (24 * getResources().getDisplayMetrics().density);
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setPadding(pad, pad, pad, pad);
        box.setGravity(Gravity.CENTER_HORIZONTAL);

        TextView title = new TextView(this);
        title.setText("MicroMan");
        title.setTextSize(28);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        box.addView(title);

        TextView info = new TextView(this);
        info.setTextSize(16);
        info.setPadding(0, pad / 2, 0, pad / 2);
        info.setText("The game files are not part of this app: use your own copy of MicroMan "
            + "(the Windows 3.1 game by Brian Goble).\n\n"
            + "Choose its zip, or the MICRO1 files themselves (MICRO1.EXE, .IMG, .RMP, .PG1, .PG2, "
            + ".M01 to .M04, .WAV), or the folder they are in. They are copied into the app, "
            + "and this is only needed once.");
        box.addView(info);

        Button files = new Button(this);
        files.setText("Choose the zip or the files");
        files.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType("*/*");
                i.putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true);
                startActivityForResult(i, PICK_FILES);
            }
        });
        box.addView(files);
        first = files;

        Button folder = new Button(this);
        folder.setText("Choose a folder");
        folder.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE), PICK_FOLDER);
            }
        });
        box.addView(folder);

        status = new TextView(this);
        status.setTextSize(16);
        status.setPadding(0, pad / 2, 0, 0);
        box.addView(status);

        ScrollView scroll = new ScrollView(this);
        scroll.addView(box);
        setContentView(scroll);
        /* a handheld (Retroid Pocket, Odin...) or a gamepad: the d-pad moves between the buttons */
        files.requestFocus();

        /* the zip or the files shared to the app (Share > MicroMan) */
        Intent in = getIntent();
        List<Uri> shared = new ArrayList<>();
        if (Intent.ACTION_SEND.equals(in.getAction())) {
            Uri u = in.getParcelableExtra(Intent.EXTRA_STREAM);
            if (u == null)
                u = in.getData();
            if (u != null)
                shared.add(u);
        } else if (Intent.ACTION_SEND_MULTIPLE.equals(in.getAction())) {
            List<Uri> l = in.getParcelableArrayListExtra(Intent.EXTRA_STREAM);
            if (l != null)
                shared.addAll(l);
        }
        if (!shared.isEmpty())
            importUris(shared, false);
    }

    void startGame() {
        startActivity(new Intent(this, MicroManActivity.class));
        finish();
    }

    @Override
    protected void onActivityResult(int request, int result, final Intent data) {
        super.onActivityResult(request, result, data);
        if (result != RESULT_OK || data == null)
            return;
        final List<Uri> uris = new ArrayList<>();
        if (request == PICK_FOLDER) {
            if (data.getData() != null)
                uris.add(data.getData());
        } else if (data.getClipData() != null) {
            for (int i = 0; i < data.getClipData().getItemCount(); i++)
                uris.add(data.getClipData().getItemAt(i).getUri());
        } else if (data.getData() != null) {
            uris.add(data.getData());
        }
        importUris(uris, request == PICK_FOLDER);
    }

    void importUris(final List<Uri> uris, final boolean tree) {
        status.setText("Copying...");
        new Thread(new Runnable() {
            public void run() {
                final StringBuilder err = new StringBuilder();
                try {
                    gameDir().mkdirs();
                    for (Uri u : uris) {
                        if (tree)
                            copyTree(u, DocumentsContract.getTreeDocumentId(u), 0);
                        else
                            copyPicked(u);
                    }
                } catch (Exception e) {
                    err.append(e.getMessage());
                }
                runOnUiThread(new Runnable() {
                    public void run() { done(err.toString()); }
                });
            }
        }).start();
    }

    void done(String err) {
        List<String> m = missing();
        if (m.isEmpty()) {
            startGame();
            return;
        }
        status.setText((err.isEmpty() ? "" : "Error: " + err + "\n\n")
            + "Still missing: " + android.text.TextUtils.join(", ", m)
            + "\n\nChoose them too (a second pick adds to the first).");
    }

    /** the name a file is kept under, or null if the game has no use for it */
    static String wanted(String path) {
        String n = path.replace('\\', '/');
        n = n.substring(n.lastIndexOf('/') + 1).toUpperCase(Locale.ROOT);
        for (String w : NEEDED)
            if (w.equals(n))
                return w;
        for (String w : OPTIONAL)
            if (w.equals(n))
                return w;
        if (n.endsWith(".SF2"))
            return "soundfont.sf2";
        return null;
    }

    String displayName(Uri u) {
        Cursor c = getContentResolver().query(u, new String[] {OpenableColumns.DISPLAY_NAME}, null, null, null);
        if (c == null)
            return "";
        try {
            return c.moveToFirst() && c.getString(0) != null ? c.getString(0) : "";
        } finally {
            c.close();
        }
    }

    void copyPicked(Uri u) throws IOException {
        String name = displayName(u);
        String keep = wanted(name);
        InputStream in = new java.io.BufferedInputStream(getContentResolver().openInputStream(u));
        try {
            if (keep != null) {
                save(in, keep);
                return;
            }
            /* a zip, by its name or its first bytes ("PK\3\4") */
            in.mark(4);
            byte[] sig = new byte[4];
            int n = in.read(sig);
            in.reset();
            if (name.toLowerCase(Locale.ROOT).endsWith(".zip")
                || (n == 4 && sig[0] == 'P' && sig[1] == 'K' && sig[2] == 3 && sig[3] == 4))
                unzip(in, 0);
        } finally {
            in.close();
        }
    }

    /** the MICRO1 files anywhere in a zip, and in zips inside it */
    void unzip(InputStream in, int depth) throws IOException {
        ZipInputStream z = new ZipInputStream(in);
        ZipEntry e;
        while ((e = z.getNextEntry()) != null) {
            if (e.isDirectory())
                continue;
            String keep = wanted(e.getName());
            if (keep != null)
                save(z, keep);
            else if (depth < 2 && e.getName().toLowerCase(Locale.ROOT).endsWith(".zip"))
                unzip(new NoClose(z), depth + 1);
        }
    }

    /** the MICRO1 files in a picked folder and the folders under it */
    void copyTree(Uri tree, String docId, int depth) throws IOException {
        ContentResolver cr = getContentResolver();
        Uri kids = DocumentsContract.buildChildDocumentsUriUsingTree(tree, docId);
        Cursor c = cr.query(kids, new String[] {DocumentsContract.Document.COLUMN_DOCUMENT_ID,
            DocumentsContract.Document.COLUMN_DISPLAY_NAME, DocumentsContract.Document.COLUMN_MIME_TYPE},
            null, null, null);
        if (c == null)
            return;
        try {
            while (c.moveToNext()) {
                String id = c.getString(0), name = c.getString(1), mime = c.getString(2);
                Uri doc = DocumentsContract.buildDocumentUriUsingTree(tree, id);
                if (DocumentsContract.Document.MIME_TYPE_DIR.equals(mime)) {
                    if (depth < 6)
                        copyTree(tree, id, depth + 1);
                } else if (name != null && name.toLowerCase(Locale.ROOT).endsWith(".zip")) {
                    InputStream in = cr.openInputStream(doc);
                    try {
                        unzip(in, 0);
                    } finally {
                        in.close();
                    }
                } else if (name != null && wanted(name) != null) {
                    InputStream in = cr.openInputStream(doc);
                    try {
                        save(in, wanted(name));
                    } finally {
                        in.close();
                    }
                }
            }
        } finally {
            c.close();
        }
    }

    void save(InputStream in, String name) throws IOException {
        File tmp = new File(gameDir(), name + ".part");
        OutputStream out = new FileOutputStream(tmp);
        try {
            byte[] buf = new byte[65536];
            int n;
            while ((n = in.read(buf)) > 0)
                out.write(buf, 0, n);
        } finally {
            out.close();
        }
        File dst = new File(gameDir(), name);
        dst.delete();
        if (!tmp.renameTo(dst))
            throw new IOException("cannot save " + name);
    }

    /** a zip entry's stream that the inner ZipInputStream must not close */
    static class NoClose extends java.io.FilterInputStream {
        NoClose(InputStream in) { super(in); }
        @Override public void close() {}
    }
}
