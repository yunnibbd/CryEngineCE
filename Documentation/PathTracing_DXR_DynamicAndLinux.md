# DXR 动态加速结构与原生 Linux Vulkan 验证

2026-12-19，`codex/character-runtime`，基准提交 `3b3bdadc`。

## DXR 动态场景

本轮将 Vulkan 实时追踪中已经验证过的动态加速结构策略拓展到 DXR 1.1。修改位于 `RenderDll/PathTracing/DxrLive.inl`，仅用于硬件追踪器。

- 每个 BLAS 使用独立的顶点范围和重定位索引。着色保留全局顶点索引及原有材质编号。
- 按骨骼矩阵范围检测真正发生变化的顶点，合并连续蒙皮任务，并依据可见性材质分组更新相应的 BLAS。
- 几何、材质、绑定和姿态精确相同的实例共享加速结构。分离实例时重新更新其 BLAS，保留各自的着色和历史数据身份。
- 独立刚性实例在只有平移时更新 TLAS 变换，旋转、缩放等复杂变化仍经由几何更新。
- 独立 BLAS 的构建命令批量提交，在 TLAS 构建前同步。对长期 refit 的 BLAS 按射线遍历耗时和三角形预算进行重建，避免持续变形后树质量退化。

独立测试在现场 RTX 4090 上通过 DXR 1.1 验证了驻留几何、流式变形、透明裁切、HDR、实例共享与分离、静止跟随实例恢复、老化 BLAS 重建、局部蒙皮和刚性平移。稀疏蒙皮用例只更新 8 个顶点中的 2 个以及 2 个 BLAS 中的 1 个。刚性变换、缩放重定位及 70% 活动追踪分辨率与重新构建对照通过。现场的 DXR 测试使用 Wine/VKD3D-Proton，物理 GPU 是 RTX 4090，DXGI 虚拟适配器名称为 GTX 470。原生日常 Windows DXR 驱动仍需在支持 DXR 的 Windows 机器验收。

### 完整游戏 DXR 对照

RTX 4090，Wine/VKD3D-Proton，同一 1080p GameSDK 场景、60 个角色、1 spp、4 次反弹、同机位同曝光，两组均启用原有渲染数据复用。`PT_SET=20` 固定游戏时钟并暂停 AI 更新，以确保场景和相机轨迹可比较。下列帧率通过同一统计脚本从每个阶段的实际持续时间计算，因此与上轮按帧时间统计的横移数值有细微差异。

| 指标 | 静止（优化前→后） | 横移（优化前→后） |
| --- | ---: | ---: |
| 提交 FPS | 24.97→27.73 | 21.40→28.16 |
| 新光追 FPS | 24.97→27.73 | 17.60→22.57 |
| 整帧 GPU ms | 38.136→32.304 | 34.973→26.946 |
| AS 更新 GPU ms | 12.570→2.480 | 11.582→0.761 |
| 每帧更新 BLAS 数量（中位数） | 127→12 | 122→12 |
| 共享部分数量（中位数） | 0→59 | 0→59 |
| 追踪 GPU ms | 3.676→5.487 | 3.019→3.652 |
| 降噪 GPU ms | 0.254→1.360 | 0.483→1.795 |
| 提交帧时间 P99 ms | 41.237→41.222 | 187.352→92.247 |

AS 更新耗时下降约 80.3% / 93.4%，整帧 GPU 耗时下降约 15.3% / 23.0%。追踪和降噪本身的耗时有所增加，以上为整帧实际测量结果。运行退出码 0、断言 0、着色器编译失败 0。

同机位 RGB MAE（8 位颜色，包含动态粒子及动画差异）全画面为 3.135/255，屋顶局部为 1.133/255，前景人物局部为 3.048/255，地面局部为 0.046/255。横移后返回同一机位的全画面 MAE 为 3.275/255。截图中角色、服装、木屋和光影仍然完整。基准及新截图、CSV 数据位于 `solutions_cmake/pt-testlevel-4090/cross-platform-dxr-game/002-dxr` 与 `solutions_cmake/pt-testlevel-4090/native-linux-gamesdk-v2/008-dxr-dynamic-after`。

## Linux Vulkan 运行时改造

本轮完成原生 Linux GameLauncher、CryGameSDK、CryRenderVulkan 及游戏运行时模块的 Clang 构建。此前完整游戏启动和渲染暴露的问题如下。

| 问题 | 修复 |
| --- | --- |
| CPU 数量超过固定处理器数组，受限 CPU 集合识别错误 | Linux 使用进程 affinity 过滤 CPU，处理器表使用连续索引，避免数组越界与无效移位 |
| 资源目录大小写不同导致默认字体及环境配置读取失败 | 在 Linux 按实际绝对文件路径解析大小写 |
| 本地着色器编译入口只允许 Windows | Linux Vulkan 支持启动原生 DXC，传递结构化参数，为每个编译任务使用独立临时文件 |
| Windows 的 Vulkan 缓存记录可能与 Linux 解析数据不一致 | 独立 Linux Vulkan 缓存目录，检查 SPIR-V 缓存及着色器依赖索引，无效记录重新生成 |
| Vulkan Adapter 未提供显存容量 | 读取物理设备标识和内存堆容量，恢复纹理流送内存池 |
| Linux 默认选用旧的最小图形管线，常规场景产生断言 | Linux 默认选择当前标准图形管线 `r_graphicspipeline=3` |
| Linux SDL_mixer 缺少已编译的音频格式入口 | 启用已有编解码器接口和运行时相关依赖 |
| Linux 截图返回成功时未执行纹理 GPU 读回，PNG 写出也未启用 | 接通原有 Vulkan staging 读回，处理 BGRA/RGBA 通道顺序，使用 libpng 写出 PNG，仅限 Linux Vulkan |
| 光追材质读到无效纹理数据 | Linux Vulkan 的 CPU 低分辨率纹理副本使用 BC1–BC7 解码，解码失败清除无效纹理数据，正常 GPU 纹理上传继续使用现有流程 |
| 较新 Clang 的诊断与历史 SDK 链接文件导致构建失败 | Linux 编译配置保留特定旧源码诊断为 warning，修复实际错误、ncurses 头文件和 ELF 库部署 |

本地 Vulkan 着色器编译使用 [DXC 1.8.2505.1](https://github.com/microsoft/DirectXShaderCompiler/releases/tag/v1.8.2505.1)。引擎优先读取 `Tools/RemoteShaderCompiler/Compiler/SPIRV/V006/dxc/linux_x64/bin/dxc`，亦支持系统 `PATH` 中的 `dxc`，应随开发环境准备对应的 Linux 本机编译器。着色器编译失败不写入有效缓存，下一次可重试。

Linux Vulkan 使用 [bcdec 0.985](https://github.com/iOrange/bcdec/tree/80859ed3b7afb1c527a2a99d70c61457bea72d0c) 作为既有 Squish CPU 解码路径的替代，保留上游 MIT/Unlicense 许可证。原来 Linux 禁用 Squish 后 `DXTDecompress` 直接返回失败，而低分辨率纹理副本仍被当作已解码数据，导致硬件和软件路径追踪的材质发黑。新增解码入口通过 BC1、BC3、BC4、非 4 倍数尺寸边缘及截断数据拒绝的独立 Clang 测试。

另外，AI 战斗测试触发了 `SampleAddAnimPart::Execute` 的归一化时间断言。诊断记录显示 CAF 1423 的持续时间为 `0.799999952` 秒，在 30 Hz 采样末帧由合法的时间 `1.0` 产生 `1.00000012`。在生成全身及局部动画采样命令时，将量化后的关键帧时间限制到该动画真实时长，保留采样断言。此数值修正只改变超出动画端点的样本。

## RTX 4090 原生 Linux GameSDK 实测

使用同一 testlevel 测试副本，60 个处于非隐藏状态的 Human 实体（由实体迭代器统计），1920×1080 输出，光追内部 1920×1080、每帧 1 spp、4 次反弹、0 EV、HUD 与粒子保留。固定机位和约 2.5 米横移使用同一 `PT_SET=20` 测试程序，固定游戏时钟并暂停 AI 更新。服务端 NVIDIA 物理设备标识为 `10de:2684`，16 个可用 CPU，Ubuntu 22.04 宿主使用独立的 glibc 2.39 测试运行时执行原生 ELF（构建环境 Ubuntu 24.04）。现场没有能够向 RTX 4090 正常呈现 Vulkan WSI 的桌面，因此使用临时的离屏交换链测试变体。GameLauncher、GameSDK、Vulkan 渲染与硬件光追均实际运行，正常窗口呈现及用户输入交互仍需单独验收。离屏交换链代码仅用于测试构建。

下表 FPS 为阶段内提交帧数除以阶段实际时长，GPU 时间为整帧有效 GPU 时间中位数，P99 为提交帧时间的第 99 百分位。实时追踪的提交帧率可能高于新光追帧率，因而两者分别记录。复用开关为照明后端共享的通用渲染数据和阴影绑定优化。

| 模式 | 复用 | 静止 FPS | 静止 GPU ms | 横移 FPS | 横移 GPU ms |
| --- | --- | ---: | ---: | ---: | ---: |
| 纯光栅 | 关 | 51.01 | 17.92 | 55.17 | 15.91 |
| 纯光栅 | 开 | 69.36 | 13.52 | 73.73 | 12.39 |
| Vulkan 硬件光追 | 关 | 39.16 | 25.37 | 36.48 | 22.07 |
| Vulkan 硬件光追 | 开 | 51.11 | 19.29 | 45.25 | 19.30 |
| Vulkan GPU 软件光追 | 默认 | 5.75 | 172.45 | 10.07 | 89.52 |

硬件实时追踪复用开启时的新光追帧率为 51.11 / 39.47 FPS，AS 更新中位耗时为 2.169 / 2.116 ms，BLAS 更新数量中位数为 15 / 14，几何共享部分中位数为 58。横移提交帧 P99 为 101.03 ms。软件追踪的新光追帧率为 5.75 / 5.26 FPS，AS 更新时间为 3.180 / 3.137 ms。软件模式可运行完整场景，恢复真实材质后的射线着色仍有较高计算成本。原生硬件追踪使用内置时空降噪，Linux NRD 运行时不在本轮测试配置内。

材质修复后的原生 Vulkan 硬件画面与 DXR 同机位的亮度一致性明显改善。以截图实际 RGB 转亮度（0–255）统计，同一区域的屋顶由 27.69 恢复为 120.35（DXR 119.10），前景人物由 34.98 恢复为 107.73（DXR 108.71），地面由 77.24 恢复为 247.42（DXR 247.34）。人物姿态、粒子与时域历史存在帧间差异。原始画面见 `016-native-hardware-image`、`020-native-hardware-final` 和 `008-dxr-dynamic-after`。

以上三组运行全部保持 60 个人物，着色器编译失败 0、断言 0、进程退出码 0。原生纯光栅超过 60 平均 FPS，原生 1080p 硬件光追仍未达到稳定 60 FPS。日志仍有高规格 CVar 组配置缺项与关卡卸载纹理引用警告。音频使用 dummy 驱动验证模块加载，实际音频播放尚未验收。

### 动态战斗验收

继续用同一原生 Linux GameSDK 执行 `PT_SET=18` 的 AI 战斗，启用游戏时钟、AI 更新、角色动画、粒子、第一人称武器和 HUD，由测试插件产生步行、横移、视角变化、射击和换弹等游戏输入。最终 12.013 秒动态战斗阶段统计提交 395 帧，平均 32.88 FPS，新光追 30.55 FPS，整帧 GPU 时间中位数 24.96 ms、AS 更新中位数 2.599 ms、提交帧 P99 183.25 ms。玩家生命值从 1000 下降至 339，随后复活；开始与结束均为 60/60 个未隐藏角色。战斗阶段与退出全程断言 0、着色器编译失败 0、进程退出码 0。画面保留武器和 HUD，高频动态区域的低采样噪点和帧时间波动仍可见。

首次同类战斗发生 25 次动画采样断言，带诊断的第二次验证记录 31 次。修正 30 Hz 取样端点后，最终测试 0 次，原断言仍存在。动态战斗截图 `023-native-combat-final/combat_path_frozen.png` 在结束后锁定相机的第 16 帧抓取。该阶段之前的战斗性能与输入记录保留在 CSV。

## 回归与原始记录

本机 RX 550 的 D3D12 GPU 软件追踪通过透明裁切、流式变形、可见性和 HDR 测试。完整 Windows D3D12 纯光栅 60 人物运行完成，输出四张截图，进程退出码 0，无断言。最终动画模块使用 Windows Profile 配置重新构建成功，重新执行了 8 秒纯光栅战斗，开始与结束均为 60/60 个未隐藏角色，断言 0，进程退出码 0。DXR 优化代码仅在硬件光追运行时调用，Linux 渲染适配针对该平台。

原始性能日志位于本地忽略的构建目录 `solutions_cmake/pt-testlevel-4090/native-linux-gamesdk-v2`，最终有效截图和测量分别保存在 `020-native-hardware-final`、`021-native-raster-final`、`022-native-software-final`、`023-native-combat-final`。初次材质诊断及动画取样诊断分别为 `016-native-hardware-image` 和 `018-native-animation-diagnostic`。独立 DXR 验证日志位于 `solutions_cmake/pathtracing-vulkan/dxr-dynamic-4090/dxr.log`，RX 550 软件光追和完整光栅记录位于 `solutions_cmake/pathtracing-vulkan/dxr-dynamic-local-software.log`、`dxr-dynamic-rx550-raster/DX12-raster` 和 `dxr-dynamic-rx550-combat-final/DX12-raster`。基准数据见 [桌面渲染后端光追与场景提交适配](PathTracing_CrossBackend.md)。

正式 Linux Vulkan 渲染器、CryAnimation 与 Windows CryAnimation Profile 二进制均已重新构建。正式 Linux Vulkan 和 CryAnimation 二进制检查未含离屏测试标记与临时动画诊断标记。现场测试结束后清理隔离运行环境。
