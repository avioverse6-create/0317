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

## Android build
An Android Gradle project is provided in `android/`. It uses NativeActivity, Android NDK, CMake and raylib's Android platform backend. The APK workflow at `.github/workflows/android.yml` prepares the CC0 character and PNG assets, builds a debug APK for `arm64-v8a` and `armeabi-v7a`, and uploads it as the `0317-debug-apk` workflow artifact. Run it from GitHub Actions with **Build Android APK → Run workflow**, or let a push to `main` trigger it.

## Verification status
The Android project and CI workflow have been committed, but no successful Android build or device test has been confirmed yet. An APK is only available after the GitHub Actions run completes successfully; this repository currently contains source code, not a tested APK.
