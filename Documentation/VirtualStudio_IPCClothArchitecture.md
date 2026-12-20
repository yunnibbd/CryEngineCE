# CryAnimation 布料求解架构与 VirtualStudio 实测

本阶段基于 `codex/character-runtime` 上的 `37244d43` 开发。上一阶段诊断记录为 [VirtualStudio_ClothSolverFeasibility.md](VirtualStudio_ClothSolverFeasibility.md)。原生 VCloth 增强位于 CryAnimation，精确布料模块也由引擎提供，VirtualStudio 使用公共接口处理运行时导入的人物资产。当前验证平台为 Windows x64。

## 模块与依赖

| 模块 | 职责 |
| --- | --- |
| [AttachmentVCloth.cpp](../Code/CryEngine/CryAnimation/AttachmentVCloth.cpp) | 原生 VCloth 附件、关节代理、材料约束、模拟网格与渲染网格绑定，以及新增三角自碰撞 |
| [TriangleSelfCollision.h](../Code/CryEngine/CryCommon/CryAnimation/TriangleSelfCollision.h) | 引擎公共三角碰撞、连续运动检测、严格边长约束和外部接触验收接口 |
| [ClothIPC](../Code/CryEngine/CryAnimation/ClothIPC) | 引擎可选 C++ DLL，使用固定提交的 IPC Toolkit 1.6.2，提供真实接触势及连续碰撞检测 |
| [CryClothIPC.h](../Code/CryEngine/CryCommon/CryAnimation/CryClothIPC.h) | 独立于具体游戏、渲染后端和第三方库类型的公共 C ABI |
| [PhysicalClothAsset.cpp](../Code/CryEngine/CryAnimation/ClothIPC/PhysicalClothAsset.cpp) | 独立物理衣片准备、原始网格可行性检查、物理网格重建、衣层分组和渲染映射 |
| [IpcClothBackend.cpp](../Code/CryEngine/CryAnimation/ClothIPC/IpcClothBackend.cpp) | 隐式时间推进、动画约束、膜片应变、弯曲、法向接触、厚度、摩擦及事务式回滚 |
| [BoundedClothCCD.h](../Code/CryEngine/CryAnimation/ClothIPC/BoundedClothCCD.h) | C-IPC 加法 CCD 确定候选步长，有限迭代的 Tight-Inclusion 检查确认安全前缀 |
| [XpbdClothPredictor.cpp](../Code/CryEngine/CryAnimation/ClothIPC/XpbdClothPredictor.cpp) | 直接调用 PositionBasedDynamics 的 CPU XPBD 距离和等距弯曲约束，为同一物理网格生成可由 IPC 验证的预测位移 |
| [NvClothRealtime.cpp](../Code/CryEngine/CryAnimation/ClothIPC/NvClothRealtime.cpp) | 可选的 NVIDIA 原生 CPU 求解器对照后端 |
| [ImportedClothIPC.inl](../Samples/VirtualStudio/Code/ImportedClothIPC.inl) | 导入角色调用引擎 DLL、维护时间步及静态姿态重铺 |
| [StudioLiveContacts.inl](../Samples/VirtualStudio/Code/StudioLiveContacts.inl) | 原始渲染三角面检查和基于每条边的质量验收 |
| [StudioJointContacts.inl](../Samples/VirtualStudio/Code/StudioJointContacts.inl) | 从角色关节代理生成独立的刚性布料碰撞网格 |

实现参考 [C-IPC](https://ipc-sim.github.io/C-IPC/) 的光滑奇异值应变势、厚度和加法 CCD，以及 [Chaos Cloth 的独立模拟资产工作流](https://dev.epicgames.com/documentation/unreal-engine/panel-cloth-editor-overview)。接入的库为 [IPC Toolkit](https://github.com/ipc-sim/ipc-toolkit)，固定提交 `078cc9fd07852a2809880f064e8b61179080aaf5`。求解器在 IPC Toolkit 提供的接触势和 CCD 之上实现膜片与弯曲模型，静态拟合的时间步为零，动画时间轴提供真实时间步。

另一个直接接入的依赖是 [PositionBasedDynamics](https://github.com/InteractiveComputerGraphics/PositionBasedDynamics)，固定提交 `10a70bc146a97873dc3c8fef372f5217e010542e`。从上游源码编译 C++ 约束实现，使用同一 Eigen 版本和双精度数据。XPBD 预测位移必须通过 IPC 的连续碰撞、材料应变及能量下降判定方可使用。其代码许可和 IPC Toolkit 许可会随 Windows 引擎布料 DLL 构建输出放入 `ThirdPartyLicenses`。

## 物理资产及求解流程

1. 读取衣物材质/部件分组，焊接同一物理衣片的重复顶点并去除退化面。用 IPC 检查初始状态的可行性。
2. 已具备可行拓扑的衣片直接采用其物理网格和绑定应变参考。存在缠绕的旧导入资产通过共用四面体采样网格构造各自分离的物理衣片，简化时再次检查整个碰撞组合。保留原渲染拓扑、UV 和材质。
3. 从已有角色关节胶囊派生布料专用刚性碰撞体，按绑定皮肤三角面重新拟合尺寸。每个胶囊使用独立的局部顶点及所属骨骼变换，同时保留解析体积，保证重建的物理衣片位于碰撞体外侧。
4. 同一求解系统包含每个动态衣片和人体碰撞体。膜片主应变在接近上限时加入应变势。每次迭代计算 IPC 接触势及其导数，在 CCD 允许的步长内寻找下降方向。动态时间步还计算隐式惯性及 IPC 切向摩擦势。
5. 任何不能完整到达约束目标的时间步都会回滚。返回引擎前再以实际输出的 float 精度验证应变和相交，避免浮点转换破坏可行状态。静态姿态编辑的大幅跳变可以重新准备旧资产的物理衣片，连续动画始终经过 CCD。
6. 将可行的物理位移传递回渲染网格。映射距离超出物理网格有效支持范围的原始顶点保留自身动画位置并计入覆盖诊断；对其余顶点计算保持渲染边长应变上限的安全位移比例。逐衣层、逐自碰撞组以及逐边验证候选结果。任何新增身体穿透、衣层相交或显著拉伸都会阻止候选替换当前结果。

当前 CPU 精确求解用于固定画质模式、姿态制作及按时间步输出的动画。实时自适应模式使用原有低开销路径。稠密旧模型的原始渲染网格需要单独判断表面质量，即使对应的物理网格已经完全可行。

## 原生 VCloth 增强

原有 `CA_VCLOTH` attachment 已经支持 `.skin` 渲染网格、独立 `.skin` 模拟网格、焊接粒子、固定点权重、关节 lozenge 碰撞代理、拉伸/剪切/弯曲、时间子步、LOD 和软件蒙皮结果传递。RC 使用 `/forceVCloth=1` 生成物理网格元数据，模拟网格顶点颜色控制固定点和模拟权重。引擎的已有 `TriangleSelfCollision` 公共实现直接接入原生 `CClothSimulator::Step`。

新增 `ca_VClothSelfCollision` 控制原生布料三角碰撞，`0` 为关闭、`1` 为开启、`2` 同时输出诊断。可设置 `ca_VClothSelfCollisionDistance`、`ca_VClothSelfCollisionPasses`、`ca_VClothSelfCollisionMaxStretch` 和 `ca_VClothSelfCollisionMaxCorrection`。默认配置保留既有 GameSDK 的求解成本。开启后针对独立模拟网格执行连续自接触检测，保持已固定粒子的位置，严格检验接触修正前后的边长比例，并拒绝新增或加重现有骨骼代理穿透的候选。接受修正时同步移动 Verlet 历史位置，避免人为注入速度。

原生 VCloth 实测还发现独立模拟网格使用渲染网格的骨骼映射长度执行 CPU skinning，导致两个皮肤骨骼列表不同时读取越界。已将模拟蒙皮使用的映射数量改为模拟皮肤的实际映射长度，并且在重建骨骼映射时同步重建渲染和模拟两套映射。该修复适用于已有的原生 VCloth 附件。

在隔离的 Windows QA 项目中从原生 Studio 上衣编译了独立模拟皮肤，并通过原生 `CA_VCLOTH` 附件执行抬手、下蹲和恢复动作。渲染皮肤使用 47 个骨骼映射，模拟皮肤使用 28 个。修复前的崩溃栈为 `VertexCommandSkin::ExecuteInternal` → `CClothPiece::UpdateSimulation`，修复后实际完成 23 个布料自接触子步，1011 个固定粒子、873 个可动粒子，启动器正常退出且断言数为零。4 个子步减少了相交数量，其他子步的相交数量与当前动画求解结果相同，最大接触修正 8.149 mm。由于测试使用的自动低模仍包含大量初始和动态几何相交，本轮没有达到全程无穿模。

## 构建和测试

Windows 引擎 CMake 提供 `OPTION_CRY_CLOTH_IPC`。开启后构建和安装 `CryClothIPC.dll` 及第三方许可；它也支持单独从 `Code/CryEngine/CryAnimation/ClothIPC` 构建。VirtualStudio 的 `Samples\VirtualStudio\Tools\build.cmd` 直接构建并安装引擎模块，联合测试输出位于 QA 工程的 `bin\win_x64`。首次构建由 CMake 下载固定版本，或通过 `CRY_CLOTH_IPC_SOURCE_DIR`、`CRY_CLOTH_PBD_SOURCE_DIR` 指定同版本源码。`CRY_CLOTH_ENABLE_NVCLOTH` 默认关闭，开启后可编译和实测官方 NvCloth 1.1.6 的 CPU 对照后端。

独立测试脚本需要 Windows Python、NumPy 和 IPC Toolkit 1.6.2 的 Python 包。

- [cloth_ipc_test.py](../Samples/VirtualStudio/Tests/cloth_ipc_test.py) 验证原生 DLL 的初始相交拒绝、活动碰撞体、双层衣物交换、硬应变上限、失败回滚、接触厚度及摩擦。
- [articulated_contacts_test.py](../Samples/VirtualStudio/Tests/articulated_contacts_test.py) 的 `--continuous-cloth` 模式捕获真实骨骼动画中间帧及独立刚性碰撞体。
- [cloth_ipc_actor_test.py](../Samples/VirtualStudio/Tests/cloth_ipc_actor_test.py) 回放实际角色的蒙皮顶点和刚性碰撞体，并使用独立的 Python IPC 检测确认物理网格状态，记录每帧应变、约束偏差和求解耗时。
- [articulated_contacts_audit.py](../Samples/VirtualStudio/Tests/articulated_contacts_audit.py) 使用 Blender 对真实渲染三角面做独立交叉检查。
- [DeformedSurfaceCollisionTests.cpp](../Code/CryEngine/CryAnimation/Vertex/DeformedSurfaceCollisionTests.cpp) 在原生 CryTest 入口验证连续自接触、固定点、严格边长与外部接触验收。

## 已定位的旧流程问题

用上一阶段保存的实际角色网格对照最初的完整蒙皮身体碰撞体，三个人物的静立物理网格均可行，但从静立直接推进到两种高难姿态时产生了以下结果。下面的最大目标应变是物理支持网格从动画顶点计算出的最大主伸长，和最终已经求解的物理应变不同。

| 人物 | 双臂交叠目标最大主伸长 | 跨身伸手目标最大主伸长 | 两种姿态的身体碰撞目标自相交 |
| --- | ---: | ---: | --- |
| Joy | 5.624 | 2.423 | 有 |
| A01 | 10.526 | 11.527 | 有 |
| Studio | 4.320 | 4.397 | 有 |

旧流程的完整蒙皮身体目标在高难姿态失去几何可行性，接触约束只能安全拒绝部分运动。此前默认的 Tight-Inclusion 在极小间距下还发生区间细分溢出，Windows 实际测试出现长时间阻塞。改为有界连续检测后基础物理测试通过，因此进一步使用独立刚性人体碰撞体避免将蒙皮身体的退化直接送入布料接触系统。

直接复用关节自碰撞的圆形胶囊也存在实际几何缺陷。其尺寸用于约束骨架，部分躯干和骨盆代理伸出人体皮肤约 130 mm。按同一角色的真实绑定皮肤表面拟合布料专用刚性代理后，重新捕获了 27 份实际蒙皮和碰撞体中间帧，三个角色的静立物理资产均通过独立相交检查。

| 人物 | 关节胶囊版本映射距离 P95 | 皮肤拟合后 P95 | 可参与布料映射的顶点 | 超出映射范围的顶点 |
| --- | ---: | ---: | ---: | ---: |
| Joy | 113.91 mm | 8.45 mm | 8,434 | 0 |
| A01 | 46.59 mm | 7.74 mm | 87,851 | 0 |
| Studio | 61.73 mm | 7.55 mm | 27,252 | 0 |

本轮还测到一个独立的 A01 时间推进故障。静立输出经 float 转换后的最大伸长为 1.099754，而内部能量势的边界为 1.099750，导致下一步计算能量直接不可行。现在材料势上限和更严格的步长接受上限各自定义，float 输出仍位于下一步能量的有效域。新增的连续应变边界回归及原生 A01 首个动作中间帧均已通过。

现有 GameSDK 的回归使用原有 testlevel、60 个角色以及原有 DX11、DX12、Vulkan 光栅路径。三个运行进程均正常退出，战斗开始和结束均保留 60 个角色，日志中的断言和设备丢失数量均为零。

## 直接接入 NvCloth 的对照结果

使用 [NVIDIA 官方 NvCloth 1.1.6](https://github.com/NVIDIAGameWorks/NvCloth) 提交 `6e86b1838ae185c527744d475d34777ff69c1b8a`，直接编译 CPU fabric cooker、求解器、每件衣物的持续粒子状态、自碰撞、衣层间碰撞、动作距离约束、连续胶囊碰撞及虚拟粒子。使用同一套物理衣片和实际姿态回放，按独立三角检测与 1.10 最大主伸长验收。NvCloth 使用 NVIDIA Source Code License (1-Way Commercial)，构建和安装保留 NvCloth 及 PxShared 的许可文件。

| 人物 | 通过端点相交与应变验收 | 最大实际主伸长 |
| --- | ---: | ---: |
| Joy | 3 / 9 | 3.8469 |
| A01 | 1 / 9 | 3.6164 |
| Studio | 1 / 9 | 3.0158 |

27 个姿态中 5 个通过。对未达到验收的快速候选，接口返回明确的应变或渲染拒绝状态。原始物理网格候选仍可用于独立审计。这个对照实现处于可选测试状态，现有原生 VCloth 和 VirtualStudio 的固定质量求解不会自动切换到它。

在 IPC 与上游 XPBD 预测组合的实际连续运动回放中，Joy 测试的 4 帧全部通过，A01 为 6 / 7，Studio 为 2 / 3。失败帧保留前一可行物理状态，实际可行输出的最大主伸长低于 1.10。相同历史的渲染三角面独立审计仍发现原始高模残余相交，下表为同一双臂交叠姿态的修复前后渲染结果。

| 人物 | 衣物自相交 | 衣层相交 | 身体与衣物相交 |
| --- | ---: | ---: | ---: |
| Joy | 177 | 0 | 541 |
| A01 | 12,714 | 234 | 641 |
| Studio | 227 | 0 | 119 |

同历史比较的渲染输出与上一阶段逐顶点一致，物理支持网格到旧高模的映射候选经过更严格的应变和接触判定后被拒绝。当前完成了引擎求解架构、原生附着件增强及错误定位，尚未彻底解决旧导入高模的相交。生产资产需要可行的物理衣片和连续的渲染表面对应关系，同时还需要原生附件间的统一衣层求解生命周期。

## 最终构建回归

- 原生 `CryAnimation.dll` 的 Profile 构建成功，三项相关 CryTest 均通过。
- `CryClothIPC.dll` 分别在启用与关闭 NvCloth 的配置下编译成功。原生 IPC 基础回归和求解器切换回归通过，引擎 CMake 选项开启及关闭时均完成配置生成。
- VirtualStudio 实际从引擎模块的新接口载入 Joy，完成静立几何捕获，物理求解最大主伸长 1.068948。旧高模的渲染修正因边长验收被拒绝。
- 原生附件改造后重新运行 GameSDK testlevel，DX11、DX12、Vulkan 三个光栅进程均正常退出，各自保留 60 个角色，断言及设备丢失均为零。

完整统计及日志索引见 [WindowsIPCClothArchitecture.json](../Samples/VirtualStudio/Reports/WindowsIPCClothArchitecture.json)。

## 面向商业级布料系统的统一验收

[Havok Cloth](https://www.havok.com/havok-cloth/) 的商业实践涵盖多层布料、夹布修复、选择性碰撞、角色体型编辑及 LOD；[NvCloth](https://github.com/NVIDIAGameWorks/NvCloth) 提供高效实时粒子约束求解器，[XRTailor](https://github.com/openxrlab/xrtailor) 提供 GPU 约束、三角层间碰撞和全局相交分析。应使用同一资产、同一骨骼输入、同一材料约束和同一接触定义完成高精度与实时路径，避免特定姿态的独立修补。

| 验收能力 | 本阶段的实现及验收方式 |
| --- | --- |
| 几何资产 | 独立可行的物理网格、刚性人体代理、绑定覆盖检查；自相交的原始高模还需要可编辑的渲染衣片资产工作流 |
| 材料约束 | 膜片应变势、IPC 安全步长、XPBD 距离与弯曲预测；逐三角面独立主应变验证 |
| 完整接触 | 物理网格的自碰撞、衣层碰撞、人体接触、厚度和摩擦，使用可行初始状态及实际连续运动序列考核 |
| 位移传递 | 物理/渲染双网格、映射覆盖诊断、渲染边长上限及实际三角面验收；未通过的候选保留可用绘制结果并记录原因 |
| 运行稳定性 | 失败回滚、有限 CCD 细分、有限迭代、静态姿态重铺、真实动画时间步、原 GameSDK 回归 |
| 商业级制作与实时表现 | 保持统一资产和约束质量，后续以持久化物理资产、衣片接缝与材料工具、渲染拓扑修复及实时 XPBD 接触路径作为完整验收项 |
