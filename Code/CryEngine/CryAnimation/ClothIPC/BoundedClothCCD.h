#pragma once

#include <ipc/ccd/additive_ccd.hpp>
#include <ipc/distance/edge_edge.hpp>
#include <ipc/distance/point_edge.hpp>
#include <ipc/distance/point_point.hpp>
#include <ipc/distance/point_triangle.hpp>
#include <tight_inclusion/ccd.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

// Meshes imported from other authoring systems can contain very small gaps.
// IPC's default Tight-Inclusion strategy retries a near-zero result with
// unbounded subdivision. Use C-IPC's additive advancement to propose a
// prefix, then certify that prefix using a bounded conservative interval query.
// A possible collision or exhausted precision limits the accepted motion.
class BoundedClothCCD final : public ipc::NarrowPhaseCCD
{
    ipc::AdditiveCCD additive{256, .8};

    // A fixed separating axis that keeps every pair of primitive vertices
    // apart at both ends of a linear motion certifies the entire interval.
    // This is particularly useful for tangential sliding at a microscopic
    // gap, where a time-of-impact subdivision can exhaust its budget even
    // though no collision occurs. Include a round-off allowance in the
    // projection test and defer all other cases to interval CCD.
    template<size_t A, size_t B>
    static bool separated(const Eigen::Vector3d& direction,
        const std::array<Eigen::Vector3d,A>& a0, const std::array<Eigen::Vector3d,A>& a1,
        const std::array<Eigen::Vector3d,B>& b0, const std::array<Eigen::Vector3d,B>& b1,
        double minimum, double end)
    {
        const double norm = direction.norm();
        if (!std::isfinite(norm) || norm <= 1e-30) return false;
        const Eigen::Vector3d axis = direction / norm;
        bool positive = true, negative = true;
        for (size_t i = 0; i < A; ++i) for (size_t j = 0; j < B; ++j)
        {
            const double scale = std::max({1., a0[i].cwiseAbs().maxCoeff(), a1[i].cwiseAbs().maxCoeff(),
                                           b0[j].cwiseAbs().maxCoeff(), b1[j].cwiseAbs().maxCoeff()});
            const double threshold = minimum + 64. * std::numeric_limits<double>::epsilon() * scale;
            const double first = axis.dot(a0[i] - b0[j]);
            const double last = axis.dot(a1[i] - b1[j]);
            const double finish = (1. - end) * first + end * last;
            positive &= first > threshold && finish > threshold;
            negative &= first < -threshold && finish < -threshold;
            if (!positive && !negative) return false;
        }
        return positive || negative;
    }

    template<class Advance, class Certify, class Separation>
    bool query(double initialSquared, double minimum, double tmax, double& toi,
               const Advance& advance, const Certify& certify, const Separation& separate) const
    {
        const double gap = std::sqrt(std::max(0., initialSquared)) - minimum;
        // A small positive gap can still move apart. Returning a zero step
        // solely due to an absolute distance threshold locks every vertex in
        // the coupled solve, including separating directions. Keep a
        // relative safety margin and let the bounded interval query certify
        // the motion at the available precision.
        if (gap <= 0. || tmax <= 0.) { toi = 0.; return true; }
        const double separation = minimum + std::min(1e-8, .1 * gap);
        if (separate(separation, tmax)) { toi = tmax; return false; }
        double estimate = tmax;
        const bool limited = advance(separation, estimate);
        if (limited && !std::isfinite(estimate)) { toi = 0.; return true; }
        const double tolerance = std::min(1e-6, std::max(1e-12, .25 * gap));
        // Additive advancement can exhaust its iteration budget while two
        // nearly touching primitives slide tangentially. Its estimated
        // prefix is then far smaller than the collision-free interval.
        // In that case let the interval method certify the whole motion,
        // retaining the additive prefix only when it cannot do so.
        double exact = tmax, outputTolerance = 0.;
        if (!certify(separation, tmax, tolerance, exact, outputTolerance))
        {
            toi = tmax;
            return false;
        }
        const double additivePrefix = limited ? std::clamp(.99 * estimate, 0., tmax) : 0.;
        const double intervalPrefix = std::isfinite(exact) ? std::clamp(conservative_rescaling * exact, 0., tmax) : 0.;
        const double prefix = std::max(additivePrefix, intervalPrefix);
        if (prefix <= 1e-12) { toi = 0.; return true; }
        exact = prefix;
        if (certify(separation, prefix, tolerance, exact, outputTolerance))
        {
            toi = std::isfinite(exact) ? std::clamp(conservative_rescaling * exact, 0., prefix) : 0.;
            return true;
        }
        toi = prefix;
        return prefix < tmax;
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
            {return certifyEdges(a,a,b,b,aa,aa,bb,bb,gap,prefix,tolerance,exact,output);},
            [&](double gap,double prefix)
            {return a.size()==3 && separated<1,1>(a-b,{a},{aa},{b},{bb},gap,prefix);});
    }

    bool point_edge_ccd(P a, P b, P c, P aa, P bb, P cc, double& toi, double minimum, double end) const override
    {
        const double squared = ipc::point_edge_distance(a,b,c);
        if (a==aa && b==bb && c==cc) { toi=0.; return squared<=minimum*minimum; }
        return query(squared,minimum,end,toi,
            [&](double gap,double& estimate){return additive.point_edge_ccd(a,b,c,aa,bb,cc,estimate,gap,end);},
            [&](double gap,double prefix,double tolerance,double& exact,double& output)
            {return certifyEdges(a,a,b,c,aa,aa,bb,cc,gap,prefix,tolerance,exact,output);},
            [&](double gap,double prefix)
            {
                if (a.size()!=3) return false;
                if (separated<1,2>(ipc::point_edge_distance_gradient(a,b,c).head<3>(),{a},{aa},{b,c},{bb,cc},gap,prefix)) return true;
                const Eigen::Vector3d edge=c-b, motion=(aa-a)-(bb-b);
                return separated<1,2>(edge.cross(motion),{a},{aa},{b,c},{bb,cc},gap,prefix);
            });
    }

    bool edge_edge_ccd(V a,V b,V c,V d,V aa,V bb,V cc,V dd,double& toi,double minimum,double end) const override
    {
        const double squared = ipc::edge_edge_distance(a,b,c,d);
        if (a==aa && b==bb && c==cc && d==dd) { toi=0.; return squared<=minimum*minimum; }
        return query(squared,minimum,end,toi,
            [&](double gap,double& estimate){return additive.edge_edge_ccd(a,b,c,d,aa,bb,cc,dd,estimate,gap,end);},
            [&](double gap,double prefix,double tolerance,double& exact,double& output)
            {return certifyEdges(a,b,c,d,aa,bb,cc,dd,gap,prefix,tolerance,exact,output);},
            [&](double gap,double prefix)
            {
                const auto gradient = ipc::edge_edge_distance_gradient(a,b,c,d);
                const Eigen::Vector3d first=b-a,second=d-c,motion=(aa-a)-(cc-c);
                const auto test = [&](const Eigen::Vector3d& axis)
                {return separated<2,2>(axis,{a,b},{aa,bb},{c,d},{cc,dd},gap,prefix);};
                return test(gradient.head<3>()+gradient.segment<3>(3)) || test(first.cross(second)) ||
                    test(first.cross(motion)) || test(second.cross(motion));
            });
    }

    bool point_triangle_ccd(V a,V b,V c,V d,V aa,V bb,V cc,V dd,double& toi,double minimum,double end) const override
    {
        const double squared = ipc::point_triangle_distance(a,b,c,d);
        if (a==aa && b==bb && c==cc && d==dd) { toi=0.; return squared<=minimum*minimum; }
        return query(squared,minimum,end,toi,
            [&](double gap,double& estimate){return additive.point_triangle_ccd(a,b,c,d,aa,bb,cc,dd,estimate,gap,end);},
            [&](double gap,double prefix,double tolerance,double& exact,double& output)
            {return ticcd::vertexFaceCCD(a,b,c,d,aa,bb,cc,dd,Eigen::Array3d::Constant(-1),
                                         gap,exact,tolerance,prefix,512,output,false);},
            [&](double gap,double prefix)
            {
                const auto test = [&](const Eigen::Vector3d& axis)
                {return separated<1,3>(axis,{a},{aa},{b,c,d},{bb,cc,dd},gap,prefix);};
                return test(ipc::point_triangle_distance_gradient(a,b,c,d).head<3>()) ||
                    test((c-b).cross(d-b)) || test((cc-bb).cross(dd-bb));
            });
    }
};
