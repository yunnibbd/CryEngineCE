# 静态 DDGI 运行时验收

本记录对应 `codex/static-ddgi` 分支。静态 DDGI 由 `r_StaticDDGI` 选择，默认值为 `0`，使用关卡的 SVOGI 设置。

## 当前完成度

截至 2026-12-06，静态 DDGI 的 Windows DX11 核心功能已经跑通。正式交付还需用分支最新代码完成标准 Release 验收。Sandbox 已支持带遮挡信息的室内外探针体积烘焙、预览和重载。testlevel 与 Airfield 已实测细粗网格的过渡。GameSDK 已实测读取关卡包内的图集，有效图集撤下后由关卡的原有 GI 设置接管。早先的隔离 Release 包已验证 testlevel 屋顶纹理和 Airfield 空用户缓存的回放。最新建树切换改动的数据来自 DX11 Profile，详见[首次切换记录](#airfield-首次切到-svogi-的体素树准备)。

Airfield 最新固定机位的三轮 DDGI 提交 P99 为 7.78、9.18 和 7.81 ms，均低于原来的 9.52 ms 提交基线。59.94 Hz 主屏上的 P99 约为 16.74 ms，后续按两种口径分别对照。SVOGI 稳态提交 P99 从 11.28 ms 变为 11.85 ms，提交 FPS 中位数从 97.91 变为 97.72。该差异纳入下一轮同机交替复测，确认能否复现。

## Sandbox 默认 GI 与切关验证

2026-12-07 在 Windows DX11 Profile Sandbox 复现了 GI 默认值被覆盖的问题。项目默认关闭 DDGI 时，在 Airfield 控制台临时执行 `r_StaticDDGI 1`，再打开同样继承项目默认值的 testlevel。修复前 testlevel 读到 `1` 并加载了探针图集，修复后读到 `0`，按关卡原有 GI 配置加载。Sandbox 已打开关卡时，控制台切换只作用于当前关卡。项目或关卡保存的 GI 设置仍用于下一次加载。[模式切换实现](../Code/CryEngine/RenderDll/XRenderD3D9/StaticDDGI.cpp#L430)

两张地图在独立测试项目中配置了有效的探针图集。每轮从 Airfield 切到 testlevel，再切回 Airfield。切关次数从首次打开完成后计起。各配置使用独立的 Sandbox 进程。

| 测试条件 | 往返轮数 | 切关次数 | 结果 |
| --- | ---: | ---: | --- |
| 两张图沿用原有 GI 配置 | 5 | 10 | 每次进关的 `r_StaticDDGI` 都为 `0`，沿用各自的关卡设置 |
| 每次手动开启 DDGI 后切关 | 5 | 10 | 日志确认两张图都加载了探针图集。下一关恢复项目默认值 `0` |
| 项目明确启用 DDGI，切关前临时关闭 | 4 | 8 | 按上次触发 CryString 断言的顺序和等待间隔复测。每次进关恢复项目配置 `1` |
| testlevel 使用现有 `testlevel_svogi` 预设，沿用项目默认 GI | 2 | 4 | 两次进 testlevel 都确认 SVOGI 已启用 |
| 同一 SVOGI 预设下手动开启 DDGI 后切关 | 2 | 4 | 切关前确认 DDGI 图集已加载，回到 testlevel 时恢复 SVOGI |

共完成 18 轮往返、36 次切关。5 个进程均正常退出，退出码为 `0`。测试期间启用断言记录，日志未见断言、崩溃或 GPU 设备丢失。

**CryString 断言未复现，原因待确认。** 上次试跑中 CryEntitySystem 在 `CryString.h:734` 报出引用计数断言 `count > -1`。当时只取得断言位置和关卡加载日志，缺少调用栈。现有记录不足以确认由 DDGI 切关引起。

本机逐次切关记录和日志位于 `solutions_cmake/win64_vs2026/ddgi-shader-startup-qa/ddgi-default-level-qa`。表内五组依次对应 `original-gi-default`、`original-gi-manual`、`crystring-repro-opt-out`、`svogi-preset-default` 和 `svogi-preset-manual`，每组汇总见 `result.json`。

## 下一阶段计划

### 第一批烘焙过期检测与 Release 出包验收

1. **扩展烘焙过期检测。** 在现有体积布局签名的基础上，检查参与烘焙的几何、地形、材质、光源和环境预设变化。在 Sandbox 显示过期原因，导出前报告无可用探针、图集缺失、损坏或过期。用 testlevel 验证修改木屋或烘焙光照后能收到提示，重烘焙后能清除提示。
2. **验收标准 Windows DX11 Release 成品包。** 用分支最新代码，通过标准关卡导出和 GameSDK 打包入口生成成品。核对 `level.pak` 内的 `staticddgi.bin` 与本次成功烘焙逐字节一致，并核对环境预设和 DX11 着色器缓存，覆盖 v4 旋转与探针避障的采样路径。在空用户缓存下启动，依次验证 testlevel 的旋转体积、Airfield 的多体积和 Woodland 的 SVOGI 回退，同时覆盖图集缺失或损坏时的加载、换关和退出。

### 后续优先级

1. **定位慢帧。** 用成品包在相同机位、曝光、分辨率和画质选项下交替测量原布置、旋转与避障布置、多体积重叠，以及 SVOGI 对照。分别记录 GPU 光照阶段耗时、提交与上屏 P99、帧率、显存和冷启动首帧。保留 Airfield 固定机位的原拷贝呈现和原 1080p 移动路线，复测冷、热切换及准备期间的出图。
2. **完善室内画质和局部布点。** 在 testlevel 检查薄墙漏光、门窗和斜屋顶阴面，在 Airfield 检查机库门口的室内外过渡。根据这些结果调校遮挡和边界混合，并评估按房间或几何密度自动加密探针。
3. **缩短重烘焙时间。** 此前 testlevel 木屋的 236 个可用探针完成两轮采集约用 2 分 55 秒。先分开测量采集、GPU 读回和过滤耗时，再验证局部重烘焙，覆盖第二轮反弹光对相邻体积的依赖。

验收通过后，静态 DDGI 可作为 Windows DX11 的可选漫反射间接光方案。直接光、动态阴影和反射沿用引擎原有路径，关卡可选择 SVOGI。SSGI 留到后续需要动态间接光的场景再评估。

## Airfield 可见帧性能待复测

2026-12-05 的调查中，原始 Airfield 窗口的 P99 为 10.281 ms。最慢的 29 帧里，15 帧在上一帧 GPU 完成后到下一次提交的间隔中位数为 6.97 ms，另有 14 帧受同一条 GPU 队列上其他进程的占用影响。原始记录只有 GPU 队列和帧时间，CPU 分段数据来自后续复现。复现中接近 10 ms 的慢帧，异步网格等待中位数为 1.30 ms，网格上传中位数为 0.38 ms。

Windows DX11 主视图先编译就绪的临时对象，再在同一帧内处理仍有异步网格任务的对象。增加对象内顺序保护之前，分段采样中的网格等待 P99 从 1.570 ms 降到 0.015 ms。当前实现只延后根编译项，以保留同一对象的其他项在根常量缓冲区写入之前编译的顺序。下表保留当时的测量结果，带顺序保护的版本纳入后续可见帧复测。[编译顺序改动](../Code/CryEngine/RenderDll/Common/RenderView.cpp)

锁屏、远控 GPU 占用为零时，干净的 Profile DLL 在固定视角的 DXGI 提交对照中得到以下数据。

| 指标 | 编译顺序优化前 | 编译顺序优化后 |
|---|---:|---:|
| 低于 9.52 ms 的 20 秒窗口 | 3/3 | 5/6 |
| 提交间隔 P99 中位数 | 8.766 ms | 8.226 ms |
| 提交间隔 P99 最大窗口 | 9.035 ms | 10.045 ms |
| 提交帧率中位数 | 161.37 FPS | 161.62 FPS |
| 专用显存中位数 | 779.0 MiB | 780.9 MiB |

同一旧 DLL 的两次零远控运行相差约 3 FPS。上次地形优化后的 0.68 FPS 差异仍需通过可见帧交错对照来归因。桌面重新解锁后，向日葵仍占用测试 GPU 的 3D 队列。

恢复验收时保持桌面解锁并暂停远控画面传输。在 Airfield 使用同一相机、829×296 视口、17:00 和 EV100 14，交错运行地形优化前、地形优化后和带顺序保护的网格编译优化版。每版至少启动两次，每次采集三个 20 秒窗口。以可见帧 P99、帧率、队列占用和专用显存为准，核对所有窗口是否低于 9.52 ms。

本机原始记录及二进制快照位于 `solutions_cmake/ddgi-qa`。复测入口为 `airfield-rt-visible-compare.py`，已完成的提交数据在 `airfield-rt-dxgi-submit-comparison.json` 和 `airfield-rt-locked-metrics.json`。

## Windows GameSDK 独立运行

在隔离的 GameSDK 项目中，用 Windows DX11 Profile 的 `GameLauncher.exe` 加载 testlevel、Airfield、Woodland，再返回 testlevel。testlevel 加载 196 个探针，Airfield 加载 320 个探针。没有探针文件的 Woodland 使用本关的 SVOGI 设置。测试用例显式打开 Woodland 的 `e_svoTI_Apply`，确认 SVOGI 进入启用状态。

运行中把 `r_DeferredShadingTiled` 从 `3` 切到 `1` 时会撤下 DDGI 图集，让关卡的 SVOGI 设置生效。切回 `3` 时重新加载图集。在两个受支持的模式 `2` 和 `3` 之间切换时复用已加载的图集。处理发生在 CVar 回调中。[照明模式切换](../Code/CryEngine/RenderDll/XRenderD3D9/StaticDDGI.cpp)

编译重排曾导致 Woodland 的临时渲染对象触发共享常量缓冲断言。延后根编译项时保留了它与同一对象其他项的先后关系。增加顺序保护后，两次独立启动都走完了照明切换、Woodland 的 SVOGI 回退和退出，共享常量缓冲断言均未复现。

开关 DDGI 的换关对照均出现了渲染阶段、地形流送取消和节点待删除断言，且 Launcher 正常退出。打开 Woodland 的 SVOGI 后，退出时的体素流送断言也在网格编译优化前的 DLL 上复现。这些断言保留为独立待查项。

本机运行记录存放在 `solutions_cmake/ddgi-qa`。照明切换结果见 `ddgi-game-shading-results.json`，换关的开关对照见 `game-runtime-levels-ordered/Game.log` 和 `game-runtime-svogi-control/Game.log`。

## 环境编辑器

在 Windows DX11 Sandbox 打开已保存的关卡，再打开 Environment Editor 的 Global Illumination 面板。旧布局首次打开时会在 Constants 旁加入该面板。Window → Panels 也可以打开它。

- **Level GI method** 选择项目默认设置、SVOGI 或静态 DDGI。状态区显示实际生效的模式，首次切回 SVOGI 时也显示体素树准备状态。在 Sandbox 控制台用 `r_StaticDDGI` 可临时切换已打开的关卡。
- **Static DDGI Probe Volumes** 编辑体积名称、原点、间距、各轴探针数和烘焙辐照度倍率。启用 Show Probe Bounds and Positions 可在视口核对探针覆盖。关卡最多八个体积、4096 个探针。
- **Static DDGI Sampling** 提供实时漫反射间接光倍率、法线偏移和边缘混合宽度。后两项以探针网格单元为单位。默认数值沿用已有采样公式。
- **Save GI Settings** 将关卡设置写入 `staticddgi.xml`。**Bake** 保存本次编辑并按可用探针数显示两轮采集进度。取消或失败时保留上一次成功的图集。新图集记录布局签名、环境预设和烘焙时刻，仍可读取 v1 和 v2 图集。

标准 Export to Engine 把默认 GI 和运行时参数写入 `level.pak` 里的 `LevelData.xml`，并将有效的 `staticddgi.bin` 放入同一个包。导出会报告过期图集或缺失图集。游戏进关后应用已保存的设置，缺少有效图集时使用关卡的 SVOGI 配置。

## Sandbox 分区烘焙

在 Windows DX11 的 Sandbox 编辑模式打开已保存的关卡。用 `r_StaticDDGIVolume set` 创建或更新命名网格。参数依次为名称、最小角的世界坐标、探针间距、三个轴的探针数，以及可选的辐照度系数。每关最多八个体积和 4096 个探针。

```text
r_StaticDDGIVolume set outdoor 501.5 494.5 32.35 4 7 7 4 1.65
r_StaticDDGIVolume set house 508.25 501.25 33.1 1.5 8 8 4 2.0
r_StaticDDGIVolume
r_StaticDDGIPreview 1
r_StaticDDGIBake
r_StaticDDGI 1
```

`r_StaticDDGIVolume remove 名称` 删除一条烘焙设置。设置存于关卡旁的 `staticddgi.xml`，成功烘焙后更新 `staticddgi.bin`。预览中的红点位于静态碰撞体或地形内。采样优先使用间距较小的体积，在边界和遮挡处衔接较疏的体积。运行时共用一张图集，离开视野的体积会从本视图的采样列表移除。

现有单体积 `staticddgi.bin` 可直接加载。`r_StaticDDGI 0` 恢复关卡的 SVOGI 设置。`r_StaticDDGIBake` 带坐标和网格参数时仍可单独烘焙一张网格。

### 分区画质对照

在隔离的 GameSDK 项目中，用 829×296 的 Sandbox 视口和 EV100 14 对照同一相机。testlevel 固定为 12:00，Airfield 固定为 17:00。testlevel 的室外探针间距为 4 米，房屋附近为 1.5 米，并把房屋体积的下沿抬到地面过渡带上方。室外辐照度系数沿用 1.65，房屋局部体积校准为 2.0。正面同一区域的截图灰度均值从 24.54 提到 26.58，相邻横向像素的平均灰度差从 2.95 提到 3.16。

Airfield 在 8 米的室外网格内布置了 2.5 米间距的机库门口网格。沿同一条直线从机库内移到室外，取八个匹配视角，再从门外看进机库。分区版在门口的间接光变化较小，沿途截图中未见体积边界导致的亮度断层。testlevel 和 Airfield 烘焙时各跳过了 7 个落在静态碰撞体或地形内的探针。

### 分区性能对照

测试机使用 Radeon RX 550、DX11 Profile。Windows 锁屏后，以 DXGI 提交事件计算帧率和 P99。每个视角采集 20 秒，等固定相机的阴影缓存建立后开始，VSync 关闭。显存为 Sandbox 进程的专用显存采样中位数。

| 场景 | 照明 | FPS | P99 帧时间 | 专用显存 |
| --- | --- | ---: | ---: | ---: |
| testlevel | 单体积 DDGI | 65.26 | 18.68 ms | 795.40 MiB |
| testlevel | 分区 DDGI | 56.67 | 25.14 ms | 831.48 MiB |
| testlevel | SVOGI | 50.31 | 25.54 ms | 868.27 MiB |
| Airfield | 单体积 DDGI | 162.48 | 8.22 ms | 772.95 MiB |
| Airfield | 分区 DDGI | 160.49 | 9.88 ms | 778.92 MiB |
| Airfield | SVOGI | 101.16 | 10.55 ms | 816.09 MiB |

Airfield 门口同一视角的 FPS/P99 分别为单体积 151.91/9.13 ms、分区 151.27/9.40 ms、SVOGI 98.54/10.90 ms。分区版的图集在两张地图都是 0.73 MiB，较之前单体积分别增加 0.39 MiB 和 0.24 MiB。

testlevel 初版分区在独立进程中为 50.49 FPS。调整局部体积和双体积着色器后为 56.67 FPS。最终渲染器在同一进程、同一视角按单体积、分区、分区、单体积的顺序各采集 14 秒。单体积的两段为 57.84 FPS/24.30 ms 和 57.41 FPS/24.39 ms，分区的两段为 57.31 FPS/25.08 ms 和 57.55 FPS/25.36 ms。FPS 的差距在同进程复测中缩小，分区的尾部帧时间仍略高。

原始记录和对照图位于 `solutions_cmake/ddgi-qa/volume-results`。最终三种照明方式的对照见 `summary.json`，testlevel 同进程复测见 `testlevel-partitioned-optimized-pair/result.json`。Airfield 初版分区同进程复测的四段 P99 为 7.88、7.75、7.81 和 7.99 ms。

最终 Windows Profile DLL 也在 GameLauncher 中完成了 testlevel 加载、切到 SVOGI、切回静态 DDGI、换到 Airfield 和正常退出。两张地图均载入两套体积，进程退出码为 0。换关仍记录 `m_maskRenderPhaseLog` 断言，之前的单体积和 SVOGI 对照也记录过同一断言。最终日志位于 `solutions_cmake/ddgi-qa/game-multivolume-optimized/Game.log`。


### 固定视角 P99 归因

在 Windows 已解锁时，每张图使用同一 Sandbox 进程，按单体积、双体积、双体积、单体积各采集 15 秒。沿用上面的相机、曝光和 829×296 视口，使用 DXGI 提交事件计算 P99。ETW 同时记录 GPU 3D 队列和线程调度，两个跟踪均无事件丢失。

| 场景 | 单体积 P99 | 双体积 P99 | 最慢 1% 中外部 GPU 占用超过 2 ms 的帧 |
| --- | ---: | ---: | ---: |
| testlevel | 27.14、27.65 ms | 27.33、28.56 ms | 24/28 |
| Airfield 远景 | 11.74、12.69 ms | 12.11、12.03 ms | 82/84 |

Airfield 双体积的中间帧到最慢 1%，Sandbox 在该 GPU 队列上的占用中位数从 6.68 ms 到 6.57 ms。渲染线程就绪等待从 0.13 ms 到 0.15 ms，线程实际运行从 5.40 ms 到 12.27 ms。同一队列上其他进程的占用从约 0.08 ms 增加到约 6.2 ms，向日葵另外占约 0.5 ms。单体积也出现这一模式。testlevel 双体积慢帧的渲染线程就绪等待中位数是 0.15 ms，与常规帧的 0.14 ms 接近。

向日葵在每个 15 秒窗口占用约 0.5 秒的 3D 队列时间。隐私遮罩期间，testlevel 只有约 2 次每秒的上屏记录。这批数据用于定位慢帧，Airfield 低于 9.52 ms 的无远控验收需要另看屏幕正常呈现时的结果。采集记录位于 `solutions_cmake/ddgi-qa/tail-results` 下两个 `*-diagnostic-r1` 目录。


### 双体积采样调整与提交帧复测

双体积着色器先按每个像素的几何覆盖选择细或粗网格，共用第一次探针采样的指令路径。细网格权重不足时才采粗网格补足，沿用原来的边界权重、自遮挡判断和混合次序。[双体积着色器](../Engine/Shaders/HWScripts/CryFX/StaticDDGI.cfi#L103)

testlevel 的 Tiled Shading GPU 中位数从单体积的 0.530 ms、原双体积的 0.554 ms 变为优化双体积的 0.547 ms。Airfield 远景视锥只保留室外网格，两版均走单体积着色器，Tiled Shading GPU 中位数均为 0.564 ms。单独的阶段计时与下面的整帧比较分开采集。

每张图在一个 Sandbox 进程内交错采集旧、新着色器各三轮，每轮 14 秒。关闭引擎阶段计时，保留固定相机、EV100 14 和 829×296 视口。两版使用同一张 750 KiB 的图集。整帧按 DXGI Present 提交间隔计算，专用显存为进程采样的中位数。

| 场景 | 模式 | 提交 FPS 中位数 | 提交 P99 中位数 | 每轮 P99 | 专用显存 |
| --- | --- | ---: | ---: | --- | ---: |
| testlevel | 原双体积 | 53.14 | 25.94 ms | 25.94、26.62、25.58 ms | 821.68 MiB |
| testlevel | 优化双体积 | 53.59 | 25.16 ms | 26.49、25.16、24.80 ms | 821.69 MiB |
| testlevel | SVOGI | 52.28 | 25.52 ms | 25.52 ms | 836.28 MiB |
| Airfield 远景 | 原双体积设置 | 159.40 | 7.44 ms | 7.78、7.35、7.44 ms | 784.45 MiB |
| Airfield 远景 | 优化双体积设置 | 159.60 | 7.97 ms | 7.97、8.05、7.64 ms | 784.45 MiB |
| Airfield 远景 | SVOGI | 100.03 | 10.92 ms | 10.92 ms | 826.46 MiB |

testlevel 测量期间隐私屏开启，向日葵每轮占用 3D 队列约 460 至 582 ms。Airfield 前检为解锁，结束后桌面已锁定。提交事件覆盖全部窗口且没有丢失事件，采样窗口中向日葵在同一 3D 队列上的占用为零。两版 Airfield 远景的三轮提交 P99 均低于 9.52 ms。两版走同一着色器，阶段计时也一致，因此表中的整帧差异用于观察波动。

旧、新版的 testlevel 木墙区域 RGB 平均绝对差小于 0.07/255。Airfield 的远景、机库门口及室内对照未见新增亮度断层。两个关卡均实测切到 SVOGI 后重新载入 DDGI 图集。汇总数据在 `solutions_cmake/ddgi-qa/tail-results/summary.json`，旧、新版画质对照图在各自 `*-gpu-stage-ab/comparison.png`。

用正式 DX11 Profile DLL 和仓库中的最终着色器，分别复跑两个关卡的加载、切到 SVOGI、重新载入双体积 DDGI 和正常退出。两次运行均未记录渲染断言、着色器编译错误或 GPU 设备丢失。

## Windows DX11 Release 验收

在隔离的 GameSDK 包内完成 testlevel → Airfield → Woodland → testlevel 的换关。testlevel 与 Airfield 的关卡包分别载入 452 和 467 个探针。两张图各有两个体积，共用 750 KiB 的图集。testlevel 从 DDGI 切到 SVOGI 后再切回，切换 Tiled Shading 也能撤下并重新载入静态图集。没有图集的 Woodland 回退到关卡的 SVOGI 设置。该轮退出码为 0，日志未记录 GPU 设备丢失。

资源编译器封包前后的两份图集逐字节一致。验收包将图集纳入各关卡的 `level.pak`，加载记录见 `release-level-atlas-pak/Game.log`。使用自定义资源包放在游戏目录根部的尝试未能载入图集。

### 烘焙和容量

Sandbox 实际完成了三体积 54 探针和八体积 144 探针的烘焙，耗时分别为 38.89 秒和 38.09 秒。两份图集都已重载。新增第九个体积或让探针总量超出 4096 的指令被拒绝，原有配置文件保持一致。

Release 用八体积、4096 探针的容量夹具验证运行时上传、切到 SVOGI、重新载入和退出。640×1280 图集为 6.25 MiB，退出码为 0。容量夹具复用了已烘焙的探针图块，实际烘焙数据以 Sandbox 的 54 和 144 探针两轮为准。日志位于 `bake-3-and-8/Sandbox.log` 和 `release-packaged-capacity/Game.log`。

### 构建和采集条件

两次 Profile 换关均复现渲染阶段和渲染节点待删除断言。对照直接关闭 DDGI，两组都正常退出。Release 编译在 `EntitySlot.cpp` 上长时间停留在优化阶段。验收构建仅对该文件降低优化级别，DX11 渲染器仍使用常规 Release 优化选项。

启动时开启着色器编译的尝试在强制重载 `DeferredShading` 时发生访问违规。后续采用随包缓存并关闭启动时编译，补齐着色器缓存条目及其索引和校验值。仍有个别材质、植被及界面资源告警需要在画质对照中核查。

回放采样使用隔离构建。为避免配置脚本读取越界和 Release 默认无 profiler 时的空指针，在该构建内加入两处保护。上述保护位于验收目录，源码分支中的对应文件未改动。原始记录位于 `solutions_cmake/ddgi-qa/release-acceptance`。

### Airfield 路线回放

在同一进程内依次回放 DDGI 和 SVOGI。每组从 Airfield 同一段 3500 帧的录制路线开始，分辨率 1920×1080，时间为 17:00，采用相同的 EV100 14 验收预设。两组在第 1300 帧截取同一机位，各去掉统计窗口首尾两秒。ETW 无事件丢失，向日葵在该 GPU 队列上的占用为零。两组在锁屏期间均未记录到可见帧。

| 照明 | 提交 FPS | 提交 P95 | 提交 P99 | 进程专用显存 |
| --- | ---: | ---: | ---: | ---: |
| 静态 DDGI | 34.03 | 35.17 ms | 36.74 ms | 1282 MiB |
| SVOGI | 16.68 | 64.86 ms | 69.37 ms | 1892 MiB |

显存为每组开始回放后七次采样的中位数。运行从随包缓存读取着色器，并记录到少量水面或植被着色器缺失。该轮使用了缺少部分 HUD 图像的资源包，因此数据用于定位和比较，画质等价验收需使用完整资源重跑。可见帧稳定性和 9.52 ms 的原固定机位门槛也仍待复测。提交采集结果见 `release-airfield-paired/metrics.json`，两张实际截图为该目录中的 `shot-00.jpg` 和 `shot-01.jpg`。

### testlevel 房屋对照

原有关卡包的任务数据未包含当前图层中的实体。重新导出副本后，Release 中房屋和角色可见。使用同一相机姿态、1920×1080 和 EV100 14，分别回放 DDGI 和 SVOGI，并在第 180 帧截图。房屋左侧同一片阴面木板的平均灰度分别为 51.20 和 27.79，色阶范围为 0 至 255。DDGI 截图中的板缝更清楚。两组屋顶仍分别出现紫色和黑色异常区域，日志同时记录到材质和粒子着色器缓存缺项，整图画质验收未通过。

自动导出日志记录保存成功，Sandbox 随后在退出时报告 `Pure function call`。重新导出的关卡包含原图集，已在隔离的 Release 包内打开并完成两组回放，进程退出码为 0。截图和日志位于 `release-testlevel-reexport`，导出日志为 `testlevel-Sandbox-export.log`。测试前的 Sandbox 关卡包和清单已恢复。验收结束后重编译了分支构建输出里的常规 `CrySystem` 和 `CryAction`，带回放保护的 DLL 保留在隔离验收包。

### DX11 Release 屋顶和着色器缓存

使用同一关卡包、DX11 Release 渲染器、1920×1080、EV100 14 和第 180 帧的同一相机对照修复前后。旧包中，DDGI 的屋顶有紫色条带，SVOGI 的同一屋面发黑。Release 启动时的着色器编译处于关闭状态，日志记录了 Illum 的深度和材质着色器组合缺失。仅更新 DX11 缓存后，两种 GI 的瓦片纹理均恢复，两轮正常退出。对照截图位于旧包的 release-testlevel-reexport 和新包的 release-testlevel-cache01。

用同一包内的 FX 二进制作为 ShaderCacheGen 的输入，离线编译本次回放记录的缺项。缓存合并保留了校验值匹配的旧变体，同时更新了 shadercache.pak、shadercachestartup.pak 和 z_gameui_shadercache.pak 中的 DX11 查找表。首批补入 175 个条目，其中 36 个属于 Illum@Common_ZPassPS。第二批补入 75 个后续材质和粒子条目，第三、四批补入 5 个粒子细分着色器条目。常规 Release 启动复核继续补入 SVOGI 光照和角色深度变体，最终补齐 267 个条目。验收包没有改变曝光、分辨率或运行时画质选项。重新编译、合并记录和包文件保存在 release-acceptance 目录。

Airfield 可见帧复测沿用 DX11 Profile、829×296、17:00、EV100 14 和固定相机。PresentMon 分别记录提交间隔和实际画面变化间隔。9.52 ms 来自原提交间隔 P99 基线。2026-12-05 17:39 测试桌面曾解锁，随后在暂停远控传输后回到了锁屏。上屏验收需要同一 GPU 3D 队列保持空闲且桌面持续解锁。

按 3500 帧的完整 Airfield 路线复测时，DDGI 和 SVOGI 的 1080p 提交帧率分别为 34.04 和 16.64 FPS，提交 P99 分别为 37.11 和 69.14 ms，进程专用显存分别为 1304.6 和 1902.4 MiB。两组采用同一机位路线、17:00 和 EV100 14，ETW 没有丢事件，远控在测试队列上的 GPU 占用为零。该轮处于锁屏，实际显示记录为零，数据位于 release-airfield-cache03。

最后补齐粒子细分后，从空用户缓存重跑 Airfield 同一路线的前 1500 帧，两组均无运行时着色器缺项且正常退出。截图均取自第 1300 帧。DDGI 组采样期间向日葵在测试 GPU 的 3D 队列占用约 1.39 秒，两组上屏条件不一致。该轮用于核对画质和缓存覆盖，记录位于 release-airfield-final。

常规 Release 启动检查发现 testlevel 引用的 levels/testlevel_svogi.env 漏封。已将原文件加入 zzz_ddgi_qa_exposure.pak，保留其中 EV100 14 和全局光照设置。Airfield 的旧版环境预设沿用关卡原设置，SVOGI 回放在进图后显式启用。常规 Release 下 DDGI 的开关通过包内的 game.cryproject 配置读取。自动回放期间使用本机验收辅助 DLL，交付包使用常规 Release DLL。

补齐 testlevel 环境预设后又从空用户缓存按同一相机回放 DDGI 和 SVOGI。屋顶瓦片、木墙纹理和该关卡的天空均正常出图，两组正常退出。回放截图位于 release-testlevel-environment-final。最后补进回放中记录的一条角色深度组合，以及常规启动时实际请求的 SVOGI 像素着色器组合。

用常规 Release DLL 启动时，通过匹配的符号读取渲染器和 3D 引擎状态。testlevel 的 DDGI 组载入两体积，SVOGI 组确认 SVO 已启用。Airfield 的常规 DDGI 启动载入两体积。三组均正常关卡加载和退出，复测日志无运行时缓存缺项。状态记录分别在 release-stock-package-verified 和 release-stock-svogi-retest。

Airfield 固定机位可见帧的入口为 solutions_cmake/ddgi-qa/airfield-ddgi-visible-final.py，准备按 DDGI、SVOGI 交替各采 3 轮、每轮 20 秒。两次远控会话解锁后桌面又回到锁屏。当前没有满足桌面解锁和远控 3D 队列空闲的采样窗口，9.52 ms 门槛尚未完成验收。

2026-12-05 18:10 再次按约定等候 30 秒。18:10:25 至 18:12:24 的 50 次预检均显示测试 GPU 的远控 3D 占用为零，输入桌面处于锁屏状态。随后用 Windows 会话状态独立核对，确认测试进程和控制台处于同一会话且已经锁定。此次预检没有进入采样，记录为 airfield-visible-preflight-180955.jsonl。


## Airfield 固定机位上屏复测

2026-12-05 在同一个 DX11 Profile Sandbox 进程内交替测 DDGI 和 SVOGI，各三轮，每轮 20 秒。沿用原固定机位、829×296、17:00 和 EV100 14。采样窗口所在屏幕报告 59 Hz，PresentMon 记录的呈现模式为 Composed Copy with GPU GDI。六轮远控 3D 队列占用均为零，ETW 无事件丢失，Sandbox 正常退出。

| 轮次 | 模式 | 上屏间隔 P99（ms） | 上屏 FPS | DXGI 提交 P99（ms） | 提交 FPS | 专用显存（MiB） |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 1 | DDGI | 32.84 | 62.17 | 8.16 | 153.41 | 783.1 |
| 1 | SVOGI | 32.64 | 61.99 | 12.55 | 95.97 | 825.5 |
| 2 | DDGI | 32.41 | 63.49 | 8.36 | 152.13 | 825.5 |
| 2 | SVOGI | 26.81 | 61.85 | 12.26 | 96.15 | 825.5 |
| 3 | DDGI | 27.94 | 62.60 | 8.98 | 152.12 | 825.5 |
| 3 | SVOGI | 29.04 | 62.47 | 11.91 | 96.55 | 825.5 |

实测上屏间隔 P99 六轮均高于 9.52 ms。按此前的 DXGI 提交间隔口径，DDGI 三轮均低于 9.52 ms。取成功上屏帧各自对应的提交间隔，DDGI 三轮 P99 为 8.36、8.52、9.08 ms。

首次 DDGI 使用 783.1 MiB，切到 SVOGI 后约 825.5 MiB。切回 DDGI 时日志确认重新载入两个探针体积，SVOGI 的体素资源仍驻留，专用显存维持约 825.5 MiB。每个窗口取七次进程专用显存采样的中位数。

原始逐帧数据、逐轮显存采样和汇总保存在 `solutions_cmake/ddgi-qa/airfield-ddgi-visible-acceptance-182457-fixed-warm-paired-visible-ab`。汇总文件为 `visible-report.json`。

## Airfield 上屏长尾与 SVOGI 显存回收

对六个有效窗口逐帧对齐了 DXGI 调用开始、GPU 渲染完成和上屏时间。150 个至少 30 ms 的上屏间隔里，GPU 均在上次上屏后的 14 ms 内完成过至少一帧，最终上屏的帧也均提前超过 16 ms 渲染完毕。六个窗口的 `Present()` 调用 P99 为 0.81–0.94 ms。最长间隔发生在 GPU 完成到上屏之间。

该 Sandbox 视口的 DX11 交换链使用 `DXGI_SWAP_EFFECT_DISCARD`，PresentMon 观测到 `Composed: Copy with GPU GDI`。59 Hz 的名义刷新间隔约为 16.95 ms，合成或显示错过一次更新时会出现接近两次刷新时间的间隔。9.52 ms 目标对应引擎的 DXGI 提交间隔。逐帧计算见上一节目录中的 `present-gap-review.json`。

试验版在静态 DDGI 图集成功启用时释放 SVOGI 的屏幕空间通道和目标。用 `r_ShowRenderTarget -l svo_ sv1_` 核对，14 张目标在切回 DDGI 后消失，目标的像素数据约 9.35 MiB。两次试跑中进程专用显存只变化约 0.1 MiB。保留体素树和反射阴影贴图可供切回 SVOGI 使用。第一次进入 SVOGI 的体素树构建仍是单独的冷启动成本。已恢复试验前的渲染器源码，三份源文件与试验前的快照逐字节一致，DX11 Profile 已重新构建。

原版和试验版均用原机位、17:00、EV100 14、829×296，分别在同一进程中按 DDGI、SVOGI 交替采样，每个稳态窗口 20 秒。原版第二轮 SVOGI 记录到 408.81 ms 未归属的 3D 队列活动，该窗口已剔除。试验版的六个稳态窗口和五个切换窗口均无 PresentMon 或 GPU 队列 ETW 事件丢失。

| 版本 | 模式 | 上屏 P99 各轮（ms） | 提交 P99 各轮（ms） | 上屏 FPS 中位数 | 提交 FPS 中位数 | 专用显存各轮（MiB） |
| --- | --- | --- | --- | ---: | ---: | --- |
| 原版 | DDGI | 27.52 / 30.80 / 33.04 | 10.94 / 9.31 / 8.45 | 62.52 | 152.11 | 784.46 / 826.75 / 826.78 |
| 原版 | SVOGI | 29.43 / 32.82 | 12.38 / 12.36 | 62.75 | 95.71 | 826.75 / 826.78 |
| 释放试验版 | DDGI | 33.03 / 32.81 / 26.81 | 9.29 / 8.54 / 8.35 | 62.25 | 151.83 | 787.37 / 829.60 / 829.85 |
| 释放试验版 | SVOGI | 32.96 / 32.38 / 27.65 | 13.03 / 12.80 / 12.65 | 62.19 | 95.00 | 829.68 / 829.60 / 835.73 |

最后一组试验版两次从 SVOGI 切回 DDGI 的专用显存分别为 829.68 → 829.60 MiB 和 829.60 → 829.85 MiB。两条路径的匹配模式截屏平均 RGB 绝对差在 1.03–1.09 / 255，两次运行均正常退出，日志无渲染断言或设备丢失。已有体素树时，跨切换的 DXGI 提交跨度为原版 18.77–25.72 ms、试验版 18.21–24.95 ms。第一次进 SVOGI 的跨度分别为 1.87 秒和 1.80 秒。

原版和最终试验的数据分别位于 `solutions_cmake/ddgi-qa/airfield-ddgi-residency-base-185809-fixed-warm-paired-visible-ab-transition` 和 `solutions_cmake/ddgi-qa/airfield-ddgi-residency-timed-191448-fixed-warm-paired-visible-ab-timed-switches`。后一目录的 `present-and-switch-review.json` 汇总了切换、上屏与同模式截图的对照。

## Sandbox DX11 主视口翻转试验

2026-12-05 使用隔离的 DX11 Profile Sandbox 包。翻转仅作用于关卡主视口的子窗口交换链。对比原版 bitblt、`DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL` 和 `DXGI_SWAP_EFFECT_FLIP_DISCARD`。三组均使用原机位、17:00、EV100 14、829×296，交替运行 DDGI 和 SVOGI，各三轮，每轮 20 秒。主屏的 Windows 显示配置为 60000/1001 Hz，名义刷新间隔约 16.68 ms。

| 呈现方式 | 模式 | 上屏 P99 各有效轮（ms） | 提交 P99 各有效轮（ms） | 提交 FPS 中位数 |
| --- | --- | --- | --- | ---: |
| bitblt | DDGI | 30.69 / 32.85 / 32.59 | 9.45 / 8.76 / 8.34 | 151.81 |
| bitblt | SVOGI | 31.74 / 31.87 / 32.84 | 12.26 / 12.45 / 12.88 | 95.75 |
| 顺序翻转 | DDGI | 32.95 / 28.70 | 8.63 / 8.71 | 148.18 |
| 顺序翻转 | SVOGI | 27.78 / 30.03 / 32.74 | 12.83 / 12.40 / 12.80 | 94.29 |
| 丢弃式翻转 | DDGI | 32.77 / 27.16 | 9.01 / 8.84 | 148.00 |
| 丢弃式翻转 | SVOGI | 32.90 / 32.23 / 28.14 | 13.43 / 12.31 / 12.60 | 93.61 |

两种翻转的实际呈现模式均为 `Composed: Flip`。表中的上屏间隔沿用 PresentMon 1.x 口径。两种翻转各有一轮 DDGI 出现额外的未归属 GPU 活动，已从表中剔除。追加采集的 542 个视口显示时间中，408 个只匹配到约 13.35 ms 节奏的 DWM 链，123 个只匹配到约 16.68 ms 节奏的链，11 个同时匹配。匹配容差为 0.15 ms。这台机器同时开启 59.94 Hz 和 75 Hz 两个输出，窗口事件的间隔包含另一输出的合成时序。

用 Desktop Duplication 单独采集主屏视口内 256×128 区域，每种呈现方式各测两轮 DDGI 和 SVOGI，每轮 8 秒。原版、顺序翻转、丢弃式翻转均有合并帧，各窗口的合并比例为 1.9%–12.4%。接口提供的是桌面图像更新时间，且采集已合并了足以影响 P99 的帧，因此这组数据不能用于确认主屏的独立上屏 P99。诊断数据和采集计数见 `solutions_cmake/ddgi-qa/airfield-59hz-panel-cadence.json`。

稳态同模式截图对比原版的平均 RGB 绝对差在 1.03–1.10 / 255。单独转镜头后，原版和顺序翻转的桌面区域均更新。保持转动后的镜头并将视口从 829×296 放大到 879×328 时，顺序翻转的桌面截图为灰底，引擎截图仍有场景，恢复原尺寸后桌面画面恢复。相同动作在原版正常。丢弃式翻转在本次缩放截图中也有正常场景。三组均正常退出，无渲染断言或 GPU 设备丢失。

试验的两种翻转均未在有效窗口中将 P99 稳定压到一次刷新附近，提交 FPS 中位数也低于原版。已恢复两份渲染器源码的试验前版本。原始结果分别位于 `solutions_cmake/ddgi-qa/airfield-ddgi-flip-blt-211625-fixed-warm-paired-visible-ab-timed-switches`、`solutions_cmake/ddgi-qa/airfield-ddgi-flip-seq-212104-fixed-warm-paired-visible-ab-timed-switches-flip-check` 和 `solutions_cmake/ddgi-qa/airfield-ddgi-flip-discard-212530-fixed-warm-paired-visible-ab-timed-switches-flip-check`。

### Airfield 仅用 59.94 Hz 主屏复测

2026-12-05 在 `codex/static-ddgi` 分支的隔离 Sandbox DX11 Profile 包中，对比原拷贝和双缓冲丢弃式翻转。采样时仅启用 `DISPLAY1`。Windows 显示路径和信号均报告 60000/1001 Hz，一次刷新约为 16.683 ms。Airfield 沿用原机位、17:00、EV100 14、829×296、VSync 关闭和无帧率上限。每种呈现方式在一个 Sandbox 进程内交替测 DDGI 和 SVOGI，各三轮，每轮 20 秒。切到单屏后的首段试采沿用了双屏坐标，视口位于屏外。正式采样将窗口放回主屏，剔除了该段试采。

| 呈现 | 照明 | 上屏 P99 各轮（ms） | 上屏 FPS 中位数 | 提交 FPS 中位数 | 提交 P99 中位数（ms） |
| --- | --- | ---: | ---: | ---: | ---: |
| 原拷贝 | DDGI | 16.749、16.734、16.737 | 59.941 | 157.037 | 7.888 |
| 原拷贝 | SVOGI | 16.738、16.747、16.741 | 59.941 | 97.791 | 11.549 |
| 丢弃式翻转 | DDGI | 16.756、16.731、16.754 | 59.941 | 153.613 | 8.106 |
| 丢弃式翻转 | SVOGI | 16.739、16.783、16.909 | 59.941 | 96.551 | 11.826 |

原拷贝呈现为 `Composed: Copy with GPU GDI`，丢弃式翻转呈现为 `Composed: Flip`。12 个有效窗口共记录 14,386 个上屏间隔，达到 30 ms 的间隔为零。PresentMon 和 GPU 队列跟踪无事件丢失，各窗的远控和未归属 3D 队列占用为零。两种模式都稳定接近一次刷新。翻转的提交 FPS 中位数比拷贝低 2.18%（DDGI）和 1.27%（SVOGI）。

六对主屏截图的平均绝对 RGB 差异为 0.80/255。两版均正常退出。额外的缩放检查中，翻转的第一次纯色截图出现在放大后，单独复测时放大截图正常，恢复原尺寸的截图出现纯色。复测在恢复后持续记录到 `Composed: Flip` 上屏事件，屏幕实际内容仍需独立核对。缩放记录位于 `solutions_cmake/ddgi-qa/airfield-ddgi-single59-resize-svogi-220321-fixed-warm-paired-flip-smoke-only`。

已核对恢复前后的双屏坐标、刷新率和隔离 QA 项目及 DLL 的哈希。逐轮记录、截图比对和上屏事件分析见 `solutions_cmake/ddgi-qa/single-display-20261205-215649/single-panel-review.json`。


### 切回静态 DDGI 后回收太阳反射阴影贴图

2026-12-05 在 `codex/static-ddgi` 的 Sandbox DX11 Profile 实测。保留原拷贝呈现，采样时仅启用 59.94 Hz 主屏。Airfield 使用原机位、17:00、EV100 14、829×296、VSync 关闭和无帧率上限。原版与最终版分别在同一进程交替测 DDGI 和 SVOGI 各三轮，每轮 20 秒。

仅卸载贴图的试验中，两张 1024×1024 RGBA8 贴图从引擎列表消失，进程专用显存仍为 824.14 和 832.18 MiB。两次切回 SVOGI 时各出现约 8 MiB 的新增分配。原生审计确认两张纹理随正常帧末栅栏回收，COM 引用数均为零。独立 DX11 探针用同一显卡复现了驱动缓存驻留，三次分配并释放后本地用量为 24.31 MiB，调用 `IDXGIDevice3::Trim()` 后降至 0.28 MiB，单独使用 `OfferResources1` 的测试未改变当时的本地用量。

最终版在有效静态 DDGI 图集接管后等待 250 ms，再卸载太阳反射阴影贴图的设备资源。帧末正常回收栅栏覆盖该批释放时调用一次驱动缓存清理，动态太阳阴影通道在切回 SVOGI 后重建两张贴图。体素池、光照历史和局部光反射阴影贴图继续驻留。延期期间切回 SVOGI 会取消尚未开始的释放。设备支持 `IDXGIDevice3` 时才进入这条路径。

| 版本 | 照明 | 专用显存各轮（MiB） | 提交 FPS 中位数 | 提交 P99 中位数（ms） | 上屏 P99 各轮（ms） |
| --- | --- | ---: | ---: | ---: | ---: |
| 原版 | DDGI | 783.340 / 825.688 / 825.688 | 157.037 | 7.888 | 16.749 / 16.734 / 16.737 |
| 原版 | SVOGI | 825.656 / 825.688 / 825.688 | 97.791 | 11.549 | 16.738 / 16.747 / 16.741 |
| 最终版 | DDGI | 782.621 / 811.754 / 811.750 | 157.430 | 7.699 | 16.734 / 16.745 / 16.742 |
| 最终版 | SVOGI | 824.969 / 819.801 / 819.797 | 97.911 | 11.282 | 16.747 / 16.748 / 16.749 |

最终版两次 SVOGI 回切 DDGI 分别回落 13.215 MiB 和 8.051 MiB。四次体素树已就绪的切换最长上屏间隔为 16.782 ms，原版为 16.934 ms。最终版首次构建 SVOGI 体素树的最长上屏间隔为 1.535 秒，原版为 1.435 秒。带计时的试跑中，两次清理调用耗时 0.782 ms 和 0.288 ms。清理后一秒内最长上屏间隔为 17.680 ms 和 16.868 ms。

最终版六对主屏截图的平均绝对 RGB 差异约 0.82/255。两版均正常退出，稳态及切换跟踪无 ETW 事件丢失。双屏坐标、刷新率、QA 项目和 QA 渲染器 DLL 均已恢复，工作树的 DX11 Profile 输出为最终版。

逐轮汇总位于 `solutions_cmake/ddgi-qa/airfield-ddgi-single59-svogi-sun-rsm-final-223007-fixed-warm-paired-visible-ab-timed-switches-flip-check/svogi-release-comparison.json`。计时试跑位于 `solutions_cmake/ddgi-qa/airfield-ddgi-single59-svogi-sun-rsm-trim-222450-fixed-warm-paired-visible-ab-timed-switches-flip-check/driver-trim-timing.json`，原生跟踪位于 `solutions_cmake/ddgi-qa/airfield-ddgi-single59-native-rsm-audit-222040-fixed-warm-paired-target-audit/editor.log`，独立探针结果位于 `solutions_cmake/ddgi-qa/svogi-native-memory-check.log`。仅卸载贴图的试验位于 `solutions_cmake/ddgi-qa/airfield-ddgi-single59-svogi-sun-rsm-221452-fixed-warm-paired-visible-ab-timed-switches-flip-check/svogi-release-comparison.json`。


## Airfield 首次切到 SVOGI 的体素树准备

2026-12-05 在 `codex/static-ddgi` 的 Windows DX11 Profile Sandbox 实测。仅启用 59.94 Hz 主屏，使用原机位、17:00、EV100 14、829×296、关闭 VSync、无帧率上限。PresentMon 记录的呈现方式为 `Composed: Copy with GPU GDI`。每轮冷切换都新启动 Sandbox，从 DDGI 开始，切换前 `e_svoTI_Active=0`。

原路径在主线程循环等待体素流送。现在先保持 DDGI 上屏，分帧准备体素纹理，限制每帧的体素流送和上传量，使用现有的低优先级体素线程。体素树就绪后在下一次系统更新切到 SVOGI。已有体素树继续用于热切换。准备期间可以取消、重试或正常退出。

| 版本和轮次 | 首次切换最长提交间隔（ms） | 首次切换最长上屏间隔（ms） | 新版体素树就绪时间（s） |
| --- | ---: | ---: | ---: |
| 原版显存回收验收 | 1,508.50 | 1,534.88 | — |
| 原版本次复测 | 1,224.26 | 1,251.17 | — |
| 新版第 1 轮 | 99.64 | 100.09 | 4.656 |
| 新版第 2 轮 | 77.57 | 83.39 | 5.151 |
| 新版第 3 轮 | 155.54 | 166.86 | 4.900 |

新版六次热切换的最长上屏间隔为 18.00 ms。每次切换从发出请求起采七秒，含分帧准备、照明切换和原有太阳反射阴影贴图回收。三轮冷切换的窗口内均未记录到远控在测试设备上的 3D 队列活动。

| 模式 | 提交 FPS 中位数，原版 → 新版 | 上屏 FPS 中位数，原版 → 新版 | 提交 P99，原版 → 新版（ms） | 上屏 P99，原版 → 新版（ms） |
| --- | ---: | ---: | ---: | ---: |
| DDGI | 157.43 → 157.79 | 59.94 → 59.94 | 7.70 → 7.81 | 16.742 → 16.745 |
| SVOGI | 97.91 → 97.72 | 59.94 → 59.94 | 11.28 → 11.85 | 16.748 → 16.738 |

稳态各取三轮有效的 20 秒样本。一轮 SVOGI 采样出现额外的 GPU 队列活动和桌面上屏丢帧，已用相同条件补采。两次切回 DDGI 的进程专用显存分别回落 13.21 和 8.16 MiB，热切换后的 DDGI 样本约为 811.8–811.9 MiB。六对同模式截图的 RGB 平均绝对差为 1.05–1.12/255，实机检查了飞机、跑道阴影和远处机库。准备中取消、重试和正常退出的单独用例通过，所有正式用例均正常退出，未记录到渲染断言或 GPU 设备丢失。测试结束后恢复了双屏布局和 QA 包中的原 DLL。

逐轮汇总位于 `solutions_cmake/ddgi-qa/svogi-cold-qa-232452/final-cold-switch-comparison.json`。
