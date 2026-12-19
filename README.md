# SHOHIN DRIFT

Mobile-first desert driving game. The main browser build is served from the repository root at GitHub Pages.

## Current implementation

- Three.js WebGL renderer with ACES tone mapping, PBR-style car paint, sun lighting, shadows, fog and a large desert ground.
- Procedural Silvia-inspired drift coupe with detailed body trim, wheel arches, cabin pieces, headlights and tail lamps.
- Long highway assembled from 18 recyclable 260-metre road sections. Sections recycle ahead of the player to create an effectively continuous drive.
- Extended desert scenery: dunes, rocks and distant mountain ranges.
- C++20 vehicle physics in `engine/shohin_physics.cpp`, compiled to WebAssembly by GitHub Actions with Emscripten. The browser keeps a JavaScript fallback if the WASM module is unavailable.
- WebAudio-generated engine tone whose pitch follows speed/throttle, plus tire squeal during a drift. Tap a control or the sound button once to unlock browser audio.
- Mobile touch controls, drift scoring, smoke and persistent tire marks.

## Controls

- Left / Right: steer.
- GAS: accelerate.
- BRAKE: slow down.
- HANDBRAKE + steering: drift.
- BOOST: stronger acceleration.
- Camera: Follow / Hood / Orbit.
- SOUND: toggle engine and tire audio.
- Drag the screen to adjust the camera.

## Build

GitHub Actions installs Emscripten, compiles the C++20 physics module to `shohin_engine.js` + `shohin_engine.wasm`, then deploys the site to GitHub Pages.

Open the published game: https://shohintajikistan.github.io/DRIFT-DESERT/

## Important scope note

This is an evolving mobile browser prototype, not yet a photorealistic AAA game engine. The renderer is still Three.js/WebGL; C++ currently owns the vehicle physics core through WebAssembly. True photorealism will require high-quality licensed car/environment assets, detailed PBR texture sets, advanced reflections, and substantial mobile GPU optimization. No paid APIs or large model downloads are required for this build.
