# Vulkan 硬件路径追踪

## 切换预览

在 Win64 Sandbox 的 **Display Options → Path Tracing** 中选择 **Vulkan Ray Query Only**，或在 Sandbox、GameLauncher 中执行 `r_PathTracing 4`。模式 4 强制使用 Vulkan 硬件，无法执行时保持光栅。只有日志显示 `Device Vulkan Ray Query` 且完成目标采样，才算硬件出图。

| 控制台 | 行为 |
|---|---|
| `r_PathTracing 0` | 默认值。保留现有的光栅输出、GI 和关卡设置 |
| `r_PathTracing 1` | 使用 `-VK` 启动时优先 Vulkan，在 D3D 下优先 DXR。Win64 上硬件路径均不可用时依次尝试 GPU Compute、CPU |
| `r_PathTracing 2` | 指定 CPU |
| `r_PathTracing 3` | 指定 DXR 1.1 |
| `r_PathTracing 4` | 指定 Vulkan Ray Query，允许在 D3D 视口中单独调用 |
| `r_PathTracing 5` | Vulkan Real-time，每帧重新采样，支持动态蒙皮、增量更新和时空降噪 |
| `r_PathTracing 6` | [Win64 GPU 软件追踪静帧](PathTracing_Compute.md)，使用独立的 SM5 设备 |

模式 1 至 4 和 6 使用 `r_PathTracingSamples` 和 `r_PathTracingBounces` 控制质量。移动相机后重新累积。静止时编辑场景或角色后，改变 `r_PathTracingRefresh` 的值重新采集。详见 [Windows 预览和采集限制](PathTracing_Windows.md)。

模式 5 使用 `r_PathTracingLiveSamples` 和 `r_PathTracingDenoise`。参见[环境预设与实时模式优化](PathTracing_Realtime_Optimization.md)和[初版对照](PathTracing_Realtime.md)。

## 接入和构建

[预览阶段](../Code/CryEngine/RenderDll/XRenderD3D9/GraphicsPipeline/PathTracingStage.cpp) 把当前视图快照交给 [CryRenderPathTracing](../Code/CryEngine/RenderDll/PathTracing)。[Vulkan 后端](../Code/CryEngine/RenderDll/PathTracing/VulkanBackend.cpp) 在工作线程内创建独立设备、计算队列、三角形 BLAS 和单实例 TLAS。计算着色器用 [KHR 内联光线查询](https://docs.vulkan.org/refpages/latest/refpages/source/VK_KHR_ray_query.html) 处理可见性、阴影和多次反弹。逐批回读 RGBA 后，原有渲染器负责显示。无需更换交换链。采样时仍是静帧快照，快速运动和超出可见集的几何体存在[原有预览限制](PathTracing_Windows.md)。

- 需要 Vulkan 1.2、`VK_KHR_acceleration_structure`、`VK_KHR_deferred_host_operations`、`VK_KHR_ray_query`、缓冲区设备地址、标量布局和计算队列。运行时检查扩展和功能位，跳过 CPU 设备。可向 `CreatePathTracer` 传入 16 字节物理设备 UUID。默认选择第一个满足要求的适配器。
- 引擎构建使用 `OPTION_RENDER_PATH_TRACING=ON` 和 `OPTION_RENDER_PATH_TRACING_VULKAN=ON`。打开 Vulkan 显示后端还需 `RENDERER_VULKAN=ON`。普通渲染启动时不开启路径追踪。Win64 D3D 仅在请求 Vulkan 光追时动态加载 Vulkan Loader。
- CMake 查找 Vulkan SDK 中的头文件和支持 SPIR-V 的 DXC。可显式设置 `CRY_PATH_TRACING_VULKAN_INCLUDE_DIR` 为包含 `vulkan/vulkan_core.h` 的目录，并设置 `CRY_PATH_TRACING_SPIRV_DXC` 为 DXC 可执行文件。确认配置日志出现 `CryRenderPathTracing: Vulkan Ray Query enabled`。构建机实测使用 Vulkan-Headers 1.3.275 和 [Microsoft DXC v1.8.2505.1](https://github.com/microsoft/DirectXShaderCompiler/releases/tag/v1.8.2505.1)。不替换引擎光栅后端自带的 SDK 或编译器。缺少工具时该硬件选项不可用。
- [共享着色器](../Code/CryEngine/RenderDll/PathTracing/PathTracing.hlsl) 由 DXC 分别生成 DXIL 和 SPIR-V，后者使用 96 字节推送常量及 0 至 7 号绑定。着色器和宿主端共用 [GPU 数据布局](../Code/CryEngine/RenderDll/PathTracing/GpuScene.h)。SPIR-V 通过 `spirv-val --target-env vulkan1.2 --scalar-block-layout`，DXIL 已重新编译。此次没有在 Windows 上验证 DXR 硬件执行。

### 单独验证

在装有相应 SDK 的 Linux 主机，从引擎根目录构建[无窗口测试](../Code/CryEngine/RenderDll/PathTracing/Tests/VulkanSmoke.cpp)。该目标无需安装 GameSDK。

```sh
cmake -S Code/CryEngine/RenderDll/PathTracing -B build-pt -DCMAKE_BUILD_TYPE=Release
cmake --build build-pt --target CryPathTracingTest
./build-pt/CryPathTracingTest
./build-pt/CryPathTracingTest --quality --rgba > room.rgba
```

Windows 多配置生成器加上 `--config Release`，执行 `Release/CryPathTracingTest.exe`。多卡时使用 `--uuid` 加 32 位十六进制设备 ID。无 Ray Query 时改用 `--expect-no-rt`，验证强制模式拒绝和自动回退的实际设备及输出。固定 Vulkan UUID 时不跨设备回退。默认测试强制检查实际设备和计算批次数，驱动执行错误或静默回退会使测试失败。统计写到标准错误流，`--rgba` 将 960 × 540 顶行在前的 RGBA8 像素写到标准输出。

## 2026-12-17 现场服务器实测

Ubuntu 22.04，NVIDIA GeForce RTX 4090，驱动 580.95.05，Vulkan 1.4.312，设备 ID 10de:2684。通过 UUID 锁定当时空闲的第 0 张卡。测试程序在本地以 GCC 13.3 编译，使用与宿主相同的路径追踪源码和着色器，在服务器内存临时目录运行并禁用磁盘着色器缓存。图像和日志回传到本机。未向服务器复制 GameSDK 项目或场景资源。

测试场景由代码创建，含双色墙、棋盘地面、发光面、两个面积光源、漫反射球、金属球和折射球，共 18,732 个三角形。固定 960 × 540、最多 4 次反弹、种子 37。每次测试在取消 4,096 spp 任务后重新开始，设备与队列随快照重新创建。

| 采样 | 计算批次 | GPU 构建 BLAS 和 TLAS | GPU 采样及阶段性复制 | 整次静帧任务 |
|---|---:|---:|---:|---:|
| 32 spp 第 1 次 | 64 | 0.376 ms | 9.780 ms | 577.930 ms |
| 32 spp 第 2 次 | 64 | 0.376 ms | 9.628 ms | 568.858 ms |
| 32 spp 第 3 次 | 64 | 0.375 ms | 9.884 ms | 567.021 ms |
| 1,024 spp | 2,048 | 0.376 ms | 286.605 ms | 1,030.153 ms |

GPU 列来自队列时间戳，整次任务从 `Start` 到完成轮询，含设备、管线、输入准备、同步、读回及释放，不含网络和编码。32 spp 的 GPU 采样中位数为 9.780 ms，整次任务中位数为 568.858 ms。这些值只适用于本测试场景，不能换算成 GameSDK 实时帧率。当前主要固定开销是每个快照重新初始化及同步，后续可单独评估复用设备和管线。

- 83 × 49、2 spp 的透明遮罩与未滤波 CPU 参考逐像素相同。显式硬件和自动模式也一致。
- 192 × 108、8 spp、4 次反弹的室内图与同种子未滤波 CPU 参考对比，RGB 三通道平均绝对误差为 0.001/255。测试禁用 CPU 显示滤波，正常 CPU 预览保留滤波。为对齐可见性及采样序列，共享着色器改为线性空间双线性采样，并对齐半球基向量、随机数使用顺序和表面偏移。
- 三轮 32 spp 的原始 RGBA SHA-256 均为 `c93fbe1006e4b3bacd0a9f6238e49bde6feef44f0bc526c852558e2b9e8d3c46`。1,024 spp 为 `091e1148d0e245c6eba680269550a34c383fdab2e120bb8de967f576881f366a`。固定后墙区域相邻像素绿色通道绝对差均值从 1 spp 的 64.997 降到 32 spp 的 19.421、1,024 spp 的 3.475。高采样仍可见少量噪点。

## 同日 Windows 主程序回归

Windows x64 Profile，i7-12700F 和 Radeon RX 550。Sandbox 与 GameLauncher 以 `-VK` 启动，在独立工程副本测试 `testlevel`。初始机位和测光沿用 [D3D 测试记录](PathTracing_Windows.md)，时间 12 点，静帧测光约 -1.72 EV。测试后再次比对原工程关卡的 19 个文件，SHA-256 全部与副本一致。没有修改 GameSDK 的代码、默认渲染设置或关卡资源。

| 程序 | 首次抓取 | 8 spp、3 次反弹上限 | 模式 4 | 结束 |
|---|---:|---|---|---|
| Sandbox | 3,554,447 个三角形 | 640 × 229，自动回退约 4 秒，指定 CPU 约 5 秒，平移后约 4 秒 | 保持光栅 | 关闭预览后重载关卡，模式仍为 0，退出码 0 |
| GameLauncher | 2,885,012 个三角形 | 640 × 360，自动回退约 3 秒，指定 CPU 约 4 秒，平移后约 4 秒 | 保持光栅 | 中止 512 spp，恢复光栅，退出码 0 |

时间取自秒级日志的 `Mode ... started` 到 `Display 8/8 spp`，不含场景采集。相机沿 X 轴平移 1.25 米。两者都验证了切换、移动失效和中途关闭。编辑器使用脚本，启动器使用测试副本内的相机插件。两端各有一项网格未被采集。这里测得的是本机回退行为，服务器测得的是同一后端的独立场景。尚未在支持硬件光追的 Windows 主机上运行完整 GameSDK。

### 本次发现及处理

1. [Vulkan 本地着色器编译](../Code/CryEngine/RenderDll/XRenderD3D9/Vulkan/CryVulkanWrappers/Resources/CCryVKShaderReflection.cpp)原先把带 `%ENGINE%` 的 CryPak 别名交给 Win32 创建子进程。Sandbox 的当前目录已切到外部工程，Windows 在工程目录下查找工具。输入文件能写入，同一份 BaseVS 用引擎工具单编成功，但编辑器没有得到输出，继而连续触发两处断言。现从引擎根目录构造可执行文件的绝对路径并显式指定工作目录，收集编译器输出，启动失败时报告路径和 Win32 错误码并立即返回。保留编译错误和读取输出时的断言。修正后重新编译及热缓存复测均未再出现该错误。
2. 辅助测试脚本曾读取 Vulkan 没注册的 `r_StaticDDGI`，触发编辑器警告。去掉这次查询后，脚本完成所有步骤。没有给 Vulkan 注册虚假的 DDGI 开关。
3. 退出 GameLauncher 时，启用路径追踪和全程光栅两组都曾命中 `eRP_AllRenderPhases`。定位到[关卡卸载](../Code/CryEngine/CryAction/LevelSystem.cpp)用额外的 `EndFrame()` 代替渲染线程同步。仅在 Windows 的 Vulkan 启动器正在退出时改用 `FlushRTCommands(true, true, true)`，保留帧阶段断言，普通切关、编辑器、D3D 和其他平台沿用原路径。复测切换组和纯光栅退出组均返回 0，无断言。
4. 最终一轮 Sandbox 和 GameLauncher 日志均为 0 次断言、0 次 Vulkan 编译器错误、0 次 D3DXCompileShader 失败。Sandbox 启动仍有 93 条图形预设 CVar 配置错误，与 D3D11 对照逐条相同。GameLauncher 还记录了 Lobby 套接字创建失败。本轮未修改画质预设、网络服务或防火墙。

Win64 三个渲染 DLL、CryAction、Sandbox 和 WindowsLauncher 均成功构建。Windows 独立测试、直接链接 Profile 静态库的回退测试和 Linux CPU 构建通过。既有 [CPU 与自动后端接口测试](../Samples/VirtualStudio/Tests/path_tracer_test.cpp) 也已在 Windows 和 Linux 复跑。现场无窗口实测程序所用的 SPIR-V 头文件与本机渲染库生成的头文件哈希相同。
