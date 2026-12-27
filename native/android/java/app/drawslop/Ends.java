package app.drawslop;

import android.app.*;
import android.content.*;
import android.util.Log;

/** Why the app ended the last few times, as Android remembers it: for the note in native/android/crash.h. */
class Ends {
    /** "process|reason|status|words", a line each, the newest first. */
    static String list(Context c) {
        StringBuilder s = new StringBuilder();
        try {
            for (ApplicationExitInfo i : c.getSystemService(ActivityManager.class).getHistoricalProcessExitReasons(c.getPackageName(), 0, 8))
                s.append(i.getPid()).append('|').append(i.getReason()).append('|').append(i.getStatus()).append('|').append(i.getDescription() == null ? "" : i.getDescription().replace('\n', ' ')).append('\n');
        } catch (RuntimeException e) { Log.w("drawslop", e); }
        return s.toString();
    }
    /** Below this many MB free Android begins to close apps. */
    static float floor(Context c) { ActivityManager.MemoryInfo m = new ActivityManager.MemoryInfo(); c.getSystemService(ActivityManager.class).getMemoryInfo(m); return m.threshold / 1048576f; }
    static String version(Context c) {
        try { android.content.pm.PackageInfo p = c.getPackageManager().getPackageInfo(c.getPackageName(), 0); return p.versionName + " of " + new java.text.SimpleDateFormat("yyyy-MM-dd HH:mm", java.util.Locale.ROOT).format(new java.util.Date(p.lastUpdateTime)); }
        catch (android.content.pm.PackageManager.NameNotFoundException e) { return "?"; }
    }
}
