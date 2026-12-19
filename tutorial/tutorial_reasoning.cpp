/***************************************************************************
 *            tutorial_reasoning.cpp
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

/** @file tutorial/tutorial_reasoning.cpp
 *  @brief Demonstrate reachability and safety analysis with Ariadne Reasoning.
 */

#include <iostream>

#include "ariadne-reasoning.hpp"

using namespace Ariadne;

int main() {
    RealVariable x("x");
    // Contract toward the centre of a grid cell so that the chain reach
    // stabilises quickly instead of continually adding neighbouring cells.
    OrdinaryDifferentialAlgebraicEquation field(List<DottedRealAssignment>{dot(x) = 0.375_dec - x});
    GradedTaylorSeriesIntegrator integrator(StepMaximumError(1e-2_pr));
    ContinuousTimeEvolver<ValidatedTag> evolver(field, integrator);

    ContinuousReachabilityAnalyser analyser(evolver);
    analyser.configuration().set_maximum_grid_fineness(2);

    RealExpressionBoundedConstraintSet initial_constraints({0.3125_dec <= x <= 0.34375_dec});
    RealExpressionBoundedConstraintSet safe_constraints({-2_dec <= x <= 2_dec});
    auto initial = initial_constraints.euclidean_set(field.state_space());
    auto safe = safe_constraints.euclidean_set(field.state_space());

    // Unlike finite-time upper_reach, verify_safety attempts to prove
    // that every reachable state remains in the safe set for all time.
    auto certificate = analyser.verify_safety(initial, safe);
    if (not definitely(certificate.is_safe)) {
        std::cerr << "Safety could not be verified.\n";
        return 1;
    }

    // The owning generic snapshot exposes the same chain-reachable cells
    // without the legacy labelled-paving subclass.
    const auto chain_value = certificate.chain_reach_set;
    std::cout << "Safety verified for all time.\n"
              << "Chain-reachable grid cells: " << chain_value.value().size() << '\n';
    // A bounded safety property on a continuous orbit uses physical time
    // automatically, without passing a domain selector.
    OrdinaryDifferentialAlgebraicEquation flow({dot(x) = 1});
    TaylorPicardIntegrator picard(StepMaximumError(1e-6_pr));
    ContinuousTimeEvolver<ValidatedTag> flow_evolver(flow, picard);
    flow_evolver.configuration().set_maximum_step_size(0.25);
    const auto seed = flow_evolver.enclosure(ExactBoxType({
        {0, 0.125_x}
    }));
    const auto orbit = flow_evolver.orbit(seed, Real(0.5_x), Semantics::UPPER);
    const auto property = G(predicate(RealExpression(x) > -1), {0, Rational(1, 2)});
    std::cout << "Bounded STL satisfaction: " << satisfies(property, orbit, Rational(0)) << '\n'
              << "Standard robustness: " << robustness(property, orbit, Rational(0)) << '\n';
    return 0;
}
