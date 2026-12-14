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
 *  @brief Finite orbit monitoring adapters.
 */

#include "reasoning/stl_orbit.hpp"

#include <optional>
#include <stdexcept>

#include "function/taylor_model.hpp"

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

namespace {

/** Extract a certified singleton integer clock, without rounding it to a step. */
Integer discrete_clock(const LabelledEnclosure& enclosure) {
    const auto clock = enclosure.time_function().range();
    const auto lower = clock.lower_bound().raw();
    const auto upper = clock.upper_bound().raw();
    if (!is_finite(lower) || !is_finite(upper) || lower != upper) {
        throw std::invalid_argument("STL discrete orbit requires exact singleton clocks");
    }
    const Rational t(lower);
    if (t.get_den() != Integer(1)) {
        throw std::invalid_argument("STL discrete orbit requires integer clocks");
    }
    return t.get_num();
}

} // namespace

STLDiscreteOrbitSignal::STLDiscreteOrbitSignal(const Orbit<LabelledEnclosure>& orbit)
    : _space(orbit.initial().state_auxiliary_space()), _first(discrete_clock(orbit.initial())) {
    if (definitely(orbit.initial().is_empty())) {
        throw std::invalid_argument("STL discrete orbit has an empty initial enclosure");
    }
    const auto add = [this](const LabelledEnclosure& enclosure) {
        if (enclosure.state_auxiliary_space() != _space) {
            throw std::invalid_argument("STL discrete orbit variable space mismatch");
        }
        const Integer k = discrete_clock(enclosure);
        if (k < _first) {
            throw std::invalid_argument("STL discrete orbit clock precedes its initial clock");
        }
        if (!definitely(enclosure.is_empty())) {
            _groups[k].push_back(enclosure);
        }
    };
    add(orbit.initial());
    for (const auto& enclosure : orbit.reach()) {
        add(enclosure);
    }
    std::optional<Integer> terminal;
    for (const auto& enclosure : orbit.final()) {
        if (definitely(enclosure.is_empty())) {
            continue;
        }
        const Integer k = discrete_clock(enclosure);
        if (terminal && k != *terminal) {
            throw std::invalid_argument("STL discrete orbit has inconsistent final clocks");
        }
        terminal = k;
        add(enclosure);
    }
    if (!terminal) {
        throw std::invalid_argument("STL discrete orbit requires a nonempty final enclosure");
    }
    if (_groups.rbegin()->first != *terminal) {
        throw std::invalid_argument("STL discrete orbit extends beyond its final clock");
    }
    Integer expected = _first;
    for (const auto& entry : _groups) {
        if (entry.first != expected) {
            throw std::invalid_argument("STL discrete orbit has missing steps");
        }
        expected += Integer(1);
    }
}

STLDiscreteOrbitSignal::ValueType STLDiscreteOrbitSignal::evaluate(const Integer& k) const {
    const auto& group = _groups.at(k);
    std::vector<FloatDP> lower;
    std::vector<FloatDP> upper;
    for (const auto& enclosure : group) {
        const auto box = enclosure.state_auxiliary_set().bounding_box();
        for (SizeType i = 0; i < _space.dimension(); ++i) {
            const auto l = box[i].lower_bound().raw();
            const auto u = box[i].upper_bound().raw();
            if (!is_finite(l) || !is_finite(u) || l > u) {
                throw std::invalid_argument("STL discrete orbit requires bounded nonempty state boxes");
            }
            if (lower.size() <= i) {
                lower.push_back(l);
                upper.push_back(u);
            } else {
                lower[i] = min(lower[i], l);
                upper[i] = max(upper[i], u);
            }
        }
    }
    FloatDPExactBox hull(_space.dimension());
    for (SizeType i = 0; i < _space.dimension(); ++i) {
        hull[i] = FloatDPExactInterval(lower[i], upper[i]);
    }
    return stl_compact_set(hull);
}

FloatDPBounds STLDiscreteOrbitSignal::evaluate_range(const EffectiveScalarMultivariateFunction& f, SizeType i) const {
    if (f.argument_size() != _space.dimension()) {
        throw std::invalid_argument("STL discrete orbit observation dimension mismatch");
    }
    std::optional<FloatDPBounds> hull;
    for (const auto& enclosure : _groups.at(step(i))) {
        const auto range = enclosure.range_of(f, EnclosureFunctionArguments::STATE_AUXILIARY);
        if (definitely(range.is_empty())) {
            continue;
        }
        const auto l = range.lower_bound().raw();
        const auto u = range.upper_bound().raw();
        if (is_nan(l) || is_nan(u) || l > u) {
            throw std::invalid_argument("Invalid STL discrete orbit observation range");
        }
        hull = hull ? FloatDPBounds(min(hull->lower_raw(), l), max(hull->upper_raw(), u))
                    : FloatDPBounds(l, u);
    }
    if (!hull) {
        throw std::invalid_argument("STL discrete orbit observation has no nonempty enclosure");
    }
    return *hull;
}

STLDiscreteOrbitSignal make_discrete_stl_signal(const Orbit<LabelledEnclosure>& orbit) {
    return STLDiscreteOrbitSignal(orbit);
}
ValidatedKleenean satisfies(const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit, const Rational& time) {
    return satisfies(formula, make_discrete_stl_signal(orbit), time);
}
FloatDPBounds robustness(const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit, const Rational& time,
                         const STLStandardSemantics& semantics) {
    return robustness(formula, make_discrete_stl_signal(orbit), time, semantics);
}
FloatDPBounds robustness(const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit, const Rational& time,
                         const STLSmoothSemantics& semantics) {
    return robustness(formula, make_discrete_stl_signal(orbit), time, semantics);
}

} // namespace Ariadne
