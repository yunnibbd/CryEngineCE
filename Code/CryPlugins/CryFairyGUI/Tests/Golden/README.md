# UI2D golden files

The files in this directory describe backend-independent draw commands. They
are generated from `FairyGUIRuntime` before any D3D11, D3D12, or Vulkan code
sees the frame, so all three renderers consume the same vertex, index, batch,
clip, and stencil state.

Changes to a golden file require an intentional schema/version update and a
visual review. Locale-dependent formatting is forbidden.
