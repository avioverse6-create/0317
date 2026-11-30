# 0317 — Android 3D game prototype

This repository is being used for a native C++ 3D game prototype.

## Current prototype scope
- Large 48 × 48 test floor and four enclosing walls.
- Collision against the wall bounds and floor-edge clamping.
- Close third-person follow camera.
- Touch joystick plus keyboard controls for desktop preview.
- PNG texture slots:
  - \`assets/textures/ground.png\`
  - \`assets/textures/wall.png\`

## Current limitations
The character shown in this first code prototype is only a temporary movement marker. The requested ready-made humanoid model and walk-cycle animations are not bundled yet: a specific downloadable model, animation files, and their redistribution licence must be checked before adding them. The same applies to GTA San Andreas texture dumps: a public GitHub repository is not automatically permission to redistribute its copyrighted game textures. Add only assets you have permission to use.

## Build note
The C++ scene currently uses raylib 5.5 through CMake. This is the game-code foundation, not yet a verified Android APK. Android packaging and on-device testing still need to be configured and verified.
