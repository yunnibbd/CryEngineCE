# GameSDK 5.7.1 FairyGUI 迁移实施计划

## 1. 范围与权威源

- GameSDK C++ 权威源：`Code/GameSDK`。
- 原始资产基线：`D:/softwares/CRYENGINE Launcher/Assets/Cryengine Asset - Cryengine gamesdk sample project/cryengine-gamesdk-sample-project/5.7.1`。
- 可修改工作副本：`D:/codes/cpp/GameSDK_571_FairyGUI`。
- 原始 Launcher 目录只作对照，不允许写入。
- 外部项目不包含 C++ 源码，只包含运行资产、关卡、项目描述和旧 `CryGameSDK.dll`。

本任务迁移 GameSDK 业务 UI，不恢复已经从引擎删除的 Scaleform/Flash 公共 ABI，也不增加兼容 stub。

## 2. 已确认的旧 UI 基线

| 类别 | 数量 |
|---|---:|
| 直接依赖旧 UI ABI 的 C++ 文件 | 41 |
| 旧 ABI/实现标识命中 | 317 |
| GFX | 22（含本地化字体与 fastload 副本） |
| UIElement XML | 7 |
| UIAction XML | 42 |
| USM 视频 | 1 |
| 独立 UI 纹理条目 | 40 |
| FLA/SWF/AS/JSFL/SWD 制作源文件 | 0 |

GFX 只有编译产物，不能自动转换成 FairyGUI 工程。页面需要以旧运行版本为行为/视觉参考，复用可用 DDS 资源并手工重建。

## 3. 原始产物 SHA-256

| 文件 | SHA-256 |
|---|---|
| `gamesdk/animations.pak` | `323C94632D2EEEF93FF0526D7E711DDB42607AA732FDCB4761E5AFC3211F461C` |
| `gamesdk/audio.pak` | `C951F708721D139256D2327814C4FFF470760C9828BD626F4C61EDE7FE9A81DF` |
| `gamesdk/cryasset.pak` | `83D41824A0A2ED9E9AA268BA8BD58F39591C353B8FE60AA6F216D66375A0BEDC` |
| `gamesdk/editor.pak` | `1A2ADA00E33666E4C0F2DB90F53957D37814C2F0414BA3AE5507C974FC7D2159` |
| `gamesdk/gamedata.pak` | `097C2F174827BA086C52A7464879843A57C5CB880BEAF9D3D199914152B400CA` |
| `gamesdk/geomcaches.pak` | `029C583A476FC37EE9BADF2F96B9063265D64DD7BCEA5F1E75E9A704959A5778` |
| `gamesdk/objects-part0.pak` | `62E3BD1C4A568E30B0696089534F0D89EC4749643A018D0310B1ABBE459CF32E` |
| `gamesdk/objects-part1.pak` | `ED06387935443E2E57DE4FA2640050E7A35700415CD2B2E8902A445C3B790614` |
| `gamesdk/scripts.pak` | `E077F098F593C0915B7EBC275D1FEB1519ADF4A97394060E61E08EBEEF617382` |
| `gamesdk/textures.pak` | `00E585425A6A5FE51332EC4182EF1EA8FB5200219D079FFAA8D7F1D2A334FA0B` |
| `gamesdk/videos.pak` | `DF10951EC77C71CF88F5BAF88DBD68D10740CAF6194BB9722A5B9AFC9F7342A6` |
| `bin/win_x64/CryGameSDK.dll` | `4D1F513AB6CA7771A7A0A0C4B517DBB50E51DCCC89F82FB4C7E7B86E84F9BDD6` |
| `gamesdk.cryproject` | `C55FFB612D2CB7A9A4FA5F20018801C1785281D5D05506072467ECEC41779EBD` |

## 4. 目标架构

`CGameUIService` 是 GameSDK 对 UI Runtime 的唯一入口：

1. GameSDK 游戏逻辑只调用类型化命令、DTO 和业务事件。
2. View 包装层把命令映射到 `IFairyGuiSystem`、`IFairyGuiObject` 和稳定对象句柄。
3. 世界空间 UI 统一使用 `IUIRenderSurface`。
4. 视频统一使用 CEVPlayer WebM 路径。
5. Dedicated Server 使用无渲染实现，不加载 CryFairyGUI。

FairyGUI 包按职责拆分为：

- `GameShared`：字体、图标、输入设备图标、通用控件。
- `GameShell`：主菜单、加载、Dialog、确认窗口。
- `GameHUD`：HUD、准星、任务、通知、聊天、计分板。
- `GameLobby`：服务器列表、多人大厅、Profile、设置。
- `GameWorldUI`：实体标签、DoorPanel、动态纹理页面。

## 5. 实施阶段

| 阶段 | 状态 | 完成条件 |
|---|---|---|
| 0. 工作副本与基线 | 完成 | 工作副本字节数一致；原始 PAK/DLL/cryproject 哈希已记录。 |
| 1. GameSDK 迁移构建目标 | 完成 | 可以显式生成迁移目标，且不会把未迁移 GameSDK 放回默认 `ALL_BUILD`。 |
| 2. GameUI 服务与类型化契约 | 完成 | 业务层不直接依赖 FairyGUI 内部对象；Dedicated Server 有空实现。 |
| 3. GameShell | 进行中 | 启动、加载、主菜单、暂停、Dialog、设置可用。 |
| 4. GameHUD | 进行中 | HUD、准星、任务、消息、聊天、计分板可用。 |
| 5. GameLobby | 进行中 | Lobby、服务器、多人、Profile 和设置事件可用。 |
| 6. GameWorldUI 与视频 | 进行中 | RTT UI 可交互；旧 USM 已归档清除，并由 CEVPlayer WebM 路径替代。 |
| 7. UIAction/FlowGraph | 进行中 | 42 个旧 UIAction 已归档映射；通用页面命令/状态绑定控制器已落地，仍需在正式页面中完成逐项对象命名与行为 smoke。 |
| 8. 清理与验收 | 进行中 | C++ 旧 ABI和工作副本旧 Adobe 资产均为 0；仍需正式页面、正式视频及运行时验收。 |

### 5.1 当前构建证据

- `OPTION_GAMESDK_MIGRATION=ON` 的 Visual Studio 2022 x64 配置与生成已通过。
- `CryGameSDKDLL_uber_GameUI.obj` 已独立生成，证明 `CGameUIService`、类型化契约和 Dedicated Server 空实现能够脱离旧 UI 单独编译。
- 完整 `CryGameSDK` 已在 `remove_scaleform_gamesdk_diagnostic` 目录通过 Profile 与 Debug 构建并生成 `bin/win_x64/CryGameSDK.dll`。
- `Code/GameSDK` 的旧 UI ABI/实现扫描已经达到 0 文件、0 命中；检查器现在作为零容忍门禁运行。
- `CUIMenuEvents` 已保留游戏暂停和输入过滤行为，并改为发布 `OpenScreen` / `CloseScreen` 类型化事件。
- `CScreenEffects` 的 HUD 可见性控制已改为发布 `HudChanged` 类型化事件。
- Dialog、Lobby、HUD3D、DoorPanel、旧视频节点和旧 FlowGraph UI 参数均已迁移到类型化服务或 CEVPlayer；当前剩余工作集中在正式 FairyGUI 页面制作、逐页命令绑定和运行时 smoke。
- `CGameUIService` 已具备六类默认包引导、懒加载、全屏页面创建、根节点挂载、置顶、关闭与 Dispose 生命周期；Dedicated Server 保持空实现。
- `CUIManager` 已恢复原生加载态、前端态、游戏态和 `no_hud` 状态控制，并通过类型化 `GameStateChanged` 与页面开关事件驱动 FairyGUI，不再依赖旧 Flash 状态机。
- 六个具有不同 package ID 的官方 FairyGUI 包已作为可加载迁移种子放入工作副本，全部通过 `FairyGUIPackageValidator`。
- 42 个旧 UIAction 已完整归档并生成 `Documentation/GameSDK_UIAction_Mapping.md`，逐项标明新类型化实现归属。
- `CGameUIPageController` 已提供约定式点击命令、类型化参数和状态回写，页面对象命名契约见 `Documentation/GameSDK_FairyGUI_Page_Contract.md`。

### 5.2 资产审计证据

- 清理前总计：22 个 `.gfx`、42 个 UIAction XML、7 个 UIElement XML、2 个 `.usm` 入口和 2 个旧 FlashAssets 目录条目。
- `videos.pak` 与 `_fastload/intromovies.pak`：同一 IntroMovies USM 与旧 USM 播放壳的重复入口。
- 原始 GameSDK 只提供不可直接迁移的 CRI USM 运行产物，没有可验证的无损源片；工作副本现提供 4 秒 VP8 WebM 链路测试片，后续发布前必须替换为项目拥有授权的正式片源。
- 代码侧 `.gfx` 预加载枚举与处理分支已删除，旧资产不再有运行时加载入口。
- 工作副本的上述 75 个旧条目已归档后删除；`migrate_gamesdk_ui_assets.py --check` 当前返回 0 个残留。Launcher 原始项目保持只读。

### 5.3 工作副本发布门禁

- `gamesdk/ui/gamesdk/packages.json` 是 GameSDK 页面清单和发布状态的唯一资产侧声明。
- `Tools/CI/validate_gamesdk_fairygui_project.py` 校验插件、六个 FUI 包、`Main` 组件、DDS 图集、WebM 签名、迁移 DLL 和旧 Adobe 资产残留。
- 普通模式用于开发期可加载性检查；`--release` 还要求 `production_ready: true` 且所有包不再标记为 `seed`。
- 当前清单明确为 `production_ready: false`。官方示例包只是运行链路种子，不得误报为完成的 GameSDK UI。

## 6. 不可回退约束

- 禁止重新增加 `IFlashUI`、`IUIElement`、`IUIAction`、`SUIArguments` 或 `pFlashUI`。
- 禁止将旧 `CryGameSDK.dll` 复制到新引擎运行目录。
- 禁止把 GFX 作为 FairyGUI 页面运行时回退方案。
- 禁止直接修改 Launcher 下载缓存中的项目。
- 解除 GameSDK 构建隔离前，必须先通过 GameSDK 专用旧 UI 检查器。

## 7. 最终验收

- `Code/GameSDK` 旧 UI ABI/实现命中为 0。
- `CryGameSDK.dll` 不导入 CryScaleform/GFx。
- 菜单、设置、加载、所有样例关卡、HUD、任务、聊天、计分板和 Lobby smoke 通过。
- 键鼠、手柄、IME、本地化、DPI、Safe Area、分辨率和设备重建通过。
- 世界空间 UI 坐标映射、材质绑定和输入通过。
- Dedicated Server 不加载 CryFairyGUI/CEVPlayer。
- Shipping PAK 不包含 `.gfx`、`.usm`、旧 UIElement 和 UIAction。
