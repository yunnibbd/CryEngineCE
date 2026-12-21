# 路径追踪皮肤高光语义与皮下散射

分支 `codex/character-runtime`，对照基线 `47a7fd77`。使用已经捕获的 Joy、A01、Studio 摄影棚场景，对比引擎修复前后的路径追踪画面。

## 高光贴图问题与修复

原实现直接将高光贴图的 RGB 当作绝对线性 F0。CryEngine 原生皮肤着色器使用材质反射率乘以高光贴图，例如 A01 的材质 F0 为 0.039，而贴图某个区域的 RGB 约为 0.66、0.59、0.56。将贴图值直接用作 F0 会使该处皮肤呈现金属般的强反射。

- 公共路径追踪材质接口增加 `CharacterMapSpecularMultiplier`。原生 CryEngine 高光贴图使用 RGB 与材质 F0 的乘积。绝对线性 F0 贴图继续使用原来的编码。
- CPU、D3D11 Compute、DXR 和 Vulkan 共用相同的贴图语义。实时场景捕获根据原生材质约定写入标志。
- VirtualStudio 的派生材质缓存升级为 `MAT3`，自动重建旧缓存。读取端兼容 `MAT1` 和 `MAT2`，新缓存同时支持两种反射率语义。

## 通用皮肤光学

启用了增强光学材质的 `Surface::Skin` 使用分层 GGX 反射。较宽的主反射层和较窄的油脂反射层使用一致的直接光照计算与采样概率密度。漫反射考虑光线进入和离开介质时的 Fresnel 损失。

皮下散射采用 [Disney 2015 归一化扩散模型](https://blog.selfshadow.com/publications/s2015-shading-course/burley/s2015_pbs_disney_bsdf_notes.pdf) 中的 RGB 双指数径向分布。随机采样对 RGB 概率密度做补偿，空间采样局限于材料一致且朝向相容的附近表面，并保留原始表面微法线用于高光。背光时检查相同皮肤材质的实际出射面，依据测得厚度对各颜色通道做透射衰减。这是局部表面扩散近似，完整的体积随机游走散射尚未接入。

上述计算均由引擎实现。三个人物使用原有材质值、贴图、几何和灯光。

## RTX 4090 同机位实测

原生 Linux Vulkan 硬件路径追踪，1920 × 1080，512 spp，5 次反弹，曝光 0 EV。重新从 Windows VirtualStudio 捕获的三组顶点、索引、灯光、相机和天空数据与基线逐字节一致。材质数据排除新增的乘数标志后 SHA-256 也完全一致。Joy、A01、Studio 分别有 4、2、3 个贴图采用原生乘数语义。使用相同的冻结几何和光照，实际渲染的 PNG 直接由路径追踪输出转换，未调整色彩或曝光。

| 人物 | 修复前 GPU Trace | 修复后 GPU Trace | 修复前成片用时 | 修复后成片用时 |
|---|---:|---:|---:|---:|
| Joy | 1622.76 ms | 1786.86 ms | 3.430 s | 3.824 s |
| A01 | 4276.40 ms | 4186.71 ms | 5.851 s | 5.984 s |
| Studio | 2866.66 ms | 3004.10 ms | 4.751 s | 5.063 s |

三组实际渲染共六次，均使用硬件 Vulkan 设备（NVIDIA GeForce RTX 4090），各完成 4096 次 dispatch，退出码均为 0。GPU Trace 是整张成片的累积追踪时间，墙钟时间包含场景构建、累积完成及输出开销。这组数据是固定画面单次成片计时，实时移动及游戏帧率需要独立测量。

从截图可以看到原有大面积银白高光消失，肤色与正常反射恢复，鼻梁、嘴唇和额头细节能够辨认。三组画面仍受到各自模型拓扑、贴图细节和当前局部散射近似的限制。

原始截图、日志和高分辨率对照图保存在本地 `solutions_cmake/virtualstudio-runtime-qa/rt4090-portrait/output/1920x1080-512spp` 与 `solutions_cmake/virtualstudio-runtime-qa/rt4090-skinfix/output/1920x1080-512spp`。`comparison-overview.png` 为缩略总览，三个 `*-comparison.png` 左右各保留原始 1920 × 1080 像素。原始快照校验见后者的上级目录 `snapshots/scene-match.json`。完整数值、截图哈希和相机及几何哈希见 [本轮实测记录](../Samples/VirtualStudio/Reports/WindowsRTX4090SkinPathTracing.json)。

## 功能与光栅回归

- 实际 CPU、本机 RX 550 Compute、现场 RTX 4090 Vulkan 均通过高光语义和透射回归。等价的绝对 F0 和乘数贴图输出平均 RGB 误差为 0.000/255。将乘数故意解释为绝对 F0 时，误差约 10.0078/255。RGB 扩散概率密度权重平均值分别为 0.99990、0.99999、1.00011。不同厚度的合成场景和不同材质遮挡测试均通过。
- 本机 VirtualStudio 新插件中三个角色的 384 × 216、8 spp CPU 与 Compute 平均绝对 RGB 差值分别为 0.00209、0.01330、0.00394（满量程 255），全部正常退出。现有 Compute 光追、切口、动态遮挡、取消与重启回归通过。
- Windows Profile 的 CryRenderPathTracing、CryRenderD3D11、CryRenderD3D12、CryRenderVulkan 及 VirtualStudio 均构建成功。DXR 着色器编译通过，DXR 的真实硬件运行尚未在本轮验证。
- 在独立 QA 目录分别启动新 DX11、DX12 和 Vulkan 渲染器的 GameSDK，以纯光栅模式加载 testlevel，启用粒子和 HUD，进行 60 人物的战斗测试。三个后端测试均完成，战斗前后人物数均为 60，正常退出且日志无断言及设备丢失。原有 `HumanSkin.cfx` 与光栅材质生成逻辑未发生更改。
- 原工程 `bin/win_x64` 中三种渲染器、CryAnimation、GameLauncher 和 CryGameSDK 的 SHA-256 均与修复前相同。新的 DLL 在独立 QA 输出目录进行验证。
