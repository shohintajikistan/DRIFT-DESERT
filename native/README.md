# Native C++ migration scaffold

This directory begins the shared C++20 game core. It is deliberately separate from the currently published browser prototype.

## Build the current core

```sh
cmake -S native -B build
cmake --build build --config Release
```

## Next integration

Integrate the official Google Filament SDK for the target platform, then implement the renderer adapter under `src/render/filament/`. Keep all simulation and gameplay decisions in C++.

The current vehicle model is only an initial migration foundation, not a finished realistic tire/suspension simulation.
