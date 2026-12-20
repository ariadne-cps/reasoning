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
 *  @details The horizon is the full relative integer horizon of the run;
 *  time is an absolute integer clock. Only full formula horizons are checked.
 *  Uses the existing validated STL monitor on each common feasible box,
 *  retaining the same parameter choices for all atoms and times. The
 *  supplied native source must represent actual admissible initial states
 *  and the dynamics must be defined on them. Never modifies the history.
 *  Exhaustion, infeasibility not proved, unsupported candidates and
 *  inconclusive formula bounds return nullopt, not proof of nonexistence.
 *  An invalid clock/query or structurally inconsistent history is rejected.
 */
std::optional<STLDiscreteWitness> find_discrete_stl_witness(
    const STLFormula&, const DiscreteEvolutionRun&, const Integer& horizon,
    const Integer& time, const STLDiscreteWitnessSearchOptions& = {});

/** @brief Universal STL satisfaction over the physical family represented by a native discrete run.
 *  @details The horizon is the full relative run horizon; time is an absolute
 *  integer clock. Requires the source and defined-dynamics contracts of
 *  discrete_horizon_evidence. UPPER can prove truth using complete path
 *  coverage; LOWER can prove falsity using a certified common witness.
 *  Unsupported or incomplete evidence, out-of-horizon queries and exhausted
 *  proof budgets yield indeterminacy. Structural or invalid-clock errors throw.
 */
ValidatedKleenean all(const STLFormula&, const DiscreteEvolutionRun&, const Integer& horizon,
                      const Integer& time, const STLSignalFamilyMonitorOptions& = {});
/** @brief Existential dual: LOWER can prove truth and UPPER can prove falsity. */
ValidatedKleenean exists(const STLFormula&, const DiscreteEvolutionRun&, const Integer& horizon,
                         const Integer& time, const STLSignalFamilyMonitorOptions& = {});
/** @brief Universal path quantifier for a native discrete run. */
inline ValidatedKleenean A(const STLFormula& f, const DiscreteEvolutionRun& run, const Integer& horizon,
                           const Integer& time, const STLSignalFamilyMonitorOptions& options = {}) {
    return all(f, run, horizon, time, options);
}
/** @brief Existential path quantifier for a native discrete run. */
inline ValidatedKleenean E(const STLFormula& f, const DiscreteEvolutionRun& run, const Integer& horizon,
                           const Integer& time, const STLSignalFamilyMonitorOptions& options = {}) {
    return exists(f, run, horizon, time, options);
}

/** @brief Universal path satisfaction on a native discrete hybrid Orbit.
 *  @details The horizon is a relative integer duration and time an absolute
 *  integer index. Symbolic formulas observe their named variables across
 *  modes, irrespective of additional local coordinates or ordering.
 *  Positional atoms retain the initial ordered space. A path missing a
 *  required observation cannot certify coverage or witnesses.
 *  Blocked paths and missing native genealogy conservatively prevent
 *  complete coverage. Discrete location and event predicates are not
 *  introduced by this real-valued observation adapter.
 */
ValidatedKleenean all(const STLFormula&, const Orbit<HybridEnclosure>&, const Integer& horizon,
                      const Integer& time, const STLSignalFamilyMonitorOptions& = {});
/** @brief Existential dual for native discrete hybrid paths. */
ValidatedKleenean exists(const STLFormula&, const Orbit<HybridEnclosure>&, const Integer& horizon,
                         const Integer& time, const STLSignalFamilyMonitorOptions& = {});
/** @brief Universal discrete hybrid path quantifier. */
inline ValidatedKleenean A(const STLFormula& f, const Orbit<HybridEnclosure>& orbit, const Integer& horizon,
                           const Integer& time, const STLSignalFamilyMonitorOptions& options = {}) {
    return all(f, orbit, horizon, time, options);
}
/** @brief Existential discrete hybrid path quantifier. */
inline ValidatedKleenean E(const STLFormula& f, const Orbit<HybridEnclosure>& orbit, const Integer& horizon,
                           const Integer& time, const STLSignalFamilyMonitorOptions& options = {}) {
    return exists(f, orbit, horizon, time, options);
}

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
    std::vector<Piece> _pieces;

    std::vector<LabelledEnclosure> sections(const RationalInterval&) const;
    STLContinuousOrbitSignal(const Orbit<LabelledEnclosure>&, const RealSpace&, bool exact_space,
                             const std::optional<RationalInterval>& certified_domain = std::nullopt);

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
/** @brief Universal satisfaction using native continuous UPPER path coverage.
 *  @details The horizon is a relative physical duration; time is an absolute
 *  rational clock. Uses the validated numerical coverage guarantees of
 *  Evolution and checks that the native history covers the formula horizon.
 *  UPPER coverage can establish universal truth; a certified complete
 *  LOWER path can establish existential truth (or refute universal truth).
 *  NONE, incomplete paths and exhausted proof budgets yield indeterminacy.
 *  UPPER coverage does not certify nonemptiness.
 */
ValidatedKleenean all(const STLFormula&, const ContinuousTimeEvolver<ValidatedTag>::EvolutionRun&,
                      const Rational& horizon, const Rational& time,
                      const STLSignalFamilyMonitorOptions& = {}, const STLContinuousMonitorOptions& = STLContinuousMonitorOptions());
/** @brief Existential dual of continuous UPPER coverage; no existence inferred from an outer set. */
ValidatedKleenean exists(const STLFormula&, const ContinuousTimeEvolver<ValidatedTag>::EvolutionRun&,
                         const Rational& horizon, const Rational& time,
                         const STLSignalFamilyMonitorOptions& = {}, const STLContinuousMonitorOptions& = STLContinuousMonitorOptions());
/** @brief Universal path quantifier for continuous native evidence. */
inline ValidatedKleenean A(const STLFormula& f, const ContinuousTimeEvolver<ValidatedTag>::EvolutionRun& run,
                           const Rational& horizon, const Rational& time,
                           const STLSignalFamilyMonitorOptions& family = {},
                           const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions()) {
    return all(f, run, horizon, time, family, continuous);
}
/** @brief Existential path quantifier for continuous native evidence. */
inline ValidatedKleenean E(const STLFormula& f, const ContinuousTimeEvolver<ValidatedTag>::EvolutionRun& run,
                           const Rational& horizon, const Rational& time,
                           const STLSignalFamilyMonitorOptions& family = {},
                           const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions()) {
    return exists(f, run, horizon, time, family, continuous);
}

/** @brief Universal satisfaction on a native continuous hybrid Orbit.
 *  @details The horizon is a relative physical duration and time an absolute
 *  rational clock. The producer's UPPER semantics and complete native
 *  paths provide the outer cover. Both sides of a jump are conservatively
 *  observed at its physical time; no interpolation across resets is used.
 *  Certified native LOWER paths provide existential witnesses, not outer
 *  coverage. Symbolic formulas observe only their named variables in
 *  each chart; positional atoms require the initial ordered space. NONE,
 *  incompatible or incomplete paths and exhausted budgets cannot prove
 *  a conclusion without other sufficient evidence.
 */
ValidatedKleenean all(const STLFormula&, const Orbit<HybridEnclosure>&,
                      const Rational& horizon, const Rational& time,
                      const STLSignalFamilyMonitorOptions& = {}, const STLContinuousMonitorOptions& = STLContinuousMonitorOptions());
/** @brief Existential satisfaction using native continuous hybrid path evidence. */
ValidatedKleenean exists(const STLFormula&, const Orbit<HybridEnclosure>&,
                         const Rational& horizon, const Rational& time,
                         const STLSignalFamilyMonitorOptions& = {}, const STLContinuousMonitorOptions& = STLContinuousMonitorOptions());
/** @brief Universal continuous hybrid path quantifier. */
inline ValidatedKleenean A(const STLFormula& f, const Orbit<HybridEnclosure>& orbit,
                           const Rational& horizon, const Rational& time,
                           const STLSignalFamilyMonitorOptions& family = {},
                           const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions()) {
    return all(f, orbit, horizon, time, family, continuous);
}
/** @brief Existential continuous hybrid path quantifier. */
inline ValidatedKleenean E(const STLFormula& f, const Orbit<HybridEnclosure>& orbit,
                           const Rational& horizon, const Rational& time,
                           const STLSignalFamilyMonitorOptions& family = {},
                           const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions()) {
    return exists(f, orbit, horizon, time, family, continuous);
}

/** @name Paired UPPER/LOWER evidence for the same physical family
 *  @details The first result must have UPPER semantics and cover the
 *  intended family; the second must have LOWER semantics and its witnesses
 *  must belong to that same family (same model, source and termination).
 *  Different numerical configurations and incomplete individual proofs are
 *  allowed. Matching clocks and labels are checked when available, but
 *  these checks cannot establish equivalence of independently evolved
 *  models or initial sets. The caller must pair results of the same target.
 *  Wrong roles or incompatible metadata throw std::invalid_argument.
 *  One STL family delegates outer coverage to UPPER and witness search to
 *  LOWER; the STL monitor owns the proof order and budgets. Pairing
 *  physically different families violates the provider precondition.
 */
///@{
/** @brief Universal satisfaction using both pieces of evidence. */
ValidatedKleenean all(const STLFormula& formula, const DiscreteEvolutionRun& upper, const DiscreteEvolutionRun& lower,
                      const Integer& horizon, const Integer& time,
                      const STLSignalFamilyMonitorOptions& family = {});
/** @brief Alias for paired universal satisfaction. */
inline ValidatedKleenean A(const STLFormula& formula, const DiscreteEvolutionRun& upper, const DiscreteEvolutionRun& lower,
                           const Integer& horizon, const Integer& time,
                           const STLSignalFamilyMonitorOptions& family = {}) {
    return all(formula, upper, lower, horizon, time, family);
}
/** @brief Existential satisfaction using both pieces of evidence. */
ValidatedKleenean exists(const STLFormula& formula, const DiscreteEvolutionRun& upper, const DiscreteEvolutionRun& lower,
                         const Integer& horizon, const Integer& time,
                         const STLSignalFamilyMonitorOptions& family = {});
/** @brief Alias for paired existential satisfaction. */
inline ValidatedKleenean E(const STLFormula& formula, const DiscreteEvolutionRun& upper, const DiscreteEvolutionRun& lower,
                           const Integer& horizon, const Integer& time,
                           const STLSignalFamilyMonitorOptions& family = {}) {
    return exists(formula, upper, lower, horizon, time, family);
}
/** @brief Universal satisfaction using both pieces of evidence. */
ValidatedKleenean all(const STLFormula& formula, const ContinuousTimeEvolver<ValidatedTag>::EvolutionRun& upper, const ContinuousTimeEvolver<ValidatedTag>::EvolutionRun& lower,
                      const Rational& horizon, const Rational& time,
                      const STLSignalFamilyMonitorOptions& family = {}, const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions());
/** @brief Alias for paired universal satisfaction. */
inline ValidatedKleenean A(const STLFormula& formula, const ContinuousTimeEvolver<ValidatedTag>::EvolutionRun& upper, const ContinuousTimeEvolver<ValidatedTag>::EvolutionRun& lower,
                           const Rational& horizon, const Rational& time,
                           const STLSignalFamilyMonitorOptions& family = {}, const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions()) {
    return all(formula, upper, lower, horizon, time, family, continuous);
}
/** @brief Existential satisfaction using both pieces of evidence. */
ValidatedKleenean exists(const STLFormula& formula, const ContinuousTimeEvolver<ValidatedTag>::EvolutionRun& upper, const ContinuousTimeEvolver<ValidatedTag>::EvolutionRun& lower,
                         const Rational& horizon, const Rational& time,
                         const STLSignalFamilyMonitorOptions& family = {}, const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions());
/** @brief Alias for paired existential satisfaction. */
inline ValidatedKleenean E(const STLFormula& formula, const ContinuousTimeEvolver<ValidatedTag>::EvolutionRun& upper, const ContinuousTimeEvolver<ValidatedTag>::EvolutionRun& lower,
                           const Rational& horizon, const Rational& time,
                           const STLSignalFamilyMonitorOptions& family = {}, const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions()) {
    return exists(formula, upper, lower, horizon, time, family, continuous);
}
/** @brief Universal satisfaction using both pieces of evidence. */
ValidatedKleenean all(const STLFormula& formula, const Orbit<HybridEnclosure>& upper, const Orbit<HybridEnclosure>& lower,
                      const Integer& horizon, const Integer& time,
                      const STLSignalFamilyMonitorOptions& family = {});
/** @brief Alias for paired universal satisfaction. */
inline ValidatedKleenean A(const STLFormula& formula, const Orbit<HybridEnclosure>& upper, const Orbit<HybridEnclosure>& lower,
                           const Integer& horizon, const Integer& time,
                           const STLSignalFamilyMonitorOptions& family = {}) {
    return all(formula, upper, lower, horizon, time, family);
}
/** @brief Existential satisfaction using both pieces of evidence. */
ValidatedKleenean exists(const STLFormula& formula, const Orbit<HybridEnclosure>& upper, const Orbit<HybridEnclosure>& lower,
                         const Integer& horizon, const Integer& time,
                         const STLSignalFamilyMonitorOptions& family = {});
/** @brief Alias for paired existential satisfaction. */
inline ValidatedKleenean E(const STLFormula& formula, const Orbit<HybridEnclosure>& upper, const Orbit<HybridEnclosure>& lower,
                           const Integer& horizon, const Integer& time,
                           const STLSignalFamilyMonitorOptions& family = {}) {
    return exists(formula, upper, lower, horizon, time, family);
}
/** @brief Universal satisfaction using both pieces of evidence. */
ValidatedKleenean all(const STLFormula& formula, const Orbit<HybridEnclosure>& upper, const Orbit<HybridEnclosure>& lower,
                      const Rational& horizon, const Rational& time,
                      const STLSignalFamilyMonitorOptions& family = {}, const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions());
/** @brief Alias for paired universal satisfaction. */
inline ValidatedKleenean A(const STLFormula& formula, const Orbit<HybridEnclosure>& upper, const Orbit<HybridEnclosure>& lower,
                           const Rational& horizon, const Rational& time,
                           const STLSignalFamilyMonitorOptions& family = {}, const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions()) {
    return all(formula, upper, lower, horizon, time, family, continuous);
}
/** @brief Existential satisfaction using both pieces of evidence. */
ValidatedKleenean exists(const STLFormula& formula, const Orbit<HybridEnclosure>& upper, const Orbit<HybridEnclosure>& lower,
                         const Rational& horizon, const Rational& time,
                         const STLSignalFamilyMonitorOptions& family = {}, const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions());
/** @brief Alias for paired existential satisfaction. */
inline ValidatedKleenean E(const STLFormula& formula, const Orbit<HybridEnclosure>& upper, const Orbit<HybridEnclosure>& lower,
                           const Rational& horizon, const Rational& time,
                           const STLSignalFamilyMonitorOptions& family = {}, const STLContinuousMonitorOptions& continuous = STLContinuousMonitorOptions()) {
    return exists(formula, upper, lower, horizon, time, family, continuous);
}
///@}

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
