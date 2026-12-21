// Trailing fields of the shared GpuData::GpuMaterial structure.
struct CharacterMapDesc { uint offset, width, height, channel; };
static const uint CharacterMapInvert = 8u;
static const uint CharacterMapSpecularMultiplier = 16u;
#define PT_CHARACTER_MATERIAL_FIELDS \
    float scattering, ior, anisotropy, sheen; \
    float3 scatteringDistance; float normalStrength; \
    float transmission, thickness; uint opticsEnabled, padding; \
    CharacterMapDesc characterMaps[5];
