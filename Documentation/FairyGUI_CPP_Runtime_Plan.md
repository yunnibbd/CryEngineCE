# CryEngine FairyGUI C++ Runtime 代码总规划

## 1. 文档目标

本文档定义将 FairyGUI Runtime 以纯 C++ 方式接入 CryEngine 的总体代码方案。

本阶段只实现运行时，不包含 FairyGUI Editor 集成。FairyGUI Editor 继续作为外部资源制作工具，向项目输出 .fui、图集、字体和音频资源。

现有 Scaleform/Flash 代码只用于研究以下 CryEngine 接入机制：

- 主线程到渲染线程的数据提交。
- RenderTarget 与 DisplayContext 管理。
- PrimitiveRenderPass。
- Blend、Scissor 和 Stencil 状态。
- 纹理、ResourceSet、PSO 和设备资源生命周期。

新 Runtime 不允许依赖 GFx、SWF、IFlashPlayer、CSFRenderer、Scaleform Shader 或 Scaleform SDK。

## 2. 核心原则

- 不机械翻译全部 C# 文件，而是等价移植 FairyGUI 的包格式、对象语义和行为。
- 不依赖现有 CryUI。
- 不依赖 Scaleform/GFx/SWF。
- 不包含 FairyGUI Editor、Qt 编辑面板或资源可视化编辑功能。
- Runtime Core 不接触 gEnv、CryRenderer、CryInput、Win32、Qt、MFC、ATL。
- RenderDll 只认识通用 UI2D 帧数据，不认识 GObject、Controller 或其他 FairyGUI 对象。
- 主线程生成不可变 UI 帧，渲染线程只消费帧数据。
- 每个实施阶段必须能够独立编译、独立测试和独立回退。
- 所有来自文件的数据都必须做边界检查，不允许使用 assert 处理损坏资源。
- 第一阶段固定 FairyGUI Editor 版本和导出契约，避免边开发边追逐格式变化。

## 3. 总体架构

~~~mermaid
flowchart TD
    Editor["FairyGUI Editor（外部工具）"]
    Assets[".fui / Atlas / Font / Audio"]
    Format["FairyGUIFormat<br/>.fui 安全解析"]
    Runtime["FairyGUIRuntime<br/>对象树、布局、状态、事件"]
    Plugin["CryFairyGUI<br/>CryEngine 平台适配"]
    Protocol["CryCommon::IUIRenderer<br/>通用 UI2D 协议"]
    Backend["RenderDll::CUI2DRenderer<br/>GPU 后端"]
    APIs["D3D11 / D3D12 / Vulkan"]

    Editor --> Assets
    Assets --> Format
    Format --> Runtime
    Runtime --> Plugin
    Plugin --> Protocol
    Protocol --> Backend
    Backend --> APIs
~~~

建议建立以下编译目标：

| Target | 类型 | 责任 | 依赖 |
|---|---|---|---|
| FairyGUIFormat | 静态库 | .fui 二进制读取、校验和不可变 PackageData | CryCore/CryMath 或标准库 |
| FairyGUIRuntime | 静态库 | 对象树、布局、状态、事件、动画、绘制命令 | FairyGUIFormat |
| CryFairyGUI | 引擎插件 | CryPak、CryInput、FreeType、CryAudio、IUIRenderer 适配 | FairyGUIRuntime |
| FairyGUIUnitTest | 单元测试 | Format、Runtime、Fake Backends 测试 | Format、Runtime |
| FairyGUIPackageValidator | 可选控制台程序 | 离线验证 .fui 导出契约 | FairyGUIFormat |
| CUI2DRenderer | 编译进各 CryRender 模块 | GPU 资源、帧池、批处理和 Graphics Pipeline Stage | RenderDll |

依赖方向必须固定：

~~~text
FairyGUIFormat
      ↓
FairyGUIRuntime
      ↓
CryFairyGUI
      ↓
CryCommon::IUIRenderer
      ↓
RenderDll::CUI2DRenderer
~~~

Format 和 Runtime 不允许反向依赖 CryFairyGUI 或 RenderDll。

## 4. 目录规划

~~~text
Code/CryPlugins/CryFairyGUI/
├── Interface/
│   ├── IFairyGuiPlugin.h
│   ├── IFairyGuiSystem.h
│   ├── IFairyGuiObject.h
│   ├── FairyGuiHandles.h
│   ├── FairyGuiEvents.h
│   └── FairyGuiVersion.h
│
├── Format/
│   ├── CMakeLists.txt
│   ├── FuiFormat.h
│   ├── FuiWireEnums.h
│   ├── FuiError.h
│   ├── Result.h
│   ├── OwnedBuffer.h/.cpp
│   ├── ByteBuffer.h/.cpp
│   ├── FuiBlockIndex.h/.cpp
│   ├── PackageData.h/.cpp
│   ├── PackageItem.h
│   ├── AtlasSprite.h
│   ├── PackageParser.h/.cpp
│   ├── ComponentBlueprint.h
│   ├── ComponentBlueprintParser.h/.cpp
│   └── PackageDump.h/.cpp
│
├── Runtime/
│   ├── CMakeLists.txt
│   ├── Foundation/
│   ├── Package/
│   ├── Display/
│   ├── Rendering/
│   ├── Events/
│   ├── Layout/
│   ├── State/
│   ├── Animation/
│   ├── Input/
│   ├── Text/
│   ├── Controls/
│   └── Resources/
│
├── Module/
│   ├── CMakeLists.txt
│   ├── CryFairyGuiPlugin.h/.cpp
│   ├── CryFairyGuiSystem.h/.cpp
│   ├── CryClock.h/.cpp
│   ├── Rendering/
│   ├── Input/
│   ├── Resources/
│   ├── Text/
│   └── Audio/
│
├── Tests/
│   ├── Unit/
│   ├── Differential/
│   ├── Golden/
│   ├── Fuzz/
│   └── Fixtures/
│
├── LICENSE.fairygui.txt
└── UPSTREAM.md
~~~

RenderDll 新增：

~~~text
Code/CryEngine/RenderDll/Common/UI2D/
├── UI2DRenderer.h/.cpp
├── UI2DFramePool.h/.cpp
├── UI2DResourceCache.h/.cpp
├── UI2DTextureRegistry.h/.cpp
├── UI2DTransientTargets.h/.cpp
├── UI2DPrimitiveBuilder.h/.cpp
└── UI2DStats.h/.cpp

Code/CryEngine/RenderDll/XRenderD3D9/GraphicsPipeline/
├── UI2DStage.h
└── UI2DStage.cpp

Engine/Shaders/HWScripts/CryFX/
├── UI2D.cfx
└── UI2DCommon.cfi
~~~

## 5. 公共游戏 API

公共 API 使用 generation handle，避免将 Runtime 中的 STL 容器或对象所有权暴露到 DLL 外。

~~~cpp
struct SFairyGuiPackageHandle
{
	uint32 index;
	uint32 generation;
};

struct SFairyGuiObjectHandle
{
	uint32 index;
	uint32 generation;
};

struct SFairyGuiTransitionHandle
{
	uint32 index;
	uint32 generation;
};

struct IFairyGuiSystem
{
	virtual bool LoadPackage(
		const char* path,
		SFairyGuiPackageHandle& outHandle,
		SFairyGuiError* pError = nullptr) = 0;

	virtual void UnloadPackage(SFairyGuiPackageHandle package) = 0;

	virtual bool CreateObject(
		SFairyGuiPackageHandle package,
		const char* resourceName,
		SFairyGuiObjectHandle& outObject) = 0;

	virtual SFairyGuiObjectHandle GetRoot() const = 0;

	virtual IFairyGuiObject* ResolveObject(
		SFairyGuiObjectHandle handle) = 0;

	virtual void SetDesignResolution(
		uint32 width,
		uint32 height,
		EFairyGuiScaleMode mode) = 0;

	virtual void Shutdown() = 0;
};
~~~

IFairyGuiObject 第一版提供：

- SetVisible。
- SetPosition。
- SetSize。
- SetScale。
- SetText。
- SetIcon。
- SetSelected。
- SetControllerPage。
- PlayTransition。
- StopTransition。
- AddEventListener。
- RemoveEventListener。
- Dispose。

Runtime 内部保留 FairyGUI 的常用类名，例如 GObject、GComponent 和 GButton；游戏侧优先通过稳定接口和 handle 访问。

## 6. Format 层

### 6.1 Foundation 文件

- FuiWireEnums.h：只保存磁盘格式的精确数值枚举。
- FuiFormat.h：魔数、支持版本、segment 名称、数量和深度上限。
- FuiError.h：错误码、文件路径、绝对 offset、block、package/item/component ID 和上下文链。
- Result.h：不使用异常的 TResult 类型。
- OwnedBuffer：拥有完整文件数据并创建只读 subview。
- FuiBlockIndex：读取 segment count 和 short/int offset table。

磁盘枚举与 Runtime 枚举必须分离，通过显式函数进行转换，避免未来格式值变化直接污染运行时。

### 6.2 ByteBuffer

参考旧 C# 的 ByteBuffer 行为，但 C++ 版本必须补齐所有边界检查。

~~~cpp
class CByteBuffer
{
public:
	TResult<uint8>       ReadU8();
	TResult<uint16>      ReadU16();
	TResult<int16>       ReadI16();
	TResult<uint32>      ReadU32();
	TResult<int32>       ReadI32();
	TResult<float>       ReadF32();
	TResult<bool>        ReadBool();
	TResult<string>      ReadUtf8();
	TResult<string_view> ReadStringRef();
	TResult<CBufferView> ReadBufferView();

	TResult<void> Skip(size_t count);
	TResult<bool> SeekBlock(size_t indexTableOffset, uint8 blockIndex);
};
~~~

规则：

- 默认按 FairyGUI 文件端序读取。
- 所有 offset、count、length 计算使用 checked arithmetic。
- 字符串索引 65534 表示 null，65533 表示空字符串。
- SeekBlock 失败时恢复原 cursor。
- 对 string、item、child 和嵌套深度设置硬上限。
- 输入文件错误只能返回 FuiError，不能 assert 或越界。
- 对错误 UTF-8 提供 Strict 和 ReplaceAndWarn 两种策略。

### 6.3 Package Parser

CPackageParser::Parse 固定执行：

1. 验证魔数 0x46475549。
2. 验证格式版本。
3. 检查压缩标志。
4. 读取 package ID/name。
5. 读取字符串表。
6. 读取依赖表。
7. 读取资源项。
8. 读取 Atlas Sprite 映射。
9. 读取 Hit Test、Branch 和高分辨率元数据。
10. 交叉验证 ID 和资源引用。
11. 保留 Component 原始数据 subview。
12. 返回不可变 FPackageData。

第一阶段固定导出未压缩 .fui。遇到压缩包返回 UnsupportedCompression；以后再使用现有 zlib 增加解压支持。

Parser 只产生不可变数据：

~~~cpp
struct FPackageData
{
	FPackageHeader header;
	vector<FPackageDependency> dependencies;
	vector<FPackageItem> items;
	vector<FAtlasSprite> sprites;
	vector<string> stringTable;
};
~~~

Parser 禁止：

- 加载纹理。
- 创建 GObject。
- 调用 CryPak。
- 调用 CryRenderer。
- 读取全局 gEnv。

### 6.4 Component Blueprint

ComponentBlueprintParser 在第一次实例化组件时，将 component raw data 转为不可变 Blueprint：

- 组件基础属性。
- Controller definitions。
- Child blueprints。
- Relations。
- Gears。
- Transitions。
- Extension data。

每个 record 先读取 nextPos，再在 bounded subview 内解析。未知 block 和未知类型跳到 nextPos，不允许猜测字段。

## 7. Runtime Foundation 与服务接口

### 7.1 Foundation

- UIEnums：运行时枚举。
- UIMath：Vec2、Rect、Insets、Color、Matrix2D。
- ObjectHandleTable：index+generation 对象解析。
- Variant：Gear、Transition、Tween 使用的紧凑值类型。
- DirtyFlags：Transform、Layout、Visual、Text、HitTest、Order。
- UIContext：Root、PackageRegistry、Tween、Timer、InputRouter 和平台服务。
- ConstructionScope：组件构建事务和失败回滚。
- Diagnostics：对象数、纹理数、listener、tween、分配和 draw call 统计。

禁止建立全局 FairyGUI singleton。每个 viewport 应能拥有独立 UIContext。

### 7.2 平台服务契约

Runtime Core 只依赖抽象接口：

- IFileSystem：读取逻辑 Asset 路径。
- ITextureProvider：请求和更新纹理。
- IRuntimeRenderer：提交不可变 DrawList。
- IFontBackend：字体解析、Glyph metrics 和 Glyph atlas。
- IInputSource：Pointer、Key、Text、IME 标准事件。
- IAudioBackend：Transition 声音钩子。
- IClock：真实时间、游戏时间和 UI 时间。
- IJobDispatcher：异步 IO 和主线程 completion。

CryEngine 适配文件：

- Module/Resources/CryPakFileSystem。
- Module/Resources/CryTextureProvider。
- Module/Rendering/CryFairyRenderer。
- Module/Input/CryInputAdapter。
- Module/Text/FreeTypeFontBackend。
- Module/Audio/CryAudioBackend。
- Module/CryClock。

## 8. Display 层

保留 FairyGUI 两层模型：

~~~text
GObject / GComponent
        ↓ 语义映射
DisplayObject / Container / ImageNode / TextNode
        ↓
RenderTraversal
        ↓
DrawList
~~~

GObject 不直接作为 GPU Render Node。

主要文件：

- DisplayObject：local/world transform、pivot、alpha、visible、touchable、blend、clip、dirty propagation。
- Container：强拥有 DisplayObject children、绘制顺序、world bounds 和反序 Hit Test。
- Stage：根显示树、viewport、设计分辨率、Hit Test 和 RenderTraversal 入口。
- ImageNode：TextureRegion、颜色、Flip、Fill、九宫格和平铺参数。
- ShapeNode：矩形、圆形、线段和填充；MVP 先实现矩形。
- MovieClipNode：Frame、Interval、Swing、Repeat。
- TextNode：TextLayout 和 TextMesh handle。
- TextureRegion：纹理 handle、UV、Rotate、Trim、原始尺寸和偏移。
- RectHitArea：MVP Hit Test。
- PixelHitArea、MeshHitArea：后续能力；第一阶段可以显式返回 Unsupported。

Rendering 子目录：

- RenderTypes。
- DrawCommand。
- DrawList。
- GeometryBuilder。
- ClipStack。
- BatchBuilder。
- RenderFrame。

BatchBuilder 只能合并相邻且状态一致的命令，不能全局排序破坏 Painter Order。

## 9. Runtime 对象树

### 9.1 第一批

- GObject。
- GComponent。
- GRoot。
- GGroup。
- GImage。
- GGraph。
- GLoader。
- GTextField。
- GLabel。
- GButton。

### 9.2 第二批

- GProgressBar。
- GSlider。
- ScrollPane。
- GScrollBar。
- GList。
- GObjectPool。
- VirtualListLayout。

### 9.3 第三批

- GComboBox。
- GTree。
- TreeNode。
- Window。
- PopupMenu。
- GMovieClip。
- GTextInput。
- GRichTextField。

### 9.4 高级延期

- GLoader3D。
- Spine。
- DragonBones。
- 世界空间 UI。
- VR Quad Layer。
- 复杂滤镜。

不支持的类型必须返回明确 Capability 状态，不能静默创建空白对象。

### 9.5 组件构建事务

从 Component Blueprint 创建对象时：

1. 分配根对象、Controller 和全部子对象。
2. 建立 source ID 到 ObjectHandle 的索引。
3. 执行 SetupBeforeAdd。
4. 连接 GObject 树。
5. 连接 DisplayObject 树。
6. 解析 Parent、Sibling 和 Controller 引用。
7. 建立 Relations。
8. 建立 Gears。
9. 建立 Transitions。
10. 应用初始 Controller 页面。
11. 执行第一次 Layout。
12. 执行 SetupAfterAdd。
13. 最后发送 Constructed 事件。

任何一步失败都销毁整个 ConstructionScope，不能留下半注册对象。

## 10. Relations 与 Layout

主要文件：

- Margin。
- RelationType。
- RelationItem。
- Relations。
- RelationSolver。
- LayoutTransaction。
- ContentScaler。
- GroupLayout。

首批支持：

- Left、Center、Right。
- Top、Middle、Bottom。
- Width、Height、Size。
- Ext 类型。
- Percent。
- Pivot 参与计算。

必须实现：

- 循环关系检测。
- 最大迭代限制。
- 重入保护。
- 变更合并。
- target 使用 weak handle。
- 逻辑 Geometry 同步生效，Mesh rebuild 可以延迟到渲染阶段。

## 11. Controller、Action 与 Gears

Controller::SetSelectedIndex 固定顺序：

1. 更新 selected 和 previous。
2. 设置 changing guard。
3. 对所有 child 应用 Gears。
4. 执行 Controller Actions。
5. 清除 changing guard。
6. 发送 Changed 事件。

文件：

- Controller。
- PageOption。
- ControllerAction。
- ChangePageAction。
- PlayTransitionAction。
- GearBase。
- GearTweenConfig。
- GearDisplay。
- GearXY。
- GearSize。
- GearLook。
- GearColor。
- GearAnimation。
- GearText。
- GearIcon。

Gear 弱引用 Controller。Gear Tween 中断时必须释放 DisplayLock，避免对象永远不可见。

## 12. Tween、Timer 与 Transition

文件：

- Ease。
- TweenValue。
- TweenTarget。
- Tweener。
- TweenManager。
- TimerScheduler。
- TransitionDefinition。
- Transition。
- TransitionPlayer。

首批 Transition 动作：

- XY。
- Size。
- Scale。
- Pivot。
- Alpha。
- Rotation。
- Color。
- Visible。

第二批：

- Animation。
- Sound。
- Shake。
- Nested Transition。
- ColorFilter。
- Text/Icon。

Tween target 保存 ObjectHandle 和 Property ID，不保存裸 GObject 指针。对象销毁、卸包、关卡切换和系统关闭时自动 kill。

## 13. 事件系统

文件：

- EventId。
- EventData。
- EventContext。
- EventListenerToken。
- EventDispatcher。
- EventPath。
- EventPool。

事件路径：

~~~text
Capture → Target → Bubble
~~~

必须支持：

- StopPropagation。
- StopImmediatePropagation。
- PreventDefault。
- CapturePointer。
- Listener Priority。
- Once Listener。
- Dispatch 期间增删 Listener。
- Dispatch 期间删除 Target。

EventPath 在分发前使用 weak handle 构建。中途失效的对象直接跳过。

## 14. 输入系统

CryInput Adapter 实现 IInputEventListener 和 IHardwareMouseEventListener。

~~~cpp
class CCryInputAdapter final
	: public IInputEventListener
	, public IHardwareMouseEventListener
{
	bool OnInputEvent(const SInputEvent&) override;
	bool OnInputEventUI(const SUnicodeEvent&) override;

	void OnHardwareMouseEvent(
		int x,
		int y,
		EHARDWAREMOUSEEVENT event,
		int wheelDelta) override;
};
~~~

CryInput 回调只做标准化并写入 InputQueue，不在系统回调中直接修改对象树。

Core 文件：

- InputTypes。
- InputQueue。
- InputRouter。
- FocusManager。
- TextInputSession。
- IInputMethodBridge。
- DragDropManager。

必须处理：

- Hover/Out。
- Down/Up。
- Click/DoubleClick。
- Wheel。
- Pointer Capture。
- Focus。
- Keyboard。
- Unicode Text。
- 对象在回调中销毁。
- 多 Pointer 基础状态。

IME Composition 独立为 IInputMethodBridge，以后分别提供 Win32、SDL/Linux 和 macOS 实现。

## 15. 文字系统

生产级 FairyGUI 文字不能直接调用 IFFont::DrawString，否则会绕过 UI 帧包和合批。

建议流程：

~~~text
FreeType
   ↓
FontFace / GlyphMetrics
   ↓
GlyphAtlas
   ↓
TextLayout
   ↓
TextMeshBuilder
   ↓
普通 UI2D Draw Commands
~~~

文件：

- TextFormat。
- FontTypes。
- Utf8。
- FontManager。
- TextShaper。
- LineBreaker。
- TextLayout。
- GlyphAtlas。
- TextMeshBuilder。
- TextField。
- SelectionModel。
- Caret。
- InputTextField。
- UBBParser。
- RichTextDocument。

第一阶段：

- UTF-8。
- 英文、中文。
- Font Fallback。
- 字号、颜色。
- 左中右对齐。
- 上中下对齐。
- 自动换行。
- 单行、多行。
- 固定测试字体。

生产阶段加入 HarfBuzz，以支持 Arabic、Indic、Ligature、Cluster 和完整 Bidi。

System.Drawing、System.Font、System.Bitmap 和 System.Graphics 不进行移植。

## 16. 资源层

文件：

- ResourceHandle。
- ResourceState。
- AssetPath。
- PackageAssetProvider。
- TextureCache。
- FontCache。
- AudioCache。
- AsyncLoadQueue。
- DeferredReleaseQueue。
- PackageLifetimeTracker。

资源状态：

~~~text
Unloaded
Queued
Loading
Ready
Failed
Cancelled
Retiring
~~~

所有权规则：

- UIContext 强拥有 GRoot、PackageRegistry、TweenManager、InputRouter 和各类 Cache。
- Parent GComponent 强拥有 Child。
- Child 弱引用 Parent。
- Component 强拥有 Controller 和 Transition。
- Gear 弱引用 Controller。
- RelationItem 弱引用 target。
- PackageRegistry 强拥有已注册 UIPackage。
- PackageData 强拥有原始 OwnedBuffer。
- RenderFrame 强持本帧纹理和 Glyph Page。
- 异步 completion 必须校验 request generation 和 owner generation。

## 17. 通用 UI2D 渲染协议

新建 Code/CryEngine/CryCommon/CryRenderer/IUIRenderer.h，并在 IRenderer 中只增加 GetUIRenderer。

为避免跨 DLL 传递 std::vector，Frame Memory 由 RenderDll 分配。

~~~cpp
using TUIFrameHandle        = uint64;
using TUITextureHandle      = uint64;
using TUIRenderTargetHandle = uint64;

struct SUIVertex
{
	Vec2   position;
	Vec2   uv;
	uint32 color;
};

enum class EUIBlendMode : uint8
{
	NormalPremultiplied,
	Add,
	Multiply,
	Screen,
	Replace
};

enum class EUIMaskOp : uint8
{
	None,
	Push,
	Pop,
	Test
};

enum class EUIShaderVariant : uint8
{
	Rgba,
	Alpha,
	SdfText,
	MaskWrite,
	Composite
};

struct SUIDrawCommand
{
	uint32 firstIndex;
	uint32 indexCount;
	uint32 baseVertex;

	TUITextureHandle texture;
	RectI            scissor;

	EUIBlendMode     blend;
	EUIMaskOp        maskOp;
	EUIShaderVariant shader;
	uint8            stencilRef;
	uint32           constantsOffset;
};

struct SUIFrameWriteView
{
	SUIVertex*      pVertices;
	uint32*         pIndices;
	SUIDrawCommand* pCommands;
	byte*           pConstants;
};

struct IUIRenderer
{
	virtual bool AcquireFrame(
		const SUIFrameDesc& desc,
		const SUIFrameCounts& counts,
		TUIFrameHandle& outHandle,
		SUIFrameWriteView& outView) = 0;

	virtual void SubmitFrame(TUIFrameHandle frame) = 0;
	virtual void CancelFrame(TUIFrameHandle frame) = 0;

	virtual TUITextureHandle CreateTexture(
		const SUITextureDesc& desc,
		const SUITextureUpload& initialData) = 0;

	virtual void UpdateTextureRegion(
		TUITextureHandle texture,
		const SUITextureUpload& data) = 0;

	virtual void DestroyTexture(TUITextureHandle texture) = 0;

	virtual uint32 GetDeviceGeneration() const = 0;
};
~~~

AcquireFrame 返回 renderer-owned memory。SubmitFrame 后内容完全不可变。

Frame 描述至少包含：

- Frame ID。
- Device Generation。
- Display Context。
- Viewport。
- Logical Size。
- DPI Scale。
- Safe Area。
- Color Space。
- Render Target Handle。
- Vertex/Index/Command 数量。
- Texture/Glyph/RenderTarget 强引用表。

## 18. RenderThread 与 Graphics Pipeline

实现：

1. ERenderCommand 增加 eRC_UI2DSubmit。
2. RC_UI2DSubmit 只提交 TUIFrameHandle。
3. ProcessCommands 将 Frame 放入 CUI2DRenderer 的 DisplayContext Queue。
4. 不在 ProcessCommands 中立即绘制。
5. CUI2DStage 在固定 Graphics Pipeline 时点消费。
6. 默认消费当前 DisplayContext 的最新有效 Frame。
7. GPU Fence 安全后归还 FramePool。

插件帧回调：

- MainUpdate：处理 Async Completion、Input、Timer、Tween、Transition 和 Layout。
- UpdateBeforeRender：生成 DrawList、编码 Frame、调用 SubmitFrame。
- UpdateAfterRender：只采集统计和处理可安全回收的数据。

CUI2DStage 的屏幕 UI 执行点放在 LDR 后处理完成之后、编辑器辅助绘制之前，使普通 HUD 不参与 Tone Mapping。

## 19. CUI2DRenderer

CUI2DRenderer 负责：

- Triple-buffered FramePool。
- 动态 Vertex/Index Ring Buffer。
- Texture Registry。
- ResourceSet/PSO Cache。
- Blend、Sampler、Scissor 和 Stencil 状态。
- DisplayContext Frame Queue。
- GPU Fence。
- Device Reset。
- Transient RenderTarget Pool。
- Runtime Stats。

Batch Key：

~~~text
Shader Variant
Texture
Sampler
Blend
Scissor
Stencil State
Stencil Reference
Render Target Format
Constants
~~~

只有相邻命令的 Batch Key 完全相同时才能合并。

### 19.1 Mask

- 矩形裁剪使用 Scissor。
- 任意形状和嵌套 Mask 使用独立 8-bit Stencil。
- UI 不复用场景 Stencil。
- 最大嵌套深度为 254。
- Push 关闭 Color Write 并写入 Stencil。
- Test 使用 Equal。
- Pop 恢复或递减 Stencil。
- 状态变化之前 Flush 当前 Batch。

### 19.2 Blend

首批：

- Normal Premultiplied。
- Add。
- Multiply。
- Screen。
- Replace。

高级 Blend 必须显式走 Offscreen Composite。未实现时输出一次明确警告，不能静默退化成普通覆盖。

### 19.3 Shader

UI2D.cfx 首批 Technique：

- UI_RGBA。
- UI_Alpha。
- UI_SDFText。
- UI_MaskWrite。
- UI_Composite。

D3D11、D3D12 和 Vulkan 共用一份 CUI2DRenderer 与 Shader。API 特例只允许出现在 RenderDll/DeviceManager。

## 20. Device、Resize 与 DPI

Device Lost：

1. 停止执行旧 Frame。
2. 清理 PSO、ResourceSet、Ring Buffer 和 Transient RT backing。
3. Device Generation 加一。
4. 保留 FairyGUI CPU 对象树。

Device Restore：

1. 重建 Shader。
2. 重建 Input Layout。
3. 重建 Sampler、Ring Buffer 和 Frame Resources。
4. 静态纹理通过逻辑 Handle 延迟重载。

如果 Frame 携带旧 Device Generation，渲染线程直接丢弃，等待下一帧重新编码。

Resize：

- 更新 Physical Pixel Size。
- 更新 Logical Size。
- 更新 DPI Scale 和 Safe Area。
- 只重建 viewport-sized RenderTarget/Stencil。
- 不重新加载 Package。

## 21. 每帧执行顺序

1. 收集异步 completion，并校验 generation。
2. 将 InputQueue 中的屏幕坐标转换为 Stage 坐标。
3. Dispatch Pointer、Key、Text 和 IME。
4. 更新 TimerScheduler。
5. 更新 TweenManager。
6. 更新 Transition 和 MovieClip。
7. 执行 Relations/Layout Transaction。
8. 更新 Display Order 和 Bounds。
9. 更新 Text Layout 和 Glyph Requests。
10. 更新 Visual Geometry。
11. RenderTraversal 生成不可变 DrawList。
12. BatchBuilder 合批。
13. CryFairyRenderer 编码 Renderer-owned Frame。
14. SubmitFrame。
15. 执行 Deferred Object/Package/Resource Destruction。

## 22. 卸包与关机

UnloadPackage：

1. 从 ID/name/path 查询表移除。
2. 标记 Pending Unload。
3. 禁止创建新实例和新异步请求。
4. 取消该 Generation 的 Pending Request。
5. 保留已有 Instance、Async 和 RenderFrame 引用。
6. 引用归零后释放 CPU Metadata。
7. GPU 资源进入 Deferred Release Queue。
8. GPU Fence 安全后真正销毁。

对象 Dispose 必须幂等：

1. 释放 Pointer Capture、Focus 和 Hover。
2. Kill Target Tween、Transition 和 Timer。
3. Disconnect Listener 和 Relation Observer。
4. Detach Display Tree。
5. 销毁 Children。
6. 释放 Package/Resource 引用。
7. Invalidate Generation。

System Shutdown：

1. 停止更新和输入。
2. 停止接受 Package Request。
3. 取消或汇合异步 IO。
4. 清理 Focus/Capture。
5. 停止 Tween、Transition 和 Timer。
6. 销毁 GRoot 和对象树。
7. 销毁 PackageRegistry。
8. 等待 UI Render Frame 和 Fence。
9. 销毁 Texture、Font 和 Audio Backend。
10. 注销 System/Render Callback。
11. 销毁插件。

## 23. CMake 计划

新增选项：

~~~cmake
option(OPTION_FAIRYGUI
	"Build FairyGUI-compatible runtime"
	OFF)

option(OPTION_FAIRYGUI_TESTS
	"Build FairyGUI runtime tests"
	${OPTION_UNIT_TEST})

option(OPTION_FAIRYGUI_TOOLS
	"Build FairyGUI package validation tools"
	OFF)
~~~

需要修改：

- Tools/CMake/BuildEngine.cmake。
- Code/CryPlugins/CMakeLists.txt。
- Code/CryEngine/CryCommon/CMakeLists.txt。
- Code/CryEngine/RenderDll/XRenderD3D9/CMakeLists.txt。

规则：

- Dedicated Server 默认关闭 CryFairyGUI 插件。
- 仓库已完成 Scaleform/Flash 移除；FairyGUI 不再保留与旧运行时同时开启的兼容轴。
- FairyGUI 关闭时不生成 DLL、不注册插件、不加载资源。
- 兼容动态模块和 OPTION_STATIC_LINKING。
- 不增加强制 Python PRE_BUILD/POST_BUILD。
- 不在 configure/build 时联网下载依赖。
- 新 Targets 继续通过 MFC-free 和 ATL-free 检查。
- 开发阶段 OPTION_FAIRYGUI 默认 OFF，全部生产门禁通过后再改为 ON。

## 24. 外部 FairyGUI Editor 导出契约

Editor 不参与 CryEngine 构建，只负责导出资源。

建议建立版本化契约 cry-fairygui-export-v1：

~~~json
{
  "contract": "cry-fairygui-export-v1",
  "editorVersion": "待首个正式测试包确认",
  "publishTarget": "Cocos2dx",
  "descriptionFormat": "binary",
  "descriptionCompressed": false,
  "branch": "default",
  "scaleLevel": "1x",
  "atlasFormat": "PNG",
  "allowRotation": true,
  "allowTrim": true
}
~~~

必须固定：

- Editor 精确版本。
- Cocos2dx 发布格式。
- 二进制 .fui。
- 第一阶段不压缩。
- 文件名小写。
- 路径统一使用 /。
- 默认 Branch 和 1x。
- Atlas Alpha 模式。
- 测试字体及其许可证。
- Export Contract 和测试资源 SHA-256。

CI 不安装或运行 FairyGUI Editor，只消费已经提交的测试资产。

## 25. 测试目录与测试项

### 25.1 Unit

- ByteBufferTests.cpp。
- PackageParserTests.cpp。
- PackageCorruptionTests.cpp。
- ComponentBlueprintTests.cpp。
- ObjectConstructionTests.cpp。
- DisplayTransformTests.cpp。
- GeometryBuilderTests.cpp。
- RelationsTests.cpp。
- ControllerGearTests.cpp。
- TweenTransitionTests.cpp。
- EventDispatcherTests.cpp。
- InputRouterTests.cpp。
- TextLayoutTests.cpp。
- ControlBehaviorTests.cpp。
- ResourceLifetimeTests.cpp。

### 25.2 Differential

使用同一 .fui，由上游 Runtime 生成固定 oracle.json，比较：

- Package 信息。
- Object Tree。
- Controller 页面。
- Relations 计算结果。
- Gear 状态。
- Transition 在固定时间点的状态。
- Hit Test 路径。
- Event Trace。

Oracle 必须记录：

- FairyGUI Editor 版本。
- 上游 Runtime 提交。
- 导出包 Hash。
- Oracle Schema 版本。

CI 不编译 Cocos2d-x，也不运行 FairyGUI Editor。Oracle 只在人工升级格式兼容版本时更新。

### 25.3 Golden

- Draw Command Golden。
- Vertex/UV Golden。
- Scissor/Stencil Golden。
- Layout Dump Golden。
- Input Trace Golden。
- 1280×720。
- 1920×1080。
- 2560×1440。
- 3440×1440。
- 100%、150%、200% DPI。
- D3D11、D3D12 和 Vulkan Screenshot。
- 固定字体，不允许使用系统字体作为基准。

GPU Screenshot 联合使用：

- 单像素最大误差。
- 差异像素比例。
- SSIM。

### 25.4 Fuzz 与 Stress

- 截断 Header。
- Offset 回绕。
- 非法字符串索引。
- 超大 Count。
- 错误 UTF-8。
- 重叠 Segment。
- 循环依赖。
- 未知 Resource/Object Type。
- 100 次 Load/Create/Destroy/Unload。
- Pending IO 时关闭。
- Input 回调期间删除对象。
- Transition Callback 中卸包。
- Resize/Device Reset 压力。
- 1000/10000 Node。
- Virtual List。
- 深度 20 的嵌套组件。
- 多 Atlas 切换。

## 26. 性能门禁

初期先建立稳定基线，再启用阻断门禁：

- Parser 中位耗时退化超过 10% 时失败。
- Component 构造退化超过 10% 时失败。
- Layout/Draw Command 生成退化超过 10% 时失败。
- 峰值内存增加超过 5% 时失败。
- 静态 UI 稳定后每帧 UI Tree 堆分配为 0。
- 重复加载卸载后常驻内存增长不超过 1 MiB 或基线 1%。
- 同 Texture/Scissor/Blend/Stencil 的相邻元素必须合批。
- MVP Golden 场景 Draw Call 数作为精确门禁。
- 参考 CI 机器上，1000 个可见节点的 Layout 加 Command Generation 在 Profile 下 P95 目标不超过 2 ms；最终阈值由首个可用实现校准。

## 27. CI 矩阵

| 平台 | 编译器 | 主要测试 |
|---|---|---|
| Windows | MSVC x64 | Unit、DX11 Visual、DX12 Smoke |
| Linux | Clang | Unit、ASan、UBSan、Fuzz、Vulkan/Lavapipe Visual |
| Linux | GCC | Compile、Unit |
| macOS | AppleClang | Format/Runtime Compile、Unit；渲染后端具备后增加 Visual |

额外构建轴：

- Debug/Profile。
- Unity Build ON/OFF。
- PCH ON/OFF。
- Static Linking ON/OFF。
- 旧 Adobe UI 零残留扫描。
- FairyGUI ON/OFF。
- Dedicated Server。

不做全笛卡尔积：

- 每个 PR：MSVC Profile、Clang ASan、GCC Compile。
- 每晚：Visual、Performance、Fuzz、Static Linking。
- 每周：全矩阵和长时间 Lifecycle。

## 28. 实施里程碑

| 里程碑 | 内容 | 双人团队时间 | 完成标准 |
|---|---|---:|---|
| M0 | CMake、许可证、接口、Fake 服务 | 1～2 周 | 空插件和测试可编译 |
| M1 | ByteBuffer、PackageParser、Validator | 2～3 周 | Parser 差分和坏包测试通过 |
| M2 | Display、DrawList、UI2DStage、图片 | 3～4 周 | Atlas、Trim、Rotate、9-slice 上屏 |
| M3 | GObject、Component、Relations、Controller、Gear、Button | 3～5 周 | 固定测试页面可交互 |
| M4 | Events、Input、Tween、Transition | 3～4 周 | Input 和 Animation Trace 一致 |
| M5 | FreeType、中文、换行、输入框、IME | 4～7 周 | 固定字体截图和文本测试通过 |
| M6 | ScrollPane、List、Virtual List、常用控件 | 4～6 周 | 菜单、HUD、背包列表可用 |
| M7 | Mask、RT、滤镜、Device Reset、性能、跨平台 | 4～8 周 | 生产门禁通过 |

两名开发者并行时：

- 首个图片页面约 4～6 周。
- 首个完整交互页面约 6～10 周。
- Alpha 约 3～4 个月。
- 常用功能生产可用约 6～9 个月。
- 广泛兼容常用 Runtime 能力约 9～14 个月。

## 29. 推荐提交顺序

每个提交必须独立编译、独立测试和可回退：

1. docs: add FairyGUI runtime ADR and MIT provenance
2. build: add OPTION_FAIRYGUI and target skeletons
3. runtime: add handles result and platform service interfaces
4. format: add bounds-checked ByteBuffer
5. format: add FUI header and block index parser
6. tests: add malformed package fixtures
7. format: parse strings dependencies items and sprites
8. tools: add optional package validator
9. runtime: add package registry URLs and object factory
10. runtime: add component blueprint parser
11. runtime: add DisplayObject Container and Stage
12. runtime: add render traversal geometry and batching
13. render: add generic IUIRenderer protocol
14. render: add renderer-owned frame pool and submit command
15. render: add UI2D graphics pipeline stage
16. render: add atlas texture scissor and normal blend
17. runtime: add GObject GComponent GImage and GLoader
18. runtime: add Relations and layout transaction
19. runtime: add Controller and MVP Gears
20. runtime: add events hit testing and GButton
21. runtime: add Tween and MVP Transition
22. font: add FreeType glyph atlas and text layout
23. runtime: add ScrollPane List and object pool
24. render: add stencil masks RT and device rebuild
25. tests: add visual golden lifecycle and performance gates
26. sample: add runtime demonstration screen
27. build: enable FairyGUI by default after production gate

Parser、渲染和输入不能在同一个提交中首次落地，否则格式错误、语义错误和视觉错误无法隔离。

## 30. 阶段门禁

### Gate 0：法律与复现

- MIT 许可证完整。
- 上游提交固定。
- UPSTREAM.md 完整。
- 不依赖 FairyGUI Editor 安装。
- 导出契约和测试资产 Hash 固定。

### Gate 1：Parser 安全

- Malformed Tests 全部通过。
- ASan/UBSan 通过。
- Fuzz 达到约定时间无崩溃。
- 未知版本不会静默加载。

### Gate 2：语义一致

- Object Tree Oracle 无差异。
- Relations、Controller、Gear、Transition 差分通过。
- 所有动画测试使用确定性时钟。

### Gate 3：渲染隔离

- Runtime 不包含图形 API 头。
- Runtime 不包含 RenderDll 私有头。
- Null Backend 结果稳定。
- D3D11、D3D12、Vulkan 共用相同 Draw Commands。

### Gate 4：视觉一致

- 所有目标分辨率 Screenshot 通过。
- Font、Alpha、sRGB 和 Clip 规则固定。
- 各后端差异在阈值内。

### Gate 5：生命周期与性能

- 无泄漏、悬空回调和 Device Reset 崩溃。
- 静态帧 UI Tree 零分配。
- Draw Call 和性能门禁通过。
- 页面关闭后 Capture、Focus、Tween、Timer 和异步回调全部归零。

### Gate 6：交付

- 无 FairyGUI Editor、Cocos2d-x、Python、Qt、MFC、ATL 运行时依赖。
- FairyGUI OFF 可以完整构建。
- FairyGUI ON 且仓库旧 Adobe UI 零残留时可以完整构建。
- Dedicated Server 不生成 FairyGUI 插件。
- 动态和静态链接均可构建。
- Shipping PAK 只包含必要运行时资源。

### Gate 7：默认启用

只有经过真实项目试用和至少一个版本周期的兼容验证后，才将 OPTION_FAIRYGUI 改为默认开启。

Scaleform/Flash 引擎运行时已在 `remove_scaleform` 工作中删除；GameSDK 与外部项目的业务页面迁移仍是各下游项目的独立任务。

## 31. 已删除 Scaleform 实现的历史参考边界

允许参考：

- 主线程到渲染线程的所有权传递。
- RenderTarget 和 DisplayContext。
- PrimitiveRenderPass。
- Blend 和 Stencil 状态。
- Texture/ResourceSet Cache。
- Device Resource Lifecycle。

以下删除前路径只用于 Git 历史考证，当前工作树不得重新建立依赖：

- Code/CryEngine/CryCommon/CryRenderer/IRenderer.h。
- Code/CryEngine/RenderDll/Common/RenderThread.h/.cpp。
- Code/CryEngine/RenderDll/XRenderD3D9/D3DRenderThread.cpp。
- Code/CryEngine/RenderDll/Scaleform/Scaleform.cpp。
- Code/CryEngine/RenderDll/Scaleform/ScaleformPlayback.cpp。
- Code/CryEngine/RenderDll/Scaleform/ScaleformRender.cpp。
- Code/CryEngine/CryScaleform/Impl/Renderer/SFRenderer.h/.cpp。
- Code/CryEngine/CryScaleform/Impl/Renderer/SFRenderCache.h/.cpp。
- Code/CryEngine/CryScaleform/Impl/Renderer/SFTexture.h/.cpp。

禁止依赖：

- IFlashPlayer。
- IFlashPlayer_RenderProxy。
- GFx。
- CSFRenderer。
- SFTexture。
- IScaleformPlayback。
- IRenderer::SF_*。
- Scaleform Shader。
- CD3D9Renderer 私有强转。
- gcpRendD3D 和 gRenDev。
- RenderDll 私有头泄漏到 CryFairyGUI Runtime。

旧 FairyGUI CryEngine C# 版本中的逐元素 Draw2dImage 只能用于行为和视觉对照，不进入正式 Renderer。

## 32. 第一阶段推荐启动范围

真正开始编码时，第一批只执行：

1. 建立 ADR、许可证和 UPSTREAM 映射。
2. 增加 CMake Options 和空 Targets。
3. 建立 Handle、Result 和 Fake Service。
4. 完成 Bounds-checked ByteBuffer。
5. 完成 Header、Block Index、String、Dependency、Item、Sprite Parser。
6. 建立 Malformed Fixtures 和 Parser Unit Tests。
7. 建立 Normalized Package Dump。
8. 建立可选 Package Validator。

Parser Gate 通过后，两个方向并行：

- 方向 A：Display Tree、GObject、Component、Relations、Controller 和 Gear。
- 方向 B：IUIRenderer、FramePool、RenderThread Submit 和 CUI2DStage。

第一个产品验收目标不是翻译完全部 C# 类，而是让一个固定 .fui 包中的 Image、Text 和 Button 经过 Controller、Gear、Relations 和 Transition 后能够正确显示和交互。
