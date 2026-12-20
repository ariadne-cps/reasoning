/***************************************************************************
 *            stl_orbit_native.hpp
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

/** @file stl_orbit_native.hpp
 *  @brief Explicit-clock native STL diagnostics, not the application API.
 */
#ifndef ARIADNE_REASONING_STL_ORBIT_NATIVE_HPP
#define ARIADNE_REASONING_STL_ORBIT_NATIVE_HPP

#include "reasoning/stl_orbit.hpp"

namespace Ariadne {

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

} // namespace Ariadne

#endif // ARIADNE_REASONING_STL_ORBIT_NATIVE_HPP
