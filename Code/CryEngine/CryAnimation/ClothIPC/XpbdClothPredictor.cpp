#include "XpbdClothPredictor.h"

#include <PositionBasedDynamics/XPBD.h>

#include <algorithm>
#include <map>

void XpbdClothPredictor::initialize(const Eigen::MatrixXd& bind,const Eigen::MatrixXi& faces,uint32_t dynamicVertices)
{
    m_stretch.clear();m_hinges.clear();
    std::map<std::array<int,2>,std::vector<int>> adjacency;
    for(int i=0;i<faces.rows();++i)
    {
        const std::array<int,3> triangle={faces(i,0),faces(i,1),faces(i,2)};
        if(std::any_of(triangle.begin(),triangle.end(),[&](int v){return v>=int(dynamicVertices);}))continue;
        for(int k=0;k<3;++k)
        {
            const int a=triangle[k],b=triangle[(k+1)%3];
            adjacency[{std::min(a,b),std::max(a,b)}].push_back(triangle[(k+2)%3]);
        }
    }
    for(const auto& item:adjacency)
    {
        const auto& edge=item.first;
        const double length=(bind.row(edge[1])-bind.row(edge[0])).norm();
        if(length>1e-10)m_stretch.push_back({edge,length});
        if(item.second.size()!=2 || item.second[0]==item.second[1])continue;
        Hinge hinge{{item.second[0],item.second[1],edge[0],edge[1]},Eigen::Matrix4d::Zero()};
        Matrix4r q;
        if(PBD::XPBD::init_IsometricBendingConstraint(bind.row(hinge.vertex[0]),bind.row(hinge.vertex[1]),
            bind.row(hinge.vertex[2]),bind.row(hinge.vertex[3]),q) && q.allFinite())
        {
            hinge.stiffness=q;m_hinges.push_back(hinge);
        }
    }
}

bool XpbdClothPredictor::project(Eigen::MatrixXd& positions,const std::vector<uint8_t>& fixed,
                                 const Eigen::VectorXd& masses,double time,double bendingStiffness) const
{
    if(positions.rows()!=Eigen::Index(fixed.size()) || positions.rows()!=masses.size())return false;
    const Real dt=Real(time>0.?time:1./60.);
    std::vector<Real> stretchLambda(m_stretch.size(),0.),bendLambda(m_hinges.size(),0.);
    const auto inverseMass=[&](int i){return fixed[i]?Real(0):Real(1./std::max(.05,masses[i]));};
    for(unsigned sweep=0;sweep<2;++sweep)
    {
        for(size_t i=0;i<m_stretch.size();++i)
        {
            const auto& edge=m_stretch[i];const int a=edge.vertex[0],b=edge.vertex[1];
            if(fixed[a] && fixed[b])continue;
            Vector3r first,second;
            if(PBD::XPBD::solve_DistanceConstraint(positions.row(a),inverseMass(a),positions.row(b),inverseMass(b),
                                                  Real(edge.length),Real(0),dt,stretchLambda[i],first,second))
            {
                positions.row(a)+=first.transpose();positions.row(b)+=second.transpose();
            }
        }
        if(bendingStiffness>0.)for(size_t i=0;i<m_hinges.size();++i)
        {
            const auto& hinge=m_hinges[i];const auto& v=hinge.vertex;
            std::array<Vector3r,4> correction;
            if(PBD::XPBD::solve_IsometricBendingConstraint(positions.row(v[0]),inverseMass(v[0]),
                positions.row(v[1]),inverseMass(v[1]),positions.row(v[2]),inverseMass(v[2]),
                positions.row(v[3]),inverseMass(v[3]),hinge.stiffness,Real(bendingStiffness),dt,bendLambda[i],
                correction[0],correction[1],correction[2],correction[3]))
                for(unsigned j=0;j<4;++j)positions.row(v[j])+=correction[j].transpose();
        }
        if(!positions.allFinite())return false;
    }
    return true;
}

bool XpbdClothPredictor::limitTargetStrain(Eigen::MatrixXd& target, const std::vector<uint8_t>& fixed,
                                         const Eigen::VectorXd& masses, double maxStretch) const
{
    if (target.rows() != Eigen::Index(fixed.size()) || target.rows() != masses.size()) return false;
    const auto inverseMass = [&](int i) { return fixed[i] ? Real(0) : Real(1. / std::max(.05, masses[i])); };
    for (unsigned sweep = 0; sweep < 8; ++sweep)
    {
        for (const auto& edge : m_stretch)
        {
            const int a = edge.vertex[0], b = edge.vertex[1];
            if (fixed[a] && fixed[b]) continue;
            const double length = (target.row(a) - target.row(b)).norm();
            const double limit = std::clamp(length, edge.length / maxStretch, edge.length * maxStretch);
            if (length == limit) continue;
            Real lambda = 0.;
            Vector3r first, second;
            if (PBD::XPBD::solve_DistanceConstraint(target.row(a), inverseMass(a), target.row(b), inverseMass(b),
                                                     Real(limit), Real(0), Real(1./60.), lambda, first, second))
            {
                target.row(a) += first.transpose();
                target.row(b) += second.transpose();
            }
        }
        if (!target.allFinite()) return false;
    }
    return true;
}
