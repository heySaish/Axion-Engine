package com.axionengine.prototype;

import com.google.androidgamesdk.GameActivity;

/**
 * Thin GameActivity subclass. All engine behavior lives in native code
 * (android_main in apps/android-prototype/cpp/main.cpp); this class only
 * loads the native library. Keep it that way — JNI beyond loadLibrary is
 * out of scope for M1 and must be justified per-use.
 */
public class AxionActivity extends GameActivity {
    static {
        System.loadLibrary("axion_prototype");
    }
}
