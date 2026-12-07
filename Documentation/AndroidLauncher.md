# Android Launcher

The Android CMake build links the game and engine into `libAndroidLauncher.so`.
The `AndroidPackage` target uses Gradle to build a debug APK containing the
native launcher, SDL libraries, cooked project assets and the Vulkan shader cache.

## Build a C++ Blank project

Use a Blank project with its generated `Code/CMakeLists.txt` and exported
`example/level.pak`. The build uses JDK 17, SDK Platform 35, Android NDK
and Ninja. Set `ANDROID_HOME` and `ANDROID_NDK_HOME` to your installed tools.
On Windows, build the Profile versions of `ShaderCacheGen`, `CrySystem` and
`CryRenderVulkan` in the engine's `bin/win_x64` directory. The package target
uses the engine's Vulkan cache as a base, cooks the mobile variants with DXC,
and exports environment-probe TIFFs to the Android HDR format with RC.

```powershell
$engine = 'D:/codes/cpp/CryEngineCE'
$project = 'D:/projects/Blank'
$build = "$project/Builds/Android"
cmake -S "$project/Code" -B $build -G Ninja `
  "-DCRYENGINE_DIR=$engine" "-DCMAKE_TOOLCHAIN_FILE=$engine/Tools/CMake/toolchain/android/Android-NDK.cmake" `
  -DOPTION_ENGINE=ON -DCMAKE_BUILD_TYPE=Profile -DAUDIO_IMPL=NONE
cmake --build $build --target AndroidPackage
```

The APK is written to `Builds/Android/AndroidPackage/AndroidLauncher-debug.apk`.
The default ABI is `arm64-v8a`. To select a different NDK for this build, pass
`-DCRY_ANDROID_NDK=<ndk-directory>`. A project with a different static game
plug-in factory name can set `CRY_ANDROID_GAME_PLUGIN` to that factory name.
GameSDK packages include the engine's Android GameSDK shader list. Add extra
Vulkan requests in `Shaders/AndroidVulkanShaderList.txt` inside the project.
To package with an existing Android Vulkan cache, set `CRY_ANDROID_SHADER_CACHE`
to its `ShaderCache.pak`.

## Install on MuMu

Use the ADB port shown by the running MuMu instance. On an instance with
port 16384, run the following commands and then open **Blank**.

```powershell
adb connect 127.0.0.1:16384
adb -s 127.0.0.1:16384 install -r "$build/AndroidPackage/AndroidLauncher-debug.apk"
adb -s 127.0.0.1:16384 logcat -s Cry SDL AndroidRuntime
```

The first launch extracts its project archive to the app's private files.
Subsequent launches reuse the extracted assets until the archive changes.
