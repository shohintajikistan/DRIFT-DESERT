# Android native shell

This is the Android SurfaceView/JNI host for the C++20 game core and the native Filament renderer.

## Local/CI prerequisites
- Android SDK + NDK **30.0.16248370** and CMake **3.31.6**.
- Official Filament **v1.82.0** Android-native distribution built for the same ABI/NDK.
- Compile `native/materials/test_scene.mat` with the matching v1.82.0 `matc` and put the result at `app/src/main/assets/test_scene.filamat`.
- Set `FILAMENT_DIST_DIR` or pass `-PfilamentDistDir=/absolute/path/to/filament`.

Build APK: `gradle :app:assembleDebug -PfilamentDistDir=/path/to/filament`.

The initial app only presents the Filament desert test scene. It is a renderer bring-up target, not the completed driving game. The C++ simulation is ready to be connected to per-frame vehicle transforms and controls in the next integration pass.
