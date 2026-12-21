# VirtualStudio 原生人物、IK、路径追踪材质与 OpenXR

开发分支为 `codex/character-runtime`，基线提交为 `2ca08f6f`。本阶段先完成 Windows 引擎功能。测试数据来自本机 RX 550、独立的 Atelier 和 GameSDK 测试工程。

## 1. 原生人物运行时

`CryAnimation/IRuntimeCharacter.h` 提供版本化的 `CryGetRuntimeCharacterInterface` 入口。`Create` 将导入的骨骼、带最多八个骨骼影响的蒙皮顶点、材质网格和稀疏 Morph 转为标准 `ICharacterInstance`、Skeleton、Skin 和 Attachment。导入方可以取得骨骼索引的重映射。输入描述数据在创建时复制，角色实例由引擎引用计数管理。

`SetPose` 在动画任务和蒙皮任务同步后发布骨骼姿态。动画命令执行结束后、附件更新前重新应用持续的外部姿态。`SetPose(character, nullptr, 0)` 释放外部姿态覆盖，`SetMorph` 通过名称更新原生 Morph。普通动画实例的外部姿态数组为空，沿用原有动画流程。

VirtualStudio 导入工具生成 `.vsn` 原生运行时描述。人物可在原有编辑流程中启用 `nativeRuntime`，接入原生计算蒙皮、附件和 Morph。开启已有的精细碰撞求解后，现有求解结果经标准蒙皮后处理接口按姿态序号传回原生附件，避免读取上一姿态的表面。此次没有改变接触、布料或头发碰撞求解算法。

## 2. 全身 IK 与动作重定向

`IRuntimeCharacter::SolveIK` 在角色空间求解多个手脚目标，支持链根、位置及旋转权重、关节约束权重。`Retarget` 根据源与目标的关节绑定轴传递旋转，并支持根运动或明确指定运动关节的平移比例。未映射的关节保留调用方提供的姿态。

VirtualStudio 人物控制中可启用引擎 IK 并选择动作来源。包含源角色的骨架映射、实例级状态、源角色删除和场景保存加载。Joy、A01、Studio 的实测使用各自导入的骨架，独立设置四个手脚位置目标，测试时复用已计算的动画输入，由引擎执行 IK。

## 3. 路径追踪人物材质

`IPathTracer.h` 的 `CharacterOptics` 和 `CharacterMapSlot` 为 CPU、GPU Compute、DXR、Vulkan 提供共用的数据描述。可设置线性颜色、高光、法线、粗糙度、金属度、散射贴图，以及散射距离、折射率、各向异性、织物光泽、透射和厚度。旧材质沿用原有的数据路径。新增模型支持以下光学效果。

- 皮肤双高光波瓣及归一化的空间扩散近似。
- 眼睛角膜菲涅耳、折射和全内反射。
- 头发沿切线的双波瓣高光及透射。
- 织物 Charlie sheen 与独立 PBR 贴图。
- CPU 和 GPU 共用材质含义，GPU 实时光追将扰动后的法线提供给降噪器。

GameSDK 等通用场景以 `r_PathTracingCharacterMaterials` 实验开关启用新增路径追踪材质，默认值为 `0`。Studio 静帧使用版本化 `MAT2` 描述，兼容已有 `MAT1` 数据。资源编译器导出的双通道有符号法线贴图会转换为追踪器可以解码的数据。

当前皮肤实现是基于表面扩散的近似。头发着色支持既有模型网格上的纤维方向，角膜效果需要模型提供对应表面。完整体积散射、逐发丝几何光追及真实硬件的材质表现需要后续按实际资源条件验证。三个人物的 CPU 与 GPU 软件光追已完成同机位及同采样数测试，DXR 和 Vulkan 着色器已通过构建。

## 4. OpenXR Windows 接入

`CryOpenXR` 插件采用 Khronos OpenXR 运行时接口，包含 HMD 与手柄追踪、独立双眼投影矩阵、D3D11 双眼 Swapchain、帧等待及提交、四边形覆盖层、抓握及瞄准姿态、触发器与摇杆、震动反馈，支持运行时提供的 `XR_EXT_hand_tracking` 26 关节手部追踪。VirtualStudio 通过 `--openxr` 使用头显相机。HMD 和手柄状态也通过引擎 `IHmdDevice`、`IHmdController` 及 `IOpenXRDevice` 提供给其他项目。

Windows 构建配置启用 `PLUGIN_VR_OPENXR=ON`，将 `CRY_OPENXR_SDK_ROOT` 指向 OpenXR SDK 的源码或安装目录。可通过 `CRY_OPENXR_LOADER` 指定待部署的 `openxr_loader.dll`。本次构建基于 Khronos [OpenXR-SDK release-1.1.49](https://github.com/KhronosGroup/OpenXR-SDK/tree/release-1.1.49)，图形绑定参照 [OpenXR 规范](https://registry.khronos.org/OpenXR/specs/1.1/html/xrspec.html)。玩家项目加载 `CryOpenXR` 插件后，由已安装的 OpenXR 运行时完成设备发现。没有运行时或头显时回到桌面模式。其他渲染后端仍可使用各自原有的设备路径。

```powershell
cmake -S . -B <Windows-build> -DPLUGIN_VR_OPENXR=ON -DCRY_OPENXR_SDK_ROOT=<OpenXR-SDK> -DCRY_OPENXR_LOADER=<openxr_loader.dll>
python Samples/VirtualStudio/Tools/studio.py --openxr
```

### 双眼渲染断言

本地模拟 OpenXR 运行时复现了 `ShadowMask.cpp:301` 的 stencil 引用计数断言。`RT_PreRenderScene` 在双眼渲染前只调用一次，左眼的阴影阶段改变了共享计数，随后右眼开始新的深度和 stencil 目标时沿用了旧值。修复位于 `CD3DStereoRenderer::RenderScene` 的右眼顺序提交处，在该眼执行渲染管线前重新初始化计数。保留 `ShadowMask` 的原始断言及正常的双眼提交验证。

## 5. Windows 验收方式

使用独立的 `solutions_cmake/virtualstudio-runtime-qa` 和 `bin/virtualstudio_runtime_qa`，主工程安装目录及原始模型资源保留。具体数值、运行日志和本地输出目录见 [WindowsNativeRuntimeOpticsOpenXR.json](../Samples/VirtualStudio/Reports/WindowsNativeRuntimeOpticsOpenXR.json)。

- `native_runtime_test.py` 实测三个人物的原生蒙皮、骨骼同步、手脚 IK、跨骨架动作和已有碰撞结果的对接。
- `character_material_test.py` 在相同人物、摄影棚、曝光和机位以 CPU 与 D3D11 GPU Compute 分别完成静帧，记录采样数、实际后端和像素误差。
- `openxr_test.py` 使用 Khronos Loader 验证无运行时的桌面回退。实际头显缺席时，独立测试版插件使用 `RuntimeMock.cpp` 提供的双眼 D3D11 纹理、姿态和动作接口验证提交顺序、左右眼颜色独立性、手关节和正常销毁。测试版由 `CRY_OPENXR_TEST_RUNTIME` 编译定义构建，仅在隔离目录使用。正式插件使用 Khronos Loader。测试保持断言开启并检查断言日志。
- 使用已有 `ProbeBench` 在 GameSDK testlevel 进行独立的 Windows 纯光栅回归，开启 60 个 AI、战斗输入、粒子和 HUD。

本阶段以功能正确性为目标。原生运行时增加了实际动画与附件工作的成本，已有精细碰撞求解仍可产生明显等待。由真实 VR 设备产生的运动延迟、控制器兼容性、视觉舒适度和硬件光追的运行性能需要对应设备实测。
