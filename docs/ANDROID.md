# D4WN on Android

D4WN is a Tracktion Engine + JUCE 9 app, and both of those build for Android - so the port is the
same CMake tree the desktop uses, wrapped in a small gradle project (`android/`) that turns the
resulting `libjuce_jni.so` plus JUCE's Java glue into an APK.

## What changed for Android

- **`android/`** - gradle/Android Studio project: manifest (RECORD_AUDIO + INTERNET, JUCE's
  `JuceActivity`), Java glue from the JUCE checkout, launcher icon, virtual-MIDI resources.
  `android/app/CMakeLists.txt` just adds the repository root, so the native build *is* the
  desktop build (JUCE, pinned Tracktion Engine, D4WN, ERROR KIT, fonts, binary data).
- **`CMakeLists.txt`** - no desktop plugin hosting (`JUCE_PLUGINHOST_VST3/AU=0`; Android hosts no
  VST3/AU/LV2 - every built-in SWTD instrument and effect still works), no nested message loop
  (`JUCE_MODAL_LOOPS_PERMITTED=0`; JUCE has no `runDispatchLoopUntil` on mobile), the shared
  library is named `juce_jni` (what JUCE's Java `System.loadLibrary` loads), `-latomic`, and the
  host test programs are skipped on cross builds.
- **`src/Common.h`** - `d4wnHome()` is the app's own folder on Android (`userApplicationDataDirectory`):
  songs, autosaves, samples and settings live there, no storage permissions needed (scoped storage
  would break the shared Documents/Music the desktop uses). `d4wnPump()` replaces
  `runDispatchLoopUntil` - a no-op on Android, used only by the desktop self-tests.
- **`src/Main.cpp`** - the window is fullscreen on Android (no resize, no saved window state, no
  native title bar); the microphone permission is requested at runtime when inputs are wanted.
- **`src/AudioInputs.h`** - `start()`/`ensure()` ask for `RECORD_AUDIO` before opening an input.
- **`src/ui/MainView.cpp`** - no VST3 folders to scan on Android; export dialog starts in D4WN's
  own folder.
- **Workflows** - `build.yml` builds the Android APK only (SDK/NDK via `sdkmanager`, gradle build,
  `D4WN-<version>-android.apk` as artifact, attached to releases); `release.yml` only got the
  matching comment.

## Build it yourself

Requirements: Linux (or macOS) with JDK 17, the Android SDK, CMake >= 3.22, git.

```sh
# 1. the pinned Tracktion Engine + its JUCE (same as the desktop build)
tools/get_engine.sh deps/tracktion_engine

# 2. SDK pieces the build needs (or install them in Android Studio's SDK manager)
yes | sdkmanager --licenses
sdkmanager "ndk;28.1.13356709" "cmake;3.22.1" "platforms;android-35" "build-tools;35.0.0"

# 3. the debug keystore the gradle project signs with (once)
mkdir -p ~/.android && keytool -genkeypair -keystore ~/.android/debug.keystore \
  -storepass android -keypass android -alias androiddebugkey -keyalg RSA \
  -keysize 2048 -validity 10000 -dname "CN=Android Debug,O=Android,C=US"

# 4. build
cd android && ./gradlew assembleRelease
#    APK: app/build/outputs/apk/release/app-release.apk
#    other ABIs:  ./gradlew assembleRelease -Pabis=arm64-v8a,armeabi-v7a
#    engine somewhere else:  -PdawTeDir=/path/to/tracktion_engine
```

Install and run: `adb install -r app/build/outputs/apk/release/app-release.apk`.

## Notes and limits of this first port

- The UI is the desktop UI: touch works as mouse (tap = click, long-press = right-click), but the
  layout still wants a tablet / large screen; phone-sized layout is future work.
- No desktop plugins on Android (no VST3 host) - the built-in instruments, the ERROR KIT, the
  master chain and everything else in the app are all there.
- Songs are in the app's own folder (`files/D4WN`); use the system file picker (FILE > Open /
  Save as ...) to move them in and out. Exports go to the folder you pick there.
- The CI APK is signed with the Android **debug** key, fine for sideloading. For a Play Store /
  public release, point `signingConfigs` in `android/app/build.gradle` at your own keystore and
  bump `versionCode`.
- OpenGL ES 3 is used for the smooth meters/playheads (`JUCE_ANDROID_GL_ES_VERSION_3_0`, set
  automatically); SETUP > "Draw with the graphics card" / `D4WN_NO_GL=1` still switch it off.
