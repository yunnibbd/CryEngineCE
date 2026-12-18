# Windows 路径追踪预览

## 入口

需要在 Sandbox 中调节采样、预览进度和保存设置时，打开 [Environment Editor → Constants → Path Tracing](PathTracing_Environment.md)。预览开关只对本次会话有效。

在 Win64 的标准 D3D11、D3D12 或 Vulkan 主视口打开一个关卡。Sandbox 的视口工具栏提供 **Display Options → Path Tracing**。Sandbox 和 GameLauncher 的控制台也支持下表命令。切换时无需重启或更换显示驱动。

| 命令 | 效果 |
|---|---|
| `r_PathTracing 0` | 默认值。保持当前关卡的原有光栅渲染与 GI 设置 |
| `r_PathTracing 1` | 硬件光追 → GPU 软件追踪 → CPU。Vulkan 视口优先 Ray Query，D3D 视口优先 DXR 1.1 |
| `r_PathTracing 2` | 只使用 CPU，可作参考图 |
| `r_PathTracing 3` | 仅接受 DXR。硬件不可用时保持光栅，日志说明原因 |
| `r_PathTracing 4` | 仅接受 Vulkan Ray Query，缺少相应硬件时保持光栅。参见 [Vulkan 构建与实测](PathTracing_Vulkan.md) |
| `r_PathTracing 5` | Vulkan 实时硬件路径追踪，使用独立的实时设置 |
| `r_PathTracing 6` | 仅接受 Win64 GPU Compute，软件遍历 BVH。详见 [RX 550 验证和降噪记录](PathTracing_Compute.md) |
| `r_PathTracingRefresh 1` | 改变数值以重新采集场景。再次刷新可切回 0，或使用面板的 Recapture Scene |
| `r_PathTracingWidth 640` | 默认采样宽度，按主视口宽高比计算高度。设为 0 可按视口宽度采样，最大边长 4096 |
| `r_PathTracingSamples 16` | 默认每像素采样数 16，范围 1 到 4096 |
| `r_PathTracingBounces 4` | 默认路径长度上限 4，范围 1 到 24 |
| `r_PathTracingExposure 0` | 在静帧测光值上补偿，每 10 个单位为 1 EV |

静帧模式等待相机稳定 6 帧后，采集当前视图的网格、相机和光照快照。首轮样本完成前和相机移动时保留光栅反馈。移动视点、改变视场角、采样尺寸或参数、关卡切换都会让上一轮结果失效。控制台与引擎日志中的 `[PathTracing]` 显示采集规模、实际设备和已显示的样本数。

**预览不暂停游戏逻辑。** 固定相机下角色仍会移动，光追画面保留采集时的姿态。编辑灯光、材质或人物姿态后需重新采集。游戏操作前可用 `r_PathTracing 0` 恢复动态画面。

## 实现边界

- [标准渲染管线](../Code/CryEngine/RenderDll/XRenderD3D9/GraphicsPipeline/StandardGraphicsPipeline.cpp)在场景输出阶段接入[路径追踪预览](../Code/CryEngine/RenderDll/XRenderD3D9/GraphicsPipeline/PathTracingStage.cpp)。光栅管线仍运行，静帧完成后替换场景颜色，显示叠加层保留。没有改变 GameSDK、SVOGI、Static DDGI 或关卡文件。立体视图、副视口及立方体贴图生成不参与。
- 输入来自主视图已经提交的网格列表。屏幕外被剔除的物体可能缺失于反射、阴影和间接光。预览支持常用顶点格式、四权重蒙皮、地形的主要材质层及低分辨率贴图。未完整重建多层地表、特效、水面、第一人称近景、复杂变形和所有引擎材质。局部光源作面积光近似，最多采集 16 个光源，包含太阳。静帧独立测光和色调映射，不承诺与光栅逐像素一致。
- 静帧采集超过 1200 万个三角形或 1200 万个顶点时保留光栅并记录原因。捕获和读取模型会占用渲染线程，构建加速结构和采样在私有工作线程完成。取消时立即撤下旧图，后台安全退出。动态画面见 [Vulkan 实时硬件路径追踪](PathTracing_Realtime.md)。
- [公共接口](../Code/CryEngine/CryCommon/CryRenderer/IPathTracer.h)仍允许离线工具直接使用 CPU。[DXR 实现](../Code/CryEngine/RenderDll/PathTracing/DxrBackend.cpp)单独选择 Windows 硬件适配器，检查 DXR 1.1 和 Shader Model 6.5。使用 D3D12 加速结构和[内联光线查询](../Code/CryEngine/RenderDll/PathTracing/PathTracing.hlsl)，完成后回读图像，交给当前 D3D 显示管线。
- Win64 保留总开关 `OPTION_RENDER_PATH_TRACING`。三个设备选项 `OPTION_RENDER_PATH_TRACING_DXR`、`OPTION_RENDER_PATH_TRACING_VULKAN`、`OPTION_RENDER_PATH_TRACING_COMPUTE` 可独立关闭，CPU 仍可使用。旧构建目录可能保留关闭值。DXR 需要 DXC，Vulkan 单独检测 SPIR-V 编译器，软件追踪需要 Windows SDK 的 FXC。运行时默认仍为 0。

## 2026-12-17 本机验证（D3D 初版）

Windows x64 Profile，i7-12700F，Radeon RX 550。D3D12 能力查询成功，Shader Model 6.5，RaytracingTier 为 0。使用 GameSDK 的独立测试副本，原 `testlevel` 的 19 个文件与副本逐个进行 SHA-256 比对，全部一致。测试时开启断言并记录日志。使用 Sandbox 脚本和仅测试副本启用的 GameLauncher 相机插件设置控制台变量，未通过鼠标操作面板。

初始机位约为 (522.852, 496.461, 33.650)，欧拉角约为 (-16.75°, 0.348°, 33.19°)。日间 12 点，采样 12 spp，3 次反弹上限，静帧测光 -1.72 EV。移动测试沿 X 正方向平移 1.25 米。计时从引擎记录 Mode started 到 Display 12/12，按秒级日志计算，不含场景采集和启动加载。

| 程序 | 采样分辨率 | 自动回退 CPU | 指定 CPU | 移动后重采样 |
|---|---|---:|---:|---:|
| Sandbox D3D11 | 960 × 343 | 约 5 秒 | 约 6 秒 | 约 5 秒 |
| GameLauncher D3D11 | 960 × 540 | 约 5 秒 | 约 6 秒 | 约 5 秒 |
| GameLauncher D3D12 | 960 × 540 | 约 4 秒 | 约 5 秒 | 约 6 秒 |

三轮均先以默认光栅模式取景，切到自动模式，记录 `DXR 1.1 unavailable. CPU fallback` 和 `Display 12/12 spp`。再切到强制 DXR，确认保留光栅且没有把 CPU 结果计作硬件出图。随后切到 CPU，完成一轮，移位后完成另一轮，最后在 512 spp 任务中途关闭。D3D11 的 Static DDGI 设置在切换过程中保持为 1。D3D12 原有后端没有注册该设置。

首次自动回退时 Sandbox 采集约 355 万个三角形，GameLauncher D3D11 采集约 300 万个，D3D12 采集约 303 万个。三者都记录到一个未采集的网格项。视口中的人物姿态随时间变化，截图仅用于核对切换和出图。当前静帧的天空偏深、地面偏亮、近景纹理偏软。

### 退出和读档问题

- Sandbox D3D11 完成测试并正常退出，最终日志没有记录断言。
- GameLauncher D3D11 正常返回 0，但在退出阶段记录 `eRP_AllRenderPhases` 断言。关闭路径追踪全程运行约 96 秒的对照组同样触发。开启预览的长测还在一次自动读档时命中 `HUDMissionObjectiveSystem.cpp` 第 328 行任务数断言。历史日志已有两种断言。本次没有改动 GameSDK 的存档或原有帧检查。
- GameLauncher D3D12 完成截图后，在卸载渲染器时以 `0xC0000374` 异常退出。运行时全程关闭路径追踪、以及用 `OPTION_RENDER_PATH_TRACING=OFF` 完全排除本模块重新编译的对照组，都出现同样的错误码。调试器在退出期间报告释放后的堆块被修改，首次错误写入的位置尚未定位。此项保留为独立问题。已恢复 ON 配置并重新编译两个显示后端。

### 单元验证和硬件复验

[接口测试](../Samples/VirtualStudio/Tests/path_tracer_test.cpp)分别以独立 CPU 源码和包含 DXR 的静态库编译。两种配置均通过单线程与多线程一致性、自动回退与 CPU 逐像素一致性、强制 DXR 不可用时拒绝、异步取消和重启测试。DXC 已编译 `cs_6_5`，生成的 DXIL 包含 `RayQuery_TraceRayInline`。硬件执行仍待验证。

在有 DXR 1.1、SM 6.5 驱动和可用 Windows D3D12 设备的机器上，使用同一套测试。先确认接口测试输出 `PASS DXR hardware`，再分别在两个程序中执行 `r_PathTracing 3`。验收时需同时确认设备日志为 `Device DXR 1.1`、样本达到目标、成片有效、相机移动后无旧帧、关闭时没有设备丢失和资源释放错误。D3D12 显示后端出图不单独作为硬件光追验收依据。
