# FairyGUI Runtime upstream map

This implementation is an independent C++ port of FairyGUI package semantics
and runtime behavior. Upstream code is not downloaded or compiled as part of
the CryEngine build.

## Pinned references

- FairyGUI Cocos2d-x Runtime: `fairygui/FairyGUI-cocos2dx`
  - Commit: `94fa2231db6814ce26631823ea6f2fafc442eb0c`
  - License: MIT
  - Used to verify the binary package format and cross-platform C++ behavior.
- FairyGUI CryEngine Runtime: `yunnibbd/FairyGUI-cryengine`
  - Commit: `92de52ed73c84e3466388ef000f85f427ffbcb41`
  - License: MIT
  - Used to verify CryEngine-facing behavior and UI semantics.
- FairyGUI Unity Runtime: `fairygui/FairyGUI-unity`
  - Commit: `8cc8f214cca79685532eef13372d0a4f74acdf08`
  - License: MIT
  - Used only to pin the serialized `BlendMode` numeric contract and blend factors.
  - Source: `Assets/Scripts/Core/BlendMode.cs`, SHA-256
    `a367fa4b21a0de3c7704f2d5485676f0aff03ed3291334c164ccd7313d7e7a27`.

## Dependency boundary

The pinned repositories are reference material only. The resulting runtime
does not depend on Cocos2d-x, C#, Mono, FairyGUI Editor, legacy UI middleware, CryUI, Qt,
MFC, or ATL.

The exported package contract is documented in
`Documentation/FairyGUI_EXPORT_CONTRACT.json`.

## Reproducible fixture

- Editor contract: FairyGUI Editor `2022.1.0`, Cocos2dx target, binary package
  description version 2, uncompressed.
- Source asset: `Examples/Resources/UI/Joystick.fui` in the pinned Cocos2d-x
  runtime commit.
- Checked-in representation:
  `Tests/Fixtures/joystick.fui.b64`.
- Decoded SHA-256:
  `ec241eb647c17356efe745a8d1c5e4fc99759ead20faef298cfe1ef83fd6fc50`.

The upstream example project uses project schema `3.0`. The pinned upstream
commit was made after FairyGUI Editor 2022.1.0 was released and before a newer
editor release. The fixture itself is authoritative: the binary header and
SHA-256 are verified by the unit tests, so CI never needs the editor.
