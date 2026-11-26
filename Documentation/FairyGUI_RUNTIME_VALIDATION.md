# FairyGUI C++ Runtime 验证说明

本文档记录 `FairyGUI_CPP_Runtime_Plan.md` 对应的可重复验证入口。运行时保持
`OPTION_FAIRYGUI=OFF` 默认值；Gate 7 要求真实项目经过至少一个发布周期后才能改变默认值。

## 当前验证状态（2026-08-02）

| 项目 | 状态 | 说明 |
|---|---|---|
| Format、Runtime、CryFairyGUI 插件和 UI2D 渲染协议 | 已实现 | Runtime 不包含图形 API 或 RenderDll 私有头；UI_Composite、离屏 RenderTarget、强引用表、设备重建和 Fence 安全的瞬态目标复用已接入；高级延期能力会显式返回不支持，不会静默降级。 |
| Windows MSVC 构建矩阵 | 通过 | Scaleform/Flash 已从仓库移除；Unity/PCH ON/ON 与 OFF/OFF、Profile 动态/静态、Dedicated Server 及 D3D11、D3D12、Vulkan Target 均通过。Debug 覆盖 Sandbox 和运行时产品，Release 覆盖实际运行时产品目标。 |
| Windows Unit/CTest | 通过 | MSVC Debug、Profile、Release、Unity/PCH OFF/OFF 与静态链接配置下均为 202 个单元测试通过；既有 `fairygui` CTest 入口继续保留。 |
| FairyGUI OFF 与 Dedicated Server 隔离 | 通过 | 两种解决方案均不生成 FairyGUI Target。 |
| 依赖、架构和资产固定检查 | 通过 | 无 Qt、MFC、ATL、Python、FairyGUI Editor、Cocos2d-x、Scaleform/GFx 运行时依赖；固定测试资产 Hash 通过；HarfBuzz 14.2.1 与 SheenBidi 3.0.0 的源码、许可证、固定提交、归档 Hash 和离线 CMake 接线由 CTest 检查。 |
| Windows clang-cl 补充编译 | 通过 | Profile、Unity OFF、PCH OFF、Sandbox OFF；Format、Runtime、UI2D FramePool 和当时基线的 160 个 Unit 已通过。该历史结果仍不是 Linux/macOS 门禁的替代品。 |
| GNU C++ 便携层补充编译 | 通过 | 独立于 CryEngine 平台宏的 Portable CMake 入口使用 MinGW-w64 GCC 13.1 编译完整 Format/Runtime 与纯 C++ Unit；修复了 `UBBParser.h` 缺失直接 `<cstdint>` 依赖。该轴用于尽早发现 GNU 编译问题，仍不替代 Linux ABI、Sanitizer 或 macOS 门禁。 |
| Windows LLVM ASan/libFuzzer 补充门禁 | 通过 | LLVM 22.1.4 clang-cl AddressSanitizer 下 160 个 Unit 通过；FUI Package Parser 的 300 秒 libFuzzer 实测执行 4,841,606 次输入、覆盖 520 个区域/1,306 个特征，未发现崩溃或 ASan 错误。该结果不替代 Linux ASan+UBSan。 |
| Windows LLVM GNU 驱动 ASan/UBSan 补充门禁 | 通过 | LLVM 22.1.4 `clang++` 使用 `-fsanitize=address,undefined` 编译完整 Format/Runtime，160 个 Unit 全部通过。Sanitizer 构建让 compiler-rt 独占全局分配拦截，精确堆分配计数仍由非 Sanitizer 性能门禁负责。该结果不替代 Linux ABI 与 LeakSanitizer。 |
| Profile 性能与内存基线 | 通过 | 参考基线以 JSON 固定 Parser/Component/Layout 时间、峰值 C++ 堆、常驻内存与 Draw Command 数；10% 时间、5% 峰值内存、1 MiB 常驻内存和精确 Draw Call 阈值均作为独立 CTest 阻断门禁。 |
| Gate 1 Sanitizer/Fuzz | 本机补充通过，正式门禁待 Linux | Windows clang-cl ASan/libFuzzer 与 GNU 风格 clang++ ASan/UBSan 已通过；规划要求的 Linux Clang ASan、UBSan、LeakSanitizer 和至少 300 秒 libFuzzer 仍必须在 Linux 环境执行。 |
| Gate 4 GPU 视觉一致 | 待采集 | 比较器和阈值已实现，仍需在 D3D11、D3D12、Vulkan/Lavapipe 采集真实截图。 |
| Gate 6 Shipping PAK | 待真实项目 | 需要对实际 Shipping PAK 审计。 |
| Gate 7 默认启用 | 待发布周期 | 至少完成一个真实项目发布周期前，`OPTION_FAIRYGUI` 必须保持 OFF。 |

因此，规划中的代码实现和 Windows 本地可执行门禁已经完成；依赖真实平台、GPU 和发布周期的
生产门禁仍保持未通过状态，不能由本机结果代替。

### 本机生命周期与渲染门禁

- 静态 UI 树（包含裁剪和文字）预热后连续 10 帧为 0 次 C++ 堆分配；测试同时覆盖普通和对齐 `operator new`。
- RenderTarget 目标句柄与采样纹理句柄均为代际句柄；Frame 的目标字段、纹理强引用表和显式 RenderTarget 强引用表都会阻止过早销毁。
- RenderTarget 销毁后由 Graphics Pipeline 发出 GPU Fence；Fence 完成前既不释放也不复用，完成后按尺寸和颜色空间进入有界瞬态池。
- Package Atlas 在加载时转成 UI2D 自有纹理和 CPU Snapshot，不再把裸引擎纹理 ID 放入 Draw Command；卸包后由 Frame 强引用延迟销毁，Device Reset 后可从 Snapshot 重传。
- Device Reset 会淘汰旧 GPU 对象，并从 CPU 注册表重新发布普通纹理和仍存活的 RenderTarget。
- Runtime 关闭时先把 UI 提交命令冲入 RenderThread，再丢弃全部待执行/飞行中的 Frame；纹理与 RenderTarget 强引用随后统一释放，避免插件卸载期间出现悬空 GPU 资源。
- 架构检查固定要求 `UI_RGBA`、`UI_Alpha`、`UI_SDFText`、`UI_MaskWrite`、`UI_Composite` 五个 Technique，并禁止恢复“跳过离屏/合成”的代码路径。
- `GLoader` 可从 `ui://` URL 创建 Image、MovieClip 和 Component，并以包 ID、资源 ID 和深度上限阻止递归组件加载。
- `ScrollPane` 覆盖 Header/Footer、锁定尺寸、PullDownRelease/PullUpRelease、Scroll/ScrollEnd 和释放回弹；锁定刷新区域时滚动百分比保持在 `[0, 1]`。
- 文本布局使用 HarfBuzz 塑形和 SheenBidi 段落级双向算法，覆盖字体回退、Ligature、Cluster、RTL、富文本样式边界、光标与选择区间。
- 文本 `AutoSize=Shrink` 会在固定控件边界内同步缩放普通/富文本字号、内嵌图片、字距、行距、描边和阴影，并在空间恢复后回到原字号。
- Transition 的 QuadOut XY 固定时间样本来自实际编译的官方 `FairyGUI-cocos2dx` `EaseManager.cpp`；Oracle 固定上游提交、源文件 SHA-256 和生成器输出 SHA-256。
- FairyGUI v2 Transition 支持 Straight、Bezier、CubicBezier 与 Catmull-Rom Motion Path；解析器限制点数、拒绝非法曲线类型和非有限坐标，并使用确定性时钟驱动路径更新。
- `GGraph` 支持圆角矩形、椭圆、凹多边形和正多边形，尺寸变化后会重建缓存 Geometry。
- 组件像素级命中测试按官方位图格式进行有界解析，采用低位优先采样，并在组件缩放后按设计尺寸同步缩放命中坐标；同时支持官方格式的子节点 Shape Hit Area，按椭圆、多边形、圆角矩形等实际几何而非包围盒判定。
- 组件和列表的 Clip Softness 会随显示变换缩放，嵌套裁剪逐边保留实际贡献边的软化距离，并通过不可变 Frame 常量传给 UI2D 像素着色器；硬 Scissor 仍限制提交范围。
- `IFairyGuiSystem::GetRuntimeStats()` 提供无分配诊断快照，统一统计对象、Package、纹理、Listener、Tween、Transition、Timer、异步请求、输入队列、Pointer Capture、Focus、拖放、MovieClip 和上一帧 Draw/Vertex/Index；生命周期测试证明对象销毁后对象绑定状态归零，运行时可用 `fgui_stats` 直接输出快照。
- `CConstructionScope` 显式拥有尚未发布的组件对象树；只有组件全部构建成功后才提交所有权，任意中途错误都会 Dispose 并回收整棵树及其代际句柄。
- 组件构建使用默认 128 层、可配置且最小为 1 的统一嵌套深度限制；source ID 索引保存紧凑的 Hash 与代际 `ObjectHandle`，覆盖重命名、重复 ID、移除晋升和 Dispose 清理，不保存裸子对象指针。
- `Constructed` 事件只在整个组件事务完成后按子节点后序、根节点最后发送，确保 Listener 观察到 Controller、Relations、Gear、Transition、首次 Layout 和 `SetupAfterAdd` 均已完成的对象树。
- BlendMode 按官方 FairyGUI Unity Runtime 的固定提交和源文件 SHA-256 锁定 `0..12` 序列值；PMA 可等价表达的 Normal、None、Add、Multiply、Screen、Off 被显式映射，Erase、Mask、Below 和 Custom 模式显式延期而不静默降级。
- `IInputMethodBridge` 在 Runtime 边界严格校验 UTF-8、规范化以 Unicode Codepoint 计数的组合选择区间，并维护 Start/Update/Commit/Cancel 状态；`IFairyGuiSystem::SubmitImeEvent()` 为 Win32、SDL/Linux 和 Cocoa 窗口层提供不含平台类型的注入入口，组合状态同时进入诊断快照。
- Transition 最后一个循环完成时会先回收 Manager Handle，再发送 `TransitionComplete`；测试在回调内立即 Dispose Owner，证明重入销毁不会留下活动 Transition 或悬空回调。
- Transition 第二批动作已覆盖 Animation、Sound、Shake、Nested Transition 与 Text/Icon，并由固定时钟验证；ColorFilter 在离屏复杂滤镜管线实现前返回明确 `UnsupportedItemType`，不会静默退化。Controller 的 PlayTransitionAction 与 ChangePageAction 使用真实线格式验证进入/离开、StopOnExit 和目标 Controller/Page ID 行为。
- `CByteBuffer::ReadF32()` 在 Format 边界直接按 IEEE-754 指数位拒绝 NaN 和正负无穷，并保持失败前游标与精确字节偏移；该实现不依赖 `std::isfinite`，在 MSVC 与启用快速浮点假设的 clang-cl 下行为一致。
- `EUtf8Policy::ReplaceAndWarn` 会对每个被替换的非法 UTF-8 序列报告精确源字节偏移；告警接收器随嵌套 Buffer 和 Package Parser 传播，调用方可在不中断兼容加载的同时获得完整诊断。
- Format 语义校验会拒绝空 Package ID、负资源/组件尺寸、越界九宫格、非法 Overflow、孤立或越界 Sprite；Block Index 拒绝进入索引表、倒序或重叠的 Segment，同时按官方契约把精确 EOF 偏移视为尾部空 Block。所有非法 offset 的诊断加法均防回绕。
- Stress 集明确覆盖 20 层真实 Component 引用链、多 Atlas 有序纹理切换和释放，以及 `TransitionComplete` 回调内卸包；已有实例在 Registry 代际句柄失效后仍安全持有 Metadata，Dispose 后引用归零。
- Profile 参考跑数固定为 Parser 中位 `0.010 ms`、Component 构造中位 `0.030 ms`、1000 节点 Layout/Command P95 `0.040 ms`、Parser 峰值 `5590 B`、Component 峰值基线 `9646 B`；当前 100 次 Component 生命周期实测峰值约 `9806 B`、常驻增长 `0 B`，仍在 5% 与 1 MiB 门限内。
- 插件提供 `fgui_capture_ppm`，通过公开 Renderer 回读接口直接生成二进制 PPM，避免截图门禁依赖外部屏幕抓取工具。

## Windows 全矩阵

在仓库根目录运行：

```powershell
& Tools/CI/run_fairygui_windows.ps1
```

脚本验证：

- 旧 Adobe UI 零残留、Unity OFF、PCH OFF 严格轴下的 Unit、Validator、插件和三个渲染后端。
- Unity ON、PCH ON 主轴下的 Unit、插件和三个渲染后端；不再存在 Scaleform ON 兼容轴。
- MSVC Debug Unit/CTest；独立测试程序使用 `FORCE_STANDARD_ASSERT`，不要求链接完整 CrySystem 断言实现。
- 动态插件与 `OPTION_STATIC_LINKING=ON` 静态插件。
- Dedicated Server 和 FairyGUI OFF 的解决方案都不生成任何 FairyGUI Target。
- 架构边界、第三方源码交付与来源、固定资产 SHA-256、坏包、差分、Golden、生命周期和性能 CTest。
- 构建独立的 `FairyGUIScreenshotComparator`，用于 GPU 截图门禁。

脚本不构建 Sandbox，也不调用 Python、FairyGUI Editor 或网络下载。

## Profile 性能基线

参考 CI 机器以显式基线配置生成候选 JSON，再由依赖 CTest 比较。普通开发配置不会误用硬件相关时间阈值：

```powershell
Tools/CMake/Win32/bin/cmake.exe -S . -B solutions_cmake/fairygui_perf_ref `
  -G "Visual Studio 17 2022" -A x64 `
  -DOPTION_FAIRYGUI=OFF `
  -DOPTION_FAIRYGUI_TESTS=ON `
  -DOPTION_SANDBOX=OFF `
  -DFAIRYGUI_PERFORMANCE_BASELINE=Code/CryPlugins/CryFairyGUI/Tests/Performance/baseline_v1.json
Tools/CMake/Win32/bin/cmake.exe --build solutions_cmake/fairygui_perf_ref `
  --config Profile --target FairyGUIUnitTest -- /m
Tools/CMake/Win32/bin/ctest.exe --test-dir solutions_cmake/fairygui_perf_ref `
  -C Profile -L performance --output-on-failure
```

候选文件使用 `cry-fairygui-performance-candidate-v1` Schema。基线只允许在同一参考机器上、确认过的性能变化后重新校准，禁止用普通开发机的一次跑数覆盖。

## GNU/Clang 便携层快速编译

在尚未准备完整 CryEngine Linux/macOS 工具链时，可先用独立 CMake 入口编译不含引擎平台宏的 Format、Runtime 和纯 C++ Unit。下面以 GCC 为例，Clang 只需替换编译器：

```powershell
Tools/CMake/Win32/bin/cmake.exe `
  -S Code/CryPlugins/CryFairyGUI/Portable `
  -B solutions_cmake/fairygui_portable_gcc -G Ninja `
  -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ `
  -DCMAKE_BUILD_TYPE=Release
Tools/CMake/Win32/bin/cmake.exe --build solutions_cmake/fairygui_portable_gcc `
  --target FairyGUIPortableUnitTest
Tools/CMake/Win32/bin/ctest.exe `
  --test-dir solutions_cmake/fairygui_portable_gcc --output-on-failure
```

此入口有意排除依赖 RenderDll/CryCommon 的 UI2D FramePool 测试；完整 Windows、Linux 和 macOS 门禁仍使用仓库根 CMake。

### Windows LLVM ASan 与 libFuzzer 补充门禁

Portable 入口还可在 Windows LLVM clang-cl 下直接运行 AddressSanitizer 和 FUI Package Parser
libFuzzer。CMake 会按 `/MD` 与 `/MT` 目标分别接入正确的 clang-cl ASan Thunk，并把运行时
DLL 复制到输出目录；Fuzz Format 库使用独立插桩，不会污染普通 Unit 目标：

```powershell
Tools/CMake/Win32/bin/cmake.exe `
  -S Code/CryPlugins/CryFairyGUI/Portable `
  -B solutions_cmake/fairygui_portable_asan -G Ninja `
  -DCMAKE_C_COMPILER=D:/softwares/LLVM/bin/clang-cl.exe `
  -DCMAKE_CXX_COMPILER=D:/softwares/LLVM/bin/clang-cl.exe `
  -DCMAKE_LINKER=D:/softwares/LLVM/bin/lld-link.exe `
  -DCMAKE_BUILD_TYPE=RelWithDebInfo `
  -DFAIRYGUI_PORTABLE_SANITIZERS=ON `
  -DFAIRYGUI_PORTABLE_FUZZ=ON
Tools/CMake/Win32/bin/cmake.exe --build solutions_cmake/fairygui_portable_asan `
  --target FairyGUIPortableUnitTest FairyGUIPortableFuzzer
$env:ASAN_OPTIONS = 'halt_on_error=1:strict_string_checks=1'
Tools/CMake/Win32/bin/ctest.exe `
  --test-dir solutions_cmake/fairygui_portable_asan --output-on-failure
solutions_cmake/fairygui_portable_asan/FairyGUIPortableFuzzer.exe `
  Code/CryPlugins/CryFairyGUI/Tests/Fuzz/Corpus `
  -max_total_time=300 -timeout=5 -rss_limit_mb=2048
```

2026-07-31 本机 LLVM 22.1.4 结果：160 个 Unit 在 ASan 下通过；300 秒 Fuzz 完成
4,841,606 次输入，最终 `cov=520`、`ft=1306`、语料 188 个/约 26 KiB、峰值 RSS
129 MiB，最慢样本不足 1 秒，未生成 Crash Artifact。Windows compiler-rt 不支持 LeakSanitizer，因此不得在
`ASAN_OPTIONS` 中设置 `detect_leaks=1`；Linux 正式门禁仍负责 ASan、UBSan、Leak 检查和
至少 300 秒 Fuzz。

Windows LLVM 的 GNU 风格驱动还可补充执行 ASan+UBSan。该配置会自动把 ASan DLL 复制到
测试程序目录；compiler-rt 必须独占全局 `new/delete` 拦截，所以测试 Harness 会明确停用自定义
分配统计器，Parser/组件峰值和静态树零分配仍由普通 Profile 性能门禁验证：

```powershell
Tools/CMake/Win32/bin/cmake.exe `
  -S Code/CryPlugins/CryFairyGUI/Portable `
  -B solutions_cmake/fairygui_portable_clang_ubsan -G Ninja `
  -DCMAKE_C_COMPILER=D:/softwares/LLVM/bin/clang.exe `
  -DCMAKE_CXX_COMPILER=D:/softwares/LLVM/bin/clang++.exe `
  -DCMAKE_BUILD_TYPE=RelWithDebInfo `
  -DFAIRYGUI_PORTABLE_SANITIZERS=ON
Tools/CMake/Win32/bin/cmake.exe --build `
  solutions_cmake/fairygui_portable_clang_ubsan --target FairyGUIPortableUnitTest
$env:ASAN_OPTIONS = 'halt_on_error=1:strict_string_checks=1'
$env:UBSAN_OPTIONS = 'halt_on_error=1:print_stacktrace=1'
Tools/CMake/Win32/bin/ctest.exe `
  --test-dir solutions_cmake/fairygui_portable_clang_ubsan --output-on-failure
```

2026-07-31 本机 LLVM 22.1.4 结果：完整编译并链接 89 个对象，160 个 Unit 在
ASan+UBSan 下通过，未报告 Address 或 Undefined Behavior 错误。

## Linux Clang Sanitizer 与 Fuzz

在 Linux 仓库根目录运行统一门禁脚本；默认同时执行 Clang ASan/UBSan、5 分钟
libFuzzer 和 GCC Unit/CTest：

```bash
bash Tools/CI/run_fairygui_linux.sh
```

可通过 `FAIRYGUI_FUZZ_SECONDS` 调整本地 Fuzz 时长；正式门禁不得低于 300 秒。
下面的命令展开仅用于排查单个轴：

```bash
cmake -S . -B solutions_cmake/fairygui_clang_asan -G Ninja \
  -DOPTION_FAIRYGUI=OFF \
  -DOPTION_FAIRYGUI_TESTS=ON \
  -DOPTION_FAIRYGUI_SANITIZERS=ON \
  -DOPTION_SANDBOX=OFF
cmake --build solutions_cmake/fairygui_clang_asan --target FairyGUIUnitTest
ctest --test-dir solutions_cmake/fairygui_clang_asan -L fairygui --output-on-failure

cmake -S . -B solutions_cmake/fairygui_fuzz -G Ninja \
  -DOPTION_FAIRYGUI=OFF \
  -DOPTION_FAIRYGUI_TESTS=OFF \
  -DOPTION_FAIRYGUI_FUZZ=ON \
  -DOPTION_SANDBOX=OFF
cmake --build solutions_cmake/fairygui_fuzz --target FairyGUIFuiFuzzer
./solutions_cmake/fairygui_fuzz/Code/CryPlugins/CryFairyGUI/FairyGUIFuiFuzzer \
  Code/CryPlugins/CryFairyGUI/Tests/Fuzz/Corpus -max_total_time=300
```

## Linux GCC

```bash
cmake -S . -B solutions_cmake/fairygui_gcc -G Ninja \
  -DCMAKE_C_COMPILER=gcc \
  -DCMAKE_CXX_COMPILER=g++ \
  -DOPTION_FAIRYGUI=OFF \
  -DOPTION_FAIRYGUI_TESTS=ON \
  -DOPTION_FAIRYGUI_TOOLS=OFF \
  -DOPTION_UNITY_BUILD=OFF \
  -DOPTION_PCH=OFF \
  -DOPTION_SANDBOX=OFF
cmake --build solutions_cmake/fairygui_gcc --target FairyGUIUnitTest
ctest --test-dir solutions_cmake/fairygui_gcc -L fairygui --output-on-failure
```

## macOS AppleClang

macOS 当前门禁只要求 Format、Runtime 和 Unit，不把尚未接入的 macOS 渲染后端伪装为已支持：

```bash
bash Tools/CI/run_fairygui_macos.sh
```

展开命令如下：

```bash
cmake -S . -B solutions_cmake/fairygui_appleclang -G Ninja \
  -DCMAKE_C_COMPILER=clang \
  -DCMAKE_CXX_COMPILER=clang++ \
  -DOPTION_FAIRYGUI=OFF \
  -DOPTION_FAIRYGUI_TESTS=ON \
  -DOPTION_FAIRYGUI_TOOLS=OFF \
  -DOPTION_UNITY_BUILD=OFF \
  -DOPTION_PCH=OFF \
  -DOPTION_SANDBOX=OFF
cmake --build solutions_cmake/fairygui_appleclang --target FairyGUIUnitTest
ctest --test-dir solutions_cmake/fairygui_appleclang -L fairygui --output-on-failure
```

## Runtime 演示

启用并加载 `CryFairyGUI` 插件后，可在控制台执行：

```text
fgui_demo_open ui/joystick/joystick.fui Main
fgui_demo_close
```

第一个命令通过正式公共 API 加载 Package、构建 Component 并挂到 `GRoot`；第二个命令执行
Dispose 和延迟卸包。项目应将 `.fui`、Atlas、字体和音频按
`FairyGUI_EXPORT_CONTRACT.json` 放入 PAK。

## GPU 截图比较

截图采集机将同一场景保存为二进制 PPM（P6）后运行：

```text
fgui_capture_ppm candidate.ppm
FairyGUIScreenshotComparator reference.ppm candidate.ppm 2 0.001 0.995 0
```

也可用 `fgui_capture_ppm candidate.ppm 1920 1080` 指定比较尺寸；命令读取当前已呈现的
Backbuffer，并通过 CryPak 写出 P6 文件。每个后端必须在相同分辨率、DPI、字体、资源和场景状态下采集。

参数依次为最大通道误差、最大差异像素比例、最小 SSIM 和判定差异像素时的通道阈值。
工具输出一行 JSON，并在越过任意阈值时返回退出码 1。D3D11、D3D12 和 Vulkan/Lavapipe
使用同一组参考图和阈值；截图采集仍必须在对应 GPU/软件 Vulkan 环境执行。

## 仍需在外部机器执行的门禁

- D3D11、D3D12、Vulkan/Lavapipe 的真实 GPU Screenshot 比较。
- Linux Clang ASan/UBSan/Fuzz、Linux GCC 和 macOS AppleClang 构建。
- 真实游戏项目的 Shipping PAK 审计和至少一个发布周期的兼容验证。

这些项目属于平台/项目发布验证，不会通过 Windows 本机构建伪造为已通过。
