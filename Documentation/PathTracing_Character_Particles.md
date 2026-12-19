# 实时路径追踪人物变形与粒子回归

分支 `codex/character-runtime`，基线 `416a484a`。本轮使用本机 Radeon RX 550（4 GB）和 Windows x64 Profile。测试在 GameSDK 的 testlevel 资源副本中进行，Joy、A01、Studio 的测试实体及粒子由 ProbeBench 临时创建。

## 1. GPU 蒙皮及 Morph

- 强制 Compute Skinning 的基线中，附件绘制选择了 GPU 蒙皮，资源加载却没有建立对应的骨骼权重缓冲区。渲染网格内部还把输入标志 `FSM_USE_COMPUTE_SKINNING` 与法线流内部标志混用。修复加载和绘制之间的配置一致性，为 Compute Skinning 使用独立内部标志。
- 八权重附件按骨骼映射生成独立的 GPU 权重上传数据。排队上传时持有自己的一份额外四权重数据，保持共享源数据，保留普通顶点蒙皮的权重流。
- Compute Skinning 输出按照实际顶点数量分配。记录准备和变形的帧号、网格及活跃 Morph 数，光追只消费当前帧的有效结果。双四元数统一符号，支持原附件的线性蒙皮标志，并处理零权重和退化切线。
- 一个阶段将所有需读取的附件复制至同一个 staging buffer，再等待和读取一次。多个材质引用同一附件时共享其变形流。提交光追场景前验证全部流，缺失或分配失败时保留光栅帧，后续帧允许重试。

基线强制 GPU 蒙皮时，纯光栅人物身体缺失，初次匹配只有 247 个绘制实例，610 个动态绘制实例未绑定，GPU 顶点回读为 0，80 秒内未能进入实际光追帧。修复后人物身体、衣物和附件重新可见，GPU 变形数如下。

| 测试 | GPU 附件 | 顶点 | 活跃 Morph | 匹配/未绑定 | 首次回读大小 | 同步回读耗时 | 批次数 |
|---|---:|---:|---:|---:|---:|---:|---:|
| 原 testlevel，强制 GPU | 305 | 1,940,349 | 0 | 857/0 | 155,227,920 B | 154.339 ms | 1 |
| 三人物、全分辨率粒子，强制 GPU | 319 | 2,400,410 | 16 | 908/0 | 192,032,800 B | 175.762 ms | 1 |
| 三人物、半分辨率粒子，默认蒙皮 | 4 | 124,110 | 16 | 908/0 | 9,928,800 B | 4.261 ms | 1 |

默认蒙皮保留普通附件的骨骼蒙皮路径，Studio 身体、服装和头发使用其 CDF 指定的 Compute Skinning。测试在固定相机下将实际形态通道权重从 0.25 改为 0.60，随后恢复动画时间。A01 的 `model_portrait_a01_Scene` 与 Joy 的 `crouch_tac_idle_planning_rifle_3p_01` 均成功播放，Studio 的 16 个实际通道进入 GPU 变形（包含表情、体型、服装和头发通道）。测试用 Studio CDF 未检出可播放的骨骼动画，本轮以其形态编辑做验证。默认蒙皮的半分辨率粒子测试仅建立一次场景结构，其后累计 35 次 refit，光追帧没有未匹配的实例。

## 2. 粒子与透明特效

融合 HDR 画面后继续执行原有透明粒子、折射、半分辨率合成、距离云及前景绘制阶段。混合模式按透明绘制列表的连续区间提交时，部分折射解析现在会将原列表分段与实际请求区间取交集，避免同一透明项被重复提交。粒子网格的软交界、半分辨率及顶点拉取标记参与分类，通用材质的折射效果也保留原光栅阶段。已有玻璃的光追材质路径仍按原逻辑处理。

使用 GameSDK 自带的 `tech_examples.Simple.Smoke`、`tech_examples.Tail.Sparks`、`smoke_and_fire.VS2_Fire.smallfire_base` 和 `tech_examples.Simple.SingleWhite` 四个特效，固定随机种子。机械核查四个发射器均创建成功；同机位光栅和混合画面观察到烟雾，折射项和粒子绘制列表在光追激活时均有提交。

| 粒子模式 | 光追透明项 | 光栅透明项 | 粒子元素 | 折射项 | 半分辨率列表项 |
|---|---:|---:|---:|---:|---:|
| 全分辨率，强制 GPU 蒙皮 | 61 | 80 | 12 | 4 | 0 |
| 半分辨率，默认蒙皮 | 64 | 73 | 8 | 4 | 4 |

这里统计的是首次激活时的实际渲染列表项，可能包含一个发射器的多个绘制项。半分辨率测试显式设置 `r_ParticlesHalfRes=2`。尚未逐项验证所有 GPU PFX2 模块、流体粒子和极端透明排序组合。

## 3. D3D11 退出与资源生命周期

初次记录 `RT_EndFrame` 的阶段掩码为 `0x1e`，退出时递归层为 1，缺少 BeginFrame。`CLevelSystem::UnLoadLevel` 在退出阶段额外提交了一次 EndFrame。普通重载复测也触发相同断言，此时 `quitting=0`。延迟的 `map` 指令由系统更新中的控制台处理，此时主循环已开始当前帧；关卡卸载中再次结束帧与主循环的 RenderEnd 重复。Windows D3D11 的关卡卸载现统一排空已有的渲染命令，由系统主循环管理帧边界；阶段完整性断言和错误掩码记录继续保留。

第一轮修复后又触发 `DeviceObjects.h` 的 `m_ComputePsoCache.empty()` 断言。原因是 Compute Skinning 实例仍持有 PSO，设备工厂先于实例释放。实例和着色器引用现在在管线与设备工厂重置前释放。ComputeSkinning 与 UI2D 的着色器按其实际所有者使用普通引用计数，退出时释放对应引用。`EF_SYSTEM` 的 Release 本来不会减少引用计数，不能用于这种生命周期。

强制 GPU 全分辨率组合测试退出码 0，两处断言均消失。随后默认蒙皮半分辨率与全分辨率组合测试退出码 0，阶段与 PSO 断言均为零，着色器泄漏警告也为零。最后的 640 × 360 全分辨率复测确认 12 个粒子元素、4 个折射项、16 个 Morph 及 30 次 refit；这一轮与其他后端的编译有时间重叠，用于功能回归。

针对普通重载补充修复后，以纯光栅重新加载 testlevel 两次，三次关卡加载均完成，最终正常退出（退出码 0），阶段断言、PSO 断言和着色器泄漏警告均为零。原始记录为 `character-exit-raster-reload`（修复前）和 `character-exit-raster-reload-fixed`（修复后）。

另外以 `r_ComputeSkinning=2` 强制 GPU 蒙皮，再重载一次 testlevel。两次关卡加载均完成，第二次的光栅截图仍显示完整的人物身体，退出码 0，阶段断言、PSO 断言和着色器泄漏警告均为零。原始记录为 `character-exit-compute-reload-fixed`。

## 4. 本机计时

1280 × 720 视口，实时光追 1 spp、4 次反弹。采用阶段 2 的完成数与提交数较小者除以实测时间。GPU 整帧中位数使用引擎 RPP 统计，回读数据来自首次匹配的独立 CPU 可见缓冲区同步计时，不能与整帧 GPU 数值直接相加。

| 测试 | 内部追踪尺寸 | 计时段 | 实际光追帧率 | 整帧 GPU 中位数 | 返回光栅提交帧率 |
|---|---|---:|---:|---:|---:|
| 原 testlevel，强制 GPU | 640 × 360 | 10.68 s | 0.94 FPS | 1,170.72 ms | 12.36 FPS |
| 三人物、全分辨率粒子，强制 GPU | 480 × 270 | 14.04 s | 0.93 FPS | 1,189.65 ms | 11.18 FPS |
| 三人物、半分辨率粒子，默认蒙皮 | 640 × 360 | 28.64 s | 0.98 FPS | 956.32 ms | 27.51 FPS |

前两组为强制所有附件采用 GPU 蒙皮的压力测试，第三组为引擎的默认选择行为。分辨率、粒子列表和人物摆放不同，不能将帧率差直接归因于某一修复。第三组的动画恢复段 21.41 秒内完成 19 个实际光追帧。RX 550 的全场景软件光追仍然很慢，GPU 变形流目前经过 CPU 可见回读，尚未完成独立光追设备之间的变形缓冲区共享。

## 5. 复现与原始记录

本轮的 CryAction、CryAnimation 与 Windows D3D11、D3D12、Vulkan 渲染器 Profile 构建通过。D3D11 ComputeSkinning 着色器独立预编译完成 4/4 个组合，包含普通 Deform、预 Morph Deform、TriangleTangents 和 VertexTangents。本机 `CryPathTracingTest.exe --compute` 退出码为 0，软件 GPU 光追能力、间接光遮挡与反遮挡、取消和重启等回归通过（`character-core-compute-test.log`）。其他后端的实际运行和硬件光追留待相应设备测试。

使用 [Realtime60 验证工具](Benchmarks/Realtime60/README.md)，设 `PT_SET=16`、`PT_MAXFRAMES=2`、`PT_BACKEND=7`、`PT_HYBRID=1`、`PT_CAPTURE_HYBRID=1`、`PT_SHADER_QUIET=1`、`PT_SHADER=0`。可选 `PT_COMPLEX_ACTORS=1`、`PT_MORPH=1`、`PT_PARTICLES=1`、`PT_PARTICLE_HALFRES=2`、`PT_FIXTURE_NEAR=1`、`PT_ANIMATE_LIVE=1`。若要压力测试，则在项目副本启动前将 `r_ComputeSkinning`、`r_ComputeSkinningMorphs`、`r_ComputeSkinningTangents` 设为 2；默认测试保持引擎值。QA 专用模型路径依赖本地 GameSDK 与 Studio 测试资源。

原始帧表、日志和固定机位截图位于 `solutions_cmake/pt-compute/complex-gpu-baseline`、`complex-gpu-fixed-first`、`complex-gpu-particles-full`、`complex-gpu-particles-half`、`complex-gpu-particles-final` 和 `complex-gpu-shader-cook`。原始数据使用本地独立输出目录，不随引擎源代码复制大型截图与模型资源。本轮没有访问现场 RTX 4090。
