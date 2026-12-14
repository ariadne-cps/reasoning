/***************************************************************************
 *            tests/test_stl_orbit.cpp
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

/** @file tests/test_stl_orbit.cpp
 *  @brief Regression tests for finite orbit monitoring.
 */

#include <stdexcept>

#include "ariadne-testing.hpp"
#include "evolution/discrete_time_evolver.hpp"
#include "logging/test_runner.hpp"
#include "reasoning/stl_orbit.hpp"

using namespace Ariadne;

class Fixture : public Ariadne::Testing::ContextFixture {
  public:
    explicit Fixture(Ariadne::Testing::Context& context) : ContextFixture(context) {}

    void test_sampled_orbit() {
        RealVariable x("x"), y("y");
        const RealSpace space({y, x});
        const auto point = [&space](int value) {
            return LabelledPoint<FloatDPApproximation>(space,
                FloatDPApproximationPoint(Vector<FloatDPApproximation>{FloatDPApproximation(7, dp), FloatDPApproximation(value, dp)}));
        };
        STLApproximateOrbit orbit(List<LabelledPoint<FloatDPApproximation>>{point(1), point(-1)});
        orbit.insert(FloatDP(0.5_x, dp), point(2), 0);
        orbit.insert(FloatDP(2, dp), point(4), 0);
        orbit.insert(FloatDP(2, dp), point(-2), 1);
        const auto signal = make_sampled_stl_signal(orbit, 0);
        ARIADNE_TESTING_PROVE(signal.size() == 3);
        ARIADNE_TESTING_PROVE(signal.time(1) == Rational(1, 2));
        ARIADNE_TESTING_PROVE(signal.time(2) == Rational(2));
        const auto safe = G(predicate(RealExpression(x) > 0), {0, 2});
        ARIADNE_TESTING_PROVE(satisfies(safe, orbit, 0, 0));
        ARIADNE_TESTING_PROVE(!satisfies(safe, orbit, 0, 1));
        ARIADNE_TESTING_PROVE(robustness(safe, orbit, 0, 0).raw() == 1);
        ARIADNE_TESTING_PROVE(robustness(safe, orbit, 0, 1).raw() == -2);
        const STLSmoothSemantics smooth(2);
        ARIADNE_TESTING_PROVE(robustness(safe, orbit, 0, 0, smooth).raw() == robustness(safe, signal, 0, smooth).raw());

        const auto at_missing_sample = F(predicate(RealExpression(x) >= 0), {1, 1});
        ARIADNE_TESTING_PROVE(!satisfies(at_missing_sample, orbit, 0, 0));
        const auto continuous = make_continuous_stl_signal(orbit, 0);
        ARIADNE_TESTING_PROVE(satisfies(at_missing_sample, continuous, 0));
        const auto halfway = continuous.evaluate(Rational(1, 4));
        ARIADNE_TESTING_PROVE(halfway[1].raw() == 1.5_x);
        ARIADNE_TESTING_PROVE(halfway[0].raw() == 7);
        const auto last = continuous.evaluate(Rational(2));
        ARIADNE_TESTING_PROVE(last[1].raw() == 4);

        Bool rejected = false;
        try {
            (void)make_sampled_stl_signal(orbit, 2);
        } catch (const std::out_of_range&) {
            rejected = true;
        }
        ARIADNE_TESTING_PROVE(rejected);
        rejected = false;
        try {
            (void)satisfies(G(predicate(RealExpression(x) > 0), {0, 3}), orbit, 0, 0);
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        ARIADNE_TESTING_PROVE(rejected);
    }

    void test_single_orbit() {
        RealVariable x("x");
        const RealSpace space({x});
        const FloatDPApproximationPoint p(Vector<FloatDPApproximation>{FloatDPApproximation(3, dp)});
        const auto formula = predicate(RealExpression(x) > 0);
        const Orbit<LabelledPoint<FloatDPApproximation>> labelled{LabelledPoint<FloatDPApproximation>(space, p)};
        const Orbit<FloatDPApproximationPoint> unlabelled(p);
        ARIADNE_TESTING_PROVE(satisfies(formula, labelled, 0));
        ARIADNE_TESTING_PROVE(robustness(formula, labelled, 0).raw() == 3);
        ARIADNE_TESTING_PROVE(robustness(formula, labelled, 0, STLSmoothSemantics()).raw() == 3);
        const auto snapshot = make_sampled_stl_signal(unlabelled, space);
        ARIADNE_TESTING_PROVE(satisfies(formula, snapshot, 0));
        const auto continuous = make_continuous_stl_signal(snapshot);
        const auto at_zero = continuous.evaluate(Rational(0));
        ARIADNE_TESTING_PROVE(at_zero[0].raw() == 3);
        Bool rejected = false;
        try {
            (void)make_continuous_stl_signal(ApproximateSTLSampledSignal(space));
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        ARIADNE_TESTING_PROVE(rejected);
    }
    void test_validated_discrete_orbit() {
        const RealVariable x("x"), y("y");
        const DifferenceAlgebraicEquation equation(
            List<PrimedRealAssignment>{next(x) = x + 1}, List<RealAssignment>{let(y) = 2 * x});
        DiscreteTimeEvolver<ValidatedTag> evolver(equation);
        evolver.configuration().set_enable_subdivisions(true);
        evolver.configuration().set_maximum_enclosure_radius(0.75);
        const auto initial = evolver.enclosure(ExactBoxType({{-1, 1}}));
        const auto orbit = evolver.orbit(initial, Integer(2), Semantics::UPPER);
        ARIADNE_TESTING_PROVE(orbit.final().size() > 1);
        const auto signal = make_discrete_stl_signal(orbit);
        ARIADNE_TESTING_PROVE(signal.first_step() == Integer(0));
        ARIADNE_TESTING_PROVE(signal.size() == 3);
        ARIADNE_TESTING_PROVE(signal.step(2) == Integer(2));
        ARIADNE_TESTING_PROVE(signal.space().dimension() == 2);
        const auto box = signal.evaluate(Integer(2)).bounding_box();
        ARIADNE_TESTING_PROVE(box[0].lower_bound().raw() <= 1);
        ARIADNE_TESTING_PROVE(box[0].upper_bound().raw() >= 3);
        const auto safe = G(predicate(RealExpression(x) > -2), {0, 2});
        ARIADNE_TESTING_PROVE(definitely(satisfies(safe, orbit, 0)));
        // A dyadic tolerance of 1/128 is exactly representable on every platform.
        const auto margin = robustness(safe, orbit, 0);
        ARIADNE_TESTING_PROVE(margin.lower_raw() <= 1);
        ARIADNE_TESTING_PROVE(margin.lower_raw() > 0.9921875_x);
        ARIADNE_TESTING_PROVE(margin.upper_raw() >= 3);
        ARIADNE_TESTING_PROVE(margin.upper_raw() < 3.0078125_x);
        const auto uncertain = F(predicate(RealExpression(x) >= 2), {2, 2});
        const auto evidence = satisfies(uncertain, orbit, 0);
        ARIADNE_TESTING_PROVE(!definitely(evidence) && possibly(evidence));
        const auto impossible = F(predicate(RealExpression(x) >= 4), {0, 2});
        ARIADNE_TESTING_PROVE(!possibly(satisfies(impossible, orbit, 0)));
        // Evaluating on the original maps preserves the correlation
        // y=2*x, unlike evaluating the predicate on a state/auxiliary hull.
        const auto invariant = G(predicate(RealExpression(y) - 2 * RealExpression(x) > -1), {0, 2});
        ARIADNE_TESTING_PROVE(definitely(satisfies(invariant, orbit, 0)));
        const auto residual = robustness(invariant, orbit, 0);
        ARIADNE_TESTING_PROVE(residual.lower_raw() > 0.9921875_x);
        ARIADNE_TESTING_PROVE(residual.upper_raw() < 1.0078125_x);
        const STLSmoothSemantics smooth(2);
        ARIADNE_TESTING_EXPECT_SAME(robustness(safe, orbit, 0, smooth), robustness(safe, signal, 0, smooth));

        const auto resumed = evolver.orbit(orbit.final()[0], Integer(1), Semantics::UPPER);
        const auto resumed_signal = make_discrete_stl_signal(resumed);
        ARIADNE_TESTING_PROVE(resumed_signal.first_step() == Integer(2));
        ARIADNE_TESTING_PROVE(resumed_signal.size() == 2);
        const auto zero = evolver.orbit(initial, Integer(0), Semantics::UPPER);
        ARIADNE_TESTING_PROVE(make_discrete_stl_signal(zero).size() == 1);

        Bool rejected = false;
        try {
            (void)make_discrete_stl_signal(Orbit<LabelledEnclosure>(orbit.initial()));
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        ARIADNE_TESTING_PROVE(rejected);
        Orbit<LabelledEnclosure> missing(orbit.initial());
        missing.adjoin_final(orbit.final());
        rejected = false;
        try {
            (void)make_discrete_stl_signal(missing);
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        ARIADNE_TESTING_PROVE(rejected);
        rejected = false;
        try {
            (void)signal.evaluate(Integer(3));
        } catch (const std::out_of_range&) {
            rejected = true;
        }
        ARIADNE_TESTING_PROVE(rejected);
    }
};

int main(int argc, char** argv) {
    ARIADNE_TESTING_SUITE("test_stl_orbit");
    ARIADNE_TESTING_ADD_TEST(Fixture, test_sampled_orbit);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_single_orbit);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_validated_discrete_orbit);
    return Ariadne::Testing::run_logging_suite(ariadne_test_suite, argc, argv);
}
