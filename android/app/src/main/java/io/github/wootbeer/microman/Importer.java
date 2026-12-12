package io.github.wootbeer.microman;

import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.content.pm.ResolveInfo;
import android.database.Cursor;
import android.net.Uri;
import android.provider.DocumentsContract;
import android.provider.OpenableColumns;

import java.io.Closeable;
import java.io.File;
import java.io.FileOutputStream;
import java.io.FilterInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/** Finding the player's game files and copying them into the app: the Descore asset picker's
 *  importer (from Descent-GX), plus zips. A source is a picked folder (Storage Access Framework
 *  tree), picked or shared files, or a typed path on devices with no folder picker. Every
 *  wanted file is found by name in any case, in the folder and the folders under it and in zips
 *  (and zips inside zips), and copied through a .part file so a failed copy leaves nothing
 *  half-written. Runs on a background thread. */
final class Importer {
    private Importer() {}

    /** A file or folder: a SAF document (tree + document id), a single picked document, or a
     *  plain File. */
    static final class Source {
        final String name;
        final boolean isDir;
        final long size;
        final Uri treeUri;
        final String docId;
        final Uri docUri;
        final File file;

        private Source(String name, boolean isDir, long size, Uri treeUri, String docId, Uri docUri, File file) {
            this.name = name;
            this.isDir = isDir;
            this.size = size;
            this.treeUri = treeUri;
            this.docId = docId;
            this.docUri = docUri;
            this.file = file;
        }

        static Source fromTree(Uri tree) {
            return new Source("", true, -1, tree, DocumentsContract.getTreeDocumentId(tree), null, null);
        }

        static Source fromFile(File f) {
            return new Source(f.getName(), f.isDirectory(), f.isDirectory() ? -1 : f.length(), null, null, null, f);
        }

        /** a document from ACTION_OPEN_DOCUMENT or a share */
        static Source fromDocument(Context c, Uri u) {
            String name = "";
            long size = -1;
            try {
                Cursor cur = c.getContentResolver().query(u,
                    new String[] {OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE}, null, null, null);
                if (cur != null) {
                    try {
                        if (cur.moveToFirst()) {
                            if (cur.getString(0) != null)
                                name = cur.getString(0);
                            if (!cur.isNull(1))
                                size = cur.getLong(1);
                        }
                    } finally {
                        cur.close();
                    }
                }
            } catch (RuntimeException e) {
                /* a provider that won't say: the name is found from the zip signature instead */
            }
            if (name.isEmpty() && u.getLastPathSegment() != null)
                name = u.getLastPathSegment();
            return new Source(name, false, size > 0 ? size : -1, null, null, u, null);
        }

        Uri uri() {
            if (docUri != null)
                return docUri;
            return file != null ? Uri.fromFile(file) : DocumentsContract.buildDocumentUriUsingTree(treeUri, docId);
        }
    }

    interface Progress {
        void update(String text, long done, long total);
    }

    /** What the game wants from a file name: the name it is kept under, or null. */
    interface Wanted {
        String keep(String name);
    }

    /** True if ACTION_OPEN_DOCUMENT_TREE opens a real folder picker. Android TV / Google TV
     *  builds often have none, only a "framework package stubs" app that claims the intent and
     *  says "You don't have an app for that", so no exception comes. No handler, or only a stub,
     *  counts as no picker. */
    static boolean hasFolderPicker(Context c) {
        return hasHandler(c, new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE));
    }

    static boolean hasFilePicker(Context c) {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("*/*");
        return hasHandler(c, i);
    }

    private static boolean hasHandler(Context c, Intent i) {
        try {
            ResolveInfo ri = c.getPackageManager().resolveActivity(i, PackageManager.MATCH_DEFAULT_ONLY);
            if (ri == null || ri.activityInfo == null)
                return false;
            String pkg = ri.activityInfo.packageName;
            if (pkg != null && pkg.toLowerCase(Locale.ROOT).contains("stub")) {
                android.util.Log.i("MicroMan", "picker intent goes to stub " + pkg + "; offering a typed path");
                return false;
            }
        } catch (RuntimeException e) {
            /* can't tell: the launch itself (and its ActivityNotFoundException) decides */
        }
        return true;
    }

    static List<Source> listChildren(Context c, Source dir) {
        List<Source> out = new ArrayList<>();
        if (dir.file != null) {
            File[] files = dir.file.listFiles();
            if (files != null)
                for (File f : files)
                    out.add(Source.fromFile(f));
            return out;
        }
        if (dir.treeUri == null)
            return out;
        /* some providers (USB drives and SD cards on TVs and older phones) throw instead of
           returning nothing: a folder they won't list is an empty one, not a crash */
        Cursor cur;
        try {
            Uri kids = DocumentsContract.buildChildDocumentsUriUsingTree(dir.treeUri, dir.docId);
            cur = c.getContentResolver().query(kids, new String[] {
                DocumentsContract.Document.COLUMN_DOCUMENT_ID,
                DocumentsContract.Document.COLUMN_DISPLAY_NAME,
                DocumentsContract.Document.COLUMN_MIME_TYPE,
                DocumentsContract.Document.COLUMN_SIZE}, null, null, null);
        } catch (RuntimeException e) {
            android.util.Log.w("MicroMan", "can't list " + dir.name, e);
            return out;
        }
        if (cur == null)
            return out;
        try {
            while (cur.moveToNext()) {
                String name = cur.getString(1);
                if (name == null)
                    continue;
                boolean isDir = DocumentsContract.Document.MIME_TYPE_DIR.equals(cur.getString(2));
                long size = cur.isNull(3) ? -1 : cur.getLong(3);
                if (size == 0 && !isDir)
                    size = -1;
                out.add(new Source(name, isDir, size, dir.treeUri, cur.getString(0), null, null));
            }
        } finally {
            cur.close();
        }
        return out;
    }

    static boolean isZipName(String name) {
        return name.toLowerCase(Locale.ROOT).endsWith(".zip");
    }

    /** One import: the files found, then copied. */
    static final class Job {
        final List<Source> files = new ArrayList<>();
        final List<String> keepAs = new ArrayList<>();
        final List<Source> zips = new ArrayList<>();
        /** sources of unknown kind (picked or shared documents): a zip by its first bytes */
        final List<Source> maybeZips = new ArrayList<>();

        void add(Source s, Wanted w) {
            String k = w.keep(s.name);
            if (k != null) {
                /* the first one found wins (the folder's own over a copy further down) */
                if (!keepAs.contains(k)) {
                    files.add(s);
                    keepAs.add(k);
                }
            } else if (isZipName(s.name)) {
                zips.add(s);
            } else if (s.docUri != null) {
                maybeZips.add(s);
            }
        }

        /** the folder and the folders under it */
        void addTree(Context c, Source dir, Wanted w, int depth) {
            if (depth > 6 || files.size() + zips.size() > 2000)
                return;
            for (Source s : listChildren(c, dir)) {
                if (s.isDir)
                    addTree(c, s, w, depth + 1);
                else
                    add(s, w);
            }
        }

        boolean isEmpty() {
            return files.isEmpty() && zips.isEmpty() && maybeZips.isEmpty();
        }
    }

    /** Copies the job's files into dir and unpacks the wanted files from its zips. Files already
     *  there with the same size are skipped. Returns null, or a message for the player. */
    static String copy(Context c, File dir, Job job, Wanted w, Progress p) {
        //noinspection ResultOfMethodCallIgnored
        dir.mkdirs();
        long total = 0;
        for (Source s : job.files)
            total += Math.max(s.size, 0);
        for (Source s : job.zips)
            total += Math.max(s.size, 0);
        for (Source s : job.maybeZips)
            total += Math.max(s.size, 0);
        long[] done = {0};
        int n = 0, all = job.files.size() + job.zips.size() + job.maybeZips.size();
        String what = "";
        try {
            for (int i = 0; i < job.files.size(); i++) {
                Source s = job.files.get(i);
                String keep = job.keepAs.get(i);
                what = keep;
                File dest = new File(dir, keep);
                n++;
                if (s.size > 0 && dest.length() == s.size) {
                    done[0] += s.size;
                    continue;
                }
                InputStream in = open(c, s);
                try {
                    save(in, dir, keep, "Copying " + keep + " (" + n + " of " + all + ")", done, total, p);
                } finally {
                    closeQuietly(in);
                }
            }
            List<Source> zips = new ArrayList<>(job.zips);
            zips.addAll(job.maybeZips);
            for (Source s : zips) {
                n++;
                what = s.name;
                String label = "Unpacking " + s.name + " (" + n + " of " + all + ")";
                Counting in = new Counting(new java.io.BufferedInputStream(open(c, s)), done, total, label, p);
                try {
                    if (job.maybeZips.contains(s) && !looksLikeZip(in))
                        continue;
                    unzip(in, dir, w, 0, label, p);
                } finally {
                    closeQuietly(in);
                }
            }
        } catch (IOException | RuntimeException e) {
            /* (RuntimeException: a provider's SecurityException or IllegalArgumentException, as some
               USB drives and SD cards give: a message, not a crash) */
            String m = e.getMessage() != null ? e.getMessage() : e.toString();
            return "Couldn't copy " + what + ": " + m + (m.contains("ENOSPC") ? " (the device's storage is full)" : "");
        }
        return null;
    }

    private static InputStream open(Context c, Source s) throws IOException {
        InputStream in = c.getContentResolver().openInputStream(s.uri());
        if (in == null)
            throw new IOException("can't open " + s.name);
        return in;
    }

    private static boolean looksLikeZip(InputStream in) throws IOException {
        in.mark(4);
        byte[] sig = new byte[4];
        int got = 0, r;
        while (got < 4 && (r = in.read(sig, got, 4 - got)) > 0)
            got += r;
        in.reset();
        return got == 4 && sig[0] == 'P' && sig[1] == 'K' && sig[2] == 3 && sig[3] == 4;
    }

    /** the wanted files anywhere in a zip, and in zips inside it */
    private static void unzip(InputStream in, File dir, Wanted w, int depth, String label, Progress p) throws IOException {
        ZipInputStream z = new ZipInputStream(in);
        ZipEntry e;
        while ((e = z.getNextEntry()) != null) {
            if (e.isDirectory())
                continue;
            String keep = w.keep(e.getName());
            if (keep != null)
                save(z, dir, keep, null, null, 0, null);
            else if (depth < 2 && isZipName(e.getName()))
                unzip(new NoClose(z), dir, w, depth + 1, label, p);
        }
    }

    private static void save(InputStream in, File dir, String name, String label, long[] done, long total,
                             Progress p) throws IOException {
        File tmp = new File(dir, name + ".part");
        OutputStream out = new FileOutputStream(tmp);
        try {
            byte[] buf = new byte[256 * 1024];
            int n;
            long last = 0;
            if (p != null)
                p.update(label, done[0], total);
            while ((n = in.read(buf)) > 0) {
                out.write(buf, 0, n);
                if (done != null) {
                    done[0] += n;
                    if (p != null && done[0] - last > 1024 * 1024) {
                        last = done[0];
                        p.update(label, done[0], total);
                    }
                }
            }
        } catch (IOException e) {
            closeQuietly(out);
            //noinspection ResultOfMethodCallIgnored
            tmp.delete();
            throw e;
        }
        out.close();
        File dst = new File(dir, name);
        //noinspection ResultOfMethodCallIgnored
        dst.delete();
        if (!tmp.renameTo(dst))
            throw new IOException("can't save " + name);
    }

    /** a zip's stream that counts what is read, for the progress bar */
    private static final class Counting extends FilterInputStream {
        final long[] done;
        final long total;
        final String label;
        final Progress p;
        long last, mark;

        Counting(InputStream in, long[] done, long total, String label, Progress p) {
            super(in);
            this.done = done;
            this.total = total;
            this.label = label;
            this.p = p;
            p.update(label, done[0], total);
        }

        private void count(long n) {
            if (n <= 0)
                return;
            done[0] += n;
            if (done[0] - last > 1024 * 1024) {
                last = done[0];
                p.update(label, done[0], total);
            }
        }

        @Override public int read() throws IOException {
            int b = super.read();
            if (b >= 0)
                count(1);
            return b;
        }

        @Override public int read(byte[] b, int off, int len) throws IOException {
            int n = super.read(b, off, len);
            count(n);
            return n;
        }

        @Override public long skip(long n) throws IOException {
            long s = super.skip(n);
            count(s);
            return s;
        }

        @Override public synchronized void mark(int limit) {
            super.mark(limit);
            mark = done[0];
        }

        @Override public synchronized void reset() throws IOException {
            super.reset();
            done[0] = mark;
        }
    }

    /** a zip entry's stream that the inner ZipInputStream must not close */
    private static final class NoClose extends FilterInputStream {
        NoClose(InputStream in) { super(in); }
        @Override public void close() {}
    }

    private static void closeQuietly(Closeable c) {
        if (c != null) {
            try {
                c.close();
            } catch (IOException ignored) {
            }
        }
    }
}
