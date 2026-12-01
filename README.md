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

CMake downloads two 1K PNG base-colour textures from ambientCG (both CC0):
- `Asphalt004` → `ground.png`
- `Concrete049` → `wall.png`

The source texture archive is downloaded at configure time and the base-colour PNG is copied into `assets/textures/`. ambientCG releases its assets under CC0, allowing reuse and redistribution. GTA San Andreas / SA-MP texture dumps are also publicly visible online, but the repository we found has no reuse license; public visibility alone does not grant permission to redistribute those copyrighted game textures. If you have files you are authorized to use, replace the two PNG files with your own versions using the same filenames.

## Automated verification
The GitHub Actions workflow at `.github/workflows/verify.yml` configures the project, downloads the model and both PNG textures, checks that the files are non-empty, and compiles the native Linux prototype on pushes affecting the source/build files. This workflow has been added but its first run has not yet been verified here.

## Important status
This is source code, not a verified Android APK. The current CMake configuration is a native desktop build foundation. Android NDK/Gradle packaging and on-device testing are still outstanding; the Linux CI workflow does not produce an APK.
