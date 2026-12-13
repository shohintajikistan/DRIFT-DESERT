# STREET RUSH 3D

Mobile-first arcade racing prototype inside the DRIFT-DESERT repository.

## Play
After the GitHub Pages workflow publishes the main branch, open:
https://shohintajikistan.github.io/DRIFT-DESERT/street-rush/

## Current prototype
- Three.js 3D chase-camera racer
- Touch steering, gas and nitro controls
- Keyboard controls for desktop
- Endless desert highway, roadside scenery and traffic
- Speed, distance and local best-score HUD
- Collision and restart loop

## Asset plan
The first web build uses lightweight procedural geometry so it loads quickly on Android. The selected vehicle pack for the next asset integration pass is **Kenney Car Kit**:
- Official page: https://kenney.nl/assets/car-kit
- Formats: glTF, FBX and OBJ
- Licence: CC0 1.0 Universal, suitable for personal and commercial projects

Do not treat the temporary procedural vehicle as a final production model. Replace it with selected GLB vehicle models and add the source licence/credits when the pack is integrated.

## Technical direction
- Web preview: Three.js + WebGL for reliable mobile-browser testing.
- Native Android build: Godot 4 with C++ GDExtension can be evaluated separately. A native C++ extension is not directly reusable in a standard browser build; web and Android targets need their own compatible builds.
- Keep the web prototype lightweight and avoid mandatory paid APIs.
