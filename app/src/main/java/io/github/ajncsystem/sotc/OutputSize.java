// SPDX-License-Identifier: GPL-2.0-or-later
package io.github.ajncsystem.sotc;

/** The automatic output size: the largest 16:9 picture that fits the device's screen. */
final class OutputSize {
    private OutputSize() {}

    /** The tallest automatic output (measured up to here on the Odin 3; 4K was not). */
    static final int AUTO_MAX_HEIGHT = 1440;

    /**
     * {width, height} for a screen of these pixels, whichever way it is turned. The game's picture
     * stays 16:9 (bars on the other screens), so both sides are exact multiples of 32x18.
     */
    static int[] forScreen(int a, int b) {
        int w = Math.max(a, b), h = Math.min(a, b);
        if (h <= 0) return new int[]{1920, 1080};  // the system did not tell
        int k = Math.min(Math.min(w / 32, h / 18), AUTO_MAX_HEIGHT / 18);
        k = Math.max(k, 20);  // 640x360, the smallest the presenter takes
        return new int[]{k * 32, k * 18};
    }

    /** "WxH" as {w, h}, or null. */
    static int[] parse(String s) {
        java.util.regex.Matcher m = java.util.regex.Pattern.compile("(\\d{3,5})x(\\d{3,5})").matcher(s);
        return m.matches() ? new int[]{Integer.parseInt(m.group(1)), Integer.parseInt(m.group(2))} : null;
    }
}
