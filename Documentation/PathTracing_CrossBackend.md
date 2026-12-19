# 桌面渲染后端光追与场景提交适配

2026-12-19，`codex/character-runtime`，基准提交 `abe52723`。

## 引擎能力

| 渲染后端 | 实时硬件追踪 | 实时软件追踪 | 降噪 |
| --- | --- | --- | --- |
| Windows D3D11 | 独立 DXR 1.1 或 Vulkan Ray Query 设备 | 原生 SM5 Compute | 内置时空降噪 |
| Windows D3D12 | 独立 DXR 1.1 设备 | 原生 SM6 Compute | 内置时空降噪 |
| Windows Vulkan | Vulkan Ray Query | Vulkan Compute BVH | 硬件路径可选 NRD，软件路径使用内置降噪 |
| Linux Vulkan | Vulkan Ray Query | Vulkan Compute BVH | 内置时空降噪 |

D3D11 没有原生 DXR 接口，硬件路径通过独立设备生产光追画面。DXR 和 Vulkan 软件实现使用公共帧状态、姿态分区、历史有效性、环境光参数及动态分辨率控制。Vulkan 通用硬件路径支持同设备预留计算队列与 GPU 直接共享输出。DXR 和原生 Vulkan 软件路径当前使用读取映射输出进行合成。

光栅仍由 `r_PathTracing=0` 控制。实时 Vulkan Ray Query 为 5，实时 GPU 软件 BVH 为 7，实时 DXR 1.1 为 8。软件模式优先选择当前图形后端对应的原生 Compute 实现。环境编辑器新增 DXR 1.1 实时选项，并通过 `liveDXR` 字段序列化到环境预设。

几何流、不可变常量、蒙皮绑定与阴影 PSO 的复用拓展到 Windows D3D11、D3D12、Vulkan 和 Linux 桌面 Vulkan。开关 `r_ReuseRenderData`、`r_ReuseShadowBindings` 默认开启，原有 Vulkan 开关名称仍兼容。阴影材质状态的省略依据真实着色器反射声明，材质相关的通道继续完整绑定。移动平台保留各自的实现条件。

## 独立追踪器正确性与性能

测试使用同一 Room 场景、18,732 个三角形、1 spp、4 次反弹，开启 ReSTIR GI。动态姿态、顶点变形、透明裁切、可见性恢复和 HDR 输出的测试均按像素判定。

| GPU / API | 内部分辨率 | 静止 FPS | 静止 GPU ms | 横移 FPS | 横移 GPU ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| RX 550 / D3D11 软件 | 320×180 | 15.300 | 64.897 | 15.242 | 65.035 |
| RX 550 / D3D12 软件 | 320×180 | 15.301 | 64.815 | 15.129 | 65.565 |
| RX 550 / Vulkan 软件 | 320×180 | 15.133 | 65.644 | 15.068 | 65.925 |
| RTX 4090 / 原生 Linux Vulkan 硬件 | 1280×720 | 1272.355 | 0.747 | 1159.067 | 0.806 |
| RTX 4090 / 原生 Linux Vulkan 软件 | 1280×720 | 143.722 | 6.833 | 143.995 | 6.855 |
| RTX 4090 / Wine + VKD3D-Proton 2.14.1 DXR 1.1 | 1280×720 | 1123.364 | 0.801 | 1013.197 | 0.894 |
| RTX 4090 / Wine + VKD3D-Proton 2.14.1 D3D12 软件 | 1280×720 | 98.492 | 9.841 | 96.781 | 9.951 |

独立测试只统计追踪生产器，帧率不等同完整游戏帧率。4090 原生 Vulkan 硬件与软件静止截图的 RGB MAE 为 0.0968/255。DXR 1.1 和原生 Vulkan 硬件截图之间的 RGB MAE 为 0.000026/255，D3D12 与原生 Vulkan 软件截图之间的 RGB MAE 为 0.000025/255。VKD3D-Proton 日志确认启用了 DXR 1.1，硬件路径与软件路径都通过了姿态、变形、透明裁切和 HDR 测试。Wine 的 DXGI 显示虚拟适配器名称 GTX 470，实际 Vulkan 物理设备由隔离宿主固定为 RTX 4090。原生 Linux 还通过同设备预留计算队列的连续五帧 GPU 共享输出验证。RX 550 的两个硬件路径正确识别到设备没有对应的硬件功能。

## GameSDK testlevel 完整场景对照

测试工程为隔离的 GameSDK 副本。保留全部 60 个人物，固定机位与曝光，在相同 2.5 米横移路径上测量。RTX 4090 运行于现场 Linux 服务器，Windows GameSDK 使用隔离 Wine 和测试专用离屏交换链以避开现场窗口呈现限制。截图为 1920×1080、追踪内部尺寸为 1920×1080。统计为引擎提交帧率与 GPU 中位数。

### RTX 4090，完整游戏

| 模式 | 静止 FPS | 静止 GPU ms | 横移 FPS | 横移 GPU ms |
| --- | ---: | ---: | ---: | ---: |
| Vulkan 光栅，复用关 | 35.99 | 24.96 | 26.98 | 23.73 |
| Vulkan 光栅，复用开 | 44.63 | 17.88 | 46.52 | 15.48 |
| Vulkan 硬件路径追踪，复用关 | 28.88 | 31.31 | 26.34 | 29.65 |
| Vulkan 硬件路径追踪，复用开 | 33.49 | 25.08 | 31.25 | 24.35 |
| DXR 1.1 硬件路径追踪，复用关 | 19.37 | 47.84 | 16.45 | 42.68 |
| DXR 1.1 硬件路径追踪，复用开 | 24.98 | 38.10 | 19.97 | 36.08 |
| Vulkan 软件路径追踪，复用开 | 3.66 | 273.75 | 11.22 | 22.86 |

软件路径横移过程中发生场景重建与光栅回退，真正产生新光追画面的速率为静止 3.40 FPS、横移 3.03 FPS。硬件路径在复用开启时产生新光追画面的速率为静止 33.32 FPS、横移 31.05 FPS。复用关闭的光栅横移阶段仍有着色器编译任务，因此不能把全部差异归因于复用算法。

光栅复用开关的同机位全图 RGB MAE 分别为静止 0.7945/255、横移返回 0.6137/255；硬件追踪为 2.4752/255 和 2.3514/255，包含跨帧动画、粒子及低采样噪声差异。GPU 软件路径的完整场景仍有明显噪点和性能不足。三种离屏游戏测试均正常退出。软件路径曾在探测 Direct3D 能力时误调用了 Vulkan 的 DXGI 兼容工厂，改为解析系统 DXGI 入口后，复测 0 次断言。

DXR 完整游戏在同一 Vulkan 离屏呈现管线中调用独立 Direct3D 12 设备，VKD3D-Proton 将 DXR 提交给现场 RTX 4090。复用开启时，新光追帧的静止与横移速率分别为 24.77 FPS 和 14.98 FPS，动态场景结构更新的 GPU 中位数为 12.57 ms 和 11.81 ms，高于对应 Vulkan 硬件路径的 2.33 ms 和 0.83 ms。当前 DXR 动态几何与共享刚体实例的性能仍有优化空间。DXR 完整场景正常退出，0 次断言，同机位复用开关的静止 RGB MAE 为 1.0308/255。日志位于 `solutions_cmake/pt-testlevel-4090/cross-platform-dxr-game`。

### RX 550，Windows 完整游戏

光栅输出为 1280×720，软件追踪内部尺寸为 320×180。

| 模式 | 静止 FPS（复用关→开） | 静止 GPU ms（关→开） | 横移 FPS（关→开） | 横移 GPU ms（关→开） |
| --- | ---: | ---: | ---: | ---: |
| D3D11 光栅 | 35.12→35.29 | 28.32→28.16 | 36.63→35.17 | 28.00→28.58 |
| D3D12 光栅 | 29.50→31.93 | 30.89→30.23 | 32.98→33.07 | 30.46→30.09 |
| Vulkan 光栅 | 25.42→27.45 | 38.27→36.31 | 28.60→27.12 | 36.69→35.27 |

三个后端输出光栅和软件光追画面，场景复用对 RX 550 并非所有阶段都能提升帧率。完整场景软件追踪在该显卡上只有约 1–4 个新光追帧每秒，适合功能验证。D3D11 与 Vulkan 实机分别完成光栅和实时软件追踪后正常退出。

D3D12 光栅及实时软件模式原先在完成 60 人物测量并输出截图之后报告进程退出异常 `0xC0000374`，复用全部关闭的对照也可复现。页堆调试捕获了非法释放的具体调用链 `CCommandListPool::Clear → CCommandList 析构 → CDescriptorHeap 析构 → CryFree`。命令列表的描述符块通过侵入式智能指针持有设备内部嵌入的描述符堆，最后一个引用释放时对嵌入对象执行了 `delete`。将共享描述符堆与描述符临时空间改为设备持有独立分配的对象，并在销毁前退出全部命令队列、等待其栅栏。最终光栅与实时软件模式的正常运行均以进程退出码 0 完成，60 个角色保持完整。

同一轮还纠正了 DX12 空资源工厂对新对象的重复引用、零尺寸资源清理、立即上下文的引用所有权，以及关卡卸载的帧边界。调试器在堆损坏修复后记录了剩余的一个空缓冲引用和两个空纹理引用。前者来自池外分配的空常量缓冲误走对象池回收分支，后者来自局部资源重载时重复创建空纹理。修正独立空常量缓冲的释放及空纹理的复用后，最新 DX12 60 人物纯光栅对照在 CDB 中完成，0 次断言、0 次堆损坏中断。随后重新运行最新二进制的纯光栅与实时软件追踪，两个 GameLauncher 进程再次以退出码 0 完成，记录见 `solutions_cmake/pathtracing-vulkan/cross-game-rx550-completed`。

## 构建与复现

Windows Profile 构建 `CryRenderD3D11`、`CryRenderD3D12`、`CryRenderVulkan`、`Sandbox`、`EditorEnvironment` 和 `CryAction`。Linux Clang 构建 `CryRenderVulkan` 成功。Windows 工作区中的 SDL2 Linux 链接文件可能以文本形式检出，Linux 构建时可将 `CRY_SDL2_LINUX_RUNTIME` 指向已有的实际 `libSDL2-2.0.so.0.8.0` 文件。

```
CryPathTracingTest --cross-live vulkan 1280 --rgba
CryPathTracingTest --cross-live vulkan-software 1280 --rgba
CryPathTracingTest --cross-live d3d11-software 320 --rgba
CryPathTracingTest --cross-live d3d12-software 320 --rgba
CryPathTracingTest --cross-live dxr 1280 --rgba
```

独立测试在缺少对应函数与 GPU 支持时返回 77。完整游戏的对照使用 Realtime60 Probe，`PT_SET=20`、`PT_RASTER_DIAG=13` 控制同进程复用开关。原始数据保存在本地 `solutions_cmake/pathtracing-vulkan/cross-rx550`、`cross-rx550-final`、`cross-4090`、`cross-game-rx550`、`cross-game-rx550-validated`、`cross-game-rx550-final-owner` 与 `solutions_cmake/pt-testlevel-4090/cross-platform-engine-qa`。CDB 页堆堆损坏日志位于 `cross-game-rx550/DX12-pageheap-final/cdb.log`，未清除空资源引用时的退出对照见 `DX12-control-context`，最终无断言验证见 `DX12-control-null-final`。

现场服务器没有原生 Windows 测试环境，Wine 的 D3D11/D3D12 结果单独统计，原始日志及同图像比较存放于 `solutions_cmake/pathtracing-vulkan/cross-4090-proton`。完整原生 Linux GameSDK 集成仍需运行时验收。
