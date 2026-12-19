# 实时路径追踪验证工具

这组文件只在独立测试工程中使用。ProbeBench 会移动相机、暂停时间、注入移动输入并主动退出 GameLauncher。不要将插件加入发布包或原工程的插件清单。

## 复现条件

1. 使用 Windows x64 Profile、High、项目资源副本和独立的用户缓存。构建 Cry3DEngine、CrySystem、GameLauncher 和待测渲染器。测试副本使用原始 GameSDK 导出的 testlevel，关闭遥测、上传及远程着色器编译。
2. 在 Visual Studio x64 开发环境中运行 `python Documentation/Benchmarks/Realtime60/build_probe.py solutions_cmake/win64_vs2026`。脚本读取已生成的 CrySensorSystem 项目编译设置，生成独立的 Realtime60Probe/ProbeBench.dll。将其作为 Native 插件加入项目副本。
3. 用 `PT_LOG` 指向新建目录下的帧记录文件，`PT_DIR` 指向同一目录。每次启动使用不同的目录，保留 `capture.log` 或 `run.log`。现场仅在无网络、只读宿主挂载的临时环境运行，返回文件后销毁工作目录。不要在生产环境改变系统时钟、电源策略或服务配置。
4. 主测设 `PT_SET=0`、`PT_SECONDS=60.5`、`PT_MAXFRAMES=5`、`PT_SPP=1`、`PT_BOUNCES=4`、`PT_BASE=1`、`PT_SHADER=0`。这里的 MAXFRAMES 是结束阶段号。Vulkan 置 `PT_BACKEND=5`、`PT_W=1920`，视口 1920×1080。D3D11 置 `PT_BACKEND=7`、`PT_W=640/960/1280` 中的一个，视口 1280×720。使用 `GameLauncher.exe -project <副本.cryproject> -logfile <独立路径> -devmode +map testlevel`，Vulkan 启动时额外指定 `-VK`。
5. 画质、纯光栅、性能、切换和独立游戏段分开运行。性能段每行 frame 为渲染提交，rt 为实际完成的光追任务。用 `python measure.py <目录...>` 输出逐段结果。每个目录需要 trace.csv 或 frames.csv，可附同一轮的 capture.log、run.log 和 gpu.csv。用 `python aggregate.py <目录...>` 按下表的轮次重算汇总，会在脚本目录更新 CSV。启用图像分析时 Python 还需要 NumPy 和 Pillow。

## 运行编号

| 目录 | 测试 |
|---|---|
| 005A1、009A2、014A3 | 85c7fbe4。前两轮只计 2–5 阶段，早期探针第 6 阶段未正确出生，不计入游戏结果。 |
| 013D1、015D2、018D3 | 新版 1080p 三轮。第一轮后给提前提交补上透明列表任务同步，第三轮含超出覆盖区的恢复处理。 |
| 003Ar、016Ar、017Har 和 007Br、017Dr、017Idr | 独立启动的两组光栅，PT_SET=1，PT_MAXFRAMES=3。第一对使用早期测试插件，相同光栅阶段。 |
| 013Q | 同进程画质，PT_SET=8，PT_N=200，PT_LIGHT=10，PT_MAXFRAMES=3。10、11 关闭邻域和提前提交，12 启用，13 为 4 spp 对照。 |
| 016Cx、016Dx、017Dx | 光栅截图 PT_SET=9。60、61 为旧版重复，62 为新版。 |
| 016Bg、017Eg、017Hgame、017Jgame | PT_SET=11，PT_MAXFRAMES=6。正常时间、出生点、AI、键盘横移，记录实际相机。计时到达限制后下一帧结束。 |
| 017Kraster、017Lnormal | probe7 打开 HUD，分别截取同一输入流程启用光栅或光追的第 5、35、90 次提交。单独抓图，不计入性能。 |
| 017Mcontrol、017Ncontrol | probe8 开启 HUD、AI 和角色模拟。光栅和光追分别使用 PT_LIGHT=70 和 71，追加鼠标点击和水平转向事件，记录玩家位置、持有物、死亡和视角。 |
| 017Oasync、017Pasync | 复用 probe8 和 v6。去掉 QA 副本强制同步编译的设置，按引擎默认异步策略再测两次。其余测试还原同步，适于同机位材质对比，可能放大新着色器的等待。 |
| 017Fdoor、017Gsc | PT_SET=12 按物理射线检查门洞，PT_SET=13 主动改变分辨率上限。 |
| 018Edy、018Fsw、018Gtp、018Hcut、018Ioverhead | 负载自适应、20 次切换与 5 次同关卡重载、25 米跳转、越界恢复、关闭统计的开销对照。 |
| 019Mixed | PT_SET=2，PT_SECONDS=601。在单一计时段内每 12 秒切换相机轨迹，保持模拟更新。 |
| live60-gpu-* | RX 550 的最终直接交接计时。另存的 live60final-* 是中间版本，不能混算。 |
| live60-resume | 正式 D3D11 DLL 再测动态上限 960、下限 50%，核对替换会话是否保持比例。 |
| live60-quality | RX 550 同进程，编号 50–53，PT_N=16，PT_SET=8。 |

## 统计口径

- 阶段 2 为静止，3 为 ±0.8 米横移，4 为横移和动画，5 为 20 米往返并转身，6 为独立输入。混合长测及专项诊断的阶段 2 含义按上表。截图和切换段不参加平均。
- 每段用完成数与提交数中的较小者除以实际秒数。多线程边界可能错开一帧。unpaired 是没有同段完成记录的提交数，包含重建期的光栅回退和边界差异，无法仅凭该数区分显示器重复扫描和实际呈现。光栅只报提交。P99 用排序后第 ceil(0.99 × N) 个间隔。分组合并用总帧数除以总时间，报告各轮最差 P99。
- 整帧 GPU 取 GetRPPStats 的正值。保留异步查询的相邻相同值并单列数量。局部 GPU 阶段取光追队列时间戳，spatial 已含在 trace，不能把队列时长与整帧相加。clock 和 memMax 是按进程起点近似对齐的 500 毫秒采样，显存含同卡其他开销。D3D11 以 WDDM 进程计数器独立采集，首轮从计时途中开始。
- 图像分析示例为 `python quality.py 013Q:13 013Q:10 013Q:11 013Q:12` 或 `python quality.py live60-quality:53@16 live60-quality:50 live60-quality:51 live60-quality:52`。采用未经缩放、未修正曝光的 PNG，整图亮度 SSIM 为 8×8 非重叠块平均。人物、衣物、墙板与暗部是归一化的固定矩形。edge_mae 使用参考图水平亮度梯度大于 18 的像素，temporal_error 为连续帧亮度变化相对参考的平均绝对偏差，bright 为参考亮度小于 50 且结果高出 30 以上的像素数。亮度与误差以 0–255 计。
- 4 spp 是实时积分器的对照上限。单独的间接光合成测试使用 256 spp 参考。实时对照不能代表离线真值。截图及原始帧表保存在本地，仓库仅记录工具和数值结果。

## AI 与实际输入

单独运行 `python play.py 015Egame 016Bg 017Eg 017Hgame 017Jgame 017Mcontrol 017Ncontrol 017Oasync 017Pasync`，用各组自身的 trace.csv、gpu.csv 和 capture.log 生成 play.csv 与 stalls.csv。归档中 capture.log 的有关行存放于 render.log。无光追标记时按首个 GPU 样本估计起点，光追组用引擎报告行中的时钟和高精度计时的差值中位数换算。日志墙钟只有一秒精度，每个慢帧的编译统计在区间两端各扩半秒，相邻帧可共享警告行。只能判断同期出现，不能按行数分摊耗时。GPU 利用率来自约 500 ms 一次的采样。输入日志证明插件调过输入接口，通过角色、相机坐标判断是否移动，不推断网络、音频或显示器的交互延迟。

`PT_SET=18` 运行实际战斗测试。`PT_HUD=1`、`PT_PARTICLES=1`、`PT_MAXFRAMES=6`、`PT_SECONDS=60` 保持游戏正常时间并启用 AI，循环注入横移、前后移动、鼠标转向、开火、快速投掷和换弹输入，记录玩家生命和相机坐标。死亡时释放按键，复活后重新开始输入循环。`PT_RASTER=1` 使用同一流程测纯光栅。`PT_SHADER_QUIET=1` 在进入计时段前等待异步着色器队列就绪。`PT_DIAG=0` 可单独验证关闭整帧渲染分析器后的提交及光追完成帧率，此轮不统计整帧 GPU 时间。用 `python gameplay.py <运行目录...>` 输出 CSV，包含提交与完成帧率、P99、动态网格 CPU 耗时和实际灯光数量。`PT_VIDEO_FPS=30` 可在单独一轮抓取实际输出，现场的 RGBA8 离屏 Vulkan 缓冲使用引擎的快速读回接口写入 PPM，按采集时钟编码成视频。负数请求值强制使用普通截图。`PT_CAPTURE_HYBRID=2` 在计时段结束时冻结实际相机和人物模拟，用光追、光栅两种方式抓取同姿态。录像和冻结对照轮次不参加帧率验收。

## 人物与粒子专项

`PT_SET=16` 固定相机，记录光栅就绪、混合光追就绪和返回光栅截图。`PT_COMPLEX_ACTORS=1` 临时加载 A01、Joy、Studio，模型及动画资源需要事先放入测试副本。`PT_MORPH=1` 将实际命名通道设为 0.25，在专项测量段第 2 次提交改为 0.60，并在第 6 次提交抓图；`PT_ANIMATE_LIVE=1` 随后恢复动画时间。`PT_FIXTURE_NEAR=1` 使用近距离人物摆放。`PT_PARTICLES=1` 创建四个 GameSDK 特效，可用 `PT_PARTICLE_HALFRES=2` 测半分辨率路径。项目级 `r_ComputeSkinning=2`、`r_ComputeSkinningMorphs=2`、`r_ComputeSkinningTangents=2` 联用可强制 GPU 蒙皮，默认设置则依照各 CDF 的配置。纯光栅 `PT_SET=1` 可用 `PT_RELOADS=2` 进行两次同关卡重载及最后的正常进程退出。

[人物变形、粒子和退出专项记录](../../PathTracing_Character_Particles.md)
