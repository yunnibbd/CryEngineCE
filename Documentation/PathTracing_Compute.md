# Win64 GPU 软件路径追踪与 RX 550 验证

2026-12-18 · `codex/character-runtime` · 基线 `7299e991` · Windows x64 Profile

## 如何选择

- **调节画质并保存**。新版 [环境编辑器](PathTracing_Environment.md) 可选择 GPU Compute、视口原生尺寸、底色贴图上限、静帧降噪和采样数。下表沿用当时的控制台配置和测试数据。
- **保存高质量静帧**。在 Sandbox 的 Display Options → Path Tracing 选择 Auto，或在 GameLauncher 控制台执行 `r_PathTracing 1`。D3D 视口依次尝试 DXR、Vulkan Ray Query，Vulkan 视口交换前两项的顺序。两种硬件路径都不能完成时，尝试 GPU Compute，最后用 CPU。
- **在本机看细节**。建议把 `r_PathTracingWidth` 设为 1280，`r_PathTracingSamples` 设为 32。等日志出现 `Display 32/32 spp` 再看。较大的图或细小金属边缘可试 64。默认采样宽度 640、16 spp 保持原值。4 或 8 spp 适合检查构图。
- **比较设备**。`r_PathTracing 6` 强制 GPU 软件追踪，`2` 强制 CPU，`3` 强制 DXR，`4` 强制 Vulkan Ray Query。强制模式失败时保留光栅并记录失败。日志中的 Device 才是实际设备。固定 Vulkan UUID 的调用仅尝试指定设备，自动模式允许回到 CPU。
- **继续游玩**。`r_PathTracing 0` 保留原有光栅和 GI，仍为默认值。模式 5 仍是 [Vulkan 实时硬件路径追踪](PathTracing_Realtime.md)。模式 1、2、3、4、6 都是渐进静帧。移动相机或改变配置会使旧结果失效。角色动作、材质和灯光变化后，可修改 `r_PathTracingRefresh` 重新采集。
- **VirtualStudio**。重建独立插件后，Atelier 的「影调」可选自动、仅 GPU 软件追踪和仅 CPU。进度栏显示实际设备。新协议仅在插件报告兼容版本后发送，原有的 20 字节请求仍用 CPU 和原始采样序列。

## 同机位结果

i7-12700F、Radeon RX 550 4 GB、驱动 31.00.12029.10015，GameLauncher D3D11，GameSDK 独立测试副本的 testlevel。1280 × 720，High，关闭垂直同步和帧率上限，隐藏 HUD，固定 12 点，静帧 −1.72 EV，路径长度上限 4。相机 (522.85181, 496.46121, 33.64980)，方向 (−0.544418, 0.832275, −0.104528)，垂直视场角 55°。初始化时固定步长 1/30 秒，330 帧后停止推进游戏时间并恢复实际帧计时。各阶段逐帧校验同一相机，所有静帧采集均为 2,909,056 个三角形、25 个材质、23 个有贴图，跳过 1 个网格项。

| 任务 | 首张预览 s | 完成 s | 视口上屏 FPS | GPU 追踪区间 ms | 相对 GPU 128 spp 的 MAE / 255 |
|---|---:|---:|---:|---:|---:|
| GPU 软件 8 spp，首次进入 | 3.21 | 5.68 | 22.52 | 2831 | 0.9244 |
| CPU 8 spp | 3.64 | 5.23 | 45.13 | — | 0.9242 |
| 自动 8 spp，选中 Compute | 2.82 | 5.32 | 27.44 | 2836 | 0.9244 |
| GPU 软件 8 spp，再次采集 | 2.27 | 4.73 | 25.98 | 2805 | 0.9245 |
| GPU 软件 32 spp | 2.34 | 13.07 | 18.29 | 11125 | 0.4320 |
| CPU 32 spp | 3.79 | 9.43 | 40.41 | — | 0.4321 |
| GPU 软件 64 spp | 2.31 | 23.98 | 16.68 | 22001 | 0.2437 |
| GPU 软件 128 spp | 2.28 | 45.71 | 14.53 | 43779 | 参考 |

从请求到目标采样完成的墙钟时间包含静止等待、场景采集、BVH、上传和累积，未包括随后截屏。首张预览计至第一次 Display。FPS 按 PresentMon 的实际显示事件计数，包含重复显示同一累积结果的帧。GPU 追踪区间用专用 D3D11 设备时间戳，包含队列等待和中间回读间隙，不代表单独着色器的执行时间。CPU 追踪无对应 GPU 时间戳。原始表另列视口每帧 GPU 时间。32 spp 下 CPU 约 0.106 张成片/秒，GPU 约 0.077 张成片/秒。此卡计算与光栅共用 GPU，自动选择按能力排序，不保证成片最快。

[逐项计时](Benchmarks/SoftwareCompute/testlevel.csv) · [同机位画质](Benchmarks/SoftwareCompute/quality.csv)

## 噪点来源与验证

1. 旧手枪材质启用了 AlphaGlow 和 `GlowAmount=4`。[旧材质转换](../Code/CryEngine/Cry3DEngine/MaterialHelpers.cpp#L806)沿用漫反射贴图作为发光贴图，并把旧参数转换为 640。过去的快照直接使用此值，遗漏了 [发光单位换算](../Code/CryEngine/RenderDll/Common/Shaders/ShaderResources.h#L104) 和 [Illum 发光遮罩](../Engine/Shaders/HWScripts/CryFX/Illum.cfx#L599)。整把枪都向附近衣物贡献极亮的间接光。捕获到的 128 × 128 贴图只有 26 个像素的 Alpha 非零。
2. 软件路径按材质取 `GetFinalEmittance()`，此例为 64，再按命中点 UV 双线性采样独立的线性 RGB 和 Alpha。发光遮罩不改变不透明表面的可见性。已指定但尚未就绪的遮罩暂不贡献光，避免整件物体发光。使用单独的 16 MiB 遮罩预算，保持原有漫反射预算。预览近似使用默认 EmittanceMapGamma 1，尚未模拟自定义曲线和所有贴图变换。
3. 低采样下的轮廓颗粒另有来源。CPU 和 GPU 软件预览使用逐像素数字移位的二维 Sobol 子像素采样。路径反弹的随机序列、曝光和 5 × 5 显示滤波参数不变。离线 API 通过 `Settings::stratifySoftwareCamera` 显式启用。没有按关卡、物体名或亮度阈值修改渲染结果。

固定快照复核用了另一轮 testlevel 采集，3,001,696 个三角形，曝光 −1.7165 EV。原始 8 spp 回放与采集当时的引擎截图 RGB 逐像素一致。在 (552,282) 起的 208 × 158 区域取第一条相机射线命中同一裤料、3 × 3 邻域亮度中值低于 120 且自身高出 55 的 121 个位置。保持这些位置和原邻域阈值不变，仅修正发光单位后剩 13 个，再启用遮罩后剩 11 个，最后启用分层采样后剩 6 个。该数字只描述原有亮点，不统计其他位置的新亮点。

[独立回放对照](Benchmarks/SoftwareCompute/replay.csv)固定同一份几何、曝光和材质，用修正单位及遮罩后的 256 spp 作为参考图，参考种子另加 104729，避免与测试图共用采样前缀。下表统计人物矩形内绝对亮度误差超过 30/255 的像素。既包括孤立噪点，也包括细边缘采样误差。

| 每像素样本数 | 修正单位和遮罩，保留随机采样 | 再启用分层采样 | 启用分层后的矩形 MAE / 255 |
|---|---:|---:|---:|
| 8 | 1518 | 1088 | 2.405 |
| 16 | 922 | 563 | 1.839 |
| 32 | 524 | 288 | 1.409 |
| 64 | 312 | 138 | 1.090 |

完全未修复的 8 spp 为 1814 个，矩形 MAE 为 2.986/255。启用全部改动后超阈值像素减少 40.0%。同一组 8 spp 的全图 MAE 从 1.254 降至 1.066，亮度 SSIM 从 0.97083 提升到 0.97992。独立回放只测画质，速度采用前面的引擎实测。

主测试另用同进程 GPU 128 spp 作为参考。人物矩形 (528,240) 起 480 × 336，含部分背景。8、32、64 spp 下亮度高出参考超过 30/255 的像素分别为 441、10、0。该参考与低采样共享样本，仍存在统计相关性。相同采样数对比 CPU 和 GPU，8 spp 的 RGB 平均绝对误差 0.003122/255，32 spp 为 0.002957/255，后者亮度 SSIM 0.9999908。SSIM 用 8 × 8 非重叠窗口，亮度按 0.2126 R + 0.7152 G + 0.0722 B 计算。

## 光栅与兼容性

对照使用改动前保留的 D3D11 DLL。旧版纯光栅、新版进入前、新版返回后、旧版纯光栅各 5 段，每段 120 帧。每组中位绘制调用数均为 2691。四组上屏 FPS 中位数依次为 50.91、48.88、49.34、46.51。合并各自 10 段后的中位数为旧版 48.76 FPS、新版 49.20 FPS，视口 GPU 时间为 20.45、20.31 ms。旧版本身跨进程波动较大，本轮未观察到持续的纯光栅退化。未锁定模拟步长的早期独立运行曾测到 49.18 和 41.52 FPS，不能据此归因于 Compute。

- 强制 DXR 和 Vulkan 均按预期拒绝，保留光栅。2048 spp 在第 1 次采样后取消，再启动 8 spp 成功。仅 CPU 的独立构建也验证了两种自动模式回退、强制 Compute 拒绝。D3D11、D3D12、Vulkan 和 Sandbox 已构建。既有 10 个 DXIL / SPIR-V 生成头文件与改动前 SHA-256 一致。RX 550 无硬件光追，本次没有执行硬件出图或 Sandbox 界面操作。
- [摄影棚](Benchmarks/SoftwareCompute/atelier.csv)用 Ensemble、640 × 360、4 spp 验证。608,043 个三角形、65 个材质、6 个光源。自动与强制 GPU 输出完全相同，新协议 CPU 参考平均误差 0.00516/255。旧协议正常返回 CPU，保留旧随机序列。表内 0 表示旧请求。逐张上传后未再触发原先 382,205,991 字节的临时贴图分配日志。
- [独立房间测试](Benchmarks/SoftwareCompute/room.csv)交替运行四轮，640 × 360、8 spp。GPU 总时间中位数 1067.74 ms，CPU 817.13 ms，首轮两图 MAE 0.000203/255。
- D3D11 GameLauncher 退出码均为 0。退出时在[帧阶段检查](../Code/CryEngine/RenderDll/XRenderD3D9/DriverD3D.cpp#L3388)记录到 `eRP_AllRenderPhases` 断言，旧 DLL 纯光栅两轮同样出现。未修改退出流程，也未屏蔽断言。

## 构建与复测

[软件后端](../Code/CryEngine/RenderDll/PathTracing/ComputeBackend.cpp)独立创建 Win64 D3D11 FL11 设备，排除软件适配器。CPU 构建一次 SAH BVH，GPU 在 [SM5 计算着色器](../Code/CryEngine/RenderDll/PathTracing/Software.hlsl) 中执行相交、遮挡和多次反弹。以短批次提交，限制在途工作，按 1、2、4 等采样数和最终目标回读。自动模式下设备失败可沿用同一快照和 BVH 进入 CPU 采样，重新开始累积。Windows SDK 的 FXC 在构建时生成内嵌代码。缺少 FXC 或关闭 `OPTION_RENDER_PATH_TRACING_COMPUTE` 时保留其他路径。

在 RX 550 上可从仓库根目录执行以下独立验证。支持硬件 Vulkan Ray Query 的机器应去掉 `CRY_PATH_TRACING_TEST_EXPECT_NO_RT` 并运行对应硬件测试。

```powershell
$pt = "Code/CryEngine/RenderDll/PathTracing"
cmake -S $pt -B solutions_cmake/pt-software -A x64 -DCRY_PATH_TRACING_TEST_COMPUTE=ON -DCRY_PATH_TRACING_TEST_EXPECT_NO_RT=ON
cmake --build solutions_cmake/pt-software --config Release
ctest --test-dir solutions_cmake/pt-software -C Release --output-on-failure
cmake -S $pt -B solutions_cmake/pt-cpu -A x64 -DOPTION_RENDER_PATH_TRACING_COMPUTE=OFF -DOPTION_RENDER_PATH_TRACING_DXR=OFF -DOPTION_RENDER_PATH_TRACING_VULKAN=OFF
cmake --build solutions_cmake/pt-cpu --config Release
ctest --test-dir solutions_cmake/pt-cpu -C Release --output-on-failure
```

`CryPathTracingTest.exe --compute-bench` 另外生成两份原始 RGBA 和逐轮计时。上面的 CTest 只需要测试场景。GameSDK 机位、进程级帧率和 Atelier 验证需要本地项目资产及测试工具，不会随 CTest 启动。
