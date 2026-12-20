#pragma once

#include <CryAnimation/CryClothIPC.h>

#include <memory>

// The fast CPU solver uses the same material surface and rigid collision
// proxies as IPC. Each garment owns a persistent NvCloth fabric/cloth pair.
class NvClothRealtime
{
public:
    NvClothRealtime(const CryClothIPCMesh& mesh, const uint32_t* groups,
                    const CryClothIPCParameters& parameters);
    ~NvClothRealtime();

    uint32_t Step(const float* animated, const CryClothIPCCapsule* capsules,
                  uint32_t capsuleCount, float dt, float* positions,
                  CryClothIPCStats& stats);

private:
    struct State;
    std::unique_ptr<State> m_state;
};
