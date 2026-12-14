/***************************************************************************
 *            reasoning/stl_orbit.hpp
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

/** @file reasoning/stl_orbit.hpp
 *  @brief Adapt finite numerical orbits to Signal Temporal Logic.
 */

#ifndef ARIADNE_REASONING_STL_ORBIT_HPP
#define ARIADNE_REASONING_STL_ORBIT_HPP

#include <map>
#include <vector>

#include "evolution/orbit.hpp"
#include "stl/monitor.hpp"

namespace Ariadne {

/** @brief A finite collection of labelled approximate trajectories. */
using STLApproximateOrbit = Orbit<List<LabelledPoint<FloatDPApproximation>>>;

/** @brief Snapshot the recorded samples of an unlabelled orbit in the specified coordinate order. */
ApproximateSTLSampledSignal make_sampled_stl_signal(const Orbit<FloatDPApproximationPoint>&, const RealSpace&);
/** @brief Snapshot a labelled single-trajectory orbit at its recorded timestamps. */
ApproximateSTLSampledSignal make_sampled_stl_signal(const Orbit<LabelledPoint<FloatDPApproximation>>&);
/** @brief Snapshot one selected trajectory of an approximate orbit collection. */
ApproximateSTLSampledSignal make_sampled_stl_signal(STLApproximateOrbit&, SizeType trajectory);

/** @brief Interpret a sampled signal as its piecewise-linear interpolant, not a certified solution. */
FunctionalContinuousTimeSignal<ApproximateTag> make_continuous_stl_signal(const ApproximateSTLSampledSignal&);
/** @brief Interpret one selected trajectory as a piecewise-linear interpolant. */
FunctionalContinuousTimeSignal<ApproximateTag> make_continuous_stl_signal(STLApproximateOrbit&, SizeType trajectory);

/** @brief Evaluate satisfaction on the recorded samples of one labelled trajectory. */
Bool satisfies(const STLFormula&, const Orbit<LabelledPoint<FloatDPApproximation>>&, const Rational&);
/** @brief Evaluate satisfaction on the recorded samples of a selected trajectory. */
Bool satisfies(const STLFormula&, STLApproximateOrbit&, const Rational&, SizeType trajectory);
/** @brief Evaluate standard robustness on one labelled trajectory. */
FloatDPApproximation robustness(const STLFormula&, const Orbit<LabelledPoint<FloatDPApproximation>>&, const Rational&,
                                const STLStandardSemantics& = STLStandardSemantics());
/** @brief Evaluate smooth robustness on one labelled trajectory. */
FloatDPApproximation robustness(const STLFormula&, const Orbit<LabelledPoint<FloatDPApproximation>>&, const Rational&,
                                const STLSmoothSemantics&);
/** @brief Evaluate standard robustness on a selected trajectory. */
FloatDPApproximation robustness(const STLFormula&, STLApproximateOrbit&, const Rational&, SizeType trajectory,
                                const STLStandardSemantics& = STLStandardSemantics());
/** @brief Evaluate smooth robustness on a selected trajectory. */
FloatDPApproximation robustness(const STLFormula&, STLApproximateOrbit&, const Rational&, SizeType trajectory,
                                const STLSmoothSemantics&);

/** @brief Snapshot of a finite discrete orbit, grouping all enclosure pieces by absolute integer clock.
 *
 * The observed space comprises state and auxiliary variables. Each scalar
 * observation is evaluated on the original enclosure maps before taking
 * the hull across pieces. Complete coverage of the intended trajectories
 * is a caller precondition (in particular, use a complete UPPER orbit to
 * verify all trajectories of an initial set). Orbit does not retain
 * evolution semantics. Non-integral clocks and incomplete time domains
 * are rejected.
 */
class STLDiscreteOrbitSignal final : public DiscreteTimeSignalInterface<ValidatedTag> {
    RealSpace _space;
    Integer _first;
    std::map<Integer, std::vector<LabelledEnclosure>> _groups;

  public:
    /** @brief Snapshot initial, reach and final enclosures of a discrete orbit. */
    explicit STLDiscreteOrbitSignal(const Orbit<LabelledEnclosure>&);
    /** @brief Ordered observed state and auxiliary variables. */
    const RealSpace& space() const override { return _space; }
    /** @brief Number of consecutive integer steps, including initial and final. */
    SizeType size() const override { return _groups.size(); }
    /** @brief Absolute initial clock. */
    Integer first_step() const override { return _first; }
    /** @brief Enclose the union of state and auxiliary sets at a step. */
    ValueType evaluate(const Integer&) const override;
    using SampledSignalInterface<ValidatedTag>::evaluate_range;
    /** @brief Enclose a scalar observation using the individual enclosure maps. */
    FloatDPBounds evaluate_range(const EffectiveScalarMultivariateFunction&, SizeType) const override;
};

/** @brief Adapt a complete validated discrete orbit without losing its clock information. */
STLDiscreteOrbitSignal make_discrete_stl_signal(const Orbit<LabelledEnclosure>&);
/** @brief Enclose satisfaction on a complete discrete orbit at an absolute integer clock. */
ValidatedKleenean satisfies(const STLFormula&, const Orbit<LabelledEnclosure>&, const Rational&);
/** @brief Enclose standard robustness on a complete discrete orbit. */
FloatDPBounds robustness(const STLFormula&, const Orbit<LabelledEnclosure>&, const Rational&,
                         const STLStandardSemantics& = STLStandardSemantics());
/** @brief Enclose conventional smooth robustness on a complete discrete orbit. */
FloatDPBounds robustness(const STLFormula&, const Orbit<LabelledEnclosure>&, const Rational&,
                         const STLSmoothSemantics&);

/** @brief A finite continuous-time enclosure oracle backed by a snapshot of a complete ordinary orbit.
 *
 * The clock must have a certified singleton value on the initial and all
 * final enclosures. The outer clock ranges must have no gaps. This is a
 * structural check, not a proof of trajectory coverage: the caller must
 * supply an enclosure of a nonempty family defined throughout the domain.
 * For all initial conditions, use a complete UPPER continuous evolution.
 * Point and interval observations restrict each candidate enclosure by
 * its absolute clock before evaluating the original state/auxiliary maps.
 */
class STLContinuousOrbitSignal final : public ContinuousTimeSignalInterface<ValidatedTag> {
    struct Piece {
        RationalInterval clock;
        LabelledEnclosure enclosure;
    };

    RealSpace _space;
    RationalInterval _domain;
    std::vector<Piece> _pieces;

    std::vector<LabelledEnclosure> sections(const RationalInterval&) const;

  public:
    /** @brief Snapshot the initial, reach and final enclosures with their absolute clocks. */
    explicit STLContinuousOrbitSignal(const Orbit<LabelledEnclosure>&);
    /** @brief Ordered observed state and auxiliary variables. */
    const RealSpace& space() const override { return _space; }
    /** @brief Common closed physical-time domain. */
    RationalInterval domain() const override { return _domain; }
    /** @brief Enclose states and auxiliary values at one physical time. */
    ValueType evaluate(const Rational&) const override;
    /** @brief Enclose states and auxiliary values over a closed physical-time interval. */
    ValueType range(const RationalInterval&) const override;
    /** @brief Enclose a scalar observation at one physical time. */
    FloatDPBounds evaluate_range(const EffectiveScalarMultivariateFunction&, const Rational&) const override;
    /** @brief Enclose a scalar observation over a closed physical-time interval. */
    FloatDPBounds evaluate_range(const EffectiveScalarMultivariateFunction&, const RationalInterval&) const override;
};

/** @brief Adapt a complete validated ordinary continuous orbit. */
STLContinuousOrbitSignal make_continuous_stl_signal(const Orbit<LabelledEnclosure>&);
/** @brief Select continuous monitoring explicitly; no-options overloads select discrete monitoring. */
ValidatedKleenean satisfies(const STLFormula&, const Orbit<LabelledEnclosure>&, const Rational&, const STLContinuousMonitorOptions&);
/** @brief Enclose continuous satisfaction uniformly over a start-time interval. */
ValidatedKleenean satisfies(const STLFormula&, const Orbit<LabelledEnclosure>&, const RationalInterval&, const STLContinuousMonitorOptions&);
/** @brief Enclose standard continuous robustness at one physical time. */
FloatDPBounds robustness(const STLFormula&, const Orbit<LabelledEnclosure>&, const Rational&, const STLContinuousMonitorOptions&);
/** @brief Enclose standard continuous robustness uniformly over start times. */
FloatDPBounds robustness(const STLFormula&, const Orbit<LabelledEnclosure>&, const RationalInterval&, const STLContinuousMonitorOptions&);
/** @brief Enclose explicit standard continuous robustness at one physical time. */
FloatDPBounds robustness(const STLFormula&, const Orbit<LabelledEnclosure>&, const Rational&, const STLStandardSemantics&, const STLContinuousMonitorOptions&);
/** @brief Enclose explicit standard continuous robustness uniformly over start times. */
FloatDPBounds robustness(const STLFormula&, const Orbit<LabelledEnclosure>&, const RationalInterval&, const STLStandardSemantics&, const STLContinuousMonitorOptions&);
/** @brief Enclose conventional smooth robustness on the finite relative-delay grid. */
FloatDPBounds robustness(const STLFormula&, const Orbit<LabelledEnclosure>&, const Rational&, const STLSmoothSemantics&, const STLContinuousMonitorOptions&);
/** @brief Enclose conventional smooth grid robustness uniformly over start times. */
FloatDPBounds robustness(const STLFormula&, const Orbit<LabelledEnclosure>&, const RationalInterval&, const STLSmoothSemantics&, const STLContinuousMonitorOptions&);

} // namespace Ariadne

#endif // ARIADNE_REASONING_STL_ORBIT_HPP
