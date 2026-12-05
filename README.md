# CRYENGINE
This repository houses the source code for CRYENGINE.
Instructions on getting started with Git can be found [here](https://docs.cryengine.com/display/CEPROG/Getting+Started+with+git), along with details on working with projects created via the CRYENGINE Launcher and Git source code.
   
   
## Building
CRYENGINE uses CMake. Maintain each module's source files and platform conditions in its `CMakeLists.txt`.
For Windows, install Visual Studio with

* Desktop Development with C++ Package
* Optional Windows SDK 10.0.20348.0
* [FBX SDK (2016.1)](https://images.autodesk.com/adsk/files/fbx20161_fbxsdk_vs2015_win0.exe) (Required by Sandbox)
   
   
Steps:
1. Install CMake and add it to PATH. Run `cry_cmake.exe` at the repository root. The SDK setup downloads and extracts the native dependencies. For offline setup, put `CRYENGINE_v5.7.0_SDKs.zip` at the repository root before running CMake.
2. _If you want to build the Sandbox Editor:_
    1. Download and Install the FBX SDK to the default location `C:\Program Files\Autodesk\FBX\FBX SDK\2016.1`.
    2. Copy `C:\Program Files\Autodesk\FBX\FBX SDK\2016.1` to `Code/SDKs` and rename it to `FbxSdk`.
    3. You may uninstall the FBX SDK from the default location in step 2.
3. Select the options in the CMake GUI dialog and click `Configure`. (Some options may require proprietary SDKs that we cannot provide and which you must license).
4. Verify the options and then click `Generate`.
5. If you would like to associate this Engine with the project\'s [right-click context menu](https://docs.cryengine.com/display/CEMANUAL/Project+Tools) in Windows File Explorer:
    1. Run the file `Tools/CryVersionSelector/install.bat`.
6. If you would like to register this Engine to appear in the "Switch Engine version" [project context menu options](https://docs.cryengine.com/display/CEMANUAL/Project+Tools):
    1. Open the `cryengine.cryengine` file in the repository folder root with a plain text file editor (eg, Notepad).
    2. Modify the line `"id": "engine-5.7",` to something unique. For example: `"id": "engine-5.7-git1",`.
    3. Modify the line `"name": "CRYENGINE 5.7",` to something memorable. For example: `"name": "CRYENGINE 5.7 - GitHub No.1",`
    
The VS 2026 preset writes its solution to `solutions_cmake/win64_vs2026`. The VS 2022 preset uses `solutions_cmake/win64`.

For a browser build, select **Web Wasm64 (Emscripten)** in the generator or CMake GUI. A Win64 solution can also expose the two Web projects by enabling `OPTION_WEB_BUILD_TARGETS`. [Web build and package settings](Documentation/WebLauncher.md#build-and-package)

WebGPU and Metal generate shader caches from the shared sources in `Engine/Shaders/HWScripts/CryFX`. Web packaging on Windows builds the cache when the project uses the engine's shader lists. [Web shader compilation](Documentation/WebLauncher.md#shader-compilation)

For a macOS package, build `MetalShaderCache` on a Windows host with the Profile engine. Set `SPIRV_CROSS_DIR` to a recent [Khronos SPIRV-Cross source tree](https://github.com/KhronosGroup/SPIRV-Cross/releases). Set `CRY_METAL_DXC` if [DXC](https://github.com/microsoft/DirectXShaderCompiler/releases) is outside `PATH`.

```powershell
cmake --preset win64-vs2026 -DOPTION_SHADERCACHEGEN=ON -DOPTION_METAL_SHADER_CACHE=ON "-DSPIRV_CROSS_DIR=C:/Tools/SPIRV-Cross"
cmake --build solutions_cmake/win64_vs2026 --config Profile --target MetalShaderCache --parallel
cmake --install solutions_cmake/win64_vs2026 --config Profile --component MetalShaderCache --prefix D:/Builds/GameSDK-macOS
```

The install step puts `ShaderCache.pak` under `Engine/Shaders/Metal` in the macOS package. The renderer mounts that archive at startup and loads Metal source and reflection data from the shader stage directories inside it.

### Command-line builds

Run these commands from the repository root after installing the platform SDK dependencies. The default build includes the engine modules and plug-ins used by the Launcher. Enable `PROJECT_CRYENGINE_GAMESDK` to build the sample game module too. Running GameSDK requires the matching game assets and project descriptor.

This Windows build uses Visual Studio 2022 x64 and includes Sandbox.

```powershell
cmake -S . -B solutions_cmake/win64 -G "Visual Studio 17 2022" -A x64 -DPROJECT_CRYENGINE_GAMESDK=ON -DOPTION_SANDBOX=ON
cmake --build solutions_cmake/win64 --config Profile --parallel
```

The Ubuntu x86-64 build uses Ninja, Clang and the Linux SDK dependencies.

```sh
cmake -S . -B solutions_cmake/linux64 -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/Tools/CMake/toolchain/linux/Linux_Clang.cmake" \
  -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
  -DPROJECT_CRYENGINE_GAMESDK=ON -DOPTION_SANDBOX=OFF
cmake --build solutions_cmake/linux64 --parallel
```

The Launcher targets are `WindowsLauncher` and `LinuxLauncher`. Both produce `GameLauncher`. The game module is `CryGameSDK`. Build the Windows editor with the `Profile` configuration. When building for an older Ubuntu release using a sysroot, set `CRY_SDL2_LINUX_RUNTIME` to the SDL2 shared library from that sysroot.
   
## Branches
- The `Release` branch provides stable snapshots of the Engine. Most of the commits to this branch are [tagged](https://github.com/CRYTEK/CRYENGINE/releases).
- The `Stabilisation` branch is used for fixing bugs in the run-up to release. This branch is created by branching from `main` or the previous release, depending on if it's a major (feature) or minor (stability) release respectively.
- A `Release_Candidate` branch may be created for a few days before a release, if we need to make critical fixes before the actual release.
Development takes place primarily in the `Main` branch. This branch is not currently available for the general public.
   
   
## Pull Requests
Pull requests are currently on hold, while we fix all the workflow issues the current process had. For more details, see this [announcement post](https://www.cryengine.com/news/cryengine-on-github-live-updates-to-main-will-go-on-hiatus). We apologize for the inconvenience.
   
   
## Licenses
The source code in this repository is governed by the CRYENGINE license agreement, which is contained in [LICENSE.md](LICENSE.md), adjacent to this README.md file. See also the FAQ [here](FAQ.md).
```diff
+ Please note that as of March 20th 2018, the new CRYENGINE business model is in effect.
+ That means 5% royalties apply to projects developed and published on CRYENGINE 5.0 and beyond.
+ Check our new FAQ.md for all facts and exemptions.
```
CRYENGINE uses certain third-party software/code which is governed by respective third-party licenses. You may find such third-party licenses in the distribution under `/Tools/thirdparty_licenses`, in addition, you may find a list of all third-party software/code, the licenses and further information with regard to the usage of third-party software/code in CRYENGINE in the [online Documentation](https://docs.cryengine.com/display/RN/Third+Party+SDKs+in+5.7) and/or in the online [FAQ.](FAQ.md) Please carefully review the information from the online documentation and the online FAQ.
