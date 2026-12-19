# SHOHIN DRIFT — C++ / Google Filament migration

## Decision

The target renderer is **Google Filament**. The game simulation and gameplay systems belong in **C++20**. Three.js is not part of the target architecture.

The existing GitHub Pages build is kept intact on `main` while the migration is developed on `filament-cpp-migration`. This prevents the playable prototype from being replaced by an incomplete port.

## Target architecture

- `game/`: C++20 game loop, vehicle state, input state, traffic, collision and route restart.
- `physics/`: C++ vehicle dynamics, suspension, tire forces, drivetrain and V8 simulation.
- `render/filament/`: Google Filament renderer, PBR materials, lighting, shadows, reflections, cameras and GLB loading.
- `audio/`: C++ audio engine integration and recorded/sampled V8 sound assets.
- `assets/vehicles/ram_trx/`: licensed/authorized RAM TRX GLB and texture assets, separated from code.
- `platform/android/`: Android native application and touch controls.
- `platform/web/`: optional browser build using Filament's supported WebAssembly/web runtime and a very thin platform shell. No gameplay rules in JavaScript.

## Migration order

1. Establish the native C++20 project and build checks.
2. Integrate Google Filament and render a test scene with a GLB vehicle, PBR paint, environment lighting and shadows.
3. Port the current vehicle physics into the shared C++ game module.
4. Add RAM TRX model, wheel animation, suspension and cockpit/rear-view mirror.
5. Add road, traffic, collision response and route restart.
6. Add V8 audio and mobile controls.
7. Add Android packaging and a browser preview target if the Filament web runtime meets device performance needs.

## Important constraints

- Do not claim the game is fully migrated until the old Three.js runtime is no longer used by the shipped build and both the renderer and gameplay have been tested.
- Keep the current Pages game available until the replacement passes build and device checks.
- Filament improves rendering capabilities; it does not automatically create AAA assets or guarantee high frame rates. Use LODs, instancing, texture compression, shadow quality tiers and dynamic resolution for the user's Android device.
- Use only legally licensed vehicle models, sounds and environment assets.
- C++ owns gameplay. A browser shell may still need a small amount of JavaScript for browser/WebAssembly startup and DOM/touch event forwarding; it must not contain gameplay logic.
