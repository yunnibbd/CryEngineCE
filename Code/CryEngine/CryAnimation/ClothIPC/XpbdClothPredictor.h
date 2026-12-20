#pragma once

#include <Eigen/Core>
#include <array>
#include <cstdint>
#include <vector>

// A PBD constraint predictor on the very same physical cloth topology as
// IPC. The caller certifies the resulting displacement using the full IPC
// line search. Rendering and the public C ABI do not depend on PBD types.
class XpbdClothPredictor
{
public:
    void initialize(const Eigen::MatrixXd& bind,const Eigen::MatrixXi& faces,uint32_t dynamicVertices);
    bool project(Eigen::MatrixXd& positions,const std::vector<uint8_t>& fixed,
                 const Eigen::VectorXd& masses,double time,double bendingStiffness) const;
    bool limitTargetStrain(Eigen::MatrixXd& target, const std::vector<uint8_t>& fixed,
                           const Eigen::VectorXd& masses, double maxStretch) const;

private:
    struct Stretch {std::array<int,2> vertex;double length;};
    struct Hinge {std::array<int,4> vertex;Eigen::Matrix4d stiffness;};
    std::vector<Stretch> m_stretch;
    std::vector<Hinge> m_hinges;
};
