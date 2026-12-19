# Google Filament test renderer

The renderer adapter uses Filament's native C++ API and an Android native window. The pinned SDK baseline is **Filament 1.82.0** (the release shown by the official upstream README when this migration started).

1. Build/download the official Filament distribution for the same Android NDK version and ABI used by this app.
2. Compile `native/materials/test_scene.mat` with the matching release's `matc` for the mobile/OpenGL backend to a `.filamat` package.
3. Pass the Android `ANativeWindow*` and compiled material package to `FilamentRenderer::initialize`.
4. Call `resize` on surface changes and `renderFrame` on the render thread. Create, use and destroy the Filament Engine on that same thread.
5. Keep Filament SDK libraries and `matc` from the exact same release.

The current test scene is intentionally procedural: desert ground, a long asphalt strip, center/edge markings and mesa silhouettes. It validates a real Filament render path; it is not yet the final detailed environment or RAM TRX asset. The RAM GLB must be licensed and placed in `assets/vehicles/ram_1500_trx/` before gltfio loading and wheel-node animation can be completed.

Upstream reference: https://github.com/google/filament
