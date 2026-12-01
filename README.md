# 0317 — native C++ 3D prototype

## Current prototype
- C++17 and raylib 5.5.
- 48 × 48 metre enclosed test area with four walls.
- Movement collision and floor-boundary clamping.
- Close third-person follow camera.
- Touch joystick and keyboard preview controls.
- Rigged, full-detail humanoid GLB (LOD0, 27,997 triangles, 56 bones) with idle/walk animations. CMake downloads the CC0 asset from tevy.dev at configure time.

## Textures
The runtime loads:
- \`assets/textures/ground.png\`
- \`assets/textures/wall.png\`

These files are not included yet. I cannot bundle ripped GTA San Andreas textures or redistribute them without permission. Add texture files only when you have the right to use and redistribute them; otherwise use CC0 texture packs with a similar concrete/asphalt look.

## Important status
This is source code, not a verified Android APK. The current CMake configuration is a native build foundation; Android NDK/Gradle packaging and on-device testing are still outstanding.
