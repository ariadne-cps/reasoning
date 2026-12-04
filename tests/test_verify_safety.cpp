/***************************************************************************
 *            test_verify_safety.cpp
 *
 *  Copyright  2006-20  Pieter Collins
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
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with Ariadne Reasoning.  If not, see <https://www.gnu.org/licenses/>.
 */

/** @file tests/test_verify_safety.cpp
 *  @brief Test verify safety semantics and regressions.
 */

#include <fstream>
#include <iostream>
#include <string>

#include "algebra/algebra.hpp"
#include "drawing/labelled_figure.hpp"
#include "evolution/continuous_time_validated_evolver.hpp"
#include "evolution/enclosure.hpp"
#include "evolution/orbit.hpp"
#include "function/formula.hpp"
#include "function/taylor_function.hpp"
#include "integration/integrator.hpp"
#include "logging/test_runner.hpp"
#include "paving/binary_tree_paving.hpp"
#include "reasoning/reachability_analyser.hpp"
#include "set/function_set.hpp"

#include "ariadne-testing.hpp"
#include "expression-set/expression_set.hpp"

using namespace std;
using namespace Ariadne;

class TestVerifySafety : public Ariadne::Testing::ContextFixture {
    typedef ContinuousTimeEvolver<ValidatedTag> EvolverType;
    typedef OrdinaryDifferentialAlgebraicEquation SystemType;
    typedef SystemType::TimeType TimeType;
    typedef SystemType::StateSpaceType StateSpaceType;
    typedef EvolverType::EnclosureType EnclosureType;
    typedef RealExpressionBoundedConstraintSet SymbolicSetType;
    typedef BoundedConstraintSet SetType;
    typedef ReachabilityAnalyser<ContinuousDynamics> AnalyserType;
    typedef AnalyserType::BoundingDomainType BoundingDomainType;
    typedef AnalyserType::StorageType StorageType;

    SystemType system;
    AnalyserType analyser;
    RealVariable x;
    SymbolicSetType symbolic_initial_set;
    SetType initial_set;
    SymbolicSetType symbolic_safe_set;
    SetType safe_set;

  public:
    static SystemType build_system() {
        std::cout << std::setprecision(20);
        std::cerr << std::setprecision(20);
        std::clog << std::setprecision(20);
        RealVariable x("x");
        // Contract toward the centre of a grid cell.  Its outer
        // approximation reaches a fixed point without accumulating
        // spurious neighbouring cells as a stationary flow can.
        SystemType sys(List<DottedRealAssignment>{dot(x) = 0.375_dec - x});
        cout << "Done building system\n";
        return sys;
    }

    static AnalyserType build_analyser(const SystemType& system) {
        GradedTaylorSeriesIntegrator integrator(StepMaximumError(1e-2_pr));

        EvolverType evolver(system, integrator);

        AnalyserType analyser(evolver);
        analyser.configuration().set_maximum_grid_fineness(2);
        cout << "Done building analyser\n";
        return analyser;
    }

    TestVerifySafety(Ariadne::Testing::Context& context)
        : ContextFixture(context),
          system(build_system()),
          analyser(build_analyser(system)),
          x("x"),
          symbolic_initial_set({0.3125_dec <= x <= 0.34375_dec}),
          initial_set(symbolic_initial_set.euclidean_set(system.state_space())),
          symbolic_safe_set({-2_dec <= x <= 2_dec}),
          safe_set(symbolic_safe_set.euclidean_set(system.state_space())) {
        cout << "Done creating initial and safe sets\n"
             << endl;

        cout << "system=" << system << endl;
        cout << "initial_set=" << initial_set << endl;
        cout << "safe_set=" << safe_set << endl;
    }

    Void test_verify_safety_no_bounding() {
        analyser.configuration().set_bounding_domain_ptr(nullptr);
        auto safety_certificate = analyser.verify_safety(initial_set, safe_set);
        ARIADNE_TESTING_NOTE(safety_certificate.is_safe);
        ARIADNE_TESTING_NOTE(safety_certificate.chain_reach_set.value().size());
        ARIADNE_TESTING_NOTE(safety_certificate.safe_set.value().size());
        ARIADNE_TESTING_PROVE(definitely(safety_certificate.is_safe));
        const auto chain_copy = safety_certificate.chain_reach_set;
        ARIADNE_TESTING_EXPECT_EQUAL(state_space(chain_copy), system.state_space());
        ARIADNE_TESTING_PROVE(subset(chain_copy, safety_certificate.chain_reach_set));
        ARIADNE_TESTING_PROVE(subset(safety_certificate.chain_reach_set, chain_copy));
    }

    Void test_verify_safety_crossing_bounding() {
        // Restriction must reject an initial set entirely outside the bounding domain.
        analyser.configuration().set_bounding_domain(BoundingDomainType(analyser.system().dimension(), {1, 2}));
        ARIADNE_TESTING_EXPECT_EXCEPTION(analyser.verify_safety(initial_set, safe_set));
    }

    Void test_verify_safety_crossing_safe() {
        analyser.configuration().set_bounding_domain_ptr(nullptr);
        // Initial cells are outside this safe set, so no proof is possible.
        SymbolicSetType smaller_symbolic_safe_set({1_dec <= x <= 2_dec});
        auto smaller_safe_set = smaller_symbolic_safe_set.euclidean_set(system.state_space());

        auto safety_certificate = analyser.verify_safety(initial_set, smaller_safe_set);
        ARIADNE_TESTING_PROVE(is_indeterminate(safety_certificate.is_safe));
    }
};

int main(int argc, char** argv) {
    ARIADNE_TESTING_SUITE("test_verify_safety");
    ARIADNE_TESTING_ADD_TEST(TestVerifySafety, test_verify_safety_no_bounding);
    ARIADNE_TESTING_ADD_TEST(TestVerifySafety, test_verify_safety_crossing_bounding);
    ARIADNE_TESTING_ADD_TEST(TestVerifySafety, test_verify_safety_crossing_safe);
    return Ariadne::Testing::run_logging_suite(ariadne_test_suite, argc, argv);
}
