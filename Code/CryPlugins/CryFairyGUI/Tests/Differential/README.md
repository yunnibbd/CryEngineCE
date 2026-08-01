# FairyGUI upstream differential oracles

`joystick_oracle_v1.json` records package/object/controller/relation results from the
pinned FairyGUI-cocos2dx fixture. `transition_oracle_v1.json` records fixed-time
`QuadOut` samples produced by the pinned upstream `EaseManager.cpp`.
`blend_mode_v1.json` pins the serialized enum and blend factors from the official
FairyGUI Unity runtime. CryFairyGUI uses premultiplied-alpha textures, so the oracle
also records the deliberate first-stage renderer mapping and the modes that remain
explicitly unsupported until offscreen composition semantics are implemented.

The transition oracle is reproducible without building cocos2d-x. Check out
`fairygui/FairyGUI-cocos2dx` at commit
`94fa2231db6814ce26631823ea6f2fafc442eb0c`, verify that
`libfairygui/Classes/tween/EaseManager.cpp` has SHA-256
`6550f86e9816617c92db7688c1f6326a33c8b23942133accfded8887bc067ed3`, then compile
that unmodified source together with `OracleGenerator/TransitionOracleGenerator.cpp`.
Place `OracleGenerator/UpstreamStub` before the upstream include directories; the
stub only supplies the namespace macros and C math declarations required by the
standalone easing source.

Example with Clang:

```text
clang++ -std=c++17 \
  -I OracleGenerator/UpstreamStub \
  -I <upstream>/libfairygui/Classes/tween \
  <upstream>/libfairygui/Classes/tween/EaseManager.cpp \
  OracleGenerator/TransitionOracleGenerator.cpp \
  -o transition_oracle_generator
```

The committed JSON is immutable test input. Regenerate it only when deliberately
updating the pinned upstream commit, and update the asset manifest at the same time.

The blend-mode oracle can be audited by checking out `fairygui/FairyGUI-unity` at
commit `8cc8f214cca79685532eef13372d0a4f74acdf08` and hashing
`Assets/Scripts/Core/BlendMode.cs`; its SHA-256 must be
`a367fa4b21a0de3c7704f2d5485676f0aff03ed3291334c164ccd7313d7e7a27`.
