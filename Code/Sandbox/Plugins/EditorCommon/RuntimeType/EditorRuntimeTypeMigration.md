# Editor runtime type transition

`EditorRuntimeType` is an MFC- and Qt-independent metadata foundation for gradually
replacing `CRuntimeClass`. Existing production classes keep their current MFC metadata
until their callers have moved; this component does not change or remove that path.

## Defining a type

Publish IDs in a small plugin interface header as explicit constants or `constexpr`
functions. Never calculate an ID from a C++ type name, `typeid`, an address, or a DLL
name. Stable names are case-sensitive identifiers intended for diagnostics and lookup;
do not localize or rename them after release.

```cpp
constexpr EditorCommon::SEditorRuntimeTypeId VehicleObjectTypeId()
{
	return { 0x628c61d0dc734244ULL, 0xb18301445a95b7edULL };
}
```

Keep the descriptor in the DLL that implements the type. A child refers to its parent
by ID, so it does not retain a pointer into a different plugin.

```cpp
namespace
{
const EditorCommon::SEditorRuntimeTypeDesc g_carType(
	{ 0x8500f14551004d8aULL, 0xa7c859ec797c2499ULL },
	"Vehicle.CarObject",
	VehicleObjectTypeId());
}
```

Register during explicit plugin initialization, after the parent module has registered
its descriptor. Registration synchronously copies the ID, parent ID, and stable name;
the string storage may be released after `RegisterType` returns. The descriptor object
itself must keep the same address until it is unregistered because that address is the
owner identity.

Unregister children before parents and always unregister before the implementing DLL
is unloaded. Do not rely on global constructor/destructor order.

```cpp
auto& registry = EditorCommon::GetEditorRuntimeTypeRegistry();
const auto result = registry.RegisterType(g_carType);
// Treat anything except Success as plugin initialization failure.

// During plugin shutdown, before unloading this DLL:
const bool removed = registry.UnregisterType(g_carType);
```

The registry rejects missing parents, duplicate IDs, duplicate names, and self-parent
cycles. It also refuses to unregister a type while registered children still use it.
Both lookup indexes are published atomically: if the second insertion fails, the first
is rolled back and `StorageFailure` is returned.

Queries return copied IDs rather than pointers to plugin descriptors. `IsDerivedFrom`
includes the type itself, matching the useful behavior of the legacy MFC check.

```cpp
EditorCommon::SEditorRuntimeTypeId carTypeId;
if (registry.FindTypeByName("Vehicle.CarObject", carTypeId)
	&& registry.IsDerivedFrom(carTypeId, VehicleObjectTypeId()))
{
	// Dispatch through the vehicle subsystem using carTypeId.
}
```

## Qt-only dialog transition

The Alembic compile-settings dialog, resource-compiler progress dialog, terrain formula
dialog, and terrain-tile resolution dialog are the first Sandbox UI batch moved
completely off MFC and ToolkitPro. They now use Qt widgets, signals, layouts,
validation, and modal execution. Their obsolete `IDD_ABCCOMPILE`, `IDD_RCPROGRESS`,
`IDD_TERRAIN_FORMULA`, and `IDD_RESIZETILERESOLUTION` Win32 dialog resources and
dedicated control IDs have been removed.

Resource-compiler messages and completion now cross from the Cry worker thread to the
Qt UI thread through queued signals; the old implementation updated MFC controls from
the worker thread. Cancellation remains explicit and invokes the existing completion
contract exactly once.

All four dialog translation units compile outside the Sandbox PCH with `_AFXDLL`
undefined. Their sources and headers run through `check_mfc_free.py` before every
Sandbox build, with equivalent Waf source settings retained for legacy builds.
`CryEdit.rc` is UTF-8 without BOM and declares code page 65001 so future resource
cleanup does not require legacy ANSI file handling.

## Typed edit-tool factory transition

Edit tools are the first subsystem with a typed creation seam. Registered edit-tool
descriptors derive from `TEditToolClassDesc<T>` in
`LevelEditor/Tools/EditToolClassDesc.h`. Callers obtain `IEditToolClassDesc`, create a
`CEditTool*` through `CreateEditTool()`, and compare an active tool through
`IsToolInstance()` without using `CRuntimeClass::CreateObject()`.

`CreateEditTool()` returns a tool with the existing zero-reference-count contract.
Transfer it immediately to `CLevelEditorSharedState::SetEditTool`, whose smart pointer
adopts it. The final `Release()` dispatches to the tool's virtual `DeleteThis()`, so
allocation and deletion stay in the implementing module. That module must not unload
while one of its tools is active.

`CEditTool` no longer derives from MFC `CObject`. Edit-tool classes must not publish
`DECLARE_DYNAMIC`, `DECLARE_DYNCREATE`, `IMPLEMENT_DYNAMIC`, or
`IMPLEMENT_DYNCREATE` metadata. UI actions and serialized buttons accept only typed
edit-tool descriptors or `SEditToolFactory`; the legacy `CRuntimeClass` fallback has
been removed.

The viewport mouse callback now uses the platform `POINT` structure rather than MFC
`CPoint`. `EditTool.cpp`, `EditTool.h`, and `EditToolClassDesc.h` are part of the
EditorCommon MFC-free build/check domain and compile outside the Unity/PCH build.

Unregistered tools use the same ownership contract through the small
`SEditToolFactory` value and `MakeEditToolFactory<T>()`. The value carries typed create
and instance-test callbacks emitted in the implementing module. Built-in terrain
actions, tool buttons, property decorators, and the temporary smooth-brush switch all
use this path.

The three class-name based production entry points prefer `IEditToolClassDesc`, and all
built-in registered descriptors use it. The remaining `CRuntimeClass` creation calls
inside this subsystem are deliberately isolated compatibility fallbacks for third-party
descriptors/callers. They can be removed after the external compatibility window closes.

## Typed object factory transition

`CObjectManager` no longer calls `CRuntimeClass::CreateObject()` directly. Both new and
deserialized object paths call the pure virtual `CObjectClassDesc::Create()` and receive
a `CBaseObject*`; there is no default MFC creator. XML template descriptors explicitly
delegate creation to their runtime-selected, typed super descriptor.

New descriptors derive from `TObjectClassDesc<T>` in
`Objects/ObjectClassDescFactory.h`; its factory constructs `T` directly. All static
first-party object descriptors in EditorQt, CryDesigner, VehicleEditor,
SmartObjectEditor, EditorTrackView, and EditorParticle now use this path. Their
non-public constructors grant friendship only to the matching typed descriptor,
preserving the old construction restriction without depending on the MFC creator.
`TObjectClassDesc<T>::CreateInstance()` also supports typed internal call sites that
need an object without registering another descriptor.

The only direct first-party `CObjectClassDesc` derivation left outside the typed bridge
is `CXMLObjectClassDesc`. It delegates to a runtime-selected typed super descriptor and
is explicitly marked as a compatibility adapter. Object-manager type queries and
converter dispatch use `SObjectTypeQuery`, while exact-type checks and hierarchy casts
use C++ RTTI. `CBaseObject` no longer derives from `CObject`; editor object classes and
their descriptors no longer publish MFC dynamic-creation or runtime-class metadata.

`Tools/CI/check_editor_factory.py` prevents new direct legacy descriptors, unmarked
no-argument runtime-class creation, MFC object type checks/downcasts, object dynamic
metadata macros, and renewed `CBaseObject`/`CObject` inheritance. Every `CryEditor` or
`CryEditorPlugin` CMake target runs this gate before building. Intentional compatibility
adapters require an adjacent `MFC-COMPAT:` explanation.

## Why there is no generic creator yet

The runtime-type registry intentionally does not expose a `void*` creator. A generic
callback cannot express the concrete base type, destruction function,
allocator/CRT ownership, outstanding-instance tracking, or the rule that prevents its
implementing plugin from unloading while instances still exist. Calling such a stale
function pointer after plugin unload would be more dangerous than the MFC dependency
being replaced.

Creation belongs in each typed subsystem factory during its migration. That factory
must define its typed ownership and destruction contract and coordinate plugin lifetime.
The runtime-type registry supplies stable IDs and ancestry only.

## Standalone probe

The probe compiles only this component and the C++ standard library. It deliberately
does not include the EditorCommon PCH, Qt, or MFC:

```powershell
clang++ -std=c++14 `
  -I Code/Sandbox/Plugins/EditorCommon `
  Code/Sandbox/Plugins/EditorCommon/RuntimeType/EditorRuntimeType.cpp `
  Code/Sandbox/Plugins/EditorCommon/RuntimeType/EditorRuntimeTypeProbe.cpp `
  -o "$env:TEMP/EditorRuntimeTypeProbe.exe"
& "$env:TEMP/EditorRuntimeTypeProbe.exe"
```

CMake also exposes the same two-translation-unit `EditorRuntimeTypeProbe` executable
as an `EXCLUDE_FROM_ALL` target, so it never enters normal editor builds.
