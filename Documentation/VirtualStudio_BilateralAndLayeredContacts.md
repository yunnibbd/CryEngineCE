# 双臂协同与多层衣料接触

本轮以 `codex/character-runtime` 的 `fd67f228` 为直接基线，使用本机 Windows x64 Profile、Radeon RX 550 和独立 VirtualStudio DX11 工程。该基线包含此前的 CryAudio 退出断言修复和连续衣料贴合改动。

## 跨表面相交上涨的原因

上一轮记录中 Joy 的九种姿态衣料跨表面相交累计为 206 → 995，A01 为 12,365 → 15,123。对同一作者输入、实际骨骼变换和蒙皮网格进行分阶段检测后，确认了两个不同的机制。

- Joy 的旧局部手部目标位于身体内部，关节求解将其推向胸部后侧。首次改成前侧可行目标后，双臂才实际交叠在胸前。以测试坐标的胸部为相对原点，旧版本右、左手腕的 Y 坐标为 +103、+151 mm，`fd67f228` 为 −248、−218 mm。测试人物的正面朝 −Y 轴。上一轮保留旧关节变换的连续衣料实验累计只有 118 对相交，切换局部 IK 后增加至 995 对。由此可定位上涨主要源于求解后的实际姿态变化。
- A01 的原始绑定网格已有 18,854 对衣料自相交，身体与内层服装有 1,665 对相交，衣层之间没有相交。`fd67f228` 的静立样本中，内层修正后身体与内层剩余 250 对，内层与连衣裙新产生 255 对，连衣裙与开衫新产生 53 对。原有按衣层依次修正的流程在移动内层后才为外层建立检测基准，且外层无法同时纠正已经固定的内层，形成了真实的跨层接触转移。

在同一轮 `neutral → folded_arms → reach_across → twisted_crouch` 的直接基线采样中，Joy 双臂交叠时剩余的 901 对衣料跨表面相交集中在手臂与胸前衣料，涉及前臂、肩部和内衬。A01 双臂交叠及跨身伸手时仍有手臂与开衫、内层与连衣裙、裙与开衫之间的接触。各表面及骨区的独立计数保存在报告附带的诊断数据中。

## 实现

- [joint_contacts.py](../Samples/VirtualStudio/Tools/joint_contacts.py) 从模型及当前可见衣料提取躯干实际表面采样。 [live_pose.py](../Samples/VirtualStudio/Tools/live_pose.py) 在原有局部 IK 目标上检查完整手臂段、手掌、对侧手臂及躯干样本。先求解世界空间和道具目标，再协同评估两条可编辑的局部手臂。目标位移也参与候选评分，避免微小的包络误差收益带来过大的手腕偏移。
- [StudioLiveContacts.inl](../Samples/VirtualStudio/Code/StudioLiveContacts.inl) 在连续衣料贴合后增加联合接触求解。同源缝口和配对的双面衣料使用共同位移粒子，身体共享点保持固定。所有相关衣层按真实三角面同时约束，检查自相交、跨表面相交、已消除的接触、原始输入中新增的接触及身体侧有向距离。候选解需要通过实际网格回查与位移、边长约束。对连续与离散接触候选使用一致的接触预算。
- 对局部投影停滞的相交面，根据实际交线端点求位移方向，使用入射侧和身体外侧约束避免向错误方向解纠缠，再用整个衣料系统的接触检测回查。对于可能转移到其他衣层的接触，尝试按接触点重心坐标分配预测位移，让内外层共同满足间距。遇到整个系统或单对衣层的候选均无法继续下降时，按相交三角面中的活动粒子建立连通区域，分别修正相互独立的区域。QA 日志记录预测、交线和连通区域候选的尝试及接受次数。
- [LiveRig.inl](../Samples/VirtualStudio/Code/LiveRig.inl) 增加显式 QA 采样开关，在同一次人物更新中保留关节求解与蒙皮后的真实输入，以及最终提交到绘制网格的位置。[articulated_contacts_audit.py](../Samples/VirtualStudio/Tests/articulated_contacts_audit.py) 使用 Blender 的 BVH 和独立的三角面相交判断统计相交对数及交线长度。

## 开源实现参考

| 项目 | 许可证 | 可复用的技术及接入条件 |
| --- | --- | --- |
| [XRTailor](https://github.com/openxrlab/xrtailor) | Apache-2.0 | 最贴近穿模问题，兼有多层布料碰撞、预测接触、交线最小化及碰撞区域优化。现有实现采用 CUDA，本轮借鉴其接触处理方法，用 CryEngine 现有 CPU 网格和任务调度验证。 |
| [IPC Toolkit](https://github.com/ipc-sim/ipc-toolkit) | MIT | C++ 连续碰撞检测、点/边/三角面距离、接触势函数及安全步长，可作为通用几何接触模块的参考。物理积分器和求解器仍需由调用方提供。 |
| [Codim-IPC](https://github.com/ipc-sim/Codim-IPC) | Apache-2.0 | 薄壳、布料和杆状结构的联合接触及应变限制，可以参考其高精度服装和头发求解。 |
| [libuipc](https://github.com/SpiriMirror/libuipc) | Apache-2.0 | 刚体、有限元软体、薄壳及发束在统一求解系统中接触，CUDA 路径适用于后续 NVIDIA GPU 高精度验证。 |
| [Newton](https://github.com/newton-physics/newton) | Apache-2.0 | VBD、XPBD、软体、布料和多求解器耦合架构，可用于对照长期人物物理系统设计。 |

本轮还将开源仓库拉取到本机 QA 的 `reference` 目录，只读取源码，核对以下具体实现。

- XRTailor `a5a4a1cb88354fcd1e9eae186e227bb6e2e4ec88` 中相交边面连通区域和梯度累加的处理，借鉴到移动粒子的连通区域候选。 [GlobalIntersectionAnalysis.cu](https://github.com/openxrlab/xrtailor/blob/a5a4a1cb88354fcd1e9eae186e227bb6e2e4ec88/xrtailor/src/physics/icm/GlobalIntersectionAnalysis.cu) · [IntersectionContourMinimization.cu](https://github.com/openxrlab/xrtailor/blob/a5a4a1cb88354fcd1e9eae186e227bb6e2e4ec88/xrtailor/src/physics/icm/IntersectionContourMinimization.cu)
- 同一版本中保存入射侧的顶点、边预测接触以及按逆质量构建的碰撞区域目标函数。当前实现使用现有 CryAnimation 网格 BVH 和顶点/面接触约束，允许两件衣料按活动粒子共同移动。 [Solver.cu](https://github.com/openxrlab/xrtailor/blob/a5a4a1cb88354fcd1e9eae186e227bb6e2e4ec88/xrtailor/src/physics/predictive_contact/Solver.cu) · [ImpactZoneOptimizer.cu](https://github.com/openxrlab/xrtailor/blob/a5a4a1cb88354fcd1e9eae186e227bb6e2e4ec88/xrtailor/src/physics/impact_zone/ImpactZoneOptimizer.cu)
- IPC Toolkit `084f918b04bf48ae4e4980ccb8213e8bd76a2394` 的初始距离判断、连续碰撞与接触屏障。零距离时屏障不可直接用于已经交叠的原始网格，因此源几何解纠缠和后续连续动力学需要分别处理。 [check_initial_distance.hpp](https://github.com/ipc-sim/ipc-toolkit/blob/084f918b04bf48ae4e4980ccb8213e8bd76a2394/src/ipc/ccd/check_initial_distance.hpp) · [barrier.cpp](https://github.com/ipc-sim/ipc-toolkit/blob/084f918b04bf48ae4e4980ccb8213e8bd76a2394/src/ipc/barrier/barrier.cpp)

交线梯度的实现同时参考 [XRTailor 技术说明](https://github.com/openxrlab/xrtailor/blob/main/docs/en/source/getting_started/technical_brief.md) 和 Ye、Zhao 的 [有向变形表面交线最小化论文](https://nlpr.ia.ac.cn/ivc/faculty/JuntaoYe/pdf/2012SCA_OnContourMinimization.pdf)。本轮接入为适配现有 CryEngine 数据结构的独立 CPU 实现，开源项目本身仍可作为后续完整求解器的对照。

## 验收范围

使用 Joy、A01、Studio 的真实导入资产，分别检测静立、跨步、双臂交叠、跨身伸手、深蹲、交叉腿、举臂、扭身深蹲和恢复九种姿态。世界空间手部输入骨骼变换、骨段长度、有限网格数据及关节误差进行回归检查。计数排除共享索引及相邻自碰撞三角面，并依据可见材质分组。相交对数和交线长度均来自实际网格，不能直接换算为肉眼可见穿模面积或深度。

## Windows 实测

使用上一轮的完整九姿态实际网格作为直接基线。重新审计了 `fd67f228` 的 27 组绘制网格，当前版本同样完成 27 组绘制网格及对应的蒙皮后输入采样。

| 角色 | 衣料跨表面相交对数（基线 → 当前） | 相交对数下降 | 交线累计长度 mm（基线 → 当前） | 服装自相交（基线 → 当前） |
| --- | ---: | ---: | ---: | ---: |
| Joy | 995 → 541 | 45.63% | 1,592.1 → 840.1 | 4,482 → 4,521 |
| A01 | 15,123 → 10,741 | 28.98% | 26,451.0 → 19,241.5 | 136,444 → 136,303 |
| Studio | 892 → 872 | 2.24% | 1,254.1 → 1,104.4 | 3,708 → 4,010 |

| 角色 | 双臂交叠（基线 → 当前） | 跨身伸手（基线 → 当前） | 扭身深蹲（基线 → 当前） |
| --- | ---: | ---: | ---: |
| Joy | 908 → 509 | 63 → 32 | 0 → 0 |
| A01 | 2,462 → 1,516 | 3,486 → 2,655 | 3,546 → 3,112 |
| Studio | 18 → 130 | 0 → 0 | 294 → 247 |

Joy 当前九种姿态中七种衣料跨表面相交为 0，双臂交叠和跨身伸手仍有残差。A01 静立时衣料跨表面相交由 558 降至 330，其中原先新产生的 308 对衣层相交降至 0，剩余对数均在身体与内层服装之间。A01 双臂交叠、跨身伸手中，蒙皮输入原本无相交的衣层对在最终结果也保持为 0；深蹲与扭身深蹲仍分别新增 906、1,033 对，说明复杂衣层还没有完全解纠缠。Studio 双臂交叠的相交对数比上一轮增加，其他姿态的消减使累计结果降低。其当前双臂交叠和扭身深蹲的蒙皮输入自相交分别为 831、1,188，对照采样为 727、1,071，局部手部可行目标改变了实际衣料形状。

27 组实际几何通过有限性、骨长、关节约束和每类表面修正前后计数的运行时检查。最大关节残余分别为 Joy 0.852 mm、A01 0.013 mm、Studio 0.468 mm。独立检测的发丝相关跨表面相交累计分别为 1,746、11,458、3,863，上轮为 1,746、11,063、3,858。A01 双臂和开衫姿态变化影响了发丝与衣料的接触，仍需继续处理。

QA 记录显示 113 次交线候选中 22 次被接受，105 次局部连通区域候选中 45 次被接受。62 次预测接触候选在当前 27 组样本中均未通过联合约束验收，因此本轮已测得的收益来自整体衣层约束、交线及连通区域求解。新增的预测接触候选仍受回查约束。

额外导入命名任意的 OBJ 衣片，显示、隐藏、恢复、关闭及重新开启碰撞和形态变化六个状态均完成。当前显示状态的相交由 441 降至 101，重新显示后为 92，形态变化时由 725 降至 217。上一轮对应显示及形态变化终值为 0、53，当前服装目标姿态的输入几何不同，生成衣片的残余接触仍有回归。自适应预览静立、双臂交叠、恢复分别耗时 567、818、582 ms，均正常退出。

固定质量模式的蒙皮与接触阶段用时中位数由 Joy 1,555 增至 2,506 ms，A01 13,678 增至 28,713 ms，Studio 2,696 增至 3,867 ms。该模式包含实际网格的多次检测及候选验证，适用于高精度姿态检查，交互性能仍需专项优化。当前统计未包含实际 GPU 绘制和显示帧率。

### GameSDK 回归

上一轮 CryAudio 生命周期修复随 `fd67f228` 已提交并推送。本轮新增代码集中于 VirtualStudio 独立插件、控制工具及 QA。使用本机 GameSDK 的 60 人 testlevel 战斗回归检查 Windows 的三种既有渲染后端，每个后端保留全部角色并执行八秒战斗输入。

| 渲染后端 | 战斗开始 → 结束角色数 | 退出码 | 断言数 | GPU 设备丢失数 |
| --- | ---: | ---: | ---: | ---: |
| DX11 | 60 → 60 | 0 | 0 | 0 |
| DX12 | 60 → 60 | 0 | 0 | 0 |
| Vulkan | 60 → 60 | 0 | 0 | 0 |

完整逐姿态、逐衣层输入输出数据、独立交线长度、原始绑定网格、源代码参考版本、求解候选记录、换装与预览数据，以及 GameSDK 日志摘要见 [WindowsBilateralLayeredContacts.json](../Samples/VirtualStudio/Reports/WindowsBilateralLayeredContacts.json)。本机原始顶点、同机位截图及审计位于 `solutions_cmake/virtualstudio-qa/verification/bilateral-contacts`，GameSDK 回归日志位于 `solutions_cmake/pathtracing-vulkan/bilateral-contacts-raster-regression`。
