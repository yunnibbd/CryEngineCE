# CryGameUI

CryGameUI 的运行时、Sandbox Canvas Editor 和 Resource Compiler 使用同一套画布定义。Windows Launcher 使用 D3D11，Ubuntu Launcher 使用 Vulkan。`.uicanvas` 表示画布，`.uiwidget` 表示可复用组件，`.uistyle` 表示样式。v1 按固定坐标布局，v2 支持锚点、垂直与水平容器、网格、叠放、裁剪和滚动。

## 在 Sandbox 制作画布

1. 在 Asset Browser 新建 Game UI Canvas。需要复用一组控件时，先建 Game UI Widget，再把组件资产拖到画布或 Hierarchy。
2. 在 Controls 双击控件进行添加。用 Hierarchy 设置父子关系。在绝对布局中可直接拖动选中控件，拖右下角调整大小，按住 Ctrl 拖动锚点标记。按住 Alt 自由调整。Ctrl 加滚轮缩放，中键拖动平移。
3. 在 Inspector 录入 ID、样式、绑定、动作和本地化字段。按钮的动作名和 C++ 保持一致。实例的 Override 可以替换目标控件的文本、动作和值。
4. 从 Preview 选择组、分辨率、DPI 和语言。用 Test Input 验证点击和键盘焦点。选中列表或表格后，可从 More > Preview data 填充数据或载入一万条预览记录。选中动画 Track 或 Key 后可预览或拖动时间滑块。
5. 保存并从 Asset Browser 重新打开资产。以发布 RC 作业检查文件。运行时使用编译后的资产，验证 Windows 和 Ubuntu 的布局与命中。

锚点与尺寸都是逻辑单位。嵌入布局里的控件由父容器分配空间，绝对布局控件才提供锚点拖动。画布视图的缩放和平移是工作区状态。

Hierarchy 的 Move to container 提供套用目标布局和保留预览位置两种方式。绝对布局中的控件也可按住 Shift 拖入新父节点。按住 Ctrl+Alt 拉动控件边缘可改边距，右键点击画布上的控件可调整叠放顺序。More > Preview presets 保存分辨率、DPI 和安全区到当前项目的 Sandbox 配置。

在 Asset Browser 移动或重命名项目里的 Game UI 组件与样式时，编辑器会更新关联 Game UI 资产的文件引用和依赖元数据。先保存引用方的修改。其它编辑器制作的纹理与字体继续通过它们各自的资产类型管理。

在 Controls 按类别或名称查找控件。Hierarchy 的眼睛用于临时预览显隐，提示会标明父节点和组等来源。右键可批量显示、隐藏、隔离和还原。锁定会阻止编辑节点及其后代。在 Inspector 设置 Visibility 后保存，`hidden` 隐藏并保留布局占位，`collapsed` 隐藏并释放占位。`hitTest` 决定节点自身、子节点或整个子树是否参与命中。选择同类控件可批量修改 Inspector 属性。More 中的 Arrange 提供对齐、等距分布、吸附和锚点预设。

More 的 Safe area 和 Preview data 提供安全区及列表数据预览。时间轴按节点和属性显示轨道，点击轨道可编辑属性，拖动关键帧可调整时间。Inspect selected node 显示运行时尺寸、裁剪、焦点、绑定值和活跃列表项数。Go to validation error 定位资源校验返回的节点。

在组件资产的 Inspector 属性上右键选择 Expose as widget parameter。组件实例可以覆盖这个公开参数，或把另一个 v2 组件填入空的 Slot。普通 Override 仍可按节点 ID 修改属性。

空白 Canvas 可以从 More > Load starting layout 载入布局。项目 `Templates/` 下的画布直接列在菜单里，Browse 可以选择其他位置。载入布局会先校验目标画布的依赖，并支持撤销。

组件实例可直接在 Hierarchy 展开只读源结构，列表的 Edit row template 可打开行模板画布。More > Preview theme 可对同一画布试用不同 `.uistyle`。主题根节点可指定字体，Style 可指定颜色、交互状态、圆角、边距、内边距和间隔。画布上显式填写的属性优先。

## 从 C++ 接入项目

在 `.cryproject` 里加载原生插件 `CryGameUI`。独立示例 `Samples/CryGameUI/CryGameUI.Cpp.cryproject` 同时加载 `CryGameUISample`。运行 `Samples/CryGameUI/Code` 下的独立 CMake 工程可编译该插件。示例有一个 `.uiwidget` 组件、具名文本参数和一万条带稳定键的虚拟列表。

通过 `IPluginManager::QueryPlugin<ICryGameUI>()` 获取接口。`CreateCanvas` 创建独立实例，`SetViewportLayer` 注册 HUD、页面或模态层。通知游戏逻辑可用 `SetActionHandler`，也可以循环调用 `PopAction`。同一实例可任选其中一种消费方式。动作、绑定、列表项和视口之间都通过稳定 ID 关联。场景和项目卸载时销毁画布并移除由游戏注册的订阅。

`SetBinding` 支持文本、数值和布尔值。`SetListItems` 使用非零的唯一键，更新数据后会按键保留有效的选择和滚动位置。`SetTextParameter` 替换模板中的 `{name}`，参数可用于译文。`VisitAccessibleElements` 向 C++ 调用方提供可见元素的名称、角色、状态和值。

`SetListEntries` 为 List、TileView 和 TreeView 提供带字段的条目，TreeView 用 `parentKey` 建立父子关系。`UpdateListEntry` 按键替换一个现有条目的文本与字段。`rowTemplate` 中可用 `row.text` 绑定主文本，也可按字段名显示文字和数字或绑定开关。行内按钮、开关和装备页的拖放通过 `PopListAction` 提供动作名、源键和值。拖放动作还提供目标键。

Table 通过 `Column` 指定标题、字段和宽度权重。表头支持按字段排序，数值列按数值比较。`SetListFilter` 筛选投影，`rowHeightField` 可给每一行提供高度，`multiSelect` 与 `GetSelectedListKeys` 按稳定键维护选中项。设置、库存表格和 HUD 样例位于 `Samples/CryGameUI/Assets/UI/Production`，共享导航组件，运行时数据由 `CryGameUISample` 提供。

项目插件可用 `RegisterProjectControl` 将 `.uiwidget` 注册为 Controls 中的项目控件。插入画布时保存组件路径及其覆盖，Resource Compiler 从资产读取和校验依赖。用 `RegisterBinding` 和 `RegisterAction` 提供属性选择器中的字段及动作名称。

控件的 `hoverAnimation`、`pressedAnimation`、`focusedAnimation` 和 `disabledAnimation` 使用该控件上的具名轨道。页面可指定 `transitionInAnimation` 和 `transitionOutAnimation`，由现有的视口过渡统一驱动。开发构建运行 `ui_gameui_inspect <x> <y>` 可查询指定归一化坐标下的显示节点、命中链和最近一次焦点变化。`ui_gameui_stats` 记录布局次数、可见行和纹理、裁剪、混合、遮罩及着色器切批原因。

独立 C++ 样例的 Inventory 页演示树形筛选、虚拟网格、重排和右键菜单。Profile 页演示富文本、多行输入、数值框、单选和搜索下拉框。Ctrl+Enter 或 Save 将备注保存到样例项目的用户目录。

Game UI Canvas Surface 组件将画布渲染到实体材质。默认每秒最多刷新三十次。`HandleWorldPointer` 将射线送给无遮挡且可交互的最近组件。

## 发布 GameSDK

GameSDK 的 UI 源资产在 `Engine/GameUI/GameSDK`，无障碍设置页在 `Engine/GameUI/GameSDK.uicanvas`。资产在项目的 `GameUI` 下有同路径副本时，优先从项目加载。预置样式和字体从 `%ENGINE%` 加载。测试资源来自用户提供的 GameSDK 首版资源项目，包含原始 Woodland、Airfield 等关卡。

1. 编译启用 `PROJECT_CRYENGINE_GAMESDK` 和 `PLUGIN_CRYGAMEUI` 的桌面运行时。以 `OPTION_PROFILE=OFF` 生成 Release。Windows 另外编译 Sandbox 配置和 `ResourceCompilerXML`。引擎、GameSDK、项目插件和 RC 使用同一源码版本。
2. 在独立可写目录中准备原项目资产。项目清单加载 `CryGameUI`，把 `Engine/GameUI/GameSDK` 和 `Engine/GameUI/GameSDK.uicanvas` 放在资源目录的 `GameUI` 下。Linux 上使用清单中准确的目录拼写。
3. 生成 D3D11 和 Vulkan 对应的着色器缓存，包括 `UI2D.cfxb`、硬件程序和 `lookupdata.bin`。使用 `Tools/CryVersionSelector/build_gameui_shader_pak.py` 把 UI2D 及其依赖和原有查找记录合并到单独的 `engine/z_gameui_shadercache.pak`。用 `--include-world-effects vulkan` 或 `--include-world-effects d3d11` 加入同版场景效果，并通过 `--stock-effects` 指定原有的 `ShadersBin.pak`。工具按后端打包同一份查找表及对应的硬件程序，并检查缓存版本。
4. 使用 CryVersionSelector 的发布流程或相同的 RC 作业 `rc_jobs/engine_assets.xml` 和 `rc_jobs/game_assets.xml`。纯原生项目使用 `TargetHasEditor=0` 和 `IncludeFairyGUIAssets=0`。原项目已经封进 pak 的退休 UI 条目也从导出副本过滤。RC 会检查引用是否存在和大小写是否准确，结构化诊断标出文件、节点和属性。
5. Release 从 `config.pak` 的 `game.cryproject` 读取清单。Windows 启动发布的 Launcher，Ubuntu 从发布目录执行 `./GameLauncher.sh`。脚本使用同目录发布的运行库，默认渲染器为 Vulkan。核对 `[CryGameUI] Opened` 中的实际来源 pak，再验证点击、键盘、窗口变更和保存重启。发布包应带上运行时、RC 输出、同版的着色器包及第三方许可。

Windows D3D11 GameSDK 打包会用 `ShaderCacheGen` 编译引擎附带的 GameSDK 着色器请求。项目可在 `Shaders/D3D11ShaderList.txt` 加入自己的请求。打包器按 CryFX、请求清单和编译工具的内容重用项目 `Builds/D3D11Shaders` 中的缓存，检查字节码、查找表和包内 CryFX 源码的校验值，再将缓存写入发布包的 `Engine/ShaderCache.pak`。Sandbox 下次启动项目时会优先载入最近一次通过校验的 D3D11 缓存。首次生成需要编译启用 `OPTION_SHADERCACHEGEN` 的 Windows 原生引擎。同一目录里有实际 Debug 的 `GameLauncher.exe` 时，打包器会将该配置显示为 Debug。

原生项目导出时会写入 `native-ui-manifest.json`，记录引擎版本、每个 pak 的 SHA-256、画布和字体条目，以及源资产元数据中的引用。新版打包完成后才替换发布目录，上一版运行时和 pak 保存在同级的 `*.previous-*` 目录里，可整套恢复。

画布和组件可在根节点声明 `requiredLocales="zh-CN"`。RC 检查源资产中为每种所需语言填写的 `Translation`，覆盖控件文字、选项和组件文字覆盖。以 `@` 开头的键使用 CryEngine 项目的本地化目录，基础 `text` 字段提供默认语言。Launcher 默认使用项目语言，`ui_gameui_locale zh-CN` 可切换原生 UI 的内联译文。`ui_gameui_stats` 输出画布的 CPU p95、批次和可见列表行数。

Windows Launcher 通过项目的 `console_variables` 设置 `sys_ime=1` 启用系统输入法。Sandbox 预览使用 Qt 的系统输入法接入。Ubuntu Launcher 需要带桌面输入法支持的 SDL2 运行库。可设置 `CRY_SDL2_LINUX_RUNTIME` 指向发行版的 `libSDL2-2.0.so.0`，并在目标桌面启用 IBus 或 Fcitx。发布时随运行库提供依赖与许可。[SDL2 的 Linux 输入法接入](https://github.com/libsdl-org/SDL/blob/release-2.30.0/src/core/linux/SDL_ime.c)

## 依赖和许可

| 依赖 | 许可文件 |
|---|---|
| FreeType | `Code/SDKs/freetype/docs/FTL.TXT` |
| HarfBuzz 14.2.1 | `Code/SDKs/harfbuzz/COPYING` |
| SheenBidi 3.0.0 | `Code/SDKs/sheenbidi/LICENSE` |
| Noto Sans SC | `Engine/Fonts/NotoSansSC-OFL.txt` |
| Bitstream Vera Mono | `Engine/Fonts/Vera_COPYRIGHT.TXT` |
