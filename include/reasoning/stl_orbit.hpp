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
#include <optional>
#include <vector>

#include "evolution/continuous_time_validated_evolver.hpp"
#include "evolution/discrete_trajectory_evidence.hpp"
#include "evolution/hybrid_orbit.hpp"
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
/** @brief Evaluate a selected trajectory using the declared time domain; unannotated trajectories use recorded samples. */
Bool satisfies(const STLFormula&, STLApproximateOrbit&, const Rational&, SizeType trajectory,
               const STLContinuousMonitorOptions& = STLContinuousMonitorOptions());
/** @brief Evaluate standard robustness on one labelled trajectory. */
FloatDPApproximation robustness(const STLFormula&, const Orbit<LabelledPoint<FloatDPApproximation>>&, const Rational&,
                                const STLStandardSemantics& = STLStandardSemantics());
/** @brief Evaluate smooth robustness on one labelled trajectory. */
FloatDPApproximation robustness(const STLFormula&, const Orbit<LabelledPoint<FloatDPApproximation>>&, const Rational&,
                                const STLSmoothSemantics&);
/** @brief Evaluate standard robustness on a selected trajectory. */
FloatDPApproximation robustness(const STLFormula&, STLApproximateOrbit&, const Rational&, SizeType trajectory,
                                const STLStandardSemantics& = STLStandardSemantics(),
                                const STLContinuousMonitorOptions& = STLContinuousMonitorOptions());
/** @brief Evaluate smooth robustness on a selected trajectory. */
FloatDPApproximation robustness(const STLFormula&, STLApproximateOrbit&, const Rational&, SizeType trajectory,
                                const STLSmoothSemantics&, const STLContinuousMonitorOptions& = STLContinuousMonitorOptions());
/** @brief Evaluate standard robustness with explicit numerical options. */
FloatDPApproximation robustness(const STLFormula&, STLApproximateOrbit&, const Rational&, SizeType trajectory,
                                const STLContinuousMonitorOptions&);

/** @brief Snapshot of a finite discrete orbit, grouping all enclosure pieces by absolute integer clock.
 *
 * The observed space comprises state and auxiliary variables. Each scalar
 * observation is evaluated on the original enclosure maps before taking
 * the hull across pieces. Complete coverage of the intended trajectories
 * is a caller precondition (in particular, use a complete UPPER orbit to
 * verify all trajectories of an initial set). The generating semantics is
 * metadata, not a certificate of coverage. Non-integral clocks and incomplete time domains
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
/** @brief Conservative evidence for universal satisfaction over the target family.
 *  @details UPPER requires coverage of a nonempty family over the observed domain.
 *  Missing temporal observations are indeterminate; decisive prefix evidence is retained.
 *  LOWER can refute a state formula or a bounded Always of a state formula using a
 *  certified terminal witness when the requested horizon is covered; otherwise it is inconclusive. NONE is inconclusive.
 *  Explicit signal adapters instead evaluate only the aggregate enclosure signal.
 *  Invalid domains and queries are still rejected. No general trajectory quantifiers are introduced.
 */
ValidatedKleenean satisfies(const STLFormula&, const Orbit<LabelledEnclosure>&, const Rational&);
/** @brief Enclose per-trajectory standard robustness for UPPER coverage of the observed domain; LOWER/NONE return the entire interval. */
FloatDPBounds robustness(const STLFormula&, const Orbit<LabelledEnclosure>&, const Rational&,
                         const STLStandardSemantics& = STLStandardSemantics());
/** @brief Enclose per-trajectory smooth robustness for complete UPPER coverage; otherwise return the entire interval. */
FloatDPBounds robustness(const STLFormula&, const Orbit<LabelledEnclosure>&, const Rational&,
                         const STLSmoothSemantics&);

/** @brief Work bounds for monitor-side search of a common discrete parameter box.
 *  @details The box budget is shared across all admitted LOWER candidates.
 *  Depth zero permits checking the unrefined terminal domains.
 *  Defaults inherit STL's unrestricted witness-search budgets.
 */
struct STLDiscreteWitnessSearchOptions {
    SizeType maximum_depth = STLSignalFamilyMonitorOptions{}.maximum_refinement_depth;
    SizeType maximum_boxes = STLSignalFamilyMonitorOptions{}.maximum_witness_candidates;
};

/** @brief A feasible common parameter box certifying a formula on one LOWER trajectory family.
 *  @details The candidate identities refer to the supplied native run.
 *  Existence is conditional on its physical initial-source and defined-dynamics
 *  contract. Every choice in the returned nonempty box satisfies the formula.
 */
struct STLDiscreteWitness {
    DiscreteWitnessCandidate candidate;
    ExactBoxType terminal_parameters;
};

/** @brief Search for a common LOWER parameter box certifying a discrete STL formula.
 *  @details The orbit must retain native ordinary discrete LOWER evidence.
 *  The formula is evaluated at the evolution origin; the termination
 *  is obtained from the native run. Only full formula horizons are checked.
 *  Uses the existing validated STL monitor on each common feasible box,
 *  retaining the same parameter choices for all atoms and times. The
 *  supplied native source must represent actual admissible initial states
 *  and the dynamics must be defined on them. Never modifies the history.
 *  Exhaustion, infeasibility not proved, unsupported candidates and
 *  inconclusive formula bounds return nullopt, not proof of nonexistence.
 *  An invalid clock/query or structurally inconsistent history is rejected.
 */
std::optional<STLDiscreteWitness> find_discrete_stl_witness(
    const STLFormula&, const Orbit<LabelledEnclosure>&, const STLDiscreteWitnessSearchOptions& = {});

/** @brief A finite continuous-time enclosure oracle backed by a snapshot of a complete ordinary orbit.
 *
 * The initial and final clocks may be nonsingleton. Without a certified
 * native duration the domain is the common interval between all possible
 * starts and final times. The outer clock ranges must have no gaps. This is a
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
    RationalInterval _observation_domain;
    std::optional<RationalInterval> _relative_origin;
    std::vector<Piece> _pieces;

    RationalInterval absolute_time_window(const RationalInterval&) const;
    std::vector<LabelledEnclosure> sections(const RationalInterval&) const;
    STLContinuousOrbitSignal(const Orbit<LabelledEnclosure>&, const RealSpace&, bool exact_space,
                             const std::optional<RationalInterval>& certified_domain = std::nullopt,
                             const std::optional<RationalInterval>& relative_origin = std::nullopt);

  public:
    /** @brief Snapshot the initial, reach and final enclosures with their absolute clocks. */
    explicit STLContinuousOrbitSignal(const Orbit<LabelledEnclosure>&);
    /** @brief Observe a path on a common physical domain certified by native evolution.
     *  @details The caller must establish that every represented trajectory is
     *  defined throughout this interval; numerical clock ranges alone do not.
     */
    STLContinuousOrbitSignal(const Orbit<LabelledEnclosure>&, const RationalInterval& certified_domain);
    /** @brief Observe selected named variables across heterogeneous charts.
     *  @details Each chart must contain all requested variables. Evaluate
     *  scalar observations in local coordinates, retaining numerical constraints.
     */
    STLContinuousOrbitSignal(const Orbit<LabelledEnclosure>&, const RealSpace& observed);
    /** @brief Observe elapsed time since the admitted source, using a certified duration.
     *  @details The provider must certify continuation for this duration from
     *  every represented start. The origin interval must enclose those starts.
     */
    STLContinuousOrbitSignal(const Orbit<LabelledEnclosure>&, const RealSpace& observed,
                             const RationalInterval& origin, const Rational& duration);
    /** @brief Ordered observed state and auxiliary variables. */
    const RealSpace& space() const override { return _space; }
    /** @brief Common closed physical-time domain used for STL monitoring. */
    RationalInterval domain() const override { return _domain; }
    /** @brief Outer hull of the retained numerical clock ranges.
     *  @details Not a certificate of physical existence or temporal coverage.
     */
    RationalInterval observation_domain() const { return _observation_domain; }
    /** @brief Enclose states and auxiliary values at one physical time. */
    ValueType evaluate(const Rational&) const override;
    /** @brief Enclose states and auxiliary values over a closed physical-time interval. */
    ValueType range(const RationalInterval&) const override;
    /** @brief Enclose a scalar observation at one physical time. */
    FloatDPBounds evaluate_range(const EffectiveScalarMultivariateFunction&, const Rational&) const override;
    /** @brief Enclose a scalar observation over a closed physical-time interval.
     *  @details Missing nonempty scalar sections yield unbounded evidence.
     */
    FloatDPBounds evaluate_range(const EffectiveScalarMultivariateFunction&, const RationalInterval&) const override;
};

/** @brief Adapt a complete validated ordinary continuous orbit. */
STLContinuousOrbitSignal make_continuous_stl_signal(const Orbit<LabelledEnclosure>&);
/** @brief Quantify a formula at the origin of the native evolution.
 *  @details The producer's termination and path evidence are read from the
 *  history. Continuous signals use elapsed time since each admitted source,
 *  not an arbitrarily selected absolute clock. Missing or insufficient
 *  evidence yields indeterminacy. Paired orbits must describe the same
 *  physical family, with UPPER first and LOWER second.
 */
ValidatedKleenean all(const STLFormula&, const Orbit<LabelledEnclosure>&,
                      const STLSignalFamilyMonitorOptions& = {}, const STLContinuousMonitorOptions& = STLContinuousMonitorOptions());
ValidatedKleenean exists(const STLFormula&, const Orbit<LabelledEnclosure>&,
                         const STLSignalFamilyMonitorOptions& = {}, const STLContinuousMonitorOptions& = STLContinuousMonitorOptions());
ValidatedKleenean all(const STLFormula&, const Orbit<LabelledEnclosure>& upper, const Orbit<LabelledEnclosure>& lower,
                      const STLSignalFamilyMonitorOptions& = {}, const STLContinuousMonitorOptions& = STLContinuousMonitorOptions());
ValidatedKleenean exists(const STLFormula&, const Orbit<LabelledEnclosure>& upper, const Orbit<LabelledEnclosure>& lower,
                         const STLSignalFamilyMonitorOptions& = {}, const STLContinuousMonitorOptions& = STLContinuousMonitorOptions());
/** @brief Universal quantifier at the evolution origin. */
inline ValidatedKleenean A(const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit,
                           const STLSignalFamilyMonitorOptions& family = {},
                           const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions()) {
    return all(formula, orbit, family, continuous);
}
/** @brief Existential quantifier at the evolution origin. */
inline ValidatedKleenean E(const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit,
                           const STLSignalFamilyMonitorOptions& family = {},
                           const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions()) {
    return exists(formula, orbit, family, continuous);
}
/** @brief Universal quantifier combining the two evidence channels. */
inline ValidatedKleenean A(const STLFormula& formula, const Orbit<LabelledEnclosure>& upper, const Orbit<LabelledEnclosure>& lower,
                           const STLSignalFamilyMonitorOptions& family = {},
                           const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions()) {
    return all(formula, upper, lower, family, continuous);
}
/** @brief Existential quantifier combining the two evidence channels. */
inline ValidatedKleenean E(const STLFormula& formula, const Orbit<LabelledEnclosure>& upper, const Orbit<LabelledEnclosure>& lower,
                           const STLSignalFamilyMonitorOptions& family = {},
                           const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions()) {
    return exists(formula, upper, lower, family, continuous);
}

ValidatedKleenean all(const STLFormula&, const Orbit<HybridEnclosure>&,
                      const STLSignalFamilyMonitorOptions& = {}, const STLContinuousMonitorOptions& = STLContinuousMonitorOptions());
ValidatedKleenean exists(const STLFormula&, const Orbit<HybridEnclosure>&,
                         const STLSignalFamilyMonitorOptions& = {}, const STLContinuousMonitorOptions& = STLContinuousMonitorOptions());
ValidatedKleenean all(const STLFormula&, const Orbit<HybridEnclosure>& upper, const Orbit<HybridEnclosure>& lower,
                      const STLSignalFamilyMonitorOptions& = {}, const STLContinuousMonitorOptions& = STLContinuousMonitorOptions());
ValidatedKleenean exists(const STLFormula&, const Orbit<HybridEnclosure>& upper, const Orbit<HybridEnclosure>& lower,
                         const STLSignalFamilyMonitorOptions& = {}, const STLContinuousMonitorOptions& = STLContinuousMonitorOptions());
/** @brief Universal quantifier at the evolution origin. */
inline ValidatedKleenean A(const STLFormula& formula, const Orbit<HybridEnclosure>& orbit,
                           const STLSignalFamilyMonitorOptions& family = {},
                           const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions()) {
    return all(formula, orbit, family, continuous);
}
/** @brief Existential quantifier at the evolution origin. */
inline ValidatedKleenean E(const STLFormula& formula, const Orbit<HybridEnclosure>& orbit,
                           const STLSignalFamilyMonitorOptions& family = {},
                           const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions()) {
    return exists(formula, orbit, family, continuous);
}
/** @brief Universal quantifier combining the two evidence channels. */
inline ValidatedKleenean A(const STLFormula& formula, const Orbit<HybridEnclosure>& upper, const Orbit<HybridEnclosure>& lower,
                           const STLSignalFamilyMonitorOptions& family = {},
                           const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions()) {
    return all(formula, upper, lower, family, continuous);
}
/** @brief Existential quantifier combining the two evidence channels. */
inline ValidatedKleenean E(const STLFormula& formula, const Orbit<HybridEnclosure>& upper, const Orbit<HybridEnclosure>& lower,
                           const STLSignalFamilyMonitorOptions& family = {},
                           const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions()) {
    return exists(formula, upper, lower, family, continuous);
}

/** @brief Monitor at an instant using the declared time domain; options affect continuous monitoring only. */
ValidatedKleenean satisfies(const STLFormula&, const Orbit<LabelledEnclosure>&, const Rational&, const STLContinuousMonitorOptions&);
/** @brief Enclose continuous satisfaction uniformly over a start-time interval. */
ValidatedKleenean satisfies(const STLFormula&, const Orbit<LabelledEnclosure>&, const RationalInterval&, const STLContinuousMonitorOptions& = STLContinuousMonitorOptions());
/** @brief Enclose standard continuous robustness at one physical time. */
FloatDPBounds robustness(const STLFormula&, const Orbit<LabelledEnclosure>&, const Rational&, const STLContinuousMonitorOptions&);
/** @brief Enclose standard continuous robustness uniformly over start times. */
FloatDPBounds robustness(const STLFormula&, const Orbit<LabelledEnclosure>&, const RationalInterval&, const STLContinuousMonitorOptions& = STLContinuousMonitorOptions());
/** @brief Enclose explicit standard continuous robustness at one physical time. */
FloatDPBounds robustness(const STLFormula&, const Orbit<LabelledEnclosure>&, const Rational&, const STLStandardSemantics&, const STLContinuousMonitorOptions&);
/** @brief Enclose explicit standard continuous robustness uniformly over start times. */
FloatDPBounds robustness(const STLFormula&, const Orbit<LabelledEnclosure>&, const RationalInterval&, const STLStandardSemantics&, const STLContinuousMonitorOptions& = STLContinuousMonitorOptions());
/** @brief Enclose conventional smooth robustness on the finite relative-delay grid. */
FloatDPBounds robustness(const STLFormula&, const Orbit<LabelledEnclosure>&, const Rational&, const STLSmoothSemantics&, const STLContinuousMonitorOptions&);
/** @brief Enclose conventional smooth grid robustness uniformly over start times. */
FloatDPBounds robustness(const STLFormula&, const Orbit<LabelledEnclosure>&, const RationalInterval&, const STLSmoothSemantics&, const STLContinuousMonitorOptions& = STLContinuousMonitorOptions());

} // namespace Ariadne

#endif // ARIADNE_REASONING_STL_ORBIT_HPP
