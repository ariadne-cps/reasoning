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

} // namespace Ariadne

#endif // ARIADNE_REASONING_STL_ORBIT_HPP
