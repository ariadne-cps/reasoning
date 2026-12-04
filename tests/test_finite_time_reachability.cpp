/***************************************************************************
 *            test_finite_time_reachability.cpp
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

/** @file tests/test_finite_time_reachability.cpp
 *  @brief Test finite time reachability semantics and regressions.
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
#include "reasoning/paving_drawing.hpp"
#include "reasoning/reachability_analyser.hpp"
#include "set/function_set.hpp"

#include "ariadne-testing.hpp"
#include "expression-set/expression_set.hpp"

using namespace std;
using namespace Ariadne;

Colour reach_set_colour(0.25, 0.25, 0.50);
Colour intermediate_set_colour(0.50, 0.50, 0.75);
Colour final_set_colour(0.75, 0.75, 1.00);
Colour evolve_set_colour(0.75, 0.75, 1.00);
Colour initial_set_colour(0.75, 0.75, 1.00);
Colour guard_set_colour(0.75, 0.75, 0.75);
Colour bounding_box_colour(0.75, 0.75, 0.875);
Colour safe_set_colour(0.50, 1.00, 0.50);

// Expose the protected helper so its behaviour can be verified directly.
struct ExposedVectorFieldAnalyser : public ReachabilityAnalyser<ContinuousDynamics> {
    using ReachabilityAnalyser<ContinuousDynamics>::ReachabilityAnalyser;
    using ReachabilityAnalyser<ContinuousDynamics>::_upper_reach;
};

class TestFiniteTimeReachability : public Ariadne::Testing::ContextFixture {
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
    Grid grid;
    RealVariable x;
    RealVariable y;
    ExactBoxType graphics_box;
    BoundingDomainType bounding;
    SymbolicSetType symbolic_initial_set;
    SetType initial_set;
    SymbolicSetType symbolic_safe_set;
    SetType safe_set;
    TimeType reach_time;

  public:
    static SystemType build_system() {
        std::cout << std::setprecision(20);
        std::cerr << std::setprecision(20);
        std::clog << std::setprecision(20);
        RealVariable x("x");
        RealVariable y("y");
        Real a(-0.5_x);
        Real b(1.0_x);
        SystemType sys({dot(x) = -a * x - b * y, dot(y) = b * x + 2 * a * y});
        cout << "Done building system\n";
        return sys;
    }

    static AnalyserType build_analyser(const SystemType& system) {
        GradedTaylorSeriesIntegrator integrator(StepMaximumError(1e-2_pr));

        EvolverType evolver(system, integrator);

        AnalyserType analyser(evolver);
        analyser.configuration().set_maximum_grid_fineness(3);
        cout << "Done building analyser\n";
        return analyser;
    }

    TestFiniteTimeReachability(Ariadne::Testing::Context& context)
        : ContextFixture(context),
          system(build_system()),
          analyser(build_analyser(system)),
          grid(2),
          x("x"),
          y("y"),
          graphics_box({
              {-3, 3},
              {-3, 3}
    }),
          bounding({{-4, 4}, {-4, 4}}),
          symbolic_initial_set({1.98_dec <= x <= 1.99_dec, 0.01_dec <= y <= 0.02_dec}),
          initial_set(symbolic_initial_set.euclidean_set(system.state_space())),
          symbolic_safe_set({-2_dec <= x <= 3_dec, -2_dec <= y <= 3_dec}, {sqr(x) + sqr(y) <= sqr((Real)3)}),
          safe_set(symbolic_safe_set.euclidean_set(system.state_space())),
          reach_time(3.0_x) {
        cout << "Done creating initial and safe sets\n"
             << endl;

        cout << "system=" << system << endl;
        cout << "initial_set=" << initial_set << endl;
        cout << "safe_set=" << safe_set << endl;
    }

    Void test_lower_reach_lower_evolve() {
        cout << "Computing timed reachable set" << endl;
        auto lower_reach = analyser.lower_reach(initial_set, reach_time);
        ARIADNE_TESTING_PROVE(lower_reach.value().size() > 0);

        cout << "Computing timed evolve set" << endl;
        auto lower_evolve = analyser.lower_evolve(initial_set, reach_time);
        ARIADNE_TESTING_PROVE(lower_evolve.value().size() > 0);

        cout << "Reached " << lower_reach.value().size() << " cells " << endl;
        cout << "Evolved to " << lower_evolve.value().size() << " cells " << endl
             << endl;

        PavingDrawing::plot("test_reachability_analyser-lower_reach_lower_evolve.png", Projection2d(2, 0, 1), graphics_box,
                            reach_set_colour, lower_reach.value(), evolve_set_colour, lower_evolve.value());
    }

    Void test_lower_reach_evolve() {
        cout << "Computing timed reach-evolve set" << endl;
        Pair<StorageType, StorageType> reach_evolve_set = analyser.lower_reach_evolve(initial_set, reach_time);
        StorageType& lower_reach = reach_evolve_set.first;
        StorageType& lower_evolve = reach_evolve_set.second;
        cout << "Reached " << lower_reach.value().size() << " cells " << endl;
        cout << "Evolved to " << lower_evolve.value().size() << " cells " << endl
             << endl;

        ARIADNE_TESTING_PROVE(lower_reach.value().size() > 0);
        ARIADNE_TESTING_PROVE(lower_evolve.value().size() > 0);

        PavingDrawing::plot("test_reachability_analyser-map_lower_reach_evolve.png", Projection2d(2, 0, 1), graphics_box,
                            reach_set_colour, lower_reach.value(), evolve_set_colour, lower_evolve.value());
    }

    Void test_upper_reach_upper_evolve() {
        cout << "Computing timed reachable set" << endl;
        StorageType upper_reach_set = analyser.upper_reach(initial_set, reach_time);
        ARIADNE_TESTING_PROVE(upper_reach_set.value().size() > 0);

        cout << "Computing timed evolve set" << endl;
        StorageType upper_evolve_set = analyser.upper_evolve(initial_set, reach_time);
        ARIADNE_TESTING_PROVE(upper_evolve_set.value().size() > 0);

        cout << "Reached " << upper_reach_set.value().size() << " cells " << endl;
        cout << "Evolved to " << upper_evolve_set.value().size() << " cells " << endl
             << endl;

        PavingDrawing::plot("test_reachability_analyser-map_upper_reach_upper_evolve.png", Projection2d(2, 0, 1), graphics_box,
                            reach_set_colour, upper_reach_set.value(), evolve_set_colour, upper_evolve_set.value());
    }

    Void test_upper_reach_evolve() {
        cout << "Computing timed reach-evolve set" << endl;
        Pair<StorageType, StorageType> reach_evolve_set = analyser.upper_reach_evolve(initial_set, reach_time);

        ARIADNE_TESTING_PROVE(reach_evolve_set.first.value().size() > 0);
        ARIADNE_TESTING_PROVE(reach_evolve_set.second.value().size() > 0);

        cout << "Reached " << reach_evolve_set.first.value().size() << " cells " << endl;
        cout << "Evolved to " << reach_evolve_set.second.value().size() << " cells " << endl
             << endl;

        PavingDrawing::plot("test_reachability_analyser-map_upper_reach_evolve.png", Projection2d(2, 0, 1), graphics_box,
                            reach_set_colour, reach_evolve_set.first.value(), final_set_colour, reach_evolve_set.second.value());
    }

    Void test_analyser_accessors() {
        const AnalyserType& const_analyser = analyser;
        // Print the configuration with no bounding domain set.
        ARIADNE_TESTING_NOTE(const_analyser.configuration());
        ARIADNE_TESTING_EXPECT_EQUAL(const_analyser.configuration().maximum_grid_fineness(), 3u);
        ARIADNE_TESTING_NOTE(analyser.evolver().system().state_space());
        ARIADNE_TESTING_PROVE(analyser.system().state_space() == system.state_space());

        std::unique_ptr<AnalyserType> copy(analyser.clone());
        ARIADNE_TESTING_PROVE(copy.get() != nullptr);
        ARIADNE_TESTING_PROVE(copy->system().state_space() == system.state_space());

        EvolverType evolver(system, GradedTaylorSeriesIntegrator(StepMaximumError(1e-2_pr)));
        ExposedVectorFieldAnalyser exposed(evolver);
        exposed.configuration().set_maximum_grid_fineness(2);
        auto reach = exposed.upper_reach(initial_set, 1.0_x);
        ARIADNE_TESTING_PROVE(reach.value().size() > 0u);
        auto upper = exposed._upper_reach(reach, 1.0_x, 3u, evolver);
        ARIADNE_TESTING_PROVE(upper.value().size() > 0u);

        // A time that is not a multiple of lock_to_grid_time exercises the
        // remainder-time step of upper_reach_evolve.
        auto reach_evolve = exposed.upper_reach_evolve(initial_set, 2.25_x);
        ARIADNE_TESTING_PROVE(reach_evolve.first.value().size() > 0u);
        ARIADNE_TESTING_PROVE(reach_evolve.second.value().size() > 0u);
    }
};

int main(int argc, char** argv) {
    ARIADNE_TESTING_SUITE("test_finite_time_reachability");
    ARIADNE_TESTING_ADD_TEST(TestFiniteTimeReachability, test_lower_reach_lower_evolve);
    ARIADNE_TESTING_ADD_TEST(TestFiniteTimeReachability, test_lower_reach_evolve);
    ARIADNE_TESTING_ADD_TEST(TestFiniteTimeReachability, test_upper_reach_upper_evolve);
    ARIADNE_TESTING_ADD_TEST(TestFiniteTimeReachability, test_upper_reach_evolve);
    ARIADNE_TESTING_ADD_TEST(TestFiniteTimeReachability, test_analyser_accessors);
    return Ariadne::Testing::run_logging_suite(ariadne_test_suite, argc, argv);
}
