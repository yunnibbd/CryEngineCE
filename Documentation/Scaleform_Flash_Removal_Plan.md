# CryEngine Scaleform / Flash 完全移除方案

## 1. 文档目的

本文档定义在 `remove_scaleform` 分支上，从 CryEngine 引擎源码、公共 ABI、运行时、编辑器、构建系统、工具链、引擎模板、引擎资源规则和发布产物中完全移除 Autodesk Scaleform、GFx 与 Adobe Flash 技术栈的实施方案。

以下历史记录中的 Waf 路径对应迁移前的源码。当前构建入口和平台命令见仓库根目录的 [README](../README.md#command-line-builds)。

本方案以现有 `CryFairyGUI + IUIRenderer/UI2D` 为主要替代方向，但不把“FairyGUI 示例能够显示”误认为引擎替代能力已经完整。最终状态必须满足：不安装 Scaleform SDK、不保留 Flash 兼容层、不加载旧 DLL、不识别 SWF/GFx 资产，同时由 Engine 自有验证工程证明编辑器、菜单、HUD、Dialog、世界空间 UI 和视频等引擎级能力可用；这不代表本次要恢复 GameSDK 的具体业务页面。

本文档既是实施计划，也是 `remove_scaleform` 分支的执行状态记录。删除工作按阶段推进；在消费者迁移和替代能力通过验证前，不提前删除其公共 ABI 或 Renderer provider。

本次范围严格限定为 CryEngine 本体。`Code/GameSDK`、GameSDK 资产、外部游戏项目、项目 PAK 和业务 UI 页面不进行 FairyGUI 迁移或资源转换。GameSDK 仅作为已知下游消费者记录兼容性影响；删除引擎 ABI 后，应从引擎默认构建/验收矩阵中隔离，后续若需要继续使用，再由独立迁移任务处理。

### 当前执行状态（2026-08-02）

| 阶段 | 状态 | 已完成内容 |
|---|---|---|
| 0 | 完成 | 新增旧依赖 ratchet；建立 1697 个 fingerprint / 7104 次命中基线；修复迁移期 `OPTION_SCALEFORM=OFF` 假关闭；最终将门禁切换为零容忍。 |
| 1 | 完成 | 稳定插件服务入口、类型化业务事件桥、`IUIRenderSurface`、RTT/材质纹理标识、坐标映射、设备重建、UI2D 多 route、输入/IME/Localization、Shipping 资源注册与热重载、原生 WebM/CEVPlayer 路径均已实现；202 项 Runtime/Format/Renderer 协议测试通过。 |
| 2 | 完成 | GameSDK 源码/资产零修改；默认 `ALL_BUILD` 隔离；显式构建在 configure 阶段诊断；影响报告由脚本固化为 `Documentation/GameSDK_Legacy_UI_Impact.md`。 |
| 3 | 完成 | Sandbox、FlowGraph、Schematyc、Lua、Managed 与 CEVPlayer 的旧消费者已删除或改走中立/FairyGUI 路径，模板不再声明旧插件。 |
| 4 | 完成 | `CryAction/FlashUI` 高层框架、UIAction 生命周期和旧事件 ABI 已删除。 |
| 5 | 完成 | Renderer Flash 命令、playback、动态纹理、Shader、公共 vtable 和三个后端接线已删除；D3D11、D3D12、Vulkan 均通过构建。 |
| 6 | 完成 | CrySystem helper 生命周期、全局环境字段、Null helper、公共头、`CryScaleform` 与 `CrySystem/Scaleform` 已删除。 |
| 7 | 完成 | Scaleform CMake/Waf 选项、SDK/Android 接线、工具、Shader、模板声明、资产规则和旧 `bin` 产物已删除。 |
| 8 | 本机代码验收完成 | 严格扫描、全新生成项目扫描、Windows 构建矩阵、202 项测试和关键二进制 import 扫描通过；真实 GPU 截图、独立干净 worktree 的 Shipping PAK 与人工编辑器 smoke 仍需在目标验证环境执行，不能用本机构建伪造。 |

## 2. 最终目标与范围

### 2.1 “完全移除”的定义

完成时必须同时满足以下条件：

1. 构建系统中不存在 `OPTION_SCALEFORM`、`OPTION_SCALEFORM3`、`OPTION_SCALEFORM4`、`INCLUDE_SCALEFORM_SDK`、`CRY_FEATURE_SCALEFORM_HELPER`、`RENDERER_SUPPORT_SCALEFORM` 等开关或宏。
2. 不再生成、链接或加载 `CryScaleform*`、`CryScaleformHelper`、`CryScaleformSchematyc`、GFx/AS/IME/Video 等 Scaleform 目标或库。
3. 公共接口中不存在 `IFlashPlayer`、`IFlashUI`、`IScaleformHelper`、`IScaleform`、`SFlashVarValue`、旧 `IUIAction` 等依赖 Flash 语义的 ABI。
4. `SSystemGlobalEnvironment` 不再暴露 `pFlashUI`、`pUIFramework`、`pScaleformHelper`。
5. CryAction、CryFlowGraph、Schematyc、Sandbox、CEVPlayer 和 Managed 绑定等引擎内消费者不再调用旧接口。
6. Renderer 不再包含 Flash render command、Scaleform playback、`CFlashTextureSource`、`DTS_I_FLASHPLAYER`、Scaleform Shader 或专用渲染后端。
7. 引擎源码、引擎模板、工具和引擎打包规则中不再包含 Scaleform/GFx/Flash 资产及制作链。
8. 干净构建目录和干净 `bin` 中不存在旧目标、宏、DLL、PDB、LIB 或导入依赖。
9. 旧项目遇到 Flash 资产、节点或配置时必须由迁移工具明确报告，不能静默黑屏、静默丢节点或继续加载残留 DLL。

### 2.2 不属于删除对象的同名概念

不能对 `flash` 或 `gfx` 做无边界全文删除。以下内容不是本任务中的 Adobe Flash/Scaleform：

- `MuzzleFlash`、flashlight、flashbang 等游戏效果。
- 通用 graphics、`gfx` 变量名或普通图片目录。
- CRI Middleware 的 `.usm` 视频格式本身。当前仓库的 CEVPlayer 固定支持 `.webm`，不能直接接管 USM；现有 USM IntroMovie 则由 `usm_player_intro.gfx` 和 Scaleform Video 驱动。移除前必须三选一：把 USM 转码为 WebM、接入具有合法授权的原生 USM 解码器，或删除对应 IntroMovie 功能。不能因为删除 Flash 而盲目保留或删除所有 `.usm`。
- zlib、expat、png、jpeg、freetype、curl、lz4 等共享第三方库。只删除 Scaleform 专用接线或 SDK 内副本，不能删除其他模块仍使用的库。

### 2.3 非目标

- 不实现 ActionScript 虚拟机或 SWF/GFx 兼容播放器。
- 不让 FairyGUI 永久实现旧 `IFlashUI` 接口。
- 不保证旧二进制插件 ABI 兼容；本次变更属于明确的 ABI 断裂，所有 Engine/Editor/Game 插件必须统一重编。
- 不在最终代码中保留 `CNullScaleformHelper` 或“什么也不做”的 Flash stub。
- 不把 FairyGUI Editor 集成进 Sandbox；资源仍可由外部 FairyGUI Editor 制作。
- 不迁移 `Code/GameSDK` 中的 UI 业务代码，也不修改 GameSDK 的 `.gfx/.swf/.fla`、UIAction、材质、关卡或 PAK 资产。
- 不把外部项目清理作为引擎完成条件；引擎只提供下游影响清单、明确的编译诊断和迁移说明。
- 不通过保留 `IFlash*` stub 让未迁移的 GameSDK 假装兼容。GameSDK 必须从本次引擎默认构建矩阵中隔离，或在后续独立任务中迁移。

## 3. 2026-08-01 基线审计

### 3.1 当前结论

Scaleform/Flash 不是一个可直接删除的插件，而是以下完整依赖链：

```text
下游消费者：GameSDK / 外部项目（本次不迁移）
                         ↓
引擎消费者：Sandbox / FlowGraph / Schematyc / CEVPlayer
                         ↓
          IFlashUI / IUIElement / UIAction
                    ↓
              CryAction/FlashUI
                    ↓
      IScaleformHelper / IFlashPlayer
                    ↓
 Renderer Flash 命令 / 动态纹理 / Scaleform Shader
                    ↓
        Scaleform 3 / Scaleform 4 SDK 后端

CryFairyGUI → IFairyGuiSystem → IUIRenderer/UI2D
             （当前与旧链路平行，尚无产品级替换）
```

必须按“先迁移消费者、再删除提供者”的顺序实施。反过来先删 SDK、播放器或 Renderer，只会把错误变成黑屏、悬空对象、FlowGraph 丢节点或运行时崩溃。

### 3.2 代码与工具规模

当前仓库审计结果：

| 区域 | 已跟踪文件 | 约占用 | 说明 |
|---|---:|---:|---|
| `Code/CryEngine/CryScaleform` | 40 | 0.42 MiB | Scaleform 3/4 选择器、后端和接口目标 |
| `Code/CryEngine/CrySystem/Scaleform` | 30 | 0.36 MiB | 旧 helper、loader、allocator、IME、video 等 |
| `Code/CryEngine/CryAction/FlashUI` | 27 | 0.44 MiB | UIElement、UIAction、事件系统与 FlowGraph 节点 |
| `Code/CryPlugins/CryScaleformSchematyc` | 31 | 0.09 MiB | Schematyc UI 节点插件 |
| `Tools/Scaleform` | 345 | 54.80 MiB | CLIK、Extensions、AMP 和 Flash 源资源 |
| `Tools/GFxExport` | 14 | 27.33 MiB | GFx 导出工具 |

按技术标识扫描，`Scaleform` 命中 392 个文件、`FlashUI` 命中 92 个文件、`GFx` 命中 303 个文件。数字用于显示影响面，不可直接作为删除列表，因为命中可能包含文档、测试和非产品名称。

仓库已跟踪的遗留制作/运行资产共 177 个，且目前全部位于 `Tools/Scaleform`：

| 扩展名 | 数量 |
|---|---:|
| `.as` | 80 |
| `.fla` | 56 |
| `.swf` | 34 |
| `.jsfl` | 6 |
| `.gfx` | 1 |

引擎仓库没有已跟踪的产品 `.fui` 文件，只有测试夹具编码。GameSDK 和外部项目资源不属于本次迁移范围；它们可在独立项目迁移时使用同一检查器扫描，但其结果不阻断引擎本体完成。

本机还发现两类 Git 不会自动清掉的残留：

- 被忽略的 `Tools/Scaleform4`，约 119 MiB。
- `bin` 中旧 `CryScaleform*`、helper、插件 DLL/PDB，约 110 MiB。

最终验收必须使用全新输出目录，并提供一次性本地清理说明，避免旧 DLL 制造假阳性。

### 3.3 当前“Scaleform OFF”是假关闭

这是本次移除的首要构建风险：

- `Tools/CMake/BuildEngine.cmake` 在 SDK 不存在时使用了 `set(OPTION_SCALEFORM3 OPTION_SCALEFORM)` 和 `set(OPTION_SCALEFORM4 OPTION_SCALEFORM)`，写入的是字面字符串，不是 `${OPTION_SCALEFORM}` 的布尔值。
- 即使 CI 传入 `-DOPTION_SCALEFORM=OFF`，现有 strict 生成项目仍包含 `CRY_FEATURE_SCALEFORM_HELPER`。
- `Code/CryEngine/RenderDll/StdAfx.h` 仍无条件定义 `RENDERER_SUPPORT_SCALEFORM 1`。
- CryAction 的 `FlashUI/` 和 Renderer 的 Scaleform source group 是无条件编译的。

所以现有“Scaleform OFF 构建通过”只能证明未链接缺失的专有 SDK，不能证明 Flash API、helper、渲染桥或消费者已移除。后续门禁必须扫描生成项目和二进制产物，不能只检查 CMake 变量。

### 3.4 主要依赖点

#### CrySystem 与公共环境

- `Code/CryEngine/CryCommon/CrySystem/ISystem.h` 暴露 `pFlashUI`、`pUIFramework`、`pScaleformHelper`。
- `Code/CryEngine/CrySystem/SystemInit.cpp` 加载 Scaleform 4 selector、回退 Scaleform 3，并在失败时安装 `CNullScaleformHelper`。
- `Code/CryEngine/CrySystem/System.cpp` 负责 helper 销毁、FlashUI 关闭和后端 DLL 卸载。
- `DllMain.cpp`、`LocalizedStringManager.cpp`、`PerfHUD.cpp`、`Statoscope.cpp`、`SystemWin32.cpp`、`SystemRender.cpp` 仍访问 Scaleform helper。

#### CryAction 与旧 UI 框架

- `Code/CryEngine/CryAction/CMakeLists.txt` 无条件编入整个 `FlashUI/`。
- `CryAction.cpp` 负责 `pFlashUI` 创建、初始化、更新、FlowGraph 更新、重载和关闭。
- `IFlashUI.h` 混合了播放器语义与看似通用的 `SUIArguments`、事件总线、UIAction、虚拟键盘等能力，不能直接删头文件后再逐个修编译错误。
- CryAction 注释明确表明 FlowSystem 持有 UI FlowNode；关闭顺序必须先释放 FlowGraph，再关闭 UI 服务。

#### Renderer 与动态材质

- `IRenderer.h` 公开 `FlashRender*`、`SF_Create*`、`SF_Playback*` 和 load-time playback 方法。
- `ITexture.h` 公开 `DTS_I_FLASHPLAYER`。
- `RenderThread`、`D3DRenderThread`、VR quad-layer、共享 RenderTarget 和 playback 路径均有专用命令。
- `Texture.h/.cpp` 的 `CFlashTextureSource` 将 `.ui/.layout/.gfx/.swf/.usm` 或特定无路径名称识别为 Flash 动态纹理。
- `ShaderTemplate.cpp`、`RenderView.cpp`、HUD3D 和世界空间面板依赖该链路。
- `IRenderer` vtable 变化会破坏旧二进制 helper/插件 ABI，因此删除阶段必须统一重编全部模块。

#### 直接消费者

- `Code/CryEngine/CryFlowGraph/FlowSystem/Nodes/FlowFlashInvokeNode.cpp`
- `Code/CryEngine/CryEntitySystem/ScriptBind_Entity.cpp` 中的 Flash Lua 绑定
- `Code/CryEngine/CryAction/MaterialEffects/MaterialHUDFXNodes.cpp`
- `Code/CryPlugins/CryScaleformSchematyc`
- `Code/CryPlugins/CEVPlayer/Module/FlowNodes/FlowNodes.cpp` 中的 Flash video node；不能误删整个视频插件
- Managed SWIG：`CryAction.i`、`CryCommon.i`、`CryRender.i`
- Sandbox 的 `HyperGraph` UIAction 支持和 `UI/UIManager.*`
- `Code/GameSDK` 是已知下游消费者，至少 23 个 cpp/h 直接依赖旧接口，包括 UIInput、UISettings、Dialogs、Lobby、EntityTag、HUD3D 和视频节点；本次只记录影响并隔离其构建，不迁移对应源码或资产
- 24 个模板或示例 `.cryproject` 仍声明 `CryScaleformSchematyc`

#### 构建、工具与打包

- `Tools/CMake/Build.cmake`、`BuildEngine.cmake`、`BuildLaunchers.cmake`
- `Code/CryEngine/CryScaleform/**/CMakeLists.txt`
- `Code/CryEngine/CrySystem/Scaleform/CMakeLists.txt` 与 `wscript`
- `Code/Tools/waf-1.7.13/crywaflib/module_extensions/module_extension_scaleform.py`
- `_WAF_/specs/scaleformhelper.json` 及 GameSDK/Tools specs
- `Tools/CMake/waf2cmake/waf2cmake.py` 的 Scaleform 特例
- `Tools/CryVersionSelector/rc_jobs/engine_assets.xml` 和 `game_assets.xml` 的 `.gfx` CopyOnly、IntroMovies 与扩展名白名单
- `Engine/Shaders/Scaleform4.ext`、`Scaleform3.cfx`、`Scaleform4.cfx` 及模板 Shader 缓存

## 4. 目标架构

### 4.1 原则

1. 产品 UI 使用 `CryFairyGUI`，渲染只通过通用 `IUIRenderer/UI2D` 协议。
2. 业务事件不得依赖 FairyGUI 对象指针，也不得复制旧 Flash 动态调用模型。
3. 屏幕 UI、世界空间 UI、视频和加载画面是不同能力，分别迁移，不能继续由一个 Flash 播放器隐式承载。
4. Runtime 生命周期明确为：停止输入与异步任务 → 移除页面/监听器/Tween → 提交空帧并 drain RenderThread → 释放 UI 资源 → 卸载插件。
5. 所有跨 DLL 对象继续使用 generation handle 或稳定接口，不跨模块传递 Runtime 内部 STL 所有权。

### 4.2 建议的最终边界

```text
Game / Sandbox / FlowGraph / Schematyc
              │
              ├── IGameUIEventBus（类型化业务事件，可选公共服务）
              ├── IFairyGuiSystem（包、对象、控制器、列表、事件）
              ├── IUIRenderSurface（RTT/材质/世界空间 UI）
              └── IVideoPlayer（CEVPlayer 或独立视频服务）
                         ↓
                 IUIRenderer / UI2D
                         ↓
            D3D11 / D3D12 / Vulkan Renderer
```

`IGameUIEventBus` 只有在多个游戏模块、FlowGraph 或脚本确实需要引擎中立事件时才建立。它应使用显式事件 ID 和类型化 payload；不能暴露 `SFlashVarValue`、任意 ActionScript 路径或字符串方法调用。

`IUIRenderSurface` 用于替代 `CFlashTextureSource` 的产品能力，至少需要：创建/销毁 surface、绑定 FairyGUI subtree、尺寸/DPI/颜色空间、dirty update、材质纹理句柄、输入坐标映射和设备重建。完成该能力前不能删除动态材质链。

### 4.3 旧能力映射

| 旧能力 | 最终替代 | 迁移策略 |
|---|---|---|
| `IFlashPlayer` / MovieClip 路径调用 | `IFairyGuiSystem` + 对象 handle | 将页面操作改为生成代码或稳定对象名/ID；不模拟 ActionScript 路径 |
| `IFlashUI` 元素管理 | 中立 UI facade + FairyGUI package/page | Engine 只提供接口和验证样例；GameSDK/项目页面另行迁移 |
| `SFlashVarValue` / `SUIArguments` | 类型化 payload 或中立 variant | 先拆出业务 DTO，再删除旧 variant |
| `IUIEventSystem` / `IUIModule` | `IGameUIEventBus` | 明确方向、线程和生命周期；禁止裸监听器悬挂 |
| UIAction FlowGraph | 新 FairyGUI/业务事件节点 | 提供迁移器或打开旧图时明确错误 |
| Scaleform Schematyc 节点 | 新 FairyGUI Schematyc 节点 | 新插件命名不能包含 Scaleform/Flash |
| Flash 动态纹理/HUD3D | `IUIRenderSurface` | 先完成 RTT、材质和输入映射，再移除旧路径 |
| IntroMovie GFx 包装 | CEVPlayer WebM、合法授权的原生 USM 解码器，或删除该功能 | 当前 CEVPlayer 不能直接播放 USM；必须先确定三选一策略，再删除 `.gfx` 外壳 |
| Scaleform 字体/IME/Localization | FairyGUI Text + CryLocalization + 原生 IME | 语言切换后刷新字体、换行和文本布局 |
| Scaleform Shader | `UI2D.cfx` 等通用 Shader | 截图验证 PMA、sRGB、裁剪、Stencil 和 blend |
| Scaleform AMP/CLIK/GFxExport | 无运行时替代 | 删除工具；FairyGUI Editor 继续作为外部制作工具 |

## 5. 分阶段实施计划

每个阶段必须独立提交、独立编译、独立验收。禁止用一个超大提交同时删除消费者、公共接口和 Renderer。

### 阶段 0：冻结新增依赖并建立可重复基线

#### 工作项

1. 增加 `check_legacy_adobe_ui_free` 扫描器，先以“债务只能下降”的 ratchet 模式运行，最终切换为零容忍。
2. 扫描 Engine 本体范围：
   - 源码与构建文件中的旧接口、宏、目标和插件声明。
   - 引擎工具与测试资源中的 `.gfx/.swf/.fla/.as/.jsfl`。
   - FlowGraph/Schematyc 的旧 UI 节点和 UIAction XML。
   - 材质中 `.ui/.layout/.gfx/.swf/.usm` 动态纹理引用。
   - 引擎模板、测试配置和发布规则中的旧 DLL/插件。
3. 为每个命中建立处置表：`迁移到 FairyGUI`、`迁移到视频服务`、`删除废弃示例`、`明确暂缓且阻断最终合并`。
4. 在全新目录生成 Windows 基线，记录所有目标、宏、测试和启动日志。
5. 修正当前假关闭逻辑，使 `OPTION_SCALEFORM=OFF` 在迁移期真正关闭 SDK/helper 路径；该开关在最终阶段整体删除。

#### 退出条件

- CI 阻止新增 Scaleform/Flash 技术依赖。
- Engine 本体范围内的资产与调用清单完整；未知项为 0。
- 干净构建能可靠区分“旧链路开启”和“旧链路关闭”。

### 阶段 1：补齐替代基础能力

当前 CryFairyGUI 已具备包加载、对象树、List/Tree、Controller、Transition、输入基础、文本基础和独立 UI2D 提交通路，但仍缺少若干引擎级替代能力，不能只凭示例显示就删除旧路径。

#### 必须补齐

1. **产品入口**：从 Game/Editor 获取 `IFairyGuiSystem` 的稳定服务入口，明确插件加载失败处理。
2. **业务事件**：实现类型化的 UI 事件桥，替代 `IUIEventSystem/IUIModule/SUIArguments`。
3. **Render-to-texture**：实现 `IUIRenderSurface`、材质绑定、世界坐标输入和设备重建。
4. **输入**：完成鼠标、键盘、Touch、Gamepad 导航、焦点、拖拽、滚轮和多指策略。
5. **文本**：接入 CryLocalization、语言切换、fallback font、换行规则和原生 IME。
6. **视频**：提供无需 GFx 的 IntroMovie/视频控制接口；USM 内容必须先转码为 WebM、接入合法授权的原生 USM 解码器，或明确删除，不能假定 CEVPlayer 直接支持 USM。
7. **资源流程**：补齐 `.fui`、atlas、font、audio 的 RC/PAK、热重载和 Shipping 路径。
8. **编辑器调试**：提供资源缺失、对象名错误和包版本不兼容的明确日志；暂不制作内置 FairyGUI Editor。
9. **缺失渲染语义**：处理或明确禁用压缩 FUI、Loader3D、Spine/DragonBones、Erase/Mask/Below/Custom blend、ColorFilter 等尚未闭环能力。

#### 退出条件

- 引擎自有验证工程覆盖一个菜单、一个 HUD、一个 Dialog、一个 RTT/世界空间 UI 和一个视频场景；不得借用或修改 GameSDK 资产作为验收样例。
- 窗口缩放、DPI、语言切换、IME、手柄、设备重建和插件关闭测试通过。
- 页面关闭后 Listener/Tween/Timer/异步请求均为 0。

### 阶段 2：隔离 GameSDK 与其他下游项目

本阶段不迁移 GameSDK 页面或资产，只保证引擎本体删除旧 ABI 时范围清晰、错误明确：

1. 固化 `Code/GameSDK` 对 `IFlash*`、`SFlashVarValue`、旧 `IUIAction` 等接口的下游影响清单。
2. 从引擎默认 `ALL_BUILD`、引擎 CI 和本次完成矩阵中移出依赖旧 ABI 的 GameSDK 目标；不得在 GameSDK 内打补丁或加入空实现掩盖问题。
3. 保持 GameSDK 资产、PAK、材质、关卡、UIAction 和业务源码不变；这些内容由未来独立的 GameSDK 迁移任务负责。
4. 当用户显式选择构建未迁移的 GameSDK 时，在 configure 阶段给出“需要单独迁移或使用迁移前引擎版本”的明确诊断，不能晚到链接阶段才出现大量未定义符号。
5. 发布引擎 ABI 断裂说明、已删除接口列表和下游迁移入口，但不把下游迁移结果作为本次合并条件。

#### 退出条件

- Engine 本体的 configure/build/test 不再编译或链接未迁移的 GameSDK UI 消费者。
- GameSDK 与外部项目资产未被本次任务修改。
- 下游影响清单和显式构建诊断已验证，且引擎中未保留旧兼容 stub。

### 阶段 3：迁移编辑器、FlowGraph、Schematyc、Lua 与 Managed

#### Sandbox

1. 删除 `UI/UIManager.*` 对 `gEnv->pFlashUI` 的注册、重载和 UIAction 保存逻辑。
2. 从 HyperGraph 树、变量选择器、菜单和文件流程中移除旧 `UI Actions` 类型。
3. 若产品仍需要可视化 UI 事件，新增与 FairyGUI 无关的业务事件节点和资源选择器。
4. 旧 UIAction 图打开时必须由迁移器转换，或显示包含文件名与节点名的明确错误；不能静默跳过。

#### FlowGraph / Schematyc / Lua / Managed

1. 删除 `FlowFlashInvokeNode.cpp` 和 CryAction FlashUI node factory。
2. 迁移或删除 `MaterialHUDFXNodes`、Entity Lua 的 Flash 方法。
3. 新建必要的 FairyGUI/业务事件节点后，删除整个 `CryScaleformSchematyc` 插件。
4. 从 24 个 `.cryproject` 模板中删除旧插件声明。
5. 清理 `CryAction.i`、`CryCommon.i`、`CryRender.i` 的 Flash/Scaleform 暴露。
6. CEVPlayer 只删除 Flash FlowNode/包装，不删除仍被原生视频使用的插件能力。

#### 退出条件

- Sandbox 启动、关闭、布局恢复和 FlowGraph 编辑不需要 `pFlashUI`。
- 模板项目启动时不再查找 `CryScaleformSchematyc`。
- 旧项目兼容检查能够列出所有未迁移节点和资源。

### 阶段 4：删除 CryAction FlashUI 高层框架

#### 工作项

1. 从 `CryAction/CMakeLists.txt`、`.waf_files` 和 unity source 中移除 `FlashUI/`。
2. 删除 `Code/CryEngine/CryAction/FlashUI` 整个目录。
3. 删除 `CryAction.cpp` 中的创建、Init、PostInit、Update、UpdateFG、Reload、ClearUIActions 和 Shutdown 路径。
4. 将仍有价值的虚拟键盘、事件 DTO 等能力迁到中立服务，确认命名和 ABI 不再携带 Flash。
5. 保持正确关闭顺序：先销毁 FlowSystem 持有的 UI 节点，再销毁新 UI 事件服务和 FairyGUI Runtime。

#### 退出条件

- CryAction 不包含 FlashUI 源文件或头文件。
- `gEnv->pFlashUI` 无消费者。
- GameLauncher、Sandbox 与自动测试在旧 helper 缺失时不会改变行为。

### 阶段 5：删除 Renderer Flash/Scaleform 路径

这是风险最高且会改变 Renderer ABI 的阶段，必须在动态材质和视频迁移完成后执行。

#### 工作项

1. 删除 `RenderDll/Scaleform` source group 和所有 `RENDERER_SUPPORT_SCALEFORM` 分支。
2. 删除 `IRenderer` 中 `FlashRender*`、`SF_Create*`、`SF_Playback*` 等虚函数。
3. 删除 `RenderThread`、`D3DRenderThread`、lockless、RenderProxy、VR quad-layer 中的 Flash 命令。
4. 删除 `CFlashTextureSource`、`DTS_I_FLASHPLAYER`、扩展名识别、ShaderTemplate 创建和 RenderView 每帧更新路径。
5. 将 load-time playback 重构成中立视频/加载画面协议；保留有用线程机制时必须去除 Flash 命名和回调类型。
6. 删除 `Scaleform3.cfx`、`Scaleform4.cfx`、`Scaleform4.ext` 和相关模板 Shader 缓存。
7. 验证 UI2D 的 PMA、sRGB、scissor、stencil、mask、RTT、mipmap、设备丢失与多后端行为。
8. 提升或更新 Renderer/Engine ABI 标识，并强制所有插件全量重编。

#### 退出条件

- Renderer 公共头、生成项目、二进制字符串和 shader 清单中不含 Scaleform/Flash 技术符号。
- D3D11、D3D12、Vulkan 均能提交 UI2D；没有旧 DLL 也能启动、加载关卡、切换窗口模式和关闭。
- 世界空间 UI、HUD3D 和视频不黑屏，输入坐标映射正确。

### 阶段 6：删除 CrySystem 生命周期与公共 ABI

#### 工作项

1. 从 `SSystemGlobalEnvironment` 删除 `pFlashUI`、`pUIFramework`、`pScaleformHelper`。
2. 删除 `SystemInit.cpp` 的 Scaleform selector/helper 加载和 Scaleform 3 回退。
3. 删除 `System.cpp` 的旧销毁、flush 和 `CryScaleform*` DLL 卸载。
4. 删除 `CNullScaleformHelper`。
5. 清理语言切换、PerfHUD、Statoscope、内存统计和 render info 中的 helper 调用；用 FairyGUI/UI2D stats 替代仍需要的指标。
6. 删除 CryCommon 公共头：
   - `CryRenderer/IScaleform.h`
   - `CrySystem/Scaleform/IFlashPlayer.h`
   - `CrySystem/Scaleform/IFlashUI.h`
   - `CrySystem/Scaleform/IUIFramework.h`
   - `CrySystem/Scaleform/IScaleformHelper.h`
   - Scaleform config 头
7. 删除 `Code/CryEngine/CrySystem/Scaleform` 和 `Code/CryEngine/CryScaleform`。
8. 从 CryCommon/CrySystem 的 CMake、Waf 文件表和 link interface 删除所有条目。
9. 与目录删除放在同一个原子提交中，移除所有直接指向被删目录或公共头的 `add_subdirectory`、source list、`.waf_files`、`wscript`、link interface 和生成器输入；提交结束时必须能够独立完成 CMake configure。

#### 退出条件

- CryCommon 和 CrySystem 不发布任何 Flash/Scaleform API。
- 不存在 Null helper 或运行时动态探测。
- 所有模块在无旧 SDK、无旧 DLL、无旧 include path 的环境中统一重编通过。

### 阶段 7：删除残余构建选项、工具和资产规则

#### CMake/Waf

1. 删除 `OPTION_SCALEFORM*` 及 Build.cmake/BuildEngine.cmake 中已经失去用途的条件分支。
2. 删除 `module_extension_scaleform.py`、`scaleformhelper.json` 和相关 Waf specs 条目。
3. 删除 Android Launcher 的 scaleform extension。
4. 删除 `waf2cmake.py` 的 Scaleform 专用生成逻辑。
5. 重新生成/核对 CMake，防止自动生成把旧文件重新加入。任何直接指向阶段 6 已删目录的 source list 或 `add_subdirectory` 都必须已在阶段 6 同步移除，不能延迟到本阶段。
6. 将 FairyGUI CI 的 `Scaleform OFF/ON` 双轴改成单一“仓库内不存在 Scaleform”轴。

#### 模板、工具与资源

1. 删除 `Tools/Scaleform` 和 `Tools/GFxExport`。
2. 删除 `.gitignore` 中仅用于本地 `Tools/Scaleform4` 的条目，并记录开发机一次性清理步骤。
3. 删除 `.gfx` CopyOnly、`usm_player_intro.gfx` 和 `.gfx` 扩展名白名单；`.usm` 仅在已接入合法原生解码器时保留，否则先转码为 WebM 或删除相应 IntroMovie 内容。
4. 删除模板和示例项目的 Scaleform plugin/module 声明。
5. 删除已废弃的 Scaleform CVar、文档、许可证、部署脚本和 IDE filter。
6. 从旧 `bin`、SDK staging 和发布包中移除所有 CryScaleform/GFx 产物。

#### 退出条件

- CMake cache、`.sln/.vcxproj`、Waf 生成结果和 PAK 清单均不含旧目标或宏。
- 全新机器无需安装 Scaleform/Flash 相关组件即可配置、构建、运行和打包。

### 阶段 8：全量验证与收尾

1. 把 ratchet 扫描切换为零容忍。
2. 更新 `FairyGUI_CPP_Runtime_Plan.md` 和 `FairyGUI_RUNTIME_VALIDATION.md`，删除“Scaleform ON 兼容轴”与不再成立的结论。
3. 执行完整编译矩阵、Runtime smoke、GPU screenshot、PAK 与二进制依赖检查。
4. 验证 GameSDK 未进入引擎默认目标矩阵；可选运行下游检查器生成报告，但报告结果不阻断引擎本体合并。
5. 记录 ABI 断裂、下游项目独立迁移入口和旧本地文件清理步骤。

## 6. 建议提交序列

推荐按以下提交/PR 边界实施，便于定位回归：

1. `ci: add scaleform dependency ratchet and inventory`
2. `build: make legacy scaleform-off mode real`
3. `ui: add neutral event and render-surface contracts`
4. `ui: complete localization input ime video and pak integration`
5. `build: isolate unmigrated gamesdk from engine-only targets`
6. `editor: replace ui actions and migrate visual scripting nodes`
7. `plugins: remove cryscaleformschematyc and template declarations`
8. `cryaction: remove flashui framework`
9. `renderer: remove flash playback dynamic textures and shaders`
10. `crysystem: remove scaleform lifecycle globals and public abi`
11. `build: remove scaleform targets options waf specs and sdk wiring`
12. `tools: remove scaleform gfxexport and flash asset rules`
13. `ci: enforce zero engine dependencies and update documentation`

临时迁移桥只能存在于前 3 至 7 个提交之间，并且必须在第 10 个提交之前删除。不得把兼容桥作为长期模块合入最终分支。

## 7. 验证方案

### 7.1 源码负向门禁

门禁必须同时扫描路径和文件内容。路径扫描可以发现只剩文件名、内容已清空的 `Scaleform3.cfx` 等残留；内容扫描覆盖公共符号、宏和构建接线。扫描根目录严格限定为 Engine 本体，不包含 `Code/GameSDK`。仅对逐项核实的非 Adobe Flash 同名项做窄 allowlist，不能用全局排除掩盖债务。

```powershell
$engineRoots = @(
  'CMakeLists.txt',
  'Code/CryEngine',
  'Code/CryPlugins',
  'Code/CryManaged',
  'Code/Launcher',
  'Code/Sandbox',
  'Code/Tools',
  'Tools',
  'Engine',
  'Templates'
) | Where-Object { Test-Path -LiteralPath $_ }

$engineFiles = git ls-files -- $engineRoots
$legacyPaths = $engineFiles | Where-Object {
  ($_ -match '(?i)(Scaleform|FlashUI|\.(swf|gfx|fla|as|jsfl|swd)$)') -or
  ($_ -cmatch 'GFx')
}

if ($legacyPaths) {
  $legacyPaths
  throw 'Legacy Scaleform/Flash paths remain.'
}

$contentPattern = @(
  '(?i:Scaleform)',
  '\bGFx[A-Za-z0-9_]*\b',
  '\bIFlash(Player|UI|Variable)\w*\b',
  '\bSFlashVarValue\b',
  '\bFlashRender\w*\b',
  '\bCFlashTextureSource\b',
  '\bDTS_I_FLASHPLAYER\b',
  '\bSF_(Create|Playback)\w*\b',
  '\b(Start|Stop)LoadtimeFlashPlayback\b',
  '(?i:CrySystem[/\\]Scaleform)',
  '(?i:FlashUI[/\\])'
) -join '|'

rg -n $contentPattern @engineRoots `
  -g '!Tools/CI/check_legacy_adobe_ui_free.*'
```

扩展名检查仍应单独保留；最终仓库允许列表必须为空：

```powershell
$engineFiles | Where-Object {
  [System.IO.Path]::GetExtension($_) -match '^\.(swf|gfx|fla|as|jsfl|swd)$'
}
```

不要把所有 `.usm` 列入禁止项；应检查它是否仍通过 GFx/Flash 包装被引用，并验证所选的转码、原生解码或功能删除策略。

### 7.2 全新 CMake 构建

仅新建 CMake build 目录还不够。`Tools/CMake/Configure.cmake` 当前把运行时输出固定到仓库 `${PROJECT_DIR}/bin`，所以新的 `solutions_cmake` 目录仍可能复用旧 DLL。最终验收必须在独立、干净的 Git worktree/checkout 中进行，按正常流程准备非 Scaleform SDK，并在生成前确认该 checkout 的 `bin` 为空：

```powershell
$verifyRoot = 'D:\verify\CryEngineCE-remove-scaleform'
git worktree add --detach $verifyRoot HEAD
Push-Location $verifyRoot

if (Test-Path -LiteralPath bin) {
  if (Get-ChildItem -LiteralPath bin -Recurse -File | Select-Object -First 1) {
    throw 'Verification checkout bin directory is not empty.'
  }
}

$cmake = 'Tools/CMake/Win32/bin/cmake.exe'
$ctest = 'Tools/CMake/Win32/bin/ctest.exe'
$build = 'solutions_cmake/remove_scaleform_verify'

& $cmake -S . -B $build `
  -G 'Visual Studio 17 2022' -A x64 `
  -DOPTION_FAIRYGUI=ON `
  -DOPTION_FAIRYGUI_TESTS=ON `
  -DOPTION_FAIRYGUI_TOOLS=ON `
  -DOPTION_SANDBOX=ON

& $cmake --build $build --config Profile --target ALL_BUILD --parallel
& $ctest --test-dir $build -C Profile --output-on-failure
```

验证结束后执行 `Pop-Location`。worktree 的创建、依赖准备和回收应由 CI job 管理；不要在当前开发工作区中自动递归删除共享 `bin`。

生成后必须扫描实际工程，而不是只读 CMakeCache：

```powershell
rg -uuu -n $contentPattern $build `
  -g '*.sln' -g '*.vcxproj' -g 'CMakeCache.txt' -g '*.ninja'
```

### 7.3 构建矩阵

| 维度 | 必测组合 |
|---|---|
| 配置 | Debug、Profile、Release |
| Unity/PCH | ON/ON 与 OFF/OFF |
| 插件 | 动态与静态链接 |
| 产品 | Sandbox、Engine 自有验证项目、GameLauncher、Dedicated Server；不包含 GameSDK |
| Renderer | D3D11、D3D12、Vulkan；支持的平台后续加入 Metal |
| 平台 | Windows 必过；Linux/macOS 在目标平台 CI 上配置并构建可支持目标 |
| 工具链 | 用 CMake 配置、生成并构建目标 |

`Release` 只验证实际 Release 产品目标。Sandbox 的原始工程设计依赖仅在非 `_RELEASE` 下存在的 Editor API，因此本仓库支持的 Sandbox 配置是 Debug/Profile；不得为了填矩阵而把这类 Editor API 临时塞进 Release。Release 轴由 WindowsLauncher、DedicatedLauncher、CEVPlayer、FairyGUIUnitTest 和三个 Renderer 目标承担。

静态和 Dedicated 可使用独立全新目录：

```powershell
& $cmake -S . -B solutions_cmake/remove_scaleform_static `
  -G 'Visual Studio 17 2022' -A x64 `
  -DOPTION_STATIC_LINKING=ON -DOPTION_SANDBOX=OFF
& $cmake --build solutions_cmake/remove_scaleform_static `
  --config Profile --target ALL_BUILD --parallel

& $cmake -S . -B solutions_cmake/remove_scaleform_dedicated `
  -G 'Visual Studio 17 2022' -A x64 `
  -DOPTION_DEDICATED_SERVER=ON -DOPTION_SANDBOX=OFF
& $cmake --build solutions_cmake/remove_scaleform_dedicated `
  --config Profile --target ALL_BUILD --parallel
```

### 7.4 运行时 smoke

至少覆盖：

- Sandbox 首次启动、二次启动、关闭、插件卸载、布局恢复。
- 新建/打开关卡、Play/Stop、关卡重载、切换项目。
- 分辨率、窗口/全屏、DPI、安全区和设备重建。
- 菜单、HUD、Dialogs、设置、输入、Lobby、EntityTag、HUD3D、世界空间 UI 和视频。
- 鼠标、键盘、手柄、Touch、滚轮、拖拽、焦点和原生 IME。
- 中英文、fallback font、运行时语言切换、换行和文本测量。
- 多页面打开/关闭、异步资源取消、Tween/Timer 清理、RenderThread drain。
- D3D11/D3D12/Vulkan GPU 截图：PMA、sRGB、裁剪、Stencil、Mask、RTT 和材质面板。

### 7.5 二进制与发布包

```powershell
Get-ChildItem -LiteralPath bin -Recurse -File | Where-Object {
  ($_.Name -match 'CryScaleform|ScaleformHelper|CryScaleformSchematyc') -or
  ($_.Name -cmatch 'GFx')
}
```

还必须用平台二进制工具检查 Sandbox、GameLauncher 和插件的 import/dependency；仅按文件名扫描不足以发现重命名后的旧库。Shipping PAK 解包清单必须确认没有 `.swf/.gfx/.fla/.as/.jsfl`，也没有旧 UIAction/Flash 材质引用。

## 8. 风险与控制措施

| 风险 | 后果 | 控制措施 |
|---|---|---|
| Renderer ABI 被直接改动 | 旧插件加载失败或 vtable 崩溃 | 明确 ABI 断裂；同一边界全量重编；扫描旧 DLL |
| 先删播放器再迁移动态材质 | HUD3D/世界 UI 静默黑屏 | 先交付并验证 `IUIRenderSurface`，再删 `CFlashTextureSource` |
| FlowGraph 持有旧 UI 对象 | 关闭/重载时 UAF | 保持先释放 FlowSystem、再销毁 UI Runtime 的顺序 |
| 旧节点/资产被静默忽略 | 关卡能打开但行为缺失 | 提供迁移器或带文件/节点定位的硬错误 |
| 假 `OPTION_SCALEFORM=OFF` | CI 误判完成 | 扫描全新生成项目、二进制和 PAK，不相信变量值 |
| 模块文件表残留旧源码 | 重新配置时引用已移除文件 | 直接维护模块的 `CMakeLists.txt`，用全新构建目录核对生成结果 |
| 误删共享依赖 | RC、Renderer 或其他插件构建失败 | 按实际 link graph 删除，只移除 Scaleform 专用接线 |
| 错误假设 CEVPlayer 能播放 USM，或把 `.usm` 全删 | IntroMovie 无法播放或视频功能回归 | 明确选择转码 WebM、合法原生 USM 解码器或删除功能；当前 CEVPlayer 只支持 WebM |
| FairyGUI demo 被当成引擎能力完成 | 输入、IME、RTT、PAK 等晚期暴雷 | 阶段 1 使用 Engine 自有验证工程覆盖菜单/HUD/RTT/视频，不修改 GameSDK 资产 |
| 未迁移的 GameSDK 被默认编译 | 删除公共 ABI 后大量编译错误 | 从 Engine 默认矩阵隔离，configure 时明确提示独立迁移要求 |
| 下游项目仍依赖旧 ABI | 项目升级引擎后无法编译或显示 UI | 发布破坏性变更和检查器；下游迁移属于独立任务，不保留引擎兼容 stub |
| 本地忽略文件污染验证 | 旧 DLL 被误加载 | 使用全新 bin/build；提供一次性清理清单 |

## 9. 工作量判断

代码删除本身不是主要工作，产品迁移和 Renderer RTT 是主要成本。按单个熟悉 CryEngine/FairyGUI 的工程师估算：

| 工作包 | 规模 | 粗略工作量 |
|---|---|---:|
| 基线、扫描器与假关闭修正 | M | 3–5 人日 |
| 中立事件、Localization/Input/IME/PAK | L | 10–20 人日 |
| RTT/材质/世界空间 UI | XL | 15–30 人日 |
| GameSDK 影响报告、默认构建隔离和明确诊断 | S | 2–5 人日 |
| Editor/FlowGraph/Schematyc/Lua/Managed | L | 10–20 人日 |
| CryAction/Renderer/CrySystem 实体删除 | L | 10–20 人日 |
| 构建、工具、资产和全矩阵验证 | L | 10–20 人日 |

以上估算明确不包含 GameSDK 资产、GameSDK UI 页面和任何外部项目迁移。多工程师可并行处理编辑器节点和基础能力，但 Renderer ABI、CrySystem 清理和最终构建收口应由一个负责人串行控制。

## 10. 完成定义（Definition of Done）

只有同时满足以下清单，才能宣布“完全移除 Scaleform 与 Flash”：

- [x] Engine、Sandbox、引擎插件和引擎模板的旧消费者为 0；`Code/GameSDK` 明确排除并已从默认构建矩阵隔离。
- [x] `IFlash*`、`IScaleform*`、`SFlashVarValue`、旧 UIAction、`pFlashUI/pUIFramework/pScaleformHelper` 已删除。
- [x] Renderer Flash 命令、动态纹理、playback、Shader 与公共 vtable 已删除并统一重编。
- [x] `CryScaleform`、helper、Schematyc 插件、CMake/Waf 目标和所有平台库接线已删除。
- [x] `Tools/Scaleform`、`Tools/GFxExport`、GFx 打包规则和旧制作资产已删除。
- [ ] 全新 build、bin、SDK staging、生成项目和引擎验证 PAK 的负向扫描为 0。当前 build/bin/生成项目/import 已为 0；独立干净 worktree 的 SDK staging 与 Shipping PAK 仍待目标环境验证。
- [x] 支持的 Debug/Profile/Release 产品、Unity/PCH ON/ON 与 OFF/OFF、静态/动态、Sandbox/Launcher/Dedicated、D3D11/D3D12/Vulkan 矩阵通过。
- [ ] Engine 自有验证工程的菜单、HUD、Dialog、输入、Localization/IME、世界空间 UI、视频和关闭生命周期人工 smoke 通过。自动化协议、生命周期与 202 项单元测试已通过；真实 GPU/窗口交互仍待目标环境。
- [x] 旧项目遇到无法迁移内容时明确失败，不存在由兼容 stub 掩盖的静默路径。
- [x] FairyGUI 相关文档、CI 和迁移说明已更新，不再保留 Scaleform 兼容轴。

## 11. 本机最终验收记录（2026-08-02）

| 验收项 | 结果 |
|---|---|
| 严格源树门禁 | `0 fingerprint(s), 0 occurrence(s), 25093 file(s) scanned` |
| 全新 CMake 生成 | `solutions_cmake/legacy_ui_clean/CRYENGINE_Win64.sln` 生成成功；`.sln/.vcxproj/.props/.targets/CMakeCache.txt` 中旧目标、宏和公共符号命中为 0 |
| 单元测试 | FairyGUI 202 项在 Debug、Profile、Release、Unity/PCH OFF/OFF 与静态链接配置中均为 0 failure |
| 动态构建 | Debug/Profile：Sandbox、CrySystem、CryAction、Cry3DEngine、D3D11/D3D12/Vulkan、WindowsLauncher、DedicatedLauncher、CEVPlayer 通过；Release：全部实际运行时产品目标通过 |
| Unity/PCH | ON/ON 与 OFF/OFF 两组均通过；OFF/OFF 同时覆盖核心、三个 Renderer、Launchers、CEVPlayer 和测试 |
| 静态链接 | Profile 静态配置下 CrySystem、CryAction、三个 Renderer、WindowsLauncher、DedicatedLauncher、CEVPlayer、FairyGUIUnitTest 全部通过 |
| Dedicated Server | `OPTION_DEDICATED_SERVER=ON` 独立配置成功，CrySystem、CryAction、DedicatedLauncher 通过 |
| 二进制依赖 | 10 个关键 EXE/DLL 的 import 扫描无 CryScaleform、ScaleformHelper、GFx 或旧 helper 依赖；`bin` 下旧产物文件名为 0 |
| GameSDK 边界 | `Code/GameSDK` 源码与资产零修改，不进入本次 Engine 默认矩阵；下游影响由独立报告记录 |

仍需在目标验证环境执行的项目只有：真实 D3D11/D3D12/Vulkan GPU 截图、Sandbox 人工窗口/关卡/设备重建 smoke、独立干净 worktree 的 Shipping PAK/SDK staging 审计，以及 Linux/macOS 平台构建。这些是发布环境验收，不是继续保留 Scaleform 源码、ABI、DLL 或资产的理由。
