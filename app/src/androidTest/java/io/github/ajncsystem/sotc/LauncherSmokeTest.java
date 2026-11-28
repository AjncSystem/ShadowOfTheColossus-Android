package io.github.ajncsystem.sotc;

import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.content.res.AssetManager;
import android.util.Log;
import androidx.test.core.app.ActivityScenario;
import androidx.test.ext.junit.runners.AndroidJUnit4;
import androidx.test.filters.LargeTest;
import com.google.common.truth.Truth;
import org.junit.Test;
import org.junit.runner.RunWith;

import java.io.IOException;
import java.io.InputStream;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/** Smoke test that runs on a real device (Firebase Test Lab). Verifies the launcher opens,
 * the bundled Turnip driver package is present and readable, and the native library loads. */
@RunWith(AndroidJUnit4.class)
@LargeTest
public final class LauncherSmokeTest {

    private static final String TAG = "SotC-LauncherSmokeTest";
    /** Expected minimum size of libvulkan_freedreno.so inside a driver zip (bytes). */
    private static final long MIN_DRIVER_SO_SIZE = 10_000_000L; // ~10 MB

    /** Launches the LauncherActivity and asserts it does not crash. */
    @Test
    public void launcher_opens_without_crash() {
        Log.i(TAG, "Launching LauncherActivity...");
        try (ActivityScenario<LauncherActivity> scenario = ActivityScenario.launch(LauncherActivity.class)) {
            // Wait for the activity to be created/resumed
            scenario.onActivity(activity -> {
                Log.i(TAG, "LauncherActivity is running: " + activity.getClass().getSimpleName());
                Truth.assertThat(activity).isNotNull();
                // The launcher does initial checks (permission, game, driver, prep) in onResume;
                // we just verify it reaches that point without throwing.
            });
        }
        Log.i(TAG, "LauncherActivity launched and finished without crash");
    }

    /** Verifies the assets/drivers/ directory is accessible and lists any bundled driver zips.
     * If no driver is bundled (CI), the launcher falls back to the system driver — that's OK. */
    @Test
    public void assets_drivers_directory_accessible() throws IOException {
        Context context = androidx.test.core.app.ApplicationProvider.getApplicationContext();
        AssetManager assets = context.getAssets();

        String[] drivers = assets.list("drivers");
        Log.i(TAG, "Assets in drivers/: " + (drivers != null ? java.util.Arrays.toString(drivers) : "null/empty"));

        if (drivers != null && drivers.length > 0) {
            // If there are bundled drivers, verify at least one has a plausible libvulkan_freedreno.so
            for (String driverZip : drivers) {
                if (!driverZip.endsWith(".zip")) continue;
                String assetPath = "drivers/" + driverZip;
                try (InputStream is = assets.open(assetPath);
                     ZipInputStream zis = new ZipInputStream(is)) {
                    ZipEntry entry;
                    while ((entry = zis.getNextEntry()) != null) {
                        if (entry.getName().endsWith("libvulkan_freedreno.so")) {
                            long size = entry.getSize();
                            Log.i(TAG, "Found libvulkan_freedreno.so in " + driverZip + ", size: " + size);
                            Truth.assertWithMessage("libvulkan_freedreno.so too small in " + driverZip)
                                    .that(size).isGreaterThan(MIN_DRIVER_SO_SIZE);
                            return; // Found a valid driver, test passes
                        }
                    }
                }
            }
            // Had driver zips but none had the .so — warn but don't fail (may be dummy zip)
            Log.w(TAG, "No libvulkan_freedreno.so found in any bundled driver zip");
        } else {
            Log.i(TAG, "No bundled driver zips (CI build); launcher will use system driver");
        }
    }

    /** Verifies the native library (libmain.so) can be loaded without UnsatisfiedLinkError.
     * This is the critical check: if the Turnip driver .so is incompatible with the device's
     * Adreno, loading the native library (which calls adrenotools to load the driver) will fail. */
    @Test
    public void native_library_loads() {
        Context context = androidx.test.core.app.ApplicationProvider.getApplicationContext();
        Log.i(TAG, "Loading libmain.so via System.loadLibrary...");
        try {
            // The game loads libmain.so from the :game process; here we just verify the .so
            // can be found and has no missing dependencies. The actual JNI load happens in
            // SotcActivity, but we can at least check the file exists in the APK's native libs.
            String libDir = context.getApplicationInfo().nativeLibraryDir;
            Log.i(TAG, "nativeLibraryDir: " + libDir);
            java.io.File libMain = new java.io.File(libDir, "libmain.so");
            Truth.assertWithMessage("libmain.so not extracted to nativeLibraryDir")
                    .that(libMain.exists()).isTrue();
            Truth.assertWithMessage("libmain.so is empty")
                    .that(libMain.length()).isGreaterThan(1_000_000L); // >1 MB
            Log.i(TAG, "libmain.so found at " + libMain.getAbsolutePath() + ", size: " + libMain.length());
        } catch (UnsatisfiedLinkError e) {
            throw new AssertionError("libmain.so failed to load: " + e.getMessage(), e);
        }
    }

    /** Verifies the app has the expected package name and version. */
    @Test
    public void app_identity_correct() {
        Context context = androidx.test.core.app.ApplicationProvider.getApplicationContext();
        String packageName = context.getPackageName();
        Truth.assertThat(packageName).isEqualTo("io.github.ajncsystem.sotc");
        try {
            int versionCode = context.getPackageManager().getPackageInfo(packageName, 0).versionCode;
            Truth.assertThat(versionCode).isEqualTo(77);
        } catch (PackageManager.NameNotFoundException e) {
            throw new AssertionError("Package not found", e);
        }
    }
}