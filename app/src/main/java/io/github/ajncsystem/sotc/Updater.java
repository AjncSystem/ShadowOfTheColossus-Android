// SPDX-License-Identifier: GPL-2.0-or-later
package io.github.ajncsystem.sotc;

import android.app.Activity;
import android.app.PendingIntent;
import android.content.Intent;
import android.content.pm.PackageInstaller;

import org.json.JSONArray;
import org.json.JSONObject;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;

/**
 * Updates from the project's GitHub releases, as SotC-PC's launcher: the latest release is read at
 * start (and on "Check for updates"), and a newer one is downloaded and handed to Android's
 * package installer (the player confirms the install there). Saves and settings stay: an update
 * keeps the app's data.
 */
final class Updater {
    static final String REPO = "AjncSystem/ShadowOfTheColossus-Android";
    static final String API = "https://api.github.com/repos/" + REPO + "/releases/latest";
    static final String PAGE = "https://github.com/" + REPO + "/releases/latest";
    static final String ACTION_STATUS = "br.com.ia.sotc.android.INSTALL_STATUS";

    static final class Release {
        String version = "";
        String notes = "";
        String apkUrl = "";
        String page = PAGE;
        long size;
    }

    interface Progress {
        void on(long done, long total);
    }

    private Updater() {}

    private static HttpURLConnection open(String url) throws Exception {
        HttpURLConnection c = (HttpURLConnection) new URL(url).openConnection();
        c.setConnectTimeout(10000);
        c.setReadTimeout(20000);
        c.setInstanceFollowRedirects(true);
        c.setRequestProperty("User-Agent", "SotC-Android-launcher");
        return c;
    }

    /** The latest release (network: call off the UI thread). */
    static Release latest() throws Exception {
        HttpURLConnection c = open(API);
        c.setRequestProperty("Accept", "application/vnd.github+json");
        try (InputStream in = c.getInputStream()) {
            ByteArrayOutputStream b = new ByteArrayOutputStream();
            byte[] buf = new byte[8192];
            int n;
            while ((n = in.read(buf)) > 0) b.write(buf, 0, n);
            JSONObject j = new JSONObject(b.toString("UTF-8"));
            Release r = new Release();
            r.version = j.optString("tag_name", "").replaceFirst("^[vV]", "");
            r.notes = j.optString("body", "");
            r.page = j.optString("html_url", PAGE);
            JSONArray assets = j.optJSONArray("assets");
            if (assets != null) {
                for (int i = 0; i < assets.length(); ++i) {
                    JSONObject a = assets.getJSONObject(i);
                    if (a.optString("name", "").endsWith(".apk")) {
                        r.apkUrl = a.optString("browser_download_url", "");
                        r.size = a.optLong("size", 0);
                        break;
                    }
                }
            }
            return r;
        } finally {
            c.disconnect();
        }
    }

    /** True when version a (e.g. "0.78.4") is newer than b. */
    static boolean isNewer(String a, String b) {
        String[] x = a.split("[^0-9]+"), y = b.split("[^0-9]+");
        for (int i = 0; i < Math.max(x.length, y.length); ++i) {
            int p = i < x.length && !x[i].isEmpty() ? Integer.parseInt(x[i]) : 0;
            int q = i < y.length && !y[i].isEmpty() ? Integer.parseInt(y[i]) : 0;
            if (p != q) return p > q;
        }
        return false;
    }

    /** The release notes, short and without the Markdown marks, for a dialog. */
    static String shortNotes(String notes) {
        StringBuilder out = new StringBuilder();
        for (String line : notes.split("\r?\n")) {
            String t = line.trim();
            if (t.startsWith("![") || t.startsWith("|") || t.startsWith("SHA-256") || t.startsWith("---")) continue;
            t = t.replaceAll("\\*\\*|`|^#+\\s*", "").replaceAll("\\[([^]]*)]\\([^)]*\\)", "$1");
            if (t.startsWith("- ")) t = "• " + t.substring(2);
            if (out.length() > 0 || !t.isEmpty()) out.append(t).append('\n');
            if (out.length() > 700) {
                out.append("…");
                break;
            }
        }
        return out.toString().trim();
    }

    /** Downloads the release's APK to out (network: call off the UI thread). */
    static void download(Release r, File out, Progress progress) throws Exception {
        HttpURLConnection c = open(r.apkUrl);
        try (InputStream in = c.getInputStream(); OutputStream o = new FileOutputStream(out)) {
            long total = c.getContentLengthLong() > 0 ? c.getContentLengthLong() : r.size;
            byte[] buf = new byte[1 << 16];
            long done = 0;
            int n;
            while ((n = in.read(buf)) > 0) {
                o.write(buf, 0, n);
                done += n;
                progress.on(done, total);
            }
        } finally {
            c.disconnect();
        }
    }

    /** Hands the APK to Android's package installer; it asks the player to confirm. */
    static void install(Activity activity, File apk) throws Exception {
        PackageInstaller installer = activity.getPackageManager().getPackageInstaller();
        PackageInstaller.SessionParams params =
                new PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL);
        params.setSize(apk.length());
        int id = installer.createSession(params);
        try (PackageInstaller.Session session = installer.openSession(id)) {
            try (InputStream in = new FileInputStream(apk);
                 OutputStream o = session.openWrite("update.apk", 0, apk.length())) {
                byte[] buf = new byte[1 << 16];
                int n;
                while ((n = in.read(buf)) > 0) o.write(buf, 0, n);
                session.fsync(o);
            }
            Intent status = new Intent(activity, LauncherActivity.class).setAction(ACTION_STATUS)
                    .addFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP);
            PendingIntent pi = PendingIntent.getActivity(activity, id, status,
                    PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_MUTABLE);
            session.commit(pi.getIntentSender());
        }
    }
}
