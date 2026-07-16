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

## Why there is no generic creator yet

This foundation intentionally does not expose a `void*` creator or `CreateInstance`.
A generic callback cannot express the concrete base type, destruction function,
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
