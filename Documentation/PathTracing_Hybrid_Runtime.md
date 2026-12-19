# 实时光追游戏渲染管线

分支 `codex/character-runtime`，基线提交 `85c7fbe4`。本轮对应动态几何、混合渲染、着色器缓存和整帧调度四项引擎改造。上一轮现场 RTX 4090 数据保留，本轮使用本机 Windows RX 550 验证。相关资源和关卡使用 testlevel 的测试副本。

## 1. 当帧动态几何

渲染对象、附件实例、网格、材料以及实际索引区间共同确定动态几何的身份。骨骼动画读取当前姿态，支持线性与双四元数蒙皮以及额外四路权重。CPU 顶点动画、布料和其他动态顶点流读取最终顶点、UV 与切线法线。GPU Compute Skinning 和 Morph 在变形阶段完成后读取当帧输出，合并拷贝后统一等待。缺少切线输出时依据当前三角面重建法线。相同拓扑使用 refit，附件显隐独立更新，拓扑不匹配时保留光栅帧并准备新结构。

关键实现位于 `GraphicsPipeline/PathTracingStage.cpp`、`ComputeSkinning.cpp`、`PathTracing/Realtime.hlsl` 和 `PathTracing/ComputeLive.inl`。GPU 最终顶点接入目前经过 CPU 可见的 staging buffer。直接共享变形 GPU 缓冲区可以继续降低成本。

## 2. 混合渲染

实时 Vulkan 与 D3D11 Compute 模式支持 `r_PathTracingHybrid 1`。实时积分器输出线性 RGBA16F HDR；合成进入原有场景 HDR 目标，复用色调映射、曝光和后处理。第一人称近景保留原有光栅深度和材质。水、粒子、透明特效、后处理叠加和 HUD 延续各自的绘制阶段。无法取得当前视角的光追画面时，原有光栅流程提供反馈。

近景深度掩码来自引擎本身的近景物体绘制列表。分块光照继续构建完整透明物体光源列表，近景专用着色器仅执行掩码内的延迟光照。无光栅照明需求的视图可以省去被光追覆盖的光栅世界延迟光照。`r_PathTracingHybrid 0` 可切回原实时路径的画面输出。`r_PathTracing 0` 仍是纯光栅入口。

## 3. Vulkan 缓存与预热

- 回传旧 Vulkan 缓存中，108 个能够与缺失请求明确对应的条目记录了失败的着色器编译结果。新版本拒绝写入失败结果，允许后续成功结果替换旧条目，并验证缓存数据的 CRC 和 SPIR-V 头。
- Windows Vulkan 的驱动管线缓存按 vendor、device、driver 和 pipeline cache UUID 匹配，存放于 `%USER%/Shaders/Cache/Vulkan/Pipelines/`。使用共享设备的实时光追复用渲染器管线缓存。后台建立的私有设备会话在完成管线构建时即可发布缓存供后续会话使用。
- `Tools/CryVersionSelector/vulkan_shader_cache.py` 可从记录的完整 Vulkan 请求列表构建私有缓存。程序文件校验会检查请求对应的着色器程序是否实际生成，包括资源布局编码的请求。示例命令 `python Tools/CryVersionSelector/vulkan_shader_cache.py --shader-list <shaderlist.txt> --work <new-work-directory>`。
- 本机离线 ShaderCacheGen 处理现场返回的 6 个请求。冷缓存生成 3 个程序中的 6 个变体，耗时 1.44 秒。重用该缓存再次执行，编译数为 0，耗时 0.04 秒。着色器预编译进程的空设备退出访问已修复。
- 新近景着色器的首轮测试揭示 CryFX 预处理使原有 Tiled 光照技术缺失。调整条件布局后重新生成普通 Tiled 与四种 Static DDGI 技术的普通、近景变体，10 个请求均完成编译。旧着色器仍需要按新源码 CRC 重新生成一次缓存。

## 4. 整帧调度

光追在 Compute Skinning 完成后使用当前数据提交。独立深度、光源列表和阴影工作在管线等待光追结果之前记录。共享光追图像的等待集中在合成所需的命令提交处。动态分辨率控制结合实际帧间隔及光追 GPU 时间。由实际视图、物体材质和开发者配置决定走哪条路径。

## 5. 验证范围

Windows Profile 的 D3D11、D3D12、Vulkan 渲染器和路径追踪核心通过构建。RX 550 的 `CryPathTracingTest --compute` 通过，涵盖固定射线结果、实时相机移动、变形几何、附件显隐、额外蒙皮权重及 HDR 高亮输出测试。

### 本机 Vulkan 光栅冷、热缓存

使用同一 QA 项目和 RX 550，纯光栅，1280 × 720，待异步编译队列连续 3 秒为零后开始计时。

| 项目 | 冷缓存 | 热缓存 |
|---|---:|---:|
| 全局着色器缺失 / 编译次数 | 316 / 316 | 0 / 0 |
| 驱动管线缓存启动字节数 | 0 | 1,166,524 |
| 正常退出保存字节数 | 1,166,524 | 1,171,504 |
| 启动至光栅就绪（秒） | 103.76 | 29.81 |
| 光栅测量段整帧 GPU 中位数（ms） | 31.83 | 29.50 |
| 进程退出码 | 0 | 0 |

冷启动包含资源编译及着色器编译。启动时间差为这两次完整运行的结果，不能单独归因于管线缓存。两次均看到了完整的木屋、地面、人物和正常阴影。旧版光栅的严格同姿态、同曝光性能差异需要成对复测。

### 本机 D3D11 软件实时光追

视口 1280 × 720，内部追踪分辨率 640 × 360，1 spp，4 次反弹。在同步编译的首次验证中，真实游戏输入段 21.08 秒内提交并完成 14 个新光追帧（0.66 FPS）。相机最大位移 7.66 米。整帧 GPU 耗时中位数 1,248.40 ms。日志确认首次匹配 850 个动态绘制实例，122 个当帧 CPU 变形顶点流，GPU Morph 回读字节数为 0。该段仅有一次初始全场景构建，其后的动态更新均使用 refit。第一人称手枪、人物、木屋及 HUD 在混合画面中同时可见，关闭光追后恢复完整光栅场景。首次切换到首个有效光追帧约 43.52 秒，期间还包含实际着色器冷编译与结构准备。

最终 DLL 与新版 QA 探针的热缓存复测恢复引擎默认异步编译策略，25.00 秒内完成 82 个新光追帧（3.28 FPS），实际相机最大位移 19.58 米。整帧 GPU 中位数 93.18 ms、P95 1,217.99 ms。初次匹配 857 个动态绘制实例，122 个 CPU 顶点流。继续保持一次初始场景构建，总 refit 计数到 88。首个有效光追帧在切换后 4.46 秒生成。运行过程中仍记录 47 次新组合缺失及编译。画质与帧率随人物动画和视线显著变化，两轮游戏输入的实际路线也不同，这些数据用于功能验收和诊断。

复测使用 `Documentation/Benchmarks/Realtime60/ProbeBench.cpp`。可选参数 `PT_HYBRID=1`、`PT_HUD=1`、`PT_SHADER_QUIET=1`、`PT_CAPTURE_HYBRID=1`、`PT_SET=6`、`PT_MAXFRAMES=6`、`PT_BACKEND=7`、`PT_W=640`、`PT_SPP=1`、`PT_BOUNCES=4`、`PT_SECONDS=25`、`PT_SHADER=0`。具体构建方式见[验证工具说明](Benchmarks/Realtime60/README.md)，同时设置 `PT_DIR` 和 `PT_LOG` 保存截图与原始帧数据。

旧有 D3D11 `DriverD3D.cpp:3388` 渲染阶段退出断言在本机仍曾出现，进程退出码为 0。本轮中间测试中出现过一个新增的已退役场景节点访问错误。动态分类已改为当前帧的渲染对象、网格标记和附件数据，最终游戏回归未出现该访问错误。

本地原始记录保存在 `solutions_cmake/pt-compute/hybrid-game-640-verified`、`hybrid-game-640-release-warm`、`hybrid-vk-raster-cold`、`hybrid-vk-raster-warm` 及 `solutions_cmake/pt-testlevel-4090/live60/hybrid-prewarm-final` 下。

本轮未连接现场 RTX 4090。硬件光追的实际 60 FPS 帧率、复杂人物服装和头发的 GPU 变形实时性能，以及完整粒子特效组合留待取得相应实测数据后验收。

后续本机人物 GPU 变形、粒子及退出资源生命周期的修复和计时见[专项回归记录](PathTracing_Character_Particles.md)。
