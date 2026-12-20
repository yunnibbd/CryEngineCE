#pragma once

#include <ipc/ccd/additive_ccd.hpp>
#include <ipc/distance/edge_edge.hpp>
#include <ipc/distance/point_edge.hpp>
#include <ipc/distance/point_point.hpp>
#include <ipc/distance/point_triangle.hpp>
#include <tight_inclusion/ccd.hpp>

#include <algorithm>
#include <cmath>

// Meshes imported from other authoring systems can contain very small gaps.
// IPC's default Tight-Inclusion strategy retries a near-zero result with
// unbounded subdivision. Use C-IPC's additive advancement to propose a
// prefix, then certify that prefix using a bounded conservative interval query.
// A possible collision or exhausted precision limits the accepted motion.
class BoundedClothCCD final : public ipc::NarrowPhaseCCD
{
    ipc::AdditiveCCD additive{256, .8};

    template<class Advance, class Certify>
    bool query(double initialSquared, double minimum, double tmax, double& toi,
               const Advance& advance, const Certify& certify) const
    {
        const double gap = std::sqrt(std::max(0., initialSquared)) - minimum;
        // A small positive gap can still move apart. Returning a zero step
        // solely due to an absolute distance threshold locks every vertex in
        // the coupled solve, including separating directions. Keep a
        // relative safety margin and let the bounded interval query certify
        // the motion at the available precision.
        if (gap <= 0. || tmax <= 0.) { toi = 0.; return true; }
        const double separation = minimum + std::min(1e-8, .1 * gap);
        double estimate = tmax;
        const bool limited = advance(separation, estimate);
        if (limited && !std::isfinite(estimate)) { toi = 0.; return true; }
        const double prefix = limited ? std::clamp(.99 * estimate, 0., tmax) : tmax;
        if (prefix <= 1e-12) { toi = 0.; return true; }
        double exact = prefix, outputTolerance = 0.;
        const double tolerance = std::min(1e-6, std::max(1e-12, .25 * gap));
        if (certify(separation, prefix, tolerance, exact, outputTolerance))
        {
            toi = std::isfinite(exact) ? std::clamp(conservative_rescaling * exact, 0., prefix) : 0.;
            return true;
        }
        toi = prefix;
        return limited;
    }

    using V = Eigen::ConstRef<Eigen::Vector3d>;
    using P = Eigen::ConstRef<ipc::VectorMax3d>;

    bool certifyEdges(V a, V b, V c, V d, V aa, V bb, V cc, V dd,
                      double separation, double end, double tolerance, double& toi, double& output) const
    {
        return ticcd::edgeEdgeCCD(a,b,c,d,aa,bb,cc,dd,Eigen::Array3d::Constant(-1),
                                  separation,toi,tolerance,end,512,output,false);
    }

public:
    BoundedClothCCD() { conservative_rescaling = .8; }

    bool point_point_ccd(P a, P b, P aa, P bb, double& toi, double minimum, double end) const override
    {
        const double squared = ipc::point_point_distance(a,b);
        if (a==aa && b==bb) { toi=0.; return squared<=minimum*minimum; }
        return query(squared,minimum,end,toi,
            [&](double gap,double& estimate){return additive.point_point_ccd(a,b,aa,bb,estimate,gap,end);},
            [&](double gap,double prefix,double tolerance,double& exact,double& output)
            {return certifyEdges(a,a,b,b,aa,aa,bb,bb,gap,prefix,tolerance,exact,output);});
    }

    bool point_edge_ccd(P a, P b, P c, P aa, P bb, P cc, double& toi, double minimum, double end) const override
    {
        const double squared = ipc::point_edge_distance(a,b,c);
        if (a==aa && b==bb && c==cc) { toi=0.; return squared<=minimum*minimum; }
        return query(squared,minimum,end,toi,
            [&](double gap,double& estimate){return additive.point_edge_ccd(a,b,c,aa,bb,cc,estimate,gap,end);},
            [&](double gap,double prefix,double tolerance,double& exact,double& output)
            {return certifyEdges(a,a,b,c,aa,aa,bb,cc,gap,prefix,tolerance,exact,output);});
    }

    bool edge_edge_ccd(V a,V b,V c,V d,V aa,V bb,V cc,V dd,double& toi,double minimum,double end) const override
    {
        const double squared = ipc::edge_edge_distance(a,b,c,d);
        if (a==aa && b==bb && c==cc && d==dd) { toi=0.; return squared<=minimum*minimum; }
        return query(squared,minimum,end,toi,
            [&](double gap,double& estimate){return additive.edge_edge_ccd(a,b,c,d,aa,bb,cc,dd,estimate,gap,end);},
            [&](double gap,double prefix,double tolerance,double& exact,double& output)
            {return certifyEdges(a,b,c,d,aa,bb,cc,dd,gap,prefix,tolerance,exact,output);});
    }

    bool point_triangle_ccd(V a,V b,V c,V d,V aa,V bb,V cc,V dd,double& toi,double minimum,double end) const override
    {
        const double squared = ipc::point_triangle_distance(a,b,c,d);
        if (a==aa && b==bb && c==cc && d==dd) { toi=0.; return squared<=minimum*minimum; }
        return query(squared,minimum,end,toi,
            [&](double gap,double& estimate){return additive.point_triangle_ccd(a,b,c,d,aa,bb,cc,dd,estimate,gap,end);},
            [&](double gap,double prefix,double tolerance,double& exact,double& output)
            {return ticcd::vertexFaceCCD(a,b,c,d,aa,bb,cc,dd,Eigen::Array3d::Constant(-1),
                                         gap,exact,tolerance,prefix,512,output,false);});
    }
};
