# D4WN - Android native build.
#
# gradle (app/build.gradle) drives this file with the NDK toolchain. All it does is add the
# repository root - the very same CMakeLists the desktop builds use - which brings in JUCE,
# the pinned Tracktion Engine and all of D4WN, producing libjuce_jni.so (the name JUCE's Java
# side loads). gradle packs that .so, the Java glue and the resources into the APK.
cmake_minimum_required(VERSION 3.22)
project(D4wnAndroid LANGUAGES C CXX)

# DAW_TE_DIR arrives from build.gradle (-DDAW_TE_DIR=..., normally tools/get_engine.sh's checkout).
# Without it the root CMakeLists falls back to fetching the pinned Tracktion Engine from GitHub.
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../.." d4wn)
