# CryAnimation 通用蒙皮后变形

`codex/character-runtime`。2026-12-20，基于路径追踪性能验收提交 `029747bb`。适用于需要人物软组织、衣物、发束、程序化修形或自定义离线变形的项目插件。

## 引擎接口

[IAttachmentSkin](../Code/CryEngine/CryCommon/CryAnimation/IAttachment.h) 的 `BindPostSkinningModifier` 接受一个 [IVertexPostSkinningModifier](../Code/CryEngine/CryCommon/CryAnimation/IVertexPostSkinning.h)，返回可以独立持有的绑定句柄。一个普通蒙皮附件可以连接一个变形器。VCloth 等专用附件使用各自的模拟路径，可以返回空句柄。

```cpp
struct OffsetModifier final : IVertexPostSkinningModifier
{
    bool Modify(SVertexPostSkinningMesh mesh, const void* data, uint32 size) noexcept override
    {
        if (size != sizeof(float)) return false;
        float offset;
        memcpy(&offset, data, sizeof(offset));
        for (uint32 i = 0; i < mesh.vertexCount; ++i)
            mesh.positions[i].z += offset;
        return true;
    }
};

OffsetModifier modifier;
auto binding = skin.BindPostSkinningModifier(modifier);
if (binding)
{
    float offset = 0.02f;
    binding->SetFrameData(&offset, sizeof(offset));
    // 在后续帧更新参数，在结束使用后断开绑定。
    binding->Disconnect();
}
```

真实项目应让变形器及其绑定跨帧存活，在销毁变形器、移除插件或者结束模拟前调用 `Disconnect`。连接和参数更新在主线程进行。回调在软件蒙皮作业中运行，接收当前已蒙皮的局部顶点、可用的上一帧位置、UV 和三角面索引。回调可以修改当前顶点，返回 `true` 后引擎根据上一帧最终顶点更新速度，随后的切线重算沿用原有的设置。

绑定自动选择 LOD0 软件蒙皮并优先请求其流送。LOD0 尚未加载时使用现有的低细节网格，变形回调在 LOD0 就绪后执行。原有顶点动画开关 `ca_vaEnable` 仍有效。一般游戏角色继续使用其原有的蒙皮方式。

每次设置的参数会复制到实际提交的顶点命令中。参数包上限为 `IVertexPostSkinningBinding::MaxFrameBytes`，用于小型逐帧控制参数。体积较大的拓扑和运行时状态可以由变形器持有。无效参数长度会返回失败并保留此前有效参数。回调应提供有限的顶点数据，遵守线程访问约定，禁止缓存作业临时指针和从回调中操作绑定。

引擎对每个绑定分配独立标识，排队的命令只保留此标识和当前帧参数。断开连接时首先注销标识，等待已经开始的回调完成。之后的旧命令自动跳过。替换附件模型或销毁附件同样会断开旧绑定，项目可以安全持有失效句柄并查询 `IsConnected`。该机制允许多个角色共享网格资源，同时各自使用独立变形状态。

CryAnimation 的 `CryGetVertexPostSkinningVersion` 导出提供动态模块能力检查。Windows 工作室在首次连接之前检查此版本，使用旧版 DLL 时会报告接口不可用。

后续版本 2 增加有序变形阶段及蒙皮帧标识，支持同一人物的跨附件接触，见 [变形表面碰撞](VirtualStudio_SurfaceContacts.md)。版本 1 的验收记录见下文。

## VirtualStudio 集成

软组织、衣物和发束的求解器在 [StudioVertex.inl](../Samples/VirtualStudio/Code/StudioVertex.inl) 中实现项目侧变形器。以 [DetailDriver.inl](../Samples/VirtualStudio/Code/DetailDriver.inl) 为入口，装配到具体皮肤，按帧提交模拟参数，换装时释放旧连接。项目侧继续拥有模型拓扑、模拟历史和 GPU Compute 求解资源。

工作室的 [build_detail.ps1](../Samples/VirtualStudio/Tools/build_detail.ps1) 使用标准 Win64 Profile CryAnimation 构建，随后编译工作室插件和 GPU 求解库，将匹配的普通引擎模块复制到独立运行目录。先前在 CryAnimation 中插入工作室源码的专用构建入口已迁移到公开接口。模型、物理参数及已保存的作品格式沿用现有版本。

## 验收记录

- CryAnimation 的 Windows Profile 和原生 Linux 构建通过。工作室独立运行目录中的 CryAnimation 与普通 Win64 构建产物的 SHA-256 相同。新 DLL 包含公开版本查询导出，改动前的标准 DLL 没有此导出。
- 引擎 `PostSkinningFrameSnapshotAndDisconnect` 单元测试通过。覆盖逐帧快照、非法输入回退、独立实例、旧命令失效、重新注册及最终顶点速度。
- 四人工作室测试 `detail_cast.py` 完成 16 次状态提交，检查 172 份有效部件输出。共享模型的角色使用不同模拟输入。隐藏及恢复人物、关闭及恢复三个部位、切换发型和独立裤装均通过，有限性检查及软体倒置检查均通过。加入版本查询后的最终构建再次通过这组测试及引擎单元测试。
- `detail_test.py --motion --quick` 完成静立、走路、抬手与下蹲共 48 个动作采样。在保持固定姿态和关闭模拟时均按预期执行。同时完成现有 68 份预设的字段和保存重开检查。
- `viewport_test.py` 中身体、上衣、裤装和头发四个部件均进入 GPU 求解路径。七组投影姿态操作、接触与发束 LOD 切换通过。隔离运行目录去掉 StudioCompute 动态库后，四个部件均进入 CPU 回退且保持有效输出。

| 动作采样中的部位 | 顶点数 | 求解元素数 | 最大位移 mm | 有限输出 | 倒置数 |
| --- | ---: | ---: | ---: | --- | ---: |
| 身体 | 23781 | 9354 | 5.946 | 48/48 | 0 |
| 上衣 | 45255 | 55307 | 18.938 | 48/48 | 0 |
| 裤装 | 21168 | 28669 | 9.907 | 48/48 | 0 |
| 发束 | 63360 | 2880 | 88.942 | 48/48 | 0 |

### GameSDK 光栅回归

本机 RX 550，1280 × 720，GameLauncher 独立测试工程的 testlevel，普通 CryAnimation，关闭路径追踪。每个后端包含 60 个角色、8 秒战斗输入（移动、转向、射击、手雷、换弹）和正常退出流程。

| 后端 | 战斗开始角色数 | 战斗结束角色数 | 退出码 | 日志中的断言与设备丢失 |
| --- | ---: | ---: | ---: | --- |
| DX11 | 60 | 60 | 0 | 未发现 |
| DX12 | 60 | 60 | 0 | 未发现 |
| Vulkan | 60 | 60 | 0 | 未发现 |

逐帧记录、角色计数和运行日志位于 `solutions_cmake/pathtracing-vulkan/postskin-raster-regression`。这轮检查以接口集成和渲染回归为目标。

原始测试日志位于 `solutions_cmake/virtualstudio-qa/verification/public-postskin-build`。四人逐次结果位于 `verification/owners-015304/actors.json` 和最终复测的 `verification/owners-020259/actors.json`，动作数据位于 `verification/detail-015556/motion.json`，并附静立、走路、抬手、下蹲及关闭模拟后的截图。这些数值反映本次变形作业与既有求解器的稳定性。完整逐三角面穿插检测、其他平台的插件求解器实测和性能优化仍属于后续验证范围。
