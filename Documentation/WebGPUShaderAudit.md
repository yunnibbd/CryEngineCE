# GameSDK WebGPU shader audit

The GameSDK request list at `214cb1a6` produced 1,825 vertex, fragment and compute permutations. Of those, 38 failed the WGSL cook. The following entries use `(md0)(mdv0)(gl0)(pss0)` and a zero light mask. The runtime mask is zero unless shown.

| Effect | Entry | Web disposition |
| --- | --- | --- |
| Clouds | `CloudShadowGenCS` | Cook. Store the three optical thickness values in RGB of an RGBA16F volume. |
| Clouds | `InjectCloudDensityAndShadowCS` | Cook. Match the two storage views to the renderer's RGBA16F shadow and R32F density volumes. |
| DebugLight | `DebugLightPS` | Cook. Write the interpolated diagnostic color to target 0. |
| DebugLight | `DebugLightVS` | Cook. Get dissolve from the per-draw constants shared with the geometry shaders. |
| DebugLight | `DebugLightZPS` | Cook. Declare the diagnostic depth-pass color attachment explicitly. |
| DeferredShading | `VolumeLightListGenPS` | Use the compute light culler. The raster path writes tile bits with fragment atomics and requires early depth testing to reject occluded fragments before those writes. |
| DeferredShading | `VolumeLightListGenVS` | Use the compute light culler. This vertex entry prepares the light volumes only for the raster pass above. |
| DepthOfField | `DofBokehRefPS` | Cook. Declare the near and far outputs as separate color attachments. |
| DepthOfField | `RefDofMBNormalizePS` | Cook. Calculate half-resolution texel offsets locally. |
| DXTCompress | `DXTCompressPS` | Cook. Use the first color attachment for the encoded block. |
| FallBack | `Sync_Comp_PS` | Cook. Sample the compiling-status texture with its linear sampler. |
| FallBack | `Sync_Err_PS` | Cook. Sample the error-status texture with its own binding. |
| FallBack | `Sync_Ter_VS` | Cook. Transform terrain diagnostic geometry using the shared view-projection constants. |
| FallBack | `Sync_VS` | Cook. Transform diagnostic geometry and pass its UV and color to the pixel shader. |
| GnmBuiltIn | `GnmConstantPS` | PlayStation GNM. Its color comes directly from command processor user data. WebGPU uses the render pass clear value. |
| GnmBuiltIn | `GnmMemCpy128CS` | PlayStation GNM. Four-word transfers use indirect GNM buffers. WebGPU records buffer copies in its command encoder. |
| GnmBuiltIn | `GnmMemCpy32CS` | PlayStation GNM. Single-word transfers use the same platform-specific descriptors. |
| GnmBuiltIn | `GnmMemSet128CS` | PlayStation GNM. The 128-bit fill value and destination are supplied through `SV_UserData`. |
| GnmBuiltIn | `GnmMemSet32CS` | PlayStation GNM. The 32-bit fill uses GNM user data and an indirect destination. |
| GnmBuiltIn | `GnmQuadArrayVS` | PlayStation GNM. Selects the render-target array slice in the vertex shader for a layered clear. WebGPU clears the attachment view. |
| GnmBuiltIn | `GnmTexCpy1DCS` | PlayStation GNM. Dereferences native texture descriptors to copy a mip region and slice. |
| GnmBuiltIn | `GnmTexCpy2DCS` | PlayStation GNM. Dereferences native texture descriptors for a 2D region and array slice. |
| GnmBuiltIn | `GnmTexCpy3DCS` | PlayStation GNM. Dereferences native texture descriptors for a 3D region. WebGPU texture transfers use command-encoder copies. |
| GpuParticles | `CalculateBoundsCS` | Cook. Reduce positions in workgroup memory, then atomically update six signed 32-bit scalars per emitter. The CPU reads the same 24-byte record. |
| GpuPhysicsParticleFluid | `CalcLambdaCS` | Cook. Calculate the density constraint and its particle gradients from the mass and rest density used by the simulation. |
| MeshBakerDilate | `MeshBakerDilate_PS` | Cook. Sample the neighboring texels for mesh baking through texture 0 and sampler 0. |
| MeshBakerDilate | `MeshBakerDilateThresholdAlpha_PS` | Cook. Preserve the baker's alpha threshold with separate texture and sampler bindings. |
| MeshBakerDilate | `MeshBakerDilateZeroAlpha_PS` | Cook. Preserve zero-alpha dilation with the same bindings. |
| MeshBakerDilate | `MeshBakerFixGamma_PS` | Cook. Use the source texture for the baker's gamma correction. |
| MeshBakerDilate | `MeshBakerFixNormals_PS` | Cook. Use the source texture for the baker's normal correction. |
| MeshBakerDilate | `MeshBakerPassthrough_PS` | Cook. Sample and tint the source with the texture and sampler bound by the baker. |
| PostAA | `DebugPostAA_PS` | Cook. Clamp the zoom center in a local value. |
| PostEffects | `DilatePS (rt0)` | Cook. Compute UV derivatives before the per-pixel alpha branch and apply them to each neighbor. |
| PostEffects | `DilatePS (rt40000)` | Cook. Use the same explicit gradients in this quality permutation. |
| PostEffects | `DilatePS (rt80000)` | Cook. Use the same explicit gradients in this quality permutation. |
| PostEffects | `NearestDepthUpsamplePS` | Cook. Sample mip zero of the half-resolution render target in the depth-dependent branch. |
| PostEffectsGame | `AlienInterferencePS` | Cook. Derive the stripe animation time locally and preserve the original noise timing. |
| ShadowMaskGen | `FrustumVolumeVS` | Omit the legacy second pass of `DeferredShadowPass`. No current C++ stage binds its `TexGen0` and `LSPos` uniforms. `CLocalLightShadows` uses `LightVolumeStencil` and samples with `ShadowMaskGenVolume` or `ShadowMaskGen`. |

The original request list now exports 1,810 permutations, including the 26 portable entries above. Excluding the GNM effect also removes three previously compilable private helpers (`GnmEmptyPS`, `GnmQuadVS`, `GnmZeroPS`). The native WebGPU device implements its own render passes and transfers.

The HTTPS gameplay runs exposed ten requests outside that original list. Loading a saved GameSDK game requests two motion-blurred first-person depth variants. The independent Blank level requests six translucent material variants (including the depth fragments paired with its depth vertices), one motion-blurred depth variant and one ocean fog variant. ShaderCacheGen expands the depth fragments to six further quality permutations, bringing this set to 1,826.

Testing Example and Woodland at different window sizes also exercised translucent materials in reflections, foliage fading, decals and water depth passes. Adding the 15 missing requests to the [shared Web shader list](../Code/GameSDK/Resources/WebShaderList.txt) produces 19 additional permutations, for a total of 1,845.

The particle storage strides and cloud storage formats follow the WebGPU device contracts. [WGSL host-shareable type layout](https://www.w3.org/TR/WGSL/#alignment-and-size) · [WebGPU texture format capabilities](https://www.w3.org/TR/webgpu/#texture-format-caps)
