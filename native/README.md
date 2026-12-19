# SHOHIN DRIFT — native migration

The migration is isolated on `filament-cpp-migration`; the published `main` browser prototype is unchanged.

## Implemented in the branch

- C++20 portable game core.
- Initial RAM-TRX-class vehicle simulation: 6.2L supercharged V8 torque approximation, 8-speed gear ratios, 4WD drive force, wheel angular motion, spring/damper suspension, steering, yaw and drift slip.
- Ten traffic simulation actors, road-edge detection, collision stop/damage state, and reset.
- Telemetry data for speed/RPM/gear/drift, steering-wheel angle, rear-view camera pose and minimap traffic positions.
- Native Filament renderer source, material source, procedural desert test scene (ground, asphalt road, markings, 3D mesas and skybox), FXAA and dynamic-resolution settings.
- Android SurfaceView/JNI shell and an automated arm64-v8a debug-APK build workflow.

## Verified

The portable C++20 core builds and its simulation tests pass in GitHub Actions.

The Android/Filament APK job is being validated separately. Do not treat an APK as ready until the Android job succeeds and the build artifact exists.

## Still not complete

- The detailed RAM 1500 TRX GLB is not yet bundled. The asset folder documents a candidate CC-BY community model; it still needs download, license/attribution verification, inspection and mobile optimization.
- The Filament scene is a renderer bring-up scene, not the finished realistic environment. No final vehicle mesh, glTF loading, animated wheels or vehicle-follow camera is wired yet.
- Traffic simulation states exist, but traffic vehicles are not yet rendered as fully featured moving cars.
- Mirror, steering wheel and minimap currently have simulation telemetry/state only; the finished in-game overlay is not yet built.
- Crash detection is a first game-physics approximation, not a full damage/rigid-body system.
- High-fidelity tire curves, detailed suspension geometry, audio, LOD/texture streaming and full Android performance profiling remain to be done.
- The optional Filament WebAssembly/browser target is not yet integrated.

## Build the portable core

```sh
cmake -S native -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --output-on-failure
```

## Android

See [android/README.md](android/README.md) and [filament/README.md](filament/README.md). The Android target requires the official Filament v1.82.0 native distribution built for the matching NDK and ABI.
