// Copyright 2001-2026 Crytek GmbH / Crytek Group. All rights reserved.

#include "EditorRuntimeType.h"

#define PROBE_CHECK(expression) do { if (!(expression)) return __LINE__; } while (false)

int main()
{
	using namespace EditorCommon;

	constexpr SEditorRuntimeTypeId rootId(0x1000000000000001ULL, 0x2000000000000001ULL);
	constexpr SEditorRuntimeTypeId childId(0x1000000000000002ULL, 0x2000000000000002ULL);
	constexpr SEditorRuntimeTypeId leafId(0x1000000000000003ULL, 0x2000000000000003ULL);
	constexpr SEditorRuntimeTypeId unknownId(0x1000000000000099ULL, 0x2000000000000099ULL);
	constexpr SEditorRuntimeTypeId duplicateNameId(0x1000000000000005ULL, 0x2000000000000005ULL);

	char childName[] = "Probe.Child";
	const SEditorRuntimeTypeDesc root(rootId, "Probe.Root");
	const SEditorRuntimeTypeDesc child(childId, childName, rootId);
	const SEditorRuntimeTypeDesc leaf(leafId, "Probe.Leaf", childId);
	const SEditorRuntimeTypeDesc missingParent(
		{ 0x1000000000000004ULL, 0x2000000000000004ULL }, "Probe.MissingParent", unknownId);
	const SEditorRuntimeTypeDesc invalidId({}, "Probe.InvalidId");
	const SEditorRuntimeTypeDesc invalidName(
		{ 0x1000000000000007ULL, 0x2000000000000007ULL }, nullptr);
	const SEditorRuntimeTypeDesc emptyName(
		{ 0x1000000000000008ULL, 0x2000000000000008ULL }, "");
	const SEditorRuntimeTypeDesc duplicateId(rootId, "Probe.DuplicateId");
	const SEditorRuntimeTypeDesc duplicateName(duplicateNameId, "Probe.Root");
	const SEditorRuntimeTypeDesc selfParent(
		{ 0x1000000000000006ULL, 0x2000000000000006ULL },
		"Probe.SelfParent",
		{ 0x1000000000000006ULL, 0x2000000000000006ULL });

	auto& registry = GetEditorRuntimeTypeRegistry();
	PROBE_CHECK(registry.RegisterType(invalidId) == EEditorRuntimeTypeRegistrationResult::InvalidId);
	PROBE_CHECK(registry.RegisterType(invalidName) == EEditorRuntimeTypeRegistrationResult::InvalidName);
	PROBE_CHECK(registry.RegisterType(emptyName) == EEditorRuntimeTypeRegistrationResult::InvalidName);
	PROBE_CHECK(registry.RegisterType(missingParent) == EEditorRuntimeTypeRegistrationResult::MissingParent);
	PROBE_CHECK(registry.RegisterType(selfParent) == EEditorRuntimeTypeRegistrationResult::ParentCycle);
	PROBE_CHECK(registry.RegisterType(root) == EEditorRuntimeTypeRegistrationResult::Success);
	PROBE_CHECK(registry.RegisterType(child) == EEditorRuntimeTypeRegistrationResult::Success);
	PROBE_CHECK(registry.RegisterType(leaf) == EEditorRuntimeTypeRegistrationResult::Success);
	PROBE_CHECK(registry.RegisterType(duplicateId) == EEditorRuntimeTypeRegistrationResult::DuplicateId);
	PROBE_CHECK(registry.RegisterType(duplicateName) == EEditorRuntimeTypeRegistrationResult::DuplicateName);

	// Rejected registrations must not leave a half-published second index entry.
	SEditorRuntimeTypeId resolvedId = unknownId;
	PROBE_CHECK(!registry.FindTypeByName("Probe.DuplicateId", resolvedId));
	PROBE_CHECK(resolvedId.IsNull());
	PROBE_CHECK(!registry.IsRegistered(duplicateNameId));

	PROBE_CHECK(registry.IsRegistered(rootId));
	PROBE_CHECK(registry.IsRegistered(childId));
	PROBE_CHECK(registry.IsRegistered(leafId));
	PROBE_CHECK(!registry.IsRegistered(unknownId));

	resolvedId = unknownId;
	PROBE_CHECK(registry.FindTypeByName("Probe.Child", resolvedId));
	PROBE_CHECK(resolvedId == childId);
	resolvedId = unknownId;
	PROBE_CHECK(!registry.FindTypeByName(nullptr, resolvedId));
	PROBE_CHECK(resolvedId.IsNull());

	SEditorRuntimeTypeId parentId = unknownId;
	PROBE_CHECK(!registry.GetParent(rootId, parentId));
	PROBE_CHECK(parentId.IsNull());
	PROBE_CHECK(registry.GetParent(childId, parentId));
	PROBE_CHECK(parentId == rootId);
	PROBE_CHECK(registry.GetParent(leafId, parentId));
	PROBE_CHECK(parentId == childId);
	PROBE_CHECK(!registry.GetParent(unknownId, parentId));
	PROBE_CHECK(parentId.IsNull());

	PROBE_CHECK(registry.IsDerivedFrom(rootId, rootId));
	PROBE_CHECK(registry.IsDerivedFrom(childId, rootId));
	PROBE_CHECK(registry.IsDerivedFrom(leafId, rootId));
	PROBE_CHECK(!registry.IsDerivedFrom(rootId, childId));
	PROBE_CHECK(!registry.IsDerivedFrom(unknownId, rootId));

	// Queries and unregister use EditorCommon's copied name, never plugin string storage.
	childName[0] = 'X';
	resolvedId = unknownId;
	PROBE_CHECK(registry.FindTypeByName("Probe.Child", resolvedId));
	PROBE_CHECK(resolvedId == childId);
	PROBE_CHECK(!registry.FindTypeByName("Xrobe.Child", resolvedId));
	PROBE_CHECK(resolvedId.IsNull());

	PROBE_CHECK(!registry.UnregisterType(duplicateId));
	PROBE_CHECK(!registry.UnregisterType(root));
	PROBE_CHECK(registry.UnregisterType(leaf));
	PROBE_CHECK(registry.UnregisterType(child));
	PROBE_CHECK(!registry.FindTypeByName("Probe.Child", resolvedId));
	PROBE_CHECK(resolvedId.IsNull());
	PROBE_CHECK(registry.UnregisterType(root));
	PROBE_CHECK(!registry.IsRegistered(rootId));

	return 0;
}

#undef PROBE_CHECK
