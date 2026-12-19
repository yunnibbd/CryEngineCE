#if defined(PT_ENTRY_Film) || defined(PT_ENTRY_FilmHDR)
RWStructuredBuffer<uint> film : register(u6);
RWTexture2D<float4> target : register(u7);
[numthreads(8,8,1)]
#ifdef PT_ENTRY_FilmHDR
void FilmHDR(uint3 p : SV_DispatchThreadID)
#else
void Film(uint3 p : SV_DispatchThreadID)
#endif
{
    uint w,h;
    target.GetDimensions(w,h);
    if (p.x >= w || p.y >= h) return;
#ifdef PT_ENTRY_FilmHDR
    uint a=film[2*(p.y*w+p.x)], b=film[2*(p.y*w+p.x)+1];
    target[p.xy]=f16tof32(uint4(a&65535,a>>16,b&65535,b>>16));
#else
    uint rgba = film[p.y*w+p.x];
    target[p.xy] = float4((rgba >> uint4(0,8,16,24)) & 255u) / 255.;
#endif
}
#else
// FXC reserves pass as an effect keyword.
#define pass sampleCount
#define PT_COMPUTE_LIVE 1
#include "Realtime.hlsl"
#endif
