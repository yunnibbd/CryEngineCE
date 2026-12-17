# VirtualStudio V8 · Windows 实测

2026 年 12 月 17 日，在 `codex/character-runtime` 的 V7 基线 `7a7fbc7b` 上测试。环境为 Windows x64 Profile、DX11、i7-12700F、Radeon RX 550、1280 × 720。使用独立工程的 GameLauncher 和隐藏的桌面面板。测试没有切换主分支，也没有向其他平台安装二进制文件。

## 导入和编辑

下表保留源网格面数。人物编辑使用原始骨架、层级、权重和可用的形态，额外生成 16 个面部和身体区域以及微笑、闭眼两个修形。Studio 还带有腰部穿搭修形。原始姿态的绑定矩阵保留在本地元数据中。面板配套的导入记录只存数值。

| 人物 | 输入 | 骨骼 | 顶点 | 三角面 | 源形态 | 导入秒数 |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Joy | 本机 joy_player.fbx，排除独立的 Arms | 71 | 64,260 | 111,257 | 0 | 2.56 |
| A01 | Portrait_A01_Motion.fbx | 52 | 166,905 | 294,042 | 0 | 3.81 |
| Studio | VirtualStudio-Dressed.blend | 80 | 114,283 | 208,788 | 7 | 2.11 |

原生 Morph 与程序生成的参数分别计数。用真实投影坐标调用视口鼠标处理函数，拖拽三人的腰围，逐个核对其他两人参数未变。重新装配 Studio 的上衣和发型时，原件保留在隐藏槽中。换装后的 Studio 有 192,653 个顶点和 348,252 个三角面，包含隐藏的旧网格。材质或骨骼命名不标准的资源可能需要映射和手调。V8 新角色导入实测覆盖 FBX 和 Blend，单独衣物覆盖 OBJ。V7 模型转换路径的 glTF、GLB 测试不能代替 V8 新人物路径的逐格式验收。

## 动作和约束

| 人物 | 右腕抬高 m | 骨盆下移 m | 转身中点肩部纵向位移 m | 行走样本脚间纵距 m | 拖动右腕 mm | 复位误差 mm |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Joy | 0.930 | 0.310 | 0.250 | 0.275 | 279.26 | 0 |
| A01 | 0.862 | 0.310 | 0.157 | 0.275 | 276.39 | 0 |
| Studio | 0.904 | 0.310 | 0.183 | 0.275 | 281.21 | 0 |

- 状态机依次运行抬手、下蹲、转身、行走。每段两秒，过渡混合 0.18 秒。验证变量分支、倒序跳转、增量点头层、上下半身遮罩、约束循环拒绝、复制、跨场景引用、删除和撤销。
- 可达的跨人手腕目标在三次移动后的最大跟随误差低于 0.001 mm。超出臂展时 IK 保持骨长，因此示例中人物相距远时手部会与目标分开。
- 接触按关节和骨段建立球与胶囊，对道具按球或定向包围盒计算。两人初始代理重叠 53.54 mm，经 30 次 1/60 秒输入后降到 0，双方各移动 91.4 mm。动态道具反推人物约 18.83 mm。不能据此推算皮肤逐三角面完全无穿插。
- 后台烘焙 0.2 秒执行 24 个物理子步。另按 30 帧每秒烘焙 1 秒，执行 120 步，含首尾共 31 帧。保留根变换、手脚绑定目标、道具位移和朝向。重开后解除实时绑定，烘焙手腕误差 0.0165 mm。逐顶点软体、布料和发丝不写入此轨道。
- 场景文件重载后逐字段比对通过，包含骨架引用、姿态、材质、状态机、分层、灯光与约束。同一进程的同机位截图平均绝对差为 0。另启进程核对 45 个关节，最大差低于 0.001 mm。全部取样中，求解值和引擎世界坐标单分量最大偏差 0.0271 mm。

## 衣物与穿插

另取一件上衣转为纯 OBJ，去掉原骨架、权重、形态和材质，再自动贴合。21,550 个顶点得到 66,252 条非零权重，关联 23 根骨骼。逐顶点权重和的最大误差为 6.71 × 10⁻⁸。改变体型后，身体最大位移 44.34 mm，上衣最大位移 44.10 mm，上衣 21,402 个顶点移动超过 1 mm。上举时袖部所在网格的最大位移为 864.42 mm。此测试验证单独网格的转移，不能证明任意服装都能自动合身。

Win64 插件在实时蒙皮和间隙修正后、UV 拆点前导出顶点。Blender 4.5.9 LTS 按原网格索引构造 BVH。每人测静立、改形、换装三帧，另取 0.25 到 7.75 秒的 31 个时间点。每人共 34 个正常样本，加一帧关闭实时服装修正的对照，合计 105 份人物数据。下表不含关闭修正的对照帧。结果为相交三角面对数，无法直接换算成穿透深度或屏幕上的像素数。

| 取样范围 | 峰值 | 非零样本数 |
| --- | ---: | ---: |
| Joy 外层与身体 | 0 | 0 |
| Joy 内衬与身体，剔除共顶点的相邻面 | 1 | 7 |
| A01 外套、裙、袜分别与身体，外套与裙 | 0 | 0 |
| Studio 上衣与绘制身体面 | 4 | 2 |
| Studio 裤装与绘制身体面 | 0 | 0 |
| Studio 上衣与裤装 | 0 | 0 |

Joy 内衬包含共用顶点的缝合边，包含这些相邻面时峰值 26 对。非相邻面在 6.25、6.5、6.75、7、7.25、7.5、7.75 秒各检出 1 对。Studio 上衣在 6.25 和 7.25 秒各 4 对。Studio 裤装若计入源材质标记为 Nodraw 的身体内层，8 帧检出相交，下蹲峰值 440 对。原始计数和实际绘制面计数均保留。没有按连续帧或所有服装组合证明零穿插。

## 画面、性能与异常

- 两个相同道具中只调整一件材质，左右半幅平均绝对差分别为 0.6223 和 0。合并改变曝光、饱和度、对比度和渲染开关后，画面平均绝对差为 77.84，关闭环境编辑后恢复到 0。点光源数量从 4 增至 5。此项是组合验证，未单独标定各项反射、阴影和雾效的物理精度。
- 三人换装后，连续提交 110 次不同时间的姿态，每次等引擎确认。耗时 3.8929 秒，记录 243 个引擎帧循环，折合 62.42 次每秒。有效姿态更新为 28.26 次每秒。提交到确认的 P95 为 44.66 ms，三人 CPU 蒙皮和网格提交计时合计平均 25.13 ms。该数值不含显示器实际上屏统计或 GPU 时间戳。未进行极致优化。
- 测试期间修复了把 Nodraw 当可见材质、鞋被用作身体投影面、按导入顺序误认网格和道具深度接触分离量过小等问题。启动日志仍有精简关卡的 CVar 组、本地化、Lua 和 `%editor%/objects/envcube.cgf` 缺失提示。视口返回码正常，捕获和交互测试完成。

[数值摘要](WindowsV8.json) · [逐帧读数和三角面相交记录](WindowsV8.samples.json) · [本机工作室记录](../../../../VirtualStudio-Local/Reports/Desktop-v8/README.md) · [操作说明](../README.md)

逐帧文件中的 `shots` 保存 46 次捕获的对象计数、关节坐标和引擎瞬时读数，`crossings` 保存 105 份人物采样。用 `sample` 匹配同名捕获，`frame_25` 表示第 25 个四分之一秒，即 6.25 秒。`unfitted` 是关闭实时服装修正的对照。连续动作速率见数值摘要的 `measurements.three`。

## 回归

原有 13 组测试全部通过，包含六人场景、投影手势、100 次文件重开、四人独立模拟、相机、16 个口型、区间视频导出、124 份预设和 15 款发型。关闭测试专用 PYTHONPATH 后，面板独立重载三人作品，通信确认序号 42、引擎错误码 0、进程退出码 0。旧六人作品与四份新版作品均通过依赖检查和正反向时间采样。

测试项为 `document_test`、`track_test`、`resource_test`、`workshop_test`、`ensemble_test`、`panel --test`、`viewport_test`、`detail_cast`、`desktop_test`、`camera_test`、`export_test`、`dialogue_test`、`native_test`。另运行了 `studio.py --test --test-rig` 并传入本机三人作品路径。

## 复测

在原有 Win64 测试工程、角色素材和配套材质就绪后，使用仓库根目录的 PowerShell。测量脚本需要独占本机的 VirtualStudio 测试工程。请先保存相关编辑，关闭该工程的启动器。命令默认把新结果写入本机 Desktop-v8 报告目录。

```powershell
$base = Join-Path (Get-Location) 'Samples\VirtualStudio'
$tools = Join-Path $base 'Tools'
$tests = Join-Path $base 'Tests'
$lab = Join-Path (Get-Location) 'solutions_cmake\virtualstudio-content8'
$qa = Join-Path (Get-Location) 'solutions_cmake\virtualstudio-qa'
$env:PYTHONPATH = "$tools;$tests;$qa\packages;$PWD\solutions_cmake\virtualstudio-content4\packages"
$env:PYTHONDONTWRITEBYTECODE = '1'
$env:VS8 = $lab
$env:VS8_REPORT = [IO.Path]::GetFullPath("$PWD\..\VirtualStudio-Local\Reports\Desktop-v8")
$env:STUDIO_BLENDER = [IO.Path]::GetFullPath("$PWD\..\SandboxMCP\artifacts\blender\blender-4.5.9-windows-x64\blender.exe")
& "$tools\build.cmd"
if ($LASTEXITCODE) { throw 'Build failed' }
foreach ($test in 'import8_test','ensemble8_test','authoring8_test','garment8_test') {
    python -u "$tests\$test.py"
    if ($LASTEXITCODE) { throw $test }
}
& $env:STUDIO_BLENDER --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$tests\skin8_audit.py" -- $lab "$qa\Assets\objects\studio\imports"
if ($LASTEXITCODE) { throw 'Audit failed' }
python "$tests\report8.py"
```

源文件路径及本机材质对应关系见 `Tests/import8_test.py`。场景和资源分开保存，源人物、纹理、转换后的网格、原始帧与私有 DLL 不写入 Git。三个测试源均为本机已有的带衣物版本。跨项目迁移时需要同时提供兼容的资产库和版本 8 桥接。
