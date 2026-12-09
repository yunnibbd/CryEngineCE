# WebLauncher

WebLauncher builds the native runtime, game module and CryGameUI for WebAssembly. CrySystem selects the WebGPU renderer at startup. The launcher advances the engine's standard graphics pipeline on the browser animation frame.

Web builds target 921,600 pixels for the 3D scene. Larger windows use the renderer's spatial upscaler, which supports up to 2× scaling on each axis. The browser canvas and pointer coordinates keep their display resolution. Set `r_WebMaxRenderPixels` in the project's console variables to change the budget, or set it to `0` for native resolution. Explicit `r_CustomResWidth` and `r_CustomResHeight` settings take precedence.

The Web build links `CryRenderWebGPU`. Its device and swap chain live in `XRenderD3D9/WebGPU/API`. Device objects, render passes and command lists live in `XRenderD3D9/DeviceManager/WebGPU` alongside the other backends. Both layers use Emdawnwebgpu's C++ API. The browser must support WebGPU, WebAssembly SIMD and JavaScript Promise Integration (JSPI).

`WebPackage` builds `WebLauncher` and `WebLauncherWasm32` from the same engine libraries. The compatibility launcher uses Emscripten's `-sMEMORY64=2` to keep the 64-bit C++ ABI and emit 32-bit memory and table indices. The package entry page tests the browser's Memory64 support and loads one JavaScript and Wasm pair. Both variants use the same asset worker and resource manifest.

WebGPU defaults to the engine's single G-buffer pass (`r_UseZPass=1`). It writes depth and material attributes together, so alpha-tested foliage and first-person meshes use the same depth samples for visibility and shading. Shadow maps and deferred lighting still run in their own passes.

## Build and package

Configure a Ninja build using `Tools/CMake/toolchain/web/Web-Emscripten.cmake`. The toolchain checks the active SDK and an installed `emsdk` beside the engine directory. `CRY_EMSCRIPTEN_ROOT` can also point to an installed emsdk root or its `upstream/emscripten` directory. On Windows, the toolchain looks for Ninja on `PATH` and in the Visual Studio CMake tools. The build has been exercised with Emscripten 5.0.7 and its emdawnwebgpu, SDL, SDL_mixer and FreeType ports.

From the engine root, select **Web Wasm64 (Emscripten)** in `cry_cmake.exe` or in the CMake GUI's **Preset** list. The command-line equivalent is `cmake --preset web-wasm64` followed by `cmake --build --preset web-wasm64`. The preset requires CMake 3.21 or newer and Ninja. It configures a Release build in `solutions_cmake/web_wasm64`. Set `PROJECT_CRYENGINE_GAMESDK` in that configuration to link GameSDK.

To build Web from a native Visual Studio solution, enable `OPTION_WEB_BUILD_TARGETS` in the Win64 configuration, then configure and generate again. Right-click **CryEngine → CryRenderWebGPU** or **Launcher → WebLauncher** and choose **Build**. The first builds the Web renderer archive. The second links the launcher and writes `GameLauncher.html`, `GameLauncher.js` and `GameLauncher.wasm` to the Web output directory (by default `bin/web_wasm64`). Both projects are excluded from the default Windows build.

The VS projects share the separate Web build directory selected by `CRY_WEB_BUILD_DIR`. An existing Web build supplies its own settings, including build type and game selection. An empty directory is initialized on the first project build using the engine Web preset and the native solution's initial GameSDK selection. For a standalone C++ game the initial configure uses that game's own source directory and the engine Web toolchain. Set `CRY_EMSCRIPTEN_ROOT` in the Windows cache if the SDK is outside the environment seen by Visual Studio.

For GameSDK, configure from the engine root with `PROJECT_CRYENGINE_GAMESDK=ON`. For a standalone C++ game, configure from the project's `Code` directory with `OPTION_ENGINE=ON` and `CRYENGINE_DIR` set to the engine root. Use the regular engine SDK configuration for the C++ dependencies.

| CMake setting | Value |
| --- | --- |
| `CRY_WEB_COOKED_RESOURCES` | Directory containing `config.pak`, the engine pak and cooked game assets |
| `CRY_WEB_PACKAGE_LAYOUT` | JSON file describing the startup group, dependencies and level packages. Standalone project builds use the project's `WebPackage.json` by default. |
| `CRY_WEB_STARTUP_BUDGET` | Maximum startup resource bytes, 64 MiB by default |
| `CRY_WEB_RESIDENT_BUDGET` | `auto` uses 1.5 GiB for GameSDK and 512 MiB for standalone projects. Enter a value in bytes to set a custom limit. |
| `CRY_WEB_COMPRESSION` | HTTP compression. Choose `none` (default), `gzip`, `brotli` (quality 6) or `brotli-11` (maximum) |
| `CRY_WEB_RESOURCE_PROFILE` | GameSDK uses `full`. An independent game defaults to `standalone`. The `-on-demand` and `-text` suffixes set the default font delivery for the selected resource profile. |
| `CRY_WEB_OPTIMIZE_SIZE` | Build Web Release objects and the launcher with `-Oz -flto`. Optional. Changing it recompiles the Web build. |
| `CRY_WEB_PHYSICS_THREAD` | Run physics on a dedicated browser worker. Defaults to ON. Changing it recompiles the Web build. |
| `CRY_WEB_AI`, `CRY_WEB_MOVIES` | Build AI and navigation or the Track View movie runtime. New standalone Web builds default to OFF. GameSDK builds default to ON. |
| `AUDIO_IMPL` | `SDL_MIXER` provides audio. Select `NONE` for a project that does not play audio. |
| `CRY_WEB_AUDIO_MP3` | Include MP3 decoding with Web SDL_mixer (default ON). Set OFF for projects that only play WAV and Ogg Vorbis. |
| `CRY_WEB_SHADER_MANIFEST` | JSON index of CryFX-generated HLSL variants for the WebGPU shaders |
| `CRY_WEB_SHADER_LIBRARY` | Optional prebuilt WebGPU shader cache pak or compiled shader library directory |
| `CRY_WEB_SHADER_CACHE_GEN` | Windows Profile `ShaderCacheGen.exe` path for a native engine built outside `bin/win_x64` |
| `CRY_WEB_DXC` and `CRY_WEB_TINT` | Paths to recent DXC and Tint executables if they are outside `PATH` |

Run `cmake --build <web-build-directory> --target WebPackage`. In Sandbox, choose **File → Package Web Build…** and select the Web CMake build directory. **HTTP compression**, **Project resources** and **Font resources** start with the selected build's settings. Your choices apply to this release. For a one-off command-line build, select `WebPackage-none`, `WebPackage-gzip`, `WebPackage-brotli` or `WebPackage-brotli-11`. They use the configured resource profile and publish to the build's `WebPackage` directory. Use **Export to Engine** to prepare level paks before packaging.

Use **Wasm variants** to select **Wasm64 and Wasm32** or **Wasm64 only**. Wasm64-only packages require browser support for WebAssembly Memory64. Compression, project resources and font delivery each have their own settings. For standalone Ninja Web builds, **Optimize for size** uses a separate Release build with `-Oz -flto` and publishes to `SizeOptimized/WebPackage`. The `WebPackage-Lite` command-line target provides the preset for Wasm64, WAV and Ogg Vorbis audio, project resources, on-demand font subsets and Brotli 11.

For a standalone C++ project with a `WebPackage.json` layout, prepare its cooked resources with `cryrun package`, then run `cryrun cmake-gui <project.cryproject>`. Select **Web Wasm64 (Emscripten)**, then click **Configure** and **Generate**. CryRun generates missing project CMake files and derives a project preset from the engine's `web-wasm64` preset when the project has no preset files. It supplies the engine path and uses `Builds/WebCooked` when that directory contains `config.pak`, or the default `<project name>_package` location. In Sandbox, select **File → Package Web Build…** and choose the project's `Builds/WebBuild` directory.

On Windows, install emsdk beside the engine or point the `EMSDK` environment variable at an existing installation. CryRun loads its environment into CMake GUI. The Web toolchain can also activate the installed SDK during configuration when launched from a fresh environment. The Blank layout mounts the paks produced by RC and maps the native game DLL to the `Blank` plug-in factory.

GameSDK publishes all assets in the cooked `Engine` and `gamesdk` directories. The Web layout selects the files to download for the menu and for each supported level. Additional cooked files stay in the published manifest, including the original level, audio, model and texture paks. Large additional paks with internally compressed entries keep their original encoding. Native binaries, logs and user profiles are outside the cooked asset directories.

Standalone packaging omits the GameSDK canvases and artwork in the engine pak and retains shared UI widgets, styles, materials and fonts. Layouts that predate `fontResources` continue to use the built-in simplified Chinese fallback and the original startup, on-demand and subset profiles.

Serve the contents of the resulting `WebPackage` directory together over HTTPS. The server needs to serve `.wasm` as `application/wasm` and `.js` as JavaScript. The asset worker downloads and verifies each chunk and inflates compressed chunks before mounting them. User data is stored in IndexedDB by deployment origin and directory.

Set the optional modules in the Web CMake build before packaging. The Sandbox Export to Engine workflow produces assets. The selected Web binary determines the supported modules, including modules called by C++ at runtime. New standalone Web builds also default `PLUGIN_DRS`, `PLUGIN_CRYUQS` and `PLUGIN_GAMEPLATFORM` to OFF. Enable the modules the project uses. For Schematyc UQS nodes, enable `PLUGIN_CRYUQS` and `OPTION_UQS_SCHEMATYC_SUPPORT`. Existing CMake caches retain the configured values.

List essential CMake targets in the layout's `requiredModules` array. Both the CMake publish target and the Sandbox menu verify the list against the selected WebLauncher build. Blank declares `CrySchematyc` for its C++ component registry and `CryDefaultEntities` for its player components. An audio project can require `CryAudioImplSDLMixer`.

### Hosting a compressed build

Gzip uses the Python standard library. When you select Brotli in Sandbox, the packager checks for the encoder and uses pip to install it if needed in the Python interpreter selected by CMake. For command-line Brotli builds, install the encoder in that interpreter (`python -m pip install Brotli`). Compression runs on the publishing machine. The browser uses its native HTTP decoder and can stream the WebAssembly module.

The launcher, Wasm, worker and manifest use content hashes in their URLs. Configure the HTTPS server to serve a matching `.gz` or `.br` file at each requested URL with `Content-Encoding: gzip` or `Content-Encoding: br` and the MIME type of the original file. Serve the plain file when it exists. The package stores a single representation per file and leaves small or poorly compressible chunks in their raw form.

Set `Cache-Control: public, max-age=31536000, immutable` on the hashed assets. Serve `index.html` and the stable `packages.json` URL with `Cache-Control: no-cache`. Upload the new hashed files before switching the entry page and keep the previous hashes available while open tabs still use that release. An asset-only update can reuse the identical launcher and Wasm. Publish to the same path to retain access to the existing saves.

The full resource profile also keeps up to 1.5 GiB of downloaded resource chunks in Cache Storage per deployment. The worker hands verified data to the engine and writes one chunk at a time in the background. Pending data can use up to 384 MiB of worker memory. During download bursts, the browser's HTTP cache can hold the remaining chunks until the writer catches up. Keep the immutable cache headers on resource URLs to enable this. Cache Storage recycles the oldest entries at its limit.

- **Apache 2.4** – Deploy the generated `.htaccess` with the package. Enable `mod_rewrite`, `mod_mime`, `mod_headers` and `AllowOverride FileInfo` for the release directory.
- **NGINX** – Enable `gzip_static on;` or `brotli_static on;` in the release location, using the matching static compression module. Include the normal JavaScript, JSON and WebAssembly MIME mappings.

To verify deployment, use Chrome Network to check the file requested with the `.wasm` extension. A compressed release returns HTTP 200, `Content-Type: application/wasm` and the selected encoding. Use **Disabled** on a host that can only serve literal files. This setting retains the original worker-based Deflate compression for resource chunks.

To read a project save opened through CryPak, pass `ICryPak::FOPEN_ONDISK` when opening the file under `%USER%`. This allows Release builds to read the restored save with pak-only asset access enabled.

## Resource layout

The layout uses resource paths relative to the cooked directory. Its `levels` keys identify cooked level directories. Each referenced group must include the corresponding `level.pak`, directly or through a dependency.

Within a group, `optionalAssets` includes each listed file when present. `pakDirectories` includes the runtime paks directly inside the listed cooked directories. Use `staticPluginNames` to map native plug-in paths to the factory names registered by their C++ code.

The GameSDK layout in `Code/GameSDK/Resources/WebPackage.json` includes Testlevel, Woodland, Particle Showcase and Airfield. It mounts the menu and HUD projection meshes at startup and fetches shared gameplay assets and the selected level on demand. The Web single-player menu opens Airfield for offline play. On the next configure, a Web build with the old 512 MiB default switches to `auto`.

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

### Size-oriented standalone publishing

Use the [standalone Web layout example](../Templates/cpp/Blank/WebPackage.json) as a starting point. In Sandbox choose **Project dependencies and enabled effects**. In CMake use `project` for full fonts at startup, `project-on-demand` for full fonts on first use, or `project-text` for project text subsets on first use. Individual declarations can override the default delivery.

Set `projectResources.enabledEffects` to the families the game can activate at runtime. The supported names are `rain`, `snow`, `screenFrost`, `breakableGlass`, `characters` (skin, hair and eyes), `vegetation` and `gpuParticles`. The publisher reads every declared level's exported resource list, project material and UI references, and referenced engine materials. It keeps their texture mip chains, explicit material shader families, common renderer passes, and unclassified engine resources. Omitted weather and breakable-glass stages are disabled in the published project configuration. Use `projectResources.keepEngineAssets` for assets constructed by name, for example `["engineassets/textures/rain/ripple/*.dds"]`.

`projectResources.disabledEffects` can opt out of `lightPatterns`, `screenDroplets`, `terrain` and `water`, which are included by default in older layouts. `lightPatterns` trims unused built-in projector and flare textures while keeping the area light defaults. `screenDroplets` disables the water droplet and blood distortion passes that share a distortion texture. `terrain` turns off terrain rendering. `water` turns off the ocean, water volumes, and underwater light passes. Enable the corresponding feature and republish for a level that uses it. Blank opts out of `lightPatterns` and `screenDroplets` and includes its terrain and sea.

Arrange shared scene meshes and materials in a project pak. Keep level-specific paks in the existing resource groups and list shared groups as dependencies, so each distinct asset is downloaded once. Export the level resource list from Sandbox to include project and engine textures referenced by materials and light projectors.

`projectResources.omitEngineTextures` accepts specific EngineAssets textures or patterns. The publisher keeps textures found in the project dependency scan, including those named in `keepEngineAssets`. `projectResources.engineTextureMaxDimension` can cap named default textures by keeping their existing smaller mips. The current cooker supports complete block-compressed DX10 DDS files and preserves their texture format and cubemap face order. Files with split or separate alpha data retain their existing layout. These settings apply to the published Web copy.

Set `projectResources.filmGrain` to `false` to disable film grain and omit its texture when no project asset references it. The Web renderer binds its existing 3D noise texture at zero grain strength. Layouts without this setting keep film grain enabled. Blank also omits the Resource Compiler's compiling and error textures in this resource profile.

### Font resources

List optional fallback faces in the layout's `fontResources` array. Paths are relative to the root of the cooked export. The publisher can extract a declared `engine/fonts/…` face from `engine/engine.pak`. Put other declared TTF or OTF files at their cooked paths before publishing.

```json
{
  "fontResources": [
    { "path": "engine/fonts/notosanssc-regular.ttf", "locales": ["zh-Hans", "zh-CN"], "delivery": "subset" },
    { "path": "assets/fonts/japanese.otf", "locales": ["ja"], "delivery": "on-demand" },
    { "path": "assets/fonts/arabic.ttf", "locales": ["ar"], "delivery": "startup" }
  ]
}
```

`delivery` accepts `startup`, `on-demand` and `subset`. Omit it to use the **Font resources** choice in Sandbox or the equivalent CMake profile. `locales` lists language tags. CryGameUI gives an explicit canvas font first priority, then prefers fallback fonts matching the current locale, with more specific tags taking precedence. It requests those faces when that locale is used and can request another face on a missing grapheme. The launcher verifies downloaded fonts and includes them in the resident resource budget.

Sandbox installs `fonttools` if needed in the packaging Python when the layout declares fonts or the legacy Project text subsets profile is selected. For command-line builds, install `fonttools` in that interpreter when using those features. Subsets include supported glyphs from project UI and localization and preserve OpenType shaping. Use `projectResources.fontCharacters` for additional text generated in C++. A declaration's `characters` can require glyphs in that specific font. Use a full font for arbitrary chat or player names.

The Blank layout lists `engine/engine.pak` in `projectResources.workerInflatedPaks` so Brotli can compress adjacent textures together. These archives use their uncompressed entry sizes in the browser's resident budget. The publisher checks both startup and per-group budgets before releasing the site.

With HTTP compression, the project resource profile also stores the CryFX entries in `Shaders.pak` and `webshaders.pak` so the HTTP encoder can compress across entries. The resource report next to the exported directory shows mounted and HTTP transfer bytes by pak, retained and omitted engine textures, and shader variant counts. Sandbox prints the report path after publishing. Texture sizes in the report are cooked entry sizes. The HTTP transfer total is measured for the archive as a whole.

If a C++ project still identifies its plug-in by a native DLL path, specify `staticPluginNames` in the layout. For the Blank template, use `{"bin/win_x64/Game.dll": "Blank"}`. The packager changes the copy of `game.cryproject` inside the Web package to point at the linked factory.

List archives in `workerInflatedPaks` to store their entries uncompressed in the browser. With HTTP compression enabled, the browser decodes the transport chunks as the worker fetches them. With HTTP compression disabled, the worker inflates Deflate chunks itself. Startup and resident budgets use the mounted sizes. The manifest records the transfer size as `startupTransferBytes`. CryPak handles entry decompression for archives outside the list.

### Hosting a physics worker build

New Web configurations enable `CRY_WEB_PHYSICS_THREAD` by default. Existing build directories use their cached setting. Set the option to ON and rebuild if an existing build has it set to OFF. The physics worker runs the solver while the browser runs input and rendering on its main thread.

Serve the published package over HTTPS or on a loopback address. Set `Cross-Origin-Opener-Policy: same-origin` and `Cross-Origin-Embedder-Policy: require-corp` on the package responses, including the JavaScript loaded by the worker. The generated Apache `.htaccess` sets both headers with `mod_headers`. On other servers, configure the same response headers for the package directory. The browser must report `crossOriginIsolated === true` when opening the entry page.

## Shader compilation

On Windows, `WebPackage` and Sandbox's **Package Web Build…** build the engine's default shader cache automatically when no shader library or manifest is supplied. Build the native Profile engine with `OPTION_SHADERCACHEGEN=ON` and make [DXC](https://github.com/microsoft/DirectXShaderCompiler/releases) and [Dawn Tint](https://github.com/google/dawn/releases) available to the Web CMake configuration. Existing native CMake directories may need `OPTION_SHADERCACHEGEN` enabled explicitly. A standalone Blank project uses the same engine shader sources and request list as GameSDK.

Extract the DXC Windows release into `Tools/WebShaderTools/DXC` so it contains `bin/x64/dxc.exe` and its DLLs. Place the extracted Dawn Windows Release directory at `Tools/WebShaderTools/Dawn` so `bin/tint.exe` is directly beneath it. DXC needs SPIR-V output and Tint needs SPIR-V input and WGSL output. CMake also searches `PATH` and the Vulkan SDK's `Bin` directory for DXC. Configure and generate the existing Web build again after installing or moving the tools to reuse the compiled objects.

`WebShaders` writes `Engine/Shaders/WebGPU/ShaderCache.pak` inside the Web CMake build directory. The target also runs independently of the launcher. CMake reuses the archive until the shader sources, request lists or compiler inputs change. On another build host, set `CRY_WEB_SHADER_LIBRARY` to the Windows build's generated cache or provide `CRY_WEB_SHADER_MANIFEST` and the matching HLSL export.

Run the host ShaderCacheGen against the game's shader request list with `r_ShaderTarget=WGSL` and `r_ShadersAllowCompilation=1`. The host expands the Web platform macros and writes each requested CryFX permutation under the project's `WebCG` directory. Use the full permutation suffix in each manifest key, including the light mask when nonzero. Each entry has a `name`, `source`, `stage` and `entry`. Optional `material` and `technique` names identify the original selection in diagnostics. `WebShaders` compiles those sources into WGSL and records their binding layouts.

Set the manifest's `cryfxTokenDirectory` to the ShaderCacheGen output directory containing the matching `.cfxb` and `.cfib` files. The shader cook extracts their platform-independent CryFX tokens into `Engine/webshaders.pak`. The startup package mounts these definitions so the renderer can resolve materials and techniques before it looks up their individual WGSL stages.

The publisher also puts the variant index, WGSL modules and shader interfaces in `Engine/webgpulibrary.pak`. All release profiles require both archives. The renderer creates each module on first use and shares it across variants with identical WGSL. Point `CRY_WEB_SHADER_LIBRARY` at a shader cache pak or at a compiled library's `shaders.json` directory. The publisher also looks for a cache or library under `Engine/Shaders/WebGPU` in the cooked resources.

To pack a custom export, pass `--cache-pak` and a destination to `web_shader_compile.py` with the normal shader cook arguments. Compiled cache members keep their effect and entry names in the `cgvshaders`, `cgpshaders` and `cgcshaders` stage directories under `shaders/cache/webgpu/`. The publisher reads the cache directly and verifies the content hashes of the selected shaders when generating the runtime paks.

For a project with a measured set of shader variants, set `projectResources.shaderVariants` to an object mapping a shader family to the exact keys to keep, such as `{"Illum": ["illum/common_sg_ps/(rt0)(md0)(mdv0)(gl0)(pss0)"]}`. In a profiling run, set `r_WebShaderUsage=1` in `game.cryproject` and collect the `Used WebGPU shader` lines from all advertised levels, quality settings and gameplay paths. Merge the keys for those runs and include any variants loaded by code paths they did not exercise. Omit a family from this object to keep its applicable cooked variants. Export checks keys against the cooked library. Test the reduced package across the same levels and settings.

With a custom manifest, `WebShaders` tracks the compiler binaries, variant options, HLSL and included files. Incremental cooks recompile affected variants and recreate missing modules. The startup archive contains the modules referenced by the current index.

The GameSDK shader audit records the outcome of each previously failing permutation, including the native passes that take its place where applicable. [GameSDK WebGPU shader audit](WebGPUShaderAudit.md)

To reproduce the GameSDK and Blank release library, use the [Web shader request list](../Code/GameSDK/Resources/WebShaderList.txt) as the export project's `user/shaders/shaderlist.txt` before running ShaderCacheGen. To extend it for another level, append the `<2>...` requests reported by the Web renderer to the project's list and repeat the export and cook.
