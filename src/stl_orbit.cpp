/***************************************************************************
 *            src/stl_orbit.cpp
 *
 *  Copyright  2026  Luca Geretti
 *
 ****************************************************************************/

/*
 *  This file is part of Ariadne Reasoning.
 *
 *  Ariadne Reasoning is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  Ariadne Reasoning is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with Ariadne Reasoning. If not, see <https://www.gnu.org/licenses/>.
 */

/** @file src/stl_orbit.cpp
 *  @brief Finite approximate orbit monitoring adapters.
 */

#include "reasoning/stl_orbit.hpp"

#include <stdexcept>

namespace Ariadne {
namespace {

ApproximateSTLSampledSignal snapshot(const InterpolatedCurve& curve, const RealSpace& space) {
    ApproximateSTLSampledSignal signal(space);
    // InterpolatedCurve::end() denotes its last point, not a past-the-end
    // iterator. Traverse by the number of stored points instead.
    auto it = curve.begin();
    for (SizeType i = 0; i < curve.size(); ++i, ++it) {
        signal.append_point(Rational(it->first), it->second);
    }
    return signal;
}

FloatDPApproximationPoint interpolated_value(const ApproximateSTLSampledSignal& signal, const Rational& t) {
    SizeType lo = 0;
    SizeType hi = signal.size() - 1;
    while (lo < hi) {
        const SizeType mid = lo + (hi - lo) / 2;
        if (signal.time(mid) < t) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    const Rational right = signal.time(lo);
    if (right == t) {
        return signal.value(lo);
    }
    // FunctionalContinuousTimeSignal checks the domain before invoking this
    // callback, so a non-exact query always has a left and a right neighbour.
    const Rational left = signal.time(lo - 1);
    const auto p = signal.value(lo - 1);
    const auto q = signal.value(lo);
    const FloatDPApproximation w((t - left) / (right - left), dp);
    const FloatDPApproximation complement((right - t) / (right - left), dp);
    Vector<FloatDPApproximation> result(signal.dimension(), FloatDPApproximation(0, dp));
    for (SizeType i = 0; i < signal.dimension(); ++i) {
        result.set(i, complement * p[i] + w * q[i]);
    }
    return FloatDPApproximationPoint(result);
}

} // namespace

ApproximateSTLSampledSignal make_sampled_stl_signal(const Orbit<FloatDPApproximationPoint>& orbit, const RealSpace& space) {
    return snapshot(orbit.curve(), space);
}
ApproximateSTLSampledSignal make_sampled_stl_signal(const Orbit<LabelledPoint<FloatDPApproximation>>& orbit) {
    const auto& curve = orbit.curves();
    return snapshot(curve, curve.space());
}
ApproximateSTLSampledSignal make_sampled_stl_signal(STLApproximateOrbit& orbit, SizeType trajectory) {
    // Evolution currently exposes curve(i) only on a non-const collection.
    // The adapter reads the curve without changing the orbit.
    if (trajectory >= orbit.curves().size()) {
        throw std::out_of_range("STL orbit trajectory index outside the collection");
    }
    const auto& curve = orbit.curve(trajectory);
    return snapshot(curve, curve.space());
}
FunctionalContinuousTimeSignal<ApproximateTag> make_continuous_stl_signal(const ApproximateSTLSampledSignal& signal) {
    if (signal.empty()) {
        throw std::invalid_argument("Cannot interpolate an empty STL signal");
    }
    const RationalInterval domain(signal.time(0), signal.time(signal.size() - 1));
    return FunctionalContinuousTimeSignal<ApproximateTag>(signal.space(), domain, [signal](const Rational& t) {
        return interpolated_value(signal, t);
    });
}
FunctionalContinuousTimeSignal<ApproximateTag> make_continuous_stl_signal(STLApproximateOrbit& orbit, SizeType trajectory) {
    return make_continuous_stl_signal(make_sampled_stl_signal(orbit, trajectory));
}
Bool satisfies(const STLFormula& formula, const Orbit<LabelledPoint<FloatDPApproximation>>& orbit, const Rational& time) {
    return satisfies(formula, make_sampled_stl_signal(orbit), time);
}
Bool satisfies(const STLFormula& formula, STLApproximateOrbit& orbit, const Rational& time, SizeType trajectory) {
    return satisfies(formula, make_sampled_stl_signal(orbit, trajectory), time);
}
FloatDPApproximation robustness(const STLFormula& formula, const Orbit<LabelledPoint<FloatDPApproximation>>& orbit,
                                const Rational& time, const STLStandardSemantics& semantics) {
    return robustness(formula, make_sampled_stl_signal(orbit), time, semantics);
}
FloatDPApproximation robustness(const STLFormula& formula, const Orbit<LabelledPoint<FloatDPApproximation>>& orbit,
                                const Rational& time, const STLSmoothSemantics& semantics) {
    return robustness(formula, make_sampled_stl_signal(orbit), time, semantics);
}
FloatDPApproximation robustness(const STLFormula& formula, STLApproximateOrbit& orbit, const Rational& time,
                                SizeType trajectory, const STLStandardSemantics& semantics) {
    return robustness(formula, make_sampled_stl_signal(orbit, trajectory), time, semantics);
}
FloatDPApproximation robustness(const STLFormula& formula, STLApproximateOrbit& orbit, const Rational& time,
                                SizeType trajectory, const STLSmoothSemantics& semantics) {
    return robustness(formula, make_sampled_stl_signal(orbit, trajectory), time, semantics);
}

} // namespace Ariadne
