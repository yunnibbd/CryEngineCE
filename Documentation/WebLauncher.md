# WebLauncher

WebLauncher builds the native runtime, game module and CryGameUI into a Wasm64 executable. CrySystem selects the WebGPU renderer at startup. The launcher advances the engine's standard graphics pipeline on the browser animation frame.

The Web build links `CryRenderWebGPU`. Its device and swap chain live in `XRenderD3D9/WebGPU/API`. Device objects, render passes and command lists live in `XRenderD3D9/DeviceManager/WebGPU` alongside the other backends. Both layers use Emdawnwebgpu's C++ API. The browser must support WebGPU, Wasm64 and WebAssembly JavaScript Promise Integration (JSPI).

WebGPU defaults to the engine's single G-buffer pass (`r_UseZPass=1`). It writes depth and material attributes together, so alpha-tested foliage and first-person meshes use the same depth samples for visibility and shading. Shadow maps and deferred lighting still run in their own passes.

## Build and package

Configure a Ninja build using `Tools/CMake/toolchain/web/Web-Emscripten.cmake`. Set `CRY_EMSCRIPTEN_ROOT` to the installed Emscripten compiler directory, or activate `emsdk` before configuring. The build has been exercised with Emscripten 5.0.7 and its emdawnwebgpu, SDL, SDL_mixer and FreeType ports.

For GameSDK, configure from the engine root with `PROJECT_CRYENGINE_GAMESDK=ON`. For a standalone C++ game, configure from the project's `Code` directory with `OPTION_ENGINE=ON` and `CRYENGINE_DIR` set to the engine root. Use the regular engine SDK configuration for the C++ dependencies.

| CMake setting | Value |
| --- | --- |
| `CRY_WEB_COOKED_RESOURCES` | Directory containing `config.pak`, the engine pak and cooked game assets |
| `CRY_WEB_PACKAGE_LAYOUT` | JSON file describing the startup group, dependencies and level packages |
| `CRY_WEB_STARTUP_BUDGET` | Maximum startup resource bytes, 64 MiB by default |
| `CRY_WEB_RESIDENT_BUDGET` | Maximum loaded resource bytes, 512 MiB by default |
| `CRY_WEB_SHADER_MANIFEST` | JSON index of CryFX-generated HLSL variants for the WebGPU shaders |
| `CRY_WEB_DXC` and `CRY_WEB_TINT` | Paths to the host executables if they are outside `PATH` |

Run `cmake --build <web-build-directory> --target WebPackage`. In Sandbox, **File → Package Web Build…** runs the same target for a selected CMake build directory. Use **Export to Engine** to prepare level paks before packaging.

Serve the contents of the resulting `WebPackage` directory together over HTTPS. The server needs to serve `.wasm` as `application/wasm` and the two JavaScript files as JavaScript. The asset worker downloads and verifies each chunk and inflates compressed chunks before mounting them. User data is stored in IndexedDB by deployment origin and directory.

To read a project save opened through CryPak, pass `ICryPak::FOPEN_ONDISK` when opening the file under `%USER%`. This allows Release builds to read the restored save with pak-only asset access enabled.

## Resource layout

The layout uses resource paths relative to the cooked directory. Its `levels` keys identify cooked level directories. Each referenced group must include the corresponding `level.pak`, directly or through a dependency.

The GameSDK layout in `Code/GameSDK/Resources/WebPackage.json` includes Testlevel, Woodland and Particle Showcase. It mounts the menu and HUD projection meshes at startup and fetches shared gameplay assets and the selected level on demand. Set `CRY_WEB_RESIDENT_BUDGET` to 1610612736 bytes for this layout.

```json
{
  "version": 1,
  "startup": "menu",
  "groups": {
    "menu": { "assets": ["config.pak", "engine/engine.pak", "assets/data.pak"] },
    "example": {
      "dependencies": ["menu"],
      "assets": ["assets/levels/example/level.pak", "assets/levels/example/terraintexture.pak"]
    }
  },
  "levels": { "assets/levels/example": "example" }
}
```

A `pakSubsets` entry selects members of a cooked archive with `members` glob patterns. Set `levelResourceList` to the path of a packaged level pak to also select resources from its exported `resourcelist.txt`, including streamed DDS mips and alpha planes. Use explicit patterns for resources loaded dynamically by game code.

If a C++ project still identifies its plug-in by a native DLL path, specify `staticPluginNames` in the layout. For the Blank template, use `{"bin/win_x64/Game.dll": "Blank"}`. The packager changes the copy of `game.cryproject` inside the Web package to point at the linked factory.

List archives in `workerInflatedPaks` to store their entries uncompressed in the browser. The worker inflates their transport chunks before CryPak opens the archives. Startup and resident budgets use the mounted sizes. The manifest records the transfer size as `startupTransferBytes`. CryPak handles entry decompression for archives outside the list.

## Shader compilation

Run the host ShaderCacheGen against the game's shader request list with `r_ShaderTarget=WGSL` and `r_ShadersAllowCompilation=1`. The host expands the Web platform macros and writes each requested CryFX permutation under the project's `WebCG` directory. Use the full permutation suffix in each manifest key, including the light mask when nonzero. Each entry has a `name`, `source`, `stage` and `entry`. Optional `material` and `technique` names identify the original selection in diagnostics. `WebShaders` compiles those sources into WGSL and records their binding layouts.

Set the manifest's `cryfxTokenDirectory` to the ShaderCacheGen output directory containing the matching `.cfxb` and `.cfib` files. The shader cook extracts their platform-independent CryFX tokens into `Engine/webshaders.pak`. The startup package mounts these definitions so the renderer can resolve materials and techniques before it looks up their individual WGSL stages.

The GameSDK shader audit records the outcome of each previously failing permutation, including the native passes that take its place where applicable. [GameSDK WebGPU shader audit](WebGPUShaderAudit.md)

To reproduce the GameSDK and Blank release library, use the [Web shader request list](../Code/GameSDK/Resources/WebShaderList.txt) as the export project's `user/shaders/shaderlist.txt` before running ShaderCacheGen. To extend it for another level, append the `<2>...` requests reported by the Web renderer to the project's list and repeat the export and cook.
