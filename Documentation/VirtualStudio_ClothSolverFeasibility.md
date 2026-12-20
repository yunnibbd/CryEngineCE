# 人物布料求解流程可行性检查

基线为 `codex/character-runtime` 的 `cfba92f7`。本轮在 Windows 本机复用上一轮 VirtualStudio DX11 的实际绘制网格，另外使用 IPC Toolkit 1.6.2 的 Windows CPU 实现检查接触初始条件和连续碰撞。原来的 GameSDK 和 VCloth 实现继续由现有引擎路径提供。

## 现有引擎能力

| 实现 | 已有能力 | 对当前问题的适用范围 |
| --- | --- | --- |
| CryEngine VCloth | 独立模拟网格、模拟到渲染顶点映射、拉伸、剪切、弯曲、与角色代理体碰撞 | 复用既有角色布料资产和时间子步设计。当前 `CClothSimulator::Step` 的碰撞主要通过代理体投影，不具备导入人物所需的完整逐三角面衣层自碰撞求解。 |
| Unreal Chaos Cloth | 独立布料资产、蒙皮权重及模拟范围、XPBD、点与三角面自碰撞、独立碰撞子步 | 作为通用实时人物布料工作流与约束设计的对照。 |
| PhysX 3.4 / NvCloth | CPU 布料、颗粒自碰撞和布料实例间碰撞 | 可对照游戏级布料约束和实时仿真；颗粒碰撞距离不能保证任意高密度渲染三角面均分离。 |
| XRTailor | GPU 布料力学、布料和环境碰撞、自碰撞 | CUDA 实现可用作算法参考；本机 RX 550 需要可在 Windows CPU 上运行的实现。 |
| IPC Toolkit / C-IPC | 连续碰撞检测、接触势及其导数；C-IPC 另有厚度、摩擦、应变限制及完整优化求解 | IPC Toolkit 已在本机运行成功。C-IPC 论文代码的 CMake 目前采用 GCC 和 Linux/macOS 构建流程，接入 Windows 需适配。 |

CryEngine 源码参考 [AttachmentVCloth.h](../Code/CryEngine/CryAnimation/AttachmentVCloth.h) 与 [AttachmentVCloth.cpp](../Code/CryEngine/CryAnimation/AttachmentVCloth.cpp)。其他实现参考 [Chaos 布料工作流](https://dev.epicgames.com/documentation/unreal-engine/panel-cloth-editor-overview)、[Chaos 自碰撞](https://dev.epicgames.com/community/learning/tutorials/KWeX/unreal-engine-a-tech-artist-s-playbook-for-chaos-performance)、[PhysX 布料文档](https://nvidiagameworks.github.io/PhysX/3.4/PhysXGuide/Manual/Cloth.html)、[XRTailor](https://github.com/openxrlab/xrtailor)、[IPC Toolkit](https://github.com/ipc-sim/ipc-toolkit) 和 [C-IPC](https://ipc-sim.github.io/C-IPC/)。本机参考的 C-IPC 源码提交为 `9c6cbe3a5bef09a967ca8d420056adfafdf1fc9a`。

## 当前网格的实际检查

[LiveRig.inl](../Samples/VirtualStudio/Code/LiveRig.inl) 的导入人物目前先对渲染顶点执行骨骼变换的线性混合，再交给 [StudioLiveContacts.inl](../Samples/VirtualStudio/Code/StudioLiveContacts.inl) 修正完成姿态中的相交。这个流程适合蒙皮后的局部贴合。复杂布料需要以相容的初始模拟网格为基础，在动画推进中同时求解应变、厚度、自碰撞和衣层接触。

独立三角面检查定位了上一轮剩余接触的来源。A01 六种困难姿态剩余的 1,512 对独立衣层相交在其原始绑定网格中均不存在。Studio 的 1,140 对残余衣料自相交只有 28 对与绑定网格中的相同三角面对重合。进一步检查确认这两种残余均无法通过只处理渲染接缝消除。

IPC Toolkit 的三角网格检查采用更严格的接触判定。Joy、A01、Studio 整套可见衣料的绑定网格及静立网格都仍报告相交。将同一衣料内位置重合的渲染顶点改用 1 µm、10 µm 的单一物理顶点映射后，三者的静立网格仍报告相交。A01 的位置焊接实验还测到静立时部分重合的绑定顶点间有最高 8.70 mm 的物理映射偏差。这说明物理衣片及渲染映射需要独立准备，并对输入几何进行可行性检查。IPC 的完整不相交保证以初始状态可行为前提，无法直接应用于当前所有渲染衣料组合。

A01 单独检测不同衣层时，绑定和静立的衣层之间均已分离。使用真正的 IPC 连续碰撞检测，从该静立状态线性推进到上一版最终困难姿态，得到以下最大无碰撞步长比例。这个比例用于诊断运动路径，表示可沿这条直接路径推进的距离比例。

| 姿态 | 原始蒙皮衣层相交 | 最终衣层相交 | 最大无相交步长比例 |
| --- | --- | --- | ---: |
| 双臂交叠 | 有 | 有 | 34.33% |
| 跨身伸手 | 有 | 有 | 24.57% |
| 深蹲 | 有 | 无 | 99.96% |
| 交叉腿 | 有 | 无 | 100% |
| 举臂 | 无 | 无 | 100% |
| 扭身深蹲 | 有 | 有 | 56.89% |

这项检查使用 87,752 个 A01 衣料碰撞顶点和 162,199 个三角面。直接在已经变形的高密度渲染网格上检测完整姿态运动，单次 CPU CCD 测试耗时约 12 至 77 秒。完整衣料测试中三个模型都缺少可行的初始状态，因此没有在这些初始网格上执行声称无相交保证的 CCD 步长求解。

## 额外候选修正的质量验收

下面的数据来自上一轮最终实际网格的独立离线回放及 Blender 三角面检查。候选不具备实时完整角色验收结果。

| 角色及姿态 | 目标相交对基线 → 候选 | 超过 1.5 倍的边数基线 → 候选 | 新增越过 1.5 倍阈值的边数 |
| --- | ---: | ---: | ---: |
| A01 双臂交叠 | 234 → 140 | 2,920 → 2,905 | 9 |
| A01 跨身伸手 | 683 → 677 | 1,939 → 1,930 | 1 |
| Studio 举臂 | 312 → 295 | 214 → 214 | 3 |

Studio 举臂最大边长变化倍率还由 4.564 增至 4.637。只用总相交数量和总体 P99 评价候选会遗漏个别新损伤；上述候选均未进入正式运行时。现有的全量三角面对检查和每条边的应变检查都要在新的求解流程中保留。

## 下一阶段实现方向

1. 建立独立的导入布料模拟资产，保留原始渲染模型、材质与皮肤权重。物理衣片的接缝及层间间距在绑定状态完成准备，输出实际三角面拓扑和从模拟网格到渲染顶点的映射。发现原始相交、非流形网格或不可行的固定点轨迹时，应记录并处理相应的物理资产问题。
2. 在连续时间子步内维护布料模拟状态。对照 VCloth 和 Chaos 的动画驱动、XPBD 距离及弯曲约束，在衣片接触前计算和应用连续碰撞，统一处理身体代理体、衣片自碰撞和衣片之间的碰撞。
3. 将 IPC Toolkit 的 CCD 和接触势直接用于高精度求解路径，对照 C-IPC 的联立厚度和应变约束。首先确保物理网格具有可行的初始状态，再测试多层服装、绑定点及动画驱动。Windows 的 CPU 实现先完成验收，原游戏布料路径独立保留。
4. 对真实渲染网格做独立检查。以 Joy、A01、Studio 的连续走路、双臂交叠、跨身伸手、深蹲和恢复为验收动作，检测持续衣层穿透、身体穿透、独立衣片的自相交和每条边的拉伸。高精度路径要以有效物理网格无真实穿透为目标，同时避免新增超过应变阈值的渲染边。

本次新增 [cloth_solver_preflight.py](../Samples/VirtualStudio/Tests/cloth_solver_preflight.py)，对实际捕获网格执行 IPC 初始状态及运动诊断。它需要独立安装的 IPC Toolkit 与 NumPy，并支持仅检查全套衣料或独立衣层的碰撞。完整测试记录和被拒绝的候选见 [WindowsClothSolverFeasibility.json](../Samples/VirtualStudio/Reports/WindowsClothSolverFeasibility.json)。原有引擎运行时和 GameSDK 没有新的修复代码进入本轮基线。完整的物理模拟资产与联立求解路径仍需实现和验收。
