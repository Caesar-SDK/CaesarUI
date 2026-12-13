# CaesarUI Android NDK Gallery

The default launcher starts the shared C++ / Dear ImGui gallery. The Android host
supplies the surface, touch and IME events, file picker and orientation sensor;
the 19 gallery pages and their interactive controls use the same C++ sources as
the Windows gallery. The older Java gallery source is retained for rollback but
is not compiled into this APK.

Only `arm64-v8a` is packaged. Android 8.0 (API 26) and OpenGL ES 3.0 are required.
The GLES renderer translates the checked-in D3D shader math at build time and
samples the original scene or previously drawn content as appropriate. The
content pass copies a padded region of the target before drawing the lens.
Foreground text and icons are drawn afterwards. Windows desktop composition
remains Windows-only; Android only samples application content.

Touch to manipulate a control; drag open space to scroll. The shared C++ spring
animations remain in use. On a supported device the fused rotation vector is
calibrated on resume and display rotation. Tilt gently offsets only the bevel's
background sample. Reduce Motion, a solid material, or missing sensors leave
the UI usable without sensor motion. Sensor sampling stops in the background.

## Build and validate

```powershell
.\examples\android\build.ps1 -Sdk D:\envs\android_sdk
.\examples\android\smoke.ps1 -Sdk D:\envs\android_sdk -Serial YOUR_DEVICE -Visual ndk-review
```

Requires JDK 17, SDK 35, build-tools 35.0.0, CMake 3.22.1 and NDK r28 (override
with `-Ndk` or `ANDROID_NDK_HOME`). The build signs with the existing gallery
key and validates the uncompressed native library's 16 KiB APK alignment.
The APK is written to `build/android/CaesarUIGallery.apk`. The smoke test
launches the real APK, reads C++ state, sends a touch drag and checks screenshots,
including controlled tilt input. It does not move the physical device.

The bundled OpenGL ES-compatible Dear ImGui renderer backend is from the same
Dear ImGui 1.91.9 sources used elsewhere in the workspace; it uses Dear ImGui's
MIT license in `third_party/imgui`.
