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

#include "evolution/continuous_time_validated_evolver.hpp"
#include "evolution/discrete_time_evolver.hpp"
#include "evolution/discrete_time_inclusion_evolver.hpp"
#include "evolution/hybrid_continuous_time_validated_evolver.hpp"
#include "evolution/hybrid_discrete_time_evolver.hpp"
#include "evolution/hybrid_set.hpp"
#include "function/taylor_function.hpp"
#include "function/taylor_model.hpp"
#include "hybrid/hybrid_box_set.hpp"
#include "integration/integrator.hpp"
#include "integration/selected_inclusion_integrator.hpp"
#include "logging/test_runner.hpp"
#include "reasoning/stl_orbit.hpp"
#include "system/discrete_time_hybrid_automaton.hpp"
#include "system/hybrid_automata.hpp"
#include "system/odae.hpp"
#include "system/odai.hpp"

#include "ariadne-testing.hpp"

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

    void test_approximate_time_domain_dispatch() {
        RealVariable x("x");
        const RealSpace space({x});
        const auto point = [&space](int value) {
            return LabelledPoint<FloatDPApproximation>(space,
                                                       FloatDPApproximationPoint(Vector<FloatDPApproximation>{FloatDPApproximation(value, dp)}));
        };
        STLApproximateOrbit discrete(List<LabelledPoint<FloatDPApproximation>>{point(1)}, TimeDomainType::DISCRETE);
        STLApproximateOrbit continuous(List<LabelledPoint<FloatDPApproximation>>{point(1)}, TimeDomainType::CONTINUOUS);
        discrete.insert(FloatDP(1, dp), point(3), 0);
        continuous.insert(FloatDP(1, dp), point(3), 0);
        const auto formula = F(predicate(RealExpression(x) >= 0), {Rational(1, 2), Rational(1, 2)});
        const STLContinuousMonitorOptions options(Rational(1, 4));
        ARIADNE_TESTING_PROVE(!satisfies(formula, discrete, 0, 0));
        ARIADNE_TESTING_PROVE(!satisfies(formula, discrete, 0, 0, options));
        ARIADNE_TESTING_PROVE(satisfies(formula, continuous, 0, 0));
        ARIADNE_TESTING_PROVE(robustness(formula, continuous, 0, 0).raw() == 2);
        ARIADNE_TESTING_PROVE(robustness(formula, continuous, 0, 0, options).raw() == 2);
        ARIADNE_TESTING_PROVE(robustness(formula, continuous, 0, 0, STLSmoothSemantics(2), options).raw() == 2);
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
        // Partition the original source once, not the reached enclosures.
        evolver.configuration().set_initial_subdivision_depth(1u);
        const auto initial = evolver.enclosure(ExactBoxType({
            {-1, 1}
        }));
        const auto orbit = evolver.orbit(initial, Integer(2), Semantics::UPPER);
        ARIADNE_TESTING_EXPECT_EQUAL(orbit.final().size(), 2u);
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
        const STLContinuousMonitorOptions options(Rational(1, 4));
        const auto between_steps = F(predicate(RealExpression(x) > -2), {Rational(1, 2), Rational(1, 2)});
        ARIADNE_TESTING_PROVE(!possibly(satisfies(between_steps, orbit, Rational(0), options)));
        ARIADNE_TESTING_EXPECT_SAME(robustness(safe, orbit, Rational(0), options), margin);
        ARIADNE_TESTING_EXPECT_THROWS(std::invalid_argument,
                                      (void)satisfies(safe, orbit, RationalInterval(Rational(0), Rational(0))));
        ARIADNE_TESTING_EXPECT_THROWS(std::invalid_argument, (void)make_continuous_stl_signal(orbit));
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

        evolver.configuration().set_initial_subdivision_depth(0u);
        const auto resumed = evolver.orbit(orbit.final()[0], Integer(1), Semantics::UPPER);
        const auto resumed_signal = make_discrete_stl_signal(resumed);
        ARIADNE_TESTING_PROVE(resumed_signal.first_step() == Integer(2));
        ARIADNE_TESTING_PROVE(resumed_signal.size() == 2);
        evolver.configuration().set_initial_subdivision_depth(1u);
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
    void test_validated_orbit_semantics() {
        const RealVariable x("x");
        const DifferenceAlgebraicEquation equation(List<PrimedRealAssignment>{next(x) = x + 1});
        DiscreteTimeEvolver<ValidatedTag> evolver(equation);
        const auto initial = evolver.enclosure(ExactBoxType({
            {0, 0}
        }));
        const auto upper = evolver.orbit(initial, Integer(2), Semantics::UPPER);
        const auto lower = evolver.orbit(initial, Integer(2), Semantics::LOWER);
        Orbit<LabelledEnclosure> manual(upper.initial(), TimeDomainType::DISCRETE, Semantics::NONE);
        manual.adjoin_reach(upper.reach());
        manual.adjoin_final(upper.final());

        const auto safe = G(predicate(RealExpression(x) >= 0), {0, 2});
        const auto terminal_unsafe = G(predicate(RealExpression(x) < 2), {0, 2});
        const auto early_unsafe = G(predicate(RealExpression(x) > 0), {0, 1});
        const auto eventually_impossible = F(predicate(RealExpression(x) > 3), {0, 2});
        ARIADNE_TESTING_PROVE(definitely(satisfies(safe, upper, 0)));
        const auto partial_safe = G(predicate(RealExpression(x) >= 0), {0, 3});
        const auto partial_unsafe = G(predicate(RealExpression(x) < 2), {0, 3});
        const auto partial_goal = F(predicate(RealExpression(x) >= 2), {0, 3});
        const auto partial_evidence = satisfies(partial_safe, upper, 0);
        ARIADNE_TESTING_PROVE(!definitely(partial_evidence) && possibly(partial_evidence));
        ARIADNE_TESTING_PROVE(!possibly(satisfies(partial_unsafe, upper, 0)));
        ARIADNE_TESTING_PROVE(definitely(satisfies(partial_goal, upper, 0)));
        const auto partial_margin = robustness(partial_unsafe, upper, 0);
        ARIADNE_TESTING_PROVE(partial_margin.lower_raw() == -FloatDP::inf(dp));
        ARIADNE_TESTING_PROVE(partial_margin.upper_raw() == 0);
        const auto incomplete_lower = satisfies(partial_unsafe, lower, 0);
        ARIADNE_TESTING_PROVE(!definitely(incomplete_lower) && possibly(incomplete_lower));
        ARIADNE_TESTING_PROVE(definitely(satisfies(safe, make_discrete_stl_signal(lower), 0)));
        const auto lower_safe = satisfies(safe, lower, 0);
        ARIADNE_TESTING_PROVE(!definitely(lower_safe) && possibly(lower_safe));
        ARIADNE_TESTING_PROVE(!possibly(satisfies(terminal_unsafe, lower, 0)));
        ARIADNE_TESTING_PROVE(!possibly(satisfies(predicate(RealExpression(x) < 2), lower, 2)));
        // A nonterminal witness need not extend to the requested full horizon.
        const auto early = satisfies(early_unsafe, lower, 0);
        ARIADNE_TESTING_PROVE(!definitely(early) && possibly(early));
        const auto impossible = satisfies(eventually_impossible, lower, 0);
        ARIADNE_TESTING_PROVE(!definitely(impossible) && possibly(impossible));
        const auto unspecified = satisfies(safe, manual, 0);
        ARIADNE_TESTING_PROVE(!definitely(unspecified) && possibly(unspecified));
        ARIADNE_TESTING_PROVE(definitely(satisfies(safe, make_discrete_stl_signal(manual), 0)));
        const auto bounds = robustness(safe, lower, 0);
        ARIADNE_TESTING_PROVE(bounds.lower_raw() == -FloatDP::inf(dp));
        ARIADNE_TESTING_PROVE(bounds.upper_raw() == FloatDP::inf(dp));
        const auto smooth = robustness(safe, manual, 0, STLSmoothSemantics(2));
        ARIADNE_TESTING_PROVE(smooth.lower_raw() == -FloatDP::inf(dp));
        ARIADNE_TESTING_PROVE(smooth.upper_raw() == FloatDP::inf(dp));
    }

    void test_discrete_stl_witness_search() {
        const RealVariable x("x");
        const DifferenceAlgebraicEquation equation(List<PrimedRealAssignment>{next(x) = -x});
        DiscreteTimeEvolver<ValidatedTag> evolver(equation);
        const auto initial = evolver.enclosure(ExactBoxType({
            {-1.0_x, 1.0_x}
        }));
        const auto orbit = evolver.orbit(initial, Integer(2), Semantics::LOWER);
        const auto native = orbit.history().get<DiscreteEvolutionRun>();
        ARIADNE_TESTING_REQUIRE(native != nullptr);
        const auto& run = *native;
        const auto positive = predicate(RealExpression(x) > 0);
        const auto negative = predicate(RealExpression(x) < 0);
        const auto alternating = positive && F(negative, {1, 1}) && F(positive, {2, 2});
        ARIADNE_TESTING_PROVE(!find_discrete_stl_witness(alternating, orbit, {0u, 32u}));
        ARIADNE_TESTING_PROVE(!find_discrete_stl_witness(alternating, orbit, {8u, 0u}));
        const auto witness = find_discrete_stl_witness(alternating, orbit);
        ARIADNE_TESTING_REQUIRE(witness.has_value());
        const auto counterexample = find_discrete_stl_witness(!alternating, orbit);
        ARIADNE_TESTING_PROVE(counterexample.has_value());
        ARIADNE_TESTING_PROVE(!find_discrete_stl_witness(!alternating, orbit, {8u, 0u}));
        const auto identity = EffectiveVectorMultivariateFunction::identity(1u);
        const auto ranges = discrete_witness_ranges(run, Integer(2), witness->candidate,
                                                    witness->terminal_parameters, identity[0u]);
        ARIADNE_TESTING_REQUIRE(ranges.has_value() && ranges->size() == 3u);
        ARIADNE_TESTING_PROVE(ranges->at(0u).lower_bound().raw() > 0);
        ARIADNE_TESTING_PROVE(ranges->at(1u).upper_bound().raw() < 0);
        ARIADNE_TESTING_PROVE(ranges->at(2u).lower_bound().raw() > 0);
        // Positive observations exist separately at both ticks, but not
        // on the same trajectory. Search exhaustion is not a refutation.
        ARIADNE_TESTING_PROVE(!find_discrete_stl_witness(G(positive, {0, 1}), orbit));
        ARIADNE_TESTING_PROVE(!find_discrete_stl_witness(F(alternating, {1, 1}), orbit));
        const auto too_short = evolver.orbit(initial, Integer(1), Semantics::LOWER);
        ARIADNE_TESTING_PROVE(!find_discrete_stl_witness(alternating, too_short));
        const Orbit<LabelledEnclosure> projected = run.project_orbit();
        ARIADNE_TESTING_PROVE(!find_discrete_stl_witness(alternating, projected));
        const auto upper = evolver.orbit(initial, Integer(2), Semantics::UPPER);
        ARIADNE_TESTING_PROVE(!find_discrete_stl_witness(alternating, upper));
        // A terminal singleton is checked even when it cannot be split.
        const auto point = evolver.enclosure(ExactBoxType({
            {0.5_x, 0.5_x}
        }));
        const auto point_run = evolver.orbit(point, Integer(0), Semantics::LOWER);
        ARIADNE_TESTING_PROVE(find_discrete_stl_witness(positive, point_run, {0u, 1u}).has_value());
        validate_evolution_history(run.history);
    }

    void test_quantified_discrete_run() {
        const STLDiscreteWitnessSearchOptions witness_defaults;
        const STLSignalFamilyMonitorOptions family_defaults;
        ARIADNE_TESTING_PROVE(witness_defaults.maximum_depth == family_defaults.maximum_refinement_depth);
        ARIADNE_TESTING_PROVE(witness_defaults.maximum_boxes == family_defaults.maximum_witness_candidates);
        const RealVariable x("x");
        const DifferenceAlgebraicEquation equation(List<PrimedRealAssignment>{next(x) = -x});
        DiscreteTimeEvolver<ValidatedTag> evolver(equation);
        const auto initial = evolver.enclosure(ExactBoxType({
            {-1.0_x, 1.0_x}
        }));
        const auto nonnegative = predicate(RealExpression(x) >= 0);
        const auto positive = predicate(RealExpression(x) > 0);
        const auto eventually = F(nonnegative, {0, 1});
        const auto unknown = [](const ValidatedKleenean& result) {
            return !definitely(result) && possibly(result);
        };
        const Integer horizon(2);
        const auto unsplit = evolver.orbit(initial, horizon, Semantics::UPPER);
        ARIADNE_TESTING_PROVE(unknown(A(eventually, unsplit)));

        evolver.configuration().set_initial_subdivision_depth(1u);
        const auto upper = evolver.orbit(initial, horizon, Semantics::UPPER);
        ARIADNE_TESTING_PROVE(definitely(A(eventually, upper)));
        ARIADNE_TESTING_PROVE(!possibly(E(!eventually, upper)));
        ARIADNE_TESTING_PROVE(unknown(E(eventually, upper)));
        ARIADNE_TESTING_PROVE(unknown(A(eventually, upper, {1u, 0u, 0u})));
        ARIADNE_TESTING_PROVE(definitely(A(eventually, upper, {2u, 0u, 0u})));
        ARIADNE_TESTING_PROVE(unknown(A(F(eventually, {2, 2}), upper)));
        ARIADNE_TESTING_PROVE(unknown(A(F(eventually, {3, 3}), upper)));

        const auto lower = evolver.orbit(initial, horizon, Semantics::LOWER);
        ARIADNE_TESTING_PROVE(definitely(E(positive, lower)));
        ARIADNE_TESTING_PROVE(!possibly(A(positive, lower)));
        ARIADNE_TESTING_PROVE(unknown(A(eventually, lower)));
        ARIADNE_TESTING_PROVE(unknown(E(!eventually, lower)));
        ARIADNE_TESTING_PROVE(unknown(E(positive, lower, {0u, 0u, 0u})));
        ARIADNE_TESTING_PROVE(definitely(A(eventually, upper, lower)));
        ARIADNE_TESTING_PROVE(!possibly(E(!eventually, upper, lower)));
        ARIADNE_TESTING_PROVE(definitely(E(positive, upper, lower)));
        ARIADNE_TESTING_PROVE(!possibly(A(positive, upper, lower)));
        ARIADNE_TESTING_PROVE(unknown(E(positive, upper, lower, {0u, 0u, 0u})));
        const auto longer = evolver.orbit(initial, Integer(3), Semantics::LOWER);
        ARIADNE_TESTING_EXPECT_THROWS(std::invalid_argument, (void)A(eventually, upper, longer));
        ARIADNE_TESTING_EXPECT_THROWS(std::invalid_argument, (void)A(eventually, lower, upper));

        // Cover exhaustion does not prevent the independent LOWER search.
        ARIADNE_TESTING_PROVE(definitely(E(positive, upper, lower, {0u, 256u, 8u})));
        // A complete refuting cover needs no witness budget.
        ARIADNE_TESTING_PROVE(definitely(A(eventually, upper, lower, {2u, 0u, 0u})));

        // Two predecessor paths share the recombined suffix. The source
        // checkpoint at tick one must retain its individual sign.
        evolver.configuration().set_recombination_group_size(2u);
        const auto merged = evolver.orbit(initial, horizon, Semantics::UPPER);
        ARIADNE_TESTING_REQUIRE(merged.final().size() == 1u);
        ARIADNE_TESTING_PROVE(definitely(A(eventually, merged)));
        ARIADNE_TESTING_PROVE(!possibly(E(!eventually, merged)));
        ARIADNE_TESTING_PROVE(unknown(A(eventually, merged, {1u, 0u, 0u})));
        ARIADNE_TESTING_PROVE(definitely(A(eventually, merged, {2u, 0u, 0u})));

        // Scheduling an arbitrary callback as UPPER does not make its
        // numerical result validated: the producer reports NONE.
        auto opaque = run_discrete_evolution_history(initial, Semantics::UPPER,
                                                           [](const DiscreteEvolutionCheckpoint& work) -> DiscreteEvolutionStepResult {
                                                               return {DiscreteEvolutionStepKind::HORIZON, {{work.enclosure, EvolutionSetKind::FINAL}}, {}, work.tick};
                                                           });
        ARIADNE_TESTING_PROVE(opaque.semantics == Semantics::NONE);
        const auto opaque_orbit = std::move(opaque).into_orbit();
        ARIADNE_TESTING_PROVE(unknown(A(truth(), opaque_orbit)));
        ARIADNE_TESTING_PROVE(unknown(E(falsity(), opaque_orbit)));
        auto opaque_lower = run_discrete_evolution_history(initial, Semantics::LOWER,
                                                                 [](const DiscreteEvolutionCheckpoint& work) -> DiscreteEvolutionStepResult {
                                                                     return {DiscreteEvolutionStepKind::HORIZON, {{work.enclosure, EvolutionSetKind::FINAL}}, {}, work.tick};
                                                                 });
        ARIADNE_TESTING_PROVE(opaque_lower.semantics == Semantics::NONE);
        const auto opaque_lower_orbit = std::move(opaque_lower).into_orbit();
        ARIADNE_TESTING_PROVE(unknown(E(truth(), opaque_lower_orbit)));
        ARIADNE_TESTING_PROVE(unknown(A(falsity(), opaque_lower_orbit)));
    }

    void test_discrete_stl_input_witness_search() {
        const RealVariable x("x"), u("u"), a("a");
        const DifferenceAlgebraicInclusion inclusion(
            List<PrimedRealAssignment>{next(x) = x + u},
            List<RealAssignment>{let(a) = x + u},
            RealVariablesBox({-1 <= u <= 1}));
        DiscreteTimeInclusionEvolver evolver(inclusion);
        const auto initial = evolver.enclosure(ExactBoxType({
            {0, 0}
        }));
        const auto run = evolver.orbit(initial, Integer(1), Semantics::LOWER);
        const auto positive_input = predicate(RealExpression(a) > 0);
        const auto positive_state = predicate(RealExpression(x) > 0);
        const auto negative_state = predicate(RealExpression(x) < 0);
        const auto consistent = positive_input && F(positive_state, {1, 1});
        const auto inconsistent = positive_input && F(negative_state, {1, 1});
        ARIADNE_TESTING_PROVE(find_discrete_stl_witness(consistent, run).has_value());
        ARIADNE_TESTING_PROVE(!find_discrete_stl_witness(inconsistent, run));
    }

    void test_quantified_hybrid_discrete_orbit() {
        const RealVariable x("x");
        const DiscreteLocation mode(1), target(2);
        const DiscreteEvent event("choice");
        DiscreteTimeHybridAutomaton system;
        system.new_mode(mode, DifferenceAlgebraicEquation(List<PrimedRealAssignment>{next(x) = x + 1}));
        system.new_mode(target, DifferenceAlgebraicEquation(List<PrimedRealAssignment>{next(x) = x}));
        system.new_permissive_transition(mode, event, target, {next(x) = x + 3}, x >= -1, x <= 2);
        HybridDiscreteTimeEvolver<ValidatedTag> evolver(system);
        const EnclosureConfiguration config(TaylorFunctionFactory(ThresholdSweeper<FloatDP>(dp, 1e-8)));
        const HybridEnclosure initial(HybridExactBox(mode, RealSpace({
                                                               x
        }),
                                                     ExactBoxType({{0.0_x, 1.0_x}})),
                                      config);
        const Integer start(0), horizon(1);
        const HybridDiscreteTimeTerminationCriterion termination(start, horizon);
        const auto unknown = [](const ValidatedKleenean& result) {
            return !definitely(result) && possibly(result);
        };
        const auto small = F(predicate(RealExpression(x) < Real(2.5_x)), {1, 1});
        const auto large = F(predicate(RealExpression(x) > Real(2.5_x)), {1, 1});
        const auto alternatives = small || large;
        const auto upper = evolver.orbit(initial, termination, Semantics::UPPER);
        ARIADNE_TESTING_PROVE(definitely(A(alternatives, upper)));
        ARIADNE_TESTING_PROVE(!possibly(E(!alternatives, upper)));
        ARIADNE_TESTING_PROVE(unknown(E(large, upper)));
        ARIADNE_TESTING_PROVE(unknown(A(alternatives, upper, {1u, 0u, 0u})));
        ARIADNE_TESTING_PROVE(definitely(A(alternatives, upper, {2u, 0u, 0u})));
        ARIADNE_TESTING_PROVE(unknown(A(F(alternatives, {1, 1}), upper)));

        const auto lower = evolver.orbit(initial, termination, Semantics::LOWER);
        ARIADNE_TESTING_PROVE(definitely(E(small, lower)));
        ARIADNE_TESTING_PROVE(definitely(E(large, lower)));
        ARIADNE_TESTING_PROVE(!possibly(A(small, lower)));
        ARIADNE_TESTING_PROVE(unknown(E(small && large, lower)));
        ARIADNE_TESTING_PROVE(unknown(A(alternatives, lower)));
        ARIADNE_TESTING_PROVE(unknown(E(large, lower, {0u, 0u, 0u})));
        ARIADNE_TESTING_PROVE(definitely(A(alternatives, upper, lower)));
        ARIADNE_TESTING_PROVE(!possibly(E(!alternatives, upper, lower)));
        ARIADNE_TESTING_PROVE(definitely(E(large, upper, lower)));
        ARIADNE_TESTING_PROVE(!possibly(A(small, upper, lower)));
        ARIADNE_TESTING_PROVE(unknown(E(large, upper, lower, {0u, 0u, 0u})));

        evolver.configuration().set_initial_subdivision_depth(1u);
        const auto split = evolver.orbit(initial, termination, Semantics::UPPER);
        ARIADNE_TESTING_PROVE(definitely(A(alternatives, split, {4u, 0u, 0u})));
        ARIADNE_TESTING_PROVE(unknown(A(alternatives, split, {3u, 0u, 0u})));
        const auto zero = evolver.orbit(initial, HybridDiscreteTimeTerminationCriterion(start, start), Semantics::LOWER);
        ARIADNE_TESTING_PROVE(definitely(E(truth(), zero)));

        DiscreteTimeHybridAutomaton blocked;
        blocked.new_mode(mode, DifferenceAlgebraicEquation(List<PrimedRealAssignment>{next(x) = x}));
        blocked.new_mode(target, DifferenceAlgebraicEquation(List<PrimedRealAssignment>{next(x) = x}));
        blocked.new_permissive_transition(mode, event, target, {next(x) = x}, x >= 2, x <= -1);
        HybridDiscreteTimeEvolver<ValidatedTag> stopped(blocked);
        const auto incomplete = stopped.orbit(initial, termination, Semantics::UPPER);
        ARIADNE_TESTING_PROVE(unknown(A(truth(), incomplete)));
        ARIADNE_TESTING_PROVE(unknown(E(falsity(), incomplete)));
        const Orbit<HybridEnclosure> manual(initial);
        ARIADNE_TESTING_PROVE(unknown(E(truth(), manual)));
    }

    void test_quantified_hybrid_continuous_upper_orbit() {
        const RealVariable x("x");
        const DiscreteLocation mode(1), target(2);
        const DiscreteEvent event("reset");
        const Rational horizon(1, 4);
        const auto unknown = [](const ValidatedKleenean& result) {
            return !definitely(result) && possibly(result);
        };
        ContinuousTimeHybridAutomaton system;
        system.new_mode(mode, OrdinaryDifferentialAlgebraicEquation({dot(x) = 0}));
        HybridContinuousTimeEvolver<ValidatedTag> evolver(system);
        evolver.set_integrator(GradedTaylorSeriesIntegrator(1e-3));
        evolver.configuration().set_maximum_step_size(0.125);
        const HybridBoxSet initial(mode, {-1 <= x <= 1});
        const HybridTime termination(0.25_x, 3);
        const auto negative = G(predicate(RealExpression(x) < Real(0.125_x)), {0, horizon});
        const auto positive = G(predicate(RealExpression(x) > Real(-0.125_x)), {0, horizon});
        const auto alternatives = negative || positive;
        const auto unsplit = evolver.orbit(initial, termination, Semantics::UPPER);
        ARIADNE_TESTING_PROVE(unknown(A(alternatives, unsplit)));
        evolver.configuration().set_initial_subdivision_depth(1u);
        const auto split = evolver.orbit(initial, termination, Semantics::UPPER);
        ARIADNE_TESTING_PROVE(definitely(A(alternatives, split)));
        ARIADNE_TESTING_PROVE(!possibly(E(!alternatives, split)));
        ARIADNE_TESTING_PROVE(unknown(A(alternatives, split, {1u, 0u, 0u})));
        ARIADNE_TESTING_PROVE(definitely(A(alternatives, split, {2u, 0u, 0u})));
        ARIADNE_TESTING_PROVE(unknown(E(positive, split)));
        ARIADNE_TESTING_PROVE(unknown(A(G(truth(), {0, Rational(1, 2)}), split)));
        const auto lower = evolver.orbit(initial, termination, Semantics::LOWER);
        ARIADNE_TESTING_PROVE(definitely(E(truth(), lower)));
        ARIADNE_TESTING_PROVE(definitely(E(positive, lower)));
        ARIADNE_TESTING_PROVE(!possibly(A(!positive, lower)));
        ARIADNE_TESTING_PROVE(unknown(A(alternatives, lower)));
        ARIADNE_TESTING_PROVE(unknown(E(!alternatives, lower)));
        ARIADNE_TESTING_PROVE(unknown(E(positive, lower, {0u, 0u, 0u})));
        ARIADNE_TESTING_PROVE(unknown(E(G(truth(), {0, Rational(1, 2)}), lower)));
        ARIADNE_TESTING_PROVE(definitely(A(alternatives, split, lower)));
        ARIADNE_TESTING_PROVE(!possibly(E(!alternatives, split, lower)));
        ARIADNE_TESTING_PROVE(definitely(E(positive, split, lower)));
        ARIADNE_TESTING_PROVE(!possibly(A(!positive, split, lower)));
        ARIADNE_TESTING_PROVE(unknown(E(positive, split, lower, {0u, 0u, 0u})));

        ContinuousTimeHybridAutomaton reset;
        reset.new_mode(mode, OrdinaryDifferentialAlgebraicEquation({dot(x) = 0}));
        reset.new_mode(target, OrdinaryDifferentialAlgebraicEquation({dot(x) = 0}));
        reset.new_transition(mode, event, target, {next(x) = x + 3}, x >= -2, EventKind::URGENT);
        HybridContinuousTimeEvolver<ValidatedTag> jumping(reset);
        jumping.set_integrator(GradedTaylorSeriesIntegrator(1e-3));
        jumping.configuration().set_maximum_step_size(0.125);
        const HybridBoxSet source(mode, {-0.25_dec <= x <= 0.25_dec});
        const auto jumped = jumping.orbit(source, termination, Semantics::UPPER);
        const auto at_end = F(predicate(RealExpression(x) > Real(2)), {horizon, horizon});
        ARIADNE_TESTING_PROVE(definitely(A(at_end, jumped)));
        ARIADNE_TESTING_PROVE(!possibly(E(!at_end, jumped)));
        const auto at_reset = predicate(RealExpression(x) > Real(2));
        ARIADNE_TESTING_PROVE(unknown(A(at_reset, jumped)));
        const auto stopped = jumping.orbit(source, HybridTime(0.25_x, 0), Semantics::UPPER);
        ARIADNE_TESTING_PROVE(unknown(A(truth(), stopped)));
        const auto zero = jumping.orbit(source, HybridTime(0.0_x, 3), Semantics::UPPER);
        ARIADNE_TESTING_PROVE(definitely(A(truth(), zero)));
        const auto lower_jump = jumping.orbit(source, termination, Semantics::LOWER);
        ARIADNE_TESTING_PROVE(definitely(E(at_end, lower_jump)));
        ARIADNE_TESTING_PROVE(!possibly(A(!at_end, lower_jump)));
        ARIADNE_TESTING_PROVE(unknown(E(at_reset, lower_jump)));
        const auto lower_stopped = jumping.orbit(source, HybridTime(0.25_x, 0), Semantics::LOWER);
        ARIADNE_TESTING_PROVE(unknown(E(truth(), lower_stopped)));
        const auto lower_zero = jumping.orbit(source, HybridTime(0.0_x, 3), Semantics::LOWER);
        ARIADNE_TESTING_PROVE(definitely(E(truth(), lower_zero)));
    }

    void test_quantified_hybrid_continuous_inclusion() {
        const RealVariable x("x"), u("u");
        const DiscreteLocation mode(1), target(2);
        const DiscreteEvent event("optional");
        ContinuousTimeHybridAutomaton system;
        system.new_mode(mode, OrdinaryDifferentialAlgebraicInclusion(
                                  {dot(x) = 1 + u}, RealVariablesBox({Real(-0.125_x) <= u <= Real(0.125_x)})));
        system.new_mode(target, OrdinaryDifferentialAlgebraicEquation({dot(x) = 0}));
        system.new_transition(mode, event, target, {next(x) = x + 2},
                              x >= Real(0.015625_x), EventKind::PERMISSIVE);
        HybridContinuousTimeEvolver<ValidatedTag> evolver(system);
        evolver.set_integrator(TaylorPicardIntegrator(step_maximum_error = 1e-7),
                               ConstantApproximation(), ConstantApproximation());
        evolver.configuration().set_maximum_step_size(0.03125);
        evolver.configuration().set_enable_reconditioning(false);
        const HybridExactBox initial(mode, RealSpace({
                                               x
        }),
                                     ExactBoxType({{0, 0}}));
        const Rational horizon(1, 16);
        const auto lower = evolver.orbit(initial, HybridTime(0.0625_x, 2), Semantics::LOWER);
        const auto flowed = F(predicate(RealExpression(x) < Real(1)), {horizon, horizon});
        const auto jumped = F(predicate(RealExpression(x) > Real(2)), {horizon, horizon});
        ARIADNE_TESTING_PROVE(definitely(E(flowed, lower)));
        ARIADNE_TESTING_PROVE(definitely(E(jumped, lower)));
        ARIADNE_TESTING_PROVE(!possibly(A(flowed, lower)));
        ARIADNE_TESTING_PROVE(!possibly(A(jumped, lower)));
        const auto impossible = E(flowed && jumped, lower);
        ARIADNE_TESTING_PROVE(!definitely(impossible) && possibly(impossible));
    }

    void test_hybrid_observation_spaces() {
        const RealVariable x("x"), b("b");
        const DiscreteLocation mode(1), target(2);
        const DiscreteEvent event("reset");
        const auto unknown = [](const ValidatedKleenean& result) {
            return !definitely(result) && possibly(result);
        };
        const auto positional = predicate(EffectiveScalarMultivariateFunction::coordinate(1u, 0u), STLComparison::Greater);
        const auto named = predicate(RealExpression(x) > Real(2));
        const auto missing = predicate(RealExpression(b) > Real(2));
        const HybridExactBox initial(mode, RealSpace({
                                               x
        }),
                                     ExactBoxType({{0, 0}}));

        DiscreteTimeHybridAutomaton discrete;
        discrete.new_mode(mode, DifferenceAlgebraicEquation(List<PrimedRealAssignment>{next(x) = x}));
        discrete.new_mode(target, DifferenceAlgebraicEquation(
                                      List<PrimedRealAssignment>{next(x) = x}, List<RealAssignment>{let(b) = 2 * x}));
        discrete.new_urgent_transition(mode, event, target, {next(x) = x + 3}, x >= -1);
        HybridDiscreteTimeEvolver<ValidatedTag> stepping(discrete);
        const EnclosureConfiguration config(TaylorFunctionFactory(ThresholdSweeper<FloatDP>(dp, 1e-8)));
        const HybridEnclosure source(initial, config);
        const Integer step(1), zero_step(0);
        const HybridDiscreteTimeTerminationCriterion discrete_end(zero_step, step);
        const auto du = stepping.orbit(source, discrete_end, Semantics::UPPER);
        const auto dl = stepping.orbit(source, discrete_end, Semantics::LOWER);
        ARIADNE_TESTING_REQUIRE(du.final().size() > 0u);
        ARIADNE_TESTING_PROVE(du.initial().state_auxiliary_space() != (*du.final().begin()).state_auxiliary_space());
        const auto at_step = F(named, {1, 1});
        ARIADNE_TESTING_PROVE(definitely(A(at_step, du, dl)));
        ARIADNE_TESTING_PROVE(definitely(E(at_step, du, dl)));
        ARIADNE_TESTING_PROVE(definitely(A(truth(), du)));
        ARIADNE_TESTING_PROVE(unknown(A(F(missing, {1, 1}), du)));
        ARIADNE_TESTING_PROVE(unknown(E(F(missing, {1, 1}), dl)));
        ARIADNE_TESTING_PROVE(unknown(A(F(positional, {1, 1}), du)));

        ContinuousTimeHybridAutomaton continuous;
        continuous.new_mode(mode, OrdinaryDifferentialAlgebraicEquation({dot(x) = 0}));
        continuous.new_mode(target, OrdinaryDifferentialAlgebraicEquation(
                                        List<DottedRealAssignment>{dot(x) = 0}, List<RealAssignment>{let(b) = 2 * x}));
        continuous.new_transition(mode, event, target, {next(x) = x + 3}, x >= -1, EventKind::URGENT);
        HybridContinuousTimeEvolver<ValidatedTag> flowing(continuous);
        flowing.set_integrator(GradedTaylorSeriesIntegrator(1e-3));
        flowing.configuration().set_maximum_step_size(0.125);
        const Rational duration(1, 4);
        const HybridTime continuous_end(0.25_x, 3);
        const auto cu = flowing.orbit(initial, continuous_end, Semantics::UPPER);
        const auto cl = flowing.orbit(initial, continuous_end, Semantics::LOWER);
        ARIADNE_TESTING_REQUIRE(cu.final().size() > 0u);
        ARIADNE_TESTING_PROVE(cu.initial().state_auxiliary_space() != (*cu.final().begin()).state_auxiliary_space());
        const auto at_end = F(named, {duration, duration});
        ARIADNE_TESTING_PROVE(definitely(A(at_end, cu, cl)));
        ARIADNE_TESTING_PROVE(definitely(E(at_end, cu, cl)));
        ARIADNE_TESTING_PROVE(definitely(A(truth(), cu)));
        ARIADNE_TESTING_PROVE(unknown(A(F(missing, {duration, duration}), cu)));
        ARIADNE_TESTING_PROVE(unknown(E(F(missing, {duration, duration}), cl)));
        ARIADNE_TESTING_PROVE(unknown(A(F(positional, {duration, duration}), cu)));
    }

    void test_quantified_continuous_run() {
        const RealVariable x("x");
        const OrdinaryDifferentialAlgebraicEquation equation({dot(x) = 1});
        const TaylorPicardIntegrator integrator(StepMaximumError(1e-6_pr));
        ContinuousTimeEvolver<ValidatedTag> evolver(equation, integrator);
        auto& config = evolver.configuration();
        config.set_maximum_step_size(0.125);
        config.set_enable_reconditioning(false);
        const auto initial = evolver.enclosure(ExactBoxType({
            {-1.0_x, 1.0_x}
        }));
        const Rational horizon(1, 4);
        const auto unknown = [](const ValidatedKleenean& result) {
            return !definitely(result) && possibly(result);
        };
        // The two admitted branches have different decisive disjuncts.
        // A wide overlap avoids relying on rounding at the split boundary.
        const auto alternatives = predicate(RealExpression(x) <= Real(0.125_x)) ||
                                  predicate(RealExpression(x) >= Real(-0.125_x));
        const auto safe = G(predicate(RealExpression(x) > -2), {0, horizon});
        const auto upper_orbit = evolver.orbit(initial, Real(0.25_x), Semantics::UPPER);
        const auto lower_orbit = evolver.orbit(initial, Real(0.25_x), Semantics::LOWER);
        ARIADNE_TESTING_PROVE(definitely(A(safe, upper_orbit)));
        ARIADNE_TESTING_PROVE(definitely(E(safe, lower_orbit)));
        ARIADNE_TESTING_PROVE(definitely(A(safe, upper_orbit, lower_orbit)));
        ARIADNE_TESTING_PROVE(!possibly(E(!safe, upper_orbit, lower_orbit)));
        ARIADNE_TESTING_PROVE(unknown(A(safe, Orbit<LabelledEnclosure>(initial))));
        const auto overlong = G(truth(), {0, Rational(1, 2)});
        ARIADNE_TESTING_PROVE(unknown(A(overlong, upper_orbit)));
        const auto shorter = evolver.orbit(initial, Real(0.125_x), Semantics::LOWER);
        ARIADNE_TESTING_EXPECT_THROWS(std::invalid_argument, (void)A(safe, upper_orbit, shorter));
        ARIADNE_TESTING_EXPECT_THROWS(std::invalid_argument, (void)A(safe, lower_orbit, upper_orbit));
        const auto unsplit = evolver.orbit(initial, Real(0.25_x), Semantics::UPPER);
        ARIADNE_TESTING_PROVE(unknown(A(alternatives, unsplit)));
        ARIADNE_TESTING_PROVE(definitely(A(safe, unsplit)));
        ARIADNE_TESTING_PROVE(unknown(E(safe, unsplit)));

        config.set_initial_subdivision_depth(1u);
        const auto split = evolver.orbit(initial, Real(0.25_x), Semantics::UPPER);
        ARIADNE_TESTING_PROVE(definitely(A(alternatives, split)));
        ARIADNE_TESTING_PROVE(!possibly(E(!alternatives, split)));
        ARIADNE_TESTING_PROVE(unknown(A(alternatives, split, {1u, 0u, 0u})));
        ARIADNE_TESTING_PROVE(definitely(A(alternatives, split, {2u, 0u, 0u})));
        ARIADNE_TESTING_PROVE(unknown(A(G(safe, {0, Rational(1, 4)}), split)));
        ARIADNE_TESTING_PROVE(unknown(A(F(safe, {Rational(1, 8), Rational(1, 8)}), split)));

        config.set_recombination_group_size(2u);
        const auto merged = evolver.orbit(initial, Real(0.25_x), Semantics::UPPER);
        ARIADNE_TESTING_REQUIRE(merged.final().size() == 1u);
        ARIADNE_TESTING_PROVE(definitely(A(alternatives, merged)));
        ARIADNE_TESTING_PROVE(definitely(A(safe, merged)));
        ARIADNE_TESTING_PROVE(unknown(A(alternatives, merged, {1u, 0u, 0u})));

        const auto lower = evolver.orbit(initial, Real(0.25_x), Semantics::LOWER);
        ARIADNE_TESTING_PROVE(definitely(E(safe, lower)));
        ARIADNE_TESTING_PROVE(!possibly(A(!safe, lower)));
        ARIADNE_TESTING_PROVE(unknown(A(safe, lower)));
        ARIADNE_TESTING_PROVE(unknown(E(!safe, lower)));
        ARIADNE_TESTING_PROVE(unknown(E(safe, lower, {0u, 0u, 0u})));
        const auto positive = G(predicate(RealExpression(x) > Real(-0.125_x)), {0, horizon});
        ARIADNE_TESTING_PROVE(definitely(E(positive, lower)));
        ARIADNE_TESTING_PROVE(unknown(E(G(safe, {0, Rational(1, 4)}), lower)));
        ARIADNE_TESTING_PROVE(definitely(A(safe, unsplit, lower)));
        ARIADNE_TESTING_PROVE(!possibly(E(!safe, unsplit, lower)));
        ARIADNE_TESTING_PROVE(definitely(E(positive, unsplit, lower)));
        ARIADNE_TESTING_PROVE(!possibly(A(!positive, unsplit, lower)));
        ARIADNE_TESTING_PROVE(unknown(E(positive, unsplit, lower, {0u, 0u, 0u})));

        const auto zero = evolver.orbit(initial, Real(0), Semantics::UPPER);
        ARIADNE_TESTING_PROVE(definitely(A(alternatives, zero)));
        config.set_initial_subdivision_depth(0u);
        config.set_maximum_enclosure_radius(0.125);
        const auto stopped = evolver.orbit(initial, Real(0.25_x), Semantics::LOWER);
        ARIADNE_TESTING_PROVE(unknown(E(truth(), stopped)));
        const auto lower_zero = evolver.orbit(initial, Real(0), Semantics::LOWER);
        ARIADNE_TESTING_PROVE(definitely(E(truth(), lower_zero)));

        auto constrained = initial;
        const auto coordinate = EffectiveScalarMultivariateFunction::coordinate(1u, 0u);
        constrained.new_positive_state_constraint(coordinate - Real(1 / 4_q));
        constrained.new_negative_state_constraint(coordinate - Real(1 / 2_q));
        const auto constrained_run = evolver.orbit(constrained, Real(0), Semantics::LOWER);
        ARIADNE_TESTING_PROVE(definitely(E(truth(), constrained_run)));
        ARIADNE_TESTING_PROVE(unknown(E(truth(), constrained_run, {0u, 0u, 0u})));
    }

    void test_quantified_continuous_rounded_clocks() {
        const RealVariable x("x");
        const OrdinaryDifferentialAlgebraicEquation equation({dot(x) = 1});
        const TaylorPicardIntegrator integrator(StepMaximumError(1e-6_pr));
        ContinuousTimeEvolver<ValidatedTag> evolver(equation, integrator);
        evolver.configuration().set_maximum_step_size(0.125);
        evolver.configuration().set_enable_reconditioning(false);
        evolver.configuration().set_initial_subdivision_depth(0u);
        const auto initial = evolver.enclosure(ExactBoxType({
            {0, 0.125_x}
        }));
        const Rational horizon(1, 4);
        const auto safe = G(predicate(RealExpression(x) > -1), {0, horizon});
        const auto interior = G(predicate(RealExpression(x) > -1), {0, Rational(1, 8)});
        const auto unknown = [](const ValidatedKleenean& result) {
            return !definitely(result) && possibly(result);
        };
        const auto widen = [](LabelledEnclosure& enclosure) {
            auto clock = dynamic_cast<const ValidatedScalarMultivariateTaylorFunctionModelDP&>(enclosure.time_function().reference());
            clock.set_error(FloatDPError(0x1p-20_x, dp));
            enclosure.set_time_function(ValidatedScalarMultivariateFunctionPatch(clock));
        };
        for (const auto semantics: {Semantics::UPPER, Semantics::LOWER}) {
            // Different immutable snapshots exercise each numerical case.
            for (Nat scenario: {0u, 1u, 2u}) {
                auto run = evolver.evolution_history(initial, Real(0.25_x), semantics);
                const auto root = run.history.root().value();
                auto& entries = run.history.object(root).entries;
                ARIADNE_TESTING_REQUIRE(entries.size() > 1u);
                for (auto& entry: entries) {
                    if (entry.work.first != Dyadic(0u))
                        widen(entry.work.second);
                    for (auto& contribution: entry.result->contributions) {
                        if (contribution.kind != EvolutionSetKind::REACH)
                            widen(contribution.enclosure);
                    }
                }
                const auto clock = entries.back().work.second.time_function().range();
                ARIADNE_TESTING_PROVE(clock.lower_bound().raw() < clock.upper_bound().raw());
                const auto oracle = make_continuous_stl_signal(run.project_orbit());
                ARIADNE_TESTING_PROVE(oracle.domain().upper_bound() < horizon);
                ARIADNE_TESTING_PROVE(oracle.observation_domain().upper_bound() >= horizon);

                if (scenario != 0u)
                    widen(entries.front().work.second);
                if (scenario == 2u)
                    entries.back().work.second.set_time_function(entries.front().work.second.time_function());
                const auto orbit = std::move(run).into_orbit();
                if (scenario == 2u) {
                    const auto shifted = F(interior, {Rational(1, 16), Rational(1, 16)});
                    ARIADNE_TESTING_PROVE(unknown(A(shifted, orbit)));
                    ARIADNE_TESTING_PROVE(unknown(E(shifted, orbit)));
                } else if (semantics == Semantics::UPPER) {
                    ARIADNE_TESTING_PROVE(definitely(A(safe, orbit)));
                    ARIADNE_TESTING_PROVE(!possibly(E(!safe, orbit)));
                    ARIADNE_TESTING_PROVE(unknown(E(safe, orbit)));
                } else {
                    ARIADNE_TESTING_PROVE(definitely(E(safe, orbit)));
                    ARIADNE_TESTING_PROVE(!possibly(A(!safe, orbit)));
                    ARIADNE_TESTING_PROVE(unknown(A(safe, orbit)));
                }
            }
        }
    }

    void test_quantified_continuous_path_clock_domains() {
        const RealVariable x("x");
        const OrdinaryDifferentialAlgebraicEquation equation({dot(x) = 1});
        const TaylorPicardIntegrator integrator(StepMaximumError(1e-6_pr));
        ContinuousTimeEvolver<ValidatedTag> evolver(equation, integrator);
        auto& config = evolver.configuration();
        config.set_maximum_step_size(0.125);
        config.set_enable_reconditioning(false);
        config.set_initial_subdivision_depth(1u);
        const auto initial = evolver.enclosure(ExactBoxType({
            {-1, 1}
        }));
        const Rational horizon(1, 4);
        const auto safe = G(predicate(RealExpression(x) > -2), {0, horizon});
        const auto widen = [](LabelledEnclosure& enclosure) {
            auto clock = dynamic_cast<const ValidatedScalarMultivariateTaylorFunctionModelDP&>(enclosure.time_function().reference());
            clock.set_error(FloatDPError(0x1p-20_x, dp));
            enclosure.set_time_function(ValidatedScalarMultivariateFunctionPatch(clock));
        };
        for (bool widen_admitted: {false, true}) {
            const auto make_orbit = [&](Semantics semantics) {
                auto run = evolver.evolution_history(initial, Real(0.25_x), semantics);
                const auto root = run.history.root().value();
                const auto children = run.history.children(root);
                ARIADNE_TESTING_REQUIRE(children.size() == 2u);
                // Only clock precision is lost, not the physical duration.
                widen(run.history.object(root).entries.front().work.second);
                if (widen_admitted)
                    widen(run.history.object(children.front()).entries.front().work.second);
                return std::move(run).into_orbit();
            };
            const auto upper = make_orbit(Semantics::UPPER);
            const auto lower = make_orbit(Semantics::LOWER);
            ARIADNE_TESTING_PROVE(definitely(A(safe, upper)));
            ARIADNE_TESTING_PROVE(!possibly(E(!safe, upper)));
            ARIADNE_TESTING_PROVE(definitely(E(safe, lower)));
            ARIADNE_TESTING_PROVE(!possibly(A(!safe, lower)));
            ARIADNE_TESTING_PROVE(definitely(A(safe, upper, lower)));
            ARIADNE_TESTING_PROVE(definitely(E(safe, upper, lower)));
            ARIADNE_TESTING_PROVE(!possibly(A(!safe, upper, lower)));
        }
    }

    void test_continuous_witness_temporal_refinement() {
        const RealVariable x("x"), y("y");
        const OrdinaryDifferentialAlgebraicEquation equation({dot(x) = 1, dot(y) = 0});
        const TaylorPicardIntegrator integrator(StepMaximumError(1e-6_pr));
        ContinuousTimeEvolver<ValidatedTag> evolver(equation, integrator);
        auto& config = evolver.configuration();
        config.set_maximum_step_size(0.125);
        config.set_maximum_enclosure_radius(2.0);
        config.set_enable_reconditioning(false);
        config.set_initial_subdivision_depth(0u);
        const ExactIntervalType x_domain(0, 0.125_x);
        const ExactIntervalType y_domain(-1, 1);
        auto initial = evolver.enclosure(ExactBoxType({x_domain, y_domain}));
        // A genuine state-dependent initial clock, not a widened constant.
        // The y parameter is wider but independent of the clock.
        const auto clock = EffectiveScalarMultivariateFunction::coordinate(initial.number_of_parameters(), 0u);
        initial.set_time_function(initial.configuration().function_factory().create(initial.parameter_domain(), clock));
        const Rational horizon(1, 4);
        const auto early = predicate(RealExpression(x) < Real(0.09375_x));
        const auto unknown = [](const ValidatedKleenean& result) {
            return !definitely(result) && possibly(result);
        };
        const auto lower = evolver.orbit(initial, Real(0.25_x), Semantics::LOWER);
        const auto upper = evolver.orbit(initial, Real(0.25_x), Semantics::UPPER);
        // Full source clock width makes the observation inconclusive.
        // Narrowing the feasible x clock (not the wider y coordinate)
        // permits a witness, without restricting any reached chart.
        ARIADNE_TESTING_PROVE(unknown(E(early, lower, {0u, 3u, 0u})));
        ARIADNE_TESTING_PROVE(unknown(E(early, lower, {0u, 1u, 1u})));
        // A later observation excludes the initial chart. A narrower
        // source clock then narrows the absolute section of the flow.
        const auto late = F(predicate(RealExpression(x) < Real(0.21875_x)), {Rational(1, 8), Rational(1, 8)});
        ARIADNE_TESTING_PROVE(unknown(E(late, lower, {0u, 3u, 0u})));
        ARIADNE_TESTING_PROVE(definitely(E(late, lower, {0u, 3u, 1u})));
        ARIADNE_TESTING_PROVE(!possibly(A(!late, lower, {0u, 3u, 1u})));
        const auto safe = G(predicate(RealExpression(x) > -1), {0, horizon});
        ARIADNE_TESTING_PROVE(definitely(A(safe, upper)));
        ARIADNE_TESTING_PROVE(definitely(E(safe, lower)));
        ARIADNE_TESTING_PROVE(definitely(A(safe, upper, lower)));
        ARIADNE_TESTING_PROVE(!possibly(E(!safe, upper, lower)));
        const auto too_long = G(predicate(RealExpression(x) > -1), {0, Rational(5, 16)});
        ARIADNE_TESTING_PROVE(unknown(E(too_long, lower)));
    }

    void test_quantified_continuous_nondyadic_interior() {
        const RealVariable x("x");
        const Rational exact_target(1, 3);
        const Rational epsilon(0x1p-60_x);
        const Rational interior = exact_target - epsilon;
        const Rational exterior = exact_target + epsilon;
        const Real target(exact_target);
        const auto bounds = target.get(dp);
        ARIADNE_TESTING_REQUIRE(Rational(bounds.lower_raw()) < interior);
        ARIADNE_TESTING_REQUIRE(exterior < Rational(bounds.upper_raw()));
        const auto positive = predicate(RealExpression(x) > -1);
        const auto inside = F(positive, {interior, interior});
        const auto outside = F(positive, {exterior, exterior});
        const auto unknown = [](const ValidatedKleenean& result) {
            return !definitely(result) && possibly(result);
        };

        // The two formulas are separated by less than a DP rounding
        // interval. Only the one strictly inside the target is certified.
        const OrdinaryDifferentialAlgebraicEquation equation({dot(x) = 0});
        const TaylorPicardIntegrator integrator(StepMaximumError(1e-6_pr));
        ContinuousTimeEvolver<ValidatedTag> evolver(equation, integrator);
        evolver.configuration().set_maximum_step_size(0.125);
        const ExactIntervalType x_domain(0, 0.125_x);
        const auto initial = evolver.enclosure(ExactBoxType({x_domain}));
        const auto upper = evolver.orbit(initial, target, Semantics::UPPER);
        const auto lower = evolver.orbit(initial, target, Semantics::LOWER);
        ARIADNE_TESTING_PROVE(definitely(A(inside, upper)));
        ARIADNE_TESTING_PROVE(!possibly(E(!inside, upper)));
        ARIADNE_TESTING_PROVE(unknown(A(outside, upper)));
        ARIADNE_TESTING_PROVE(unknown(E(outside, lower)));
        ARIADNE_TESTING_PROVE(unknown(E(inside, lower)));
        ARIADNE_TESTING_PROVE(definitely(A(inside, upper, lower)));

        // Equal DP intervals do not establish equal termination criteria.
        const Real other_target(exterior);
        const auto other_bounds = other_target.get(dp);
        ARIADNE_TESTING_PROVE(bounds.lower_raw() == other_bounds.lower_raw());
        ARIADNE_TESTING_PROVE(bounds.upper_raw() == other_bounds.upper_raw());
        const auto other_lower = evolver.orbit(initial, other_target, Semantics::LOWER);
        ARIADNE_TESTING_EXPECT_THROWS(std::invalid_argument, (void)A(positive, upper, other_lower));
        ARIADNE_TESTING_EXPECT_THROWS(std::invalid_argument, (void)E(positive, upper, other_lower));
    }

    void test_quantified_hybrid_continuous_nondyadic_interior() {
        const RealVariable x("x"), y("y");
        const DiscreteLocation mode(1);
        ContinuousTimeHybridAutomaton system;
        system.new_mode(mode, OrdinaryDifferentialAlgebraicEquation({dot(x) = 0, dot(y) = 0}));
        HybridContinuousTimeEvolver<ValidatedTag> evolver(system);
        evolver.set_integrator(GradedTaylorSeriesIntegrator(1e-3));
        evolver.configuration().set_maximum_step_size(0.125);
        const auto safe = predicate(RealExpression(x) > -1);
        const auto unknown = [](const ValidatedKleenean& result) {
            return !definitely(result) && possibly(result);
        };

        // The native UPPER path certifies the rounded terminal section.
        // Distinguish rational queries on either side of the effective
        // target even though both lie in its DP rounding interval.
        const Rational endpoint(1, 3);
        const Rational epsilon(0x1p-60_x);
        const Real target(endpoint);
        const Rational inside = endpoint - epsilon;
        const Rational outside = endpoint + epsilon;
        const HybridBoxSet initial(mode, {-0.25_dec <= x <= 0.25_dec, -0.125_dec <= y <= 0.125_dec});
        const auto upper = evolver.orbit(initial, HybridTime(target, 3), Semantics::UPPER);
        ARIADNE_TESTING_PROVE(definitely(A(F(safe, {inside, inside}), upper)));
        ARIADNE_TESTING_PROVE(!possibly(E(F(!safe, {inside, inside}), upper)));
        ARIADNE_TESTING_PROVE(unknown(A(F(safe, {outside, outside}), upper)));
        const auto other_lower = evolver.orbit(initial, HybridTime(Real(outside), 3), Semantics::LOWER);
        ARIADNE_TESTING_EXPECT_THROWS(std::invalid_argument, (void)A(safe, upper, other_lower));
        ARIADNE_TESTING_EXPECT_THROWS(std::invalid_argument, (void)E(safe, upper, other_lower));

        // A certified native LOWER continuation from an uncertain source
        // can reach the same absolute target after different durations.
        // The feasible early-start half has enough time for this formula;
        // the wider, clock-independent y coordinate must not drive refinement.
        const ExactIntervalType x_domain(0, 0.03125_x);
        const ExactIntervalType y_domain(-0.03125_x, 0.03125_x);
        const ExactBoxType domain({x_domain, y_domain});
        auto source = evolver.enclosure(HybridExactBox(mode, RealSpace({x, y}), domain));
        source.set_time_function(evolver.function_factory().create_coordinate(domain, 0u));
        const Rational end(1, 12);
        const auto lower = evolver.orbit(source, HybridTime(Real(end), 3), Semantics::LOWER);
        const Rational duration = end - Rational(3, 128);
        const auto late = F(safe, {duration, duration});
        ARIADNE_TESTING_PROVE(unknown(E(late, lower, {0u, 3u, 0u})));
        ARIADNE_TESTING_PROVE(definitely(E(late, lower, {0u, 3u, 1u})));
        ARIADNE_TESTING_PROVE(!possibly(A(!late, lower, {0u, 3u, 1u})));
        const auto too_long = F(safe, {endpoint, endpoint});
        ARIADNE_TESTING_PROVE(unknown(E(too_long, lower, {0u, 3u, 1u})));
    }

    void test_validated_continuous_orbit() {
        const RealVariable x("x");
        const OrdinaryDifferentialAlgebraicEquation equation({dot(x) = 1});
        const TaylorPicardIntegrator integrator(StepMaximumError(1e-6_pr));
        ContinuousTimeEvolver<ValidatedTag> evolver(equation, integrator);
        evolver.configuration().set_maximum_step_size(0.25);
        evolver.configuration().set_enable_reconditioning(false);
        const auto initial = evolver.enclosure(ExactBoxType({
            {0, 0.125_x}
        }));
        const auto orbit = evolver.orbit(initial, Real(0.5_x), Semantics::UPPER);
        const auto signal = make_continuous_stl_signal(orbit);
        ARIADNE_TESTING_PROVE(signal.domain().lower_bound() == 0);
        ARIADNE_TESTING_PROVE(signal.domain().upper_bound() == Rational(1, 2));
        const auto f = make_function(signal.space(), RealExpression(x));
        const auto mid = signal.evaluate_range(f, Rational(1, 4));
        ARIADNE_TESTING_PROVE(mid.lower_raw() <= 0.25_x);
        ARIADNE_TESTING_PROVE(mid.upper_raw() >= 0.375_x);
        ARIADNE_TESTING_PROVE(mid.lower_raw() > 0.234375_x);
        ARIADNE_TESTING_PROVE(mid.upper_raw() < 0.390625_x);
        const auto third = signal.evaluate_range(f, Rational(1, 3));
        ARIADNE_TESTING_PROVE(Rational(third.lower_raw()) <= Rational(1, 3));
        ARIADNE_TESTING_PROVE(Rational(third.upper_raw()) >= Rational(11, 24));
        ARIADNE_TESTING_PROVE(third.lower_raw() > 0.3125_x);
        ARIADNE_TESTING_PROVE(third.upper_raw() < 0.5_x);
        const RationalInterval window(Rational(1, 8), Rational(3, 8));
        const auto interval = signal.evaluate_range(f, window);
        ARIADNE_TESTING_PROVE(interval.lower_raw() <= 0.125_x);
        ARIADNE_TESTING_PROVE(interval.upper_raw() >= 0.5_x);
        ARIADNE_TESTING_PROVE(interval.lower_raw() > 0.109375_x);
        ARIADNE_TESTING_PROVE(interval.upper_raw() < 0.515625_x);
        const auto box = signal.range(window).bounding_box();
        ARIADNE_TESTING_PROVE(box[0].lower_bound().raw() <= 0.125_x);
        ARIADNE_TESTING_PROVE(box[0].upper_bound().raw() >= 0.5_x);
        const auto at_end = signal.evaluate(Rational(1, 2)).bounding_box();
        ARIADNE_TESTING_PROVE(at_end[0].lower_bound().raw() > 0.484375_x);
        ARIADNE_TESTING_PROVE(at_end[0].upper_bound().raw() < 0.640625_x);

        const STLContinuousMonitorOptions options(Rational(1, 8));
        const auto safe = G(predicate(RealExpression(x) > -1), {0, Rational(1, 2)});
        const auto goal = F(predicate(RealExpression(x) > Real(0.375_x)), {0, Rational(1, 2)});
        const auto lower = evolver.orbit(initial, Real(0.5_x), Semantics::LOWER);
        const auto lower_safe = satisfies(safe, lower, Rational(0), options);
        ARIADNE_TESTING_PROVE(!definitely(lower_safe) && possibly(lower_safe));
        const auto unsafe_terminal = G(predicate(RealExpression(x) < Real(0.375_x)), {0, Rational(1, 2)});
        ARIADNE_TESTING_PROVE(!possibly(satisfies(unsafe_terminal, lower, Rational(0), options)));
        const auto lower_interval = satisfies(predicate(RealExpression(x) > -1), lower, window, options);
        ARIADNE_TESTING_PROVE(!definitely(lower_interval) && possibly(lower_interval));
        const auto lower_margin = robustness(safe, lower, Rational(0), options);
        ARIADNE_TESTING_PROVE(lower_margin.lower_raw() == -FloatDP::inf(dp));
        ARIADNE_TESTING_PROVE(lower_margin.upper_raw() == FloatDP::inf(dp));
        ARIADNE_TESTING_PROVE(definitely(satisfies(safe, orbit, Rational(0), options)));
        const auto partial_safe = G(predicate(RealExpression(x) > -1), {0, Rational(3, 4)});
        const auto partial_unsafe = G(predicate(RealExpression(x) < Real(0.375_x)), {0, Rational(3, 4)});
        const auto partial_goal = F(predicate(RealExpression(x) > Real(0.375_x)), {0, Rational(3, 4)});
        const auto partial_evidence = satisfies(partial_safe, orbit, Rational(0), options);
        ARIADNE_TESTING_PROVE(!definitely(partial_evidence) && possibly(partial_evidence));
        ARIADNE_TESTING_PROVE(!possibly(satisfies(partial_unsafe, orbit, Rational(0), options)));
        ARIADNE_TESTING_PROVE(definitely(satisfies(partial_goal, orbit, Rational(0), options)));
        const auto partial_margin = robustness(partial_unsafe, orbit, Rational(0), options);
        ARIADNE_TESTING_PROVE(partial_margin.lower_raw() == -FloatDP::inf(dp));
        ARIADNE_TESTING_PROVE(partial_margin.upper_raw() < 0);
        const auto incomplete_lower = satisfies(partial_unsafe, lower, Rational(0), options);
        ARIADNE_TESTING_PROVE(!definitely(incomplete_lower) && possibly(incomplete_lower));
        ARIADNE_TESTING_PROVE(definitely(satisfies(safe, orbit, Rational(0))));
        ARIADNE_TESTING_EXPECT_SAME(robustness(safe, orbit, Rational(0)), robustness(safe, signal, Rational(0)));
        ARIADNE_TESTING_EXPECT_SAME(robustness(safe, orbit, Rational(0), STLSmoothSemantics(2)),
                                    robustness(safe, signal, Rational(0), STLSmoothSemantics(2)));
        ARIADNE_TESTING_EXPECT_THROWS(std::invalid_argument,
                                      (void)satisfies(safe, Orbit<LabelledEnclosure>(orbit.initial()), Rational(0)));
        ARIADNE_TESTING_PROVE(definitely(satisfies(goal, orbit, Rational(0), options)));
        const auto margin = robustness(safe, orbit, Rational(0), options);
        ARIADNE_TESTING_PROVE(margin.lower_raw() <= 1);
        ARIADNE_TESTING_PROVE(margin.upper_raw() >= 1.125_x);
        ARIADNE_TESTING_PROVE(margin.lower_raw() > 0.984375_x);
        ARIADNE_TESTING_PROVE(margin.upper_raw() < 1.140625_x);
        const auto atom = predicate(RealExpression(x) > 0);
        ARIADNE_TESTING_PROVE(definitely(satisfies(atom, orbit, window, options)));
        ARIADNE_TESTING_PROVE(definitely(satisfies(atom, orbit, window)));
        const auto uncertain = predicate(RealExpression(x) >= Real(0.3125_x));
        const auto evidence = satisfies(uncertain, orbit, Rational(1, 4), options);
        ARIADNE_TESTING_PROVE(!definitely(evidence) && possibly(evidence));
        ARIADNE_TESTING_EXPECT_SAME(robustness(safe, orbit, Rational(0), STLSmoothSemantics(2), options),
                                    robustness(safe, signal, Rational(0), STLSmoothSemantics(2), options));
        ARIADNE_TESTING_EXPECT_SAME(robustness(atom, orbit, window, STLStandardSemantics(), options),
                                    robustness(atom, signal, window, options));
        ARIADNE_TESTING_EXPECT_SAME(robustness(atom, orbit, window, STLSmoothSemantics(2), options),
                                    robustness(atom, signal, window, STLSmoothSemantics(2), options));

        const auto resumed = evolver.orbit(orbit.final()[0], Real(0.25_x), Semantics::UPPER);
        const auto resumed_signal = make_continuous_stl_signal(resumed);
        ARIADNE_TESTING_PROVE(resumed_signal.domain().lower_bound() == Rational(1, 2));
        ARIADNE_TESTING_PROVE(resumed_signal.domain().upper_bound() == Rational(3, 4));
        const auto zero = evolver.orbit(initial, Real(0), Semantics::UPPER);
        const auto zero_signal = make_continuous_stl_signal(zero);
        ARIADNE_TESTING_PROVE(zero_signal.domain().upper_bound() == 0);

        Orbit<LabelledEnclosure> missing(orbit.initial());
        missing.adjoin_final(orbit.final());
        Bool rejected = false;
        try {
            (void)make_continuous_stl_signal(missing);
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        ARIADNE_TESTING_PROVE(rejected);
        rejected = false;
        try {
            (void)signal.evaluate(Rational(3, 4));
        } catch (const std::out_of_range&) {
            rejected = true;
        }
        ARIADNE_TESTING_PROVE(rejected);
        rejected = false;
        try {
            (void)make_discrete_stl_signal(orbit);
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        ARIADNE_TESTING_PROVE(rejected);
    }
};

int main(int argc, char** argv) {
    ARIADNE_TESTING_SUITE("test_stl_orbit");
    ARIADNE_TESTING_ADD_TEST(Fixture, test_sampled_orbit);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_approximate_time_domain_dispatch);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_single_orbit);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_validated_discrete_orbit);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_validated_orbit_semantics);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_discrete_stl_witness_search);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_quantified_discrete_run);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_discrete_stl_input_witness_search);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_quantified_hybrid_discrete_orbit);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_quantified_hybrid_continuous_upper_orbit);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_quantified_hybrid_continuous_inclusion);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_hybrid_observation_spaces);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_quantified_continuous_run);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_quantified_continuous_rounded_clocks);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_quantified_continuous_path_clock_domains);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_continuous_witness_temporal_refinement);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_quantified_continuous_nondyadic_interior);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_quantified_hybrid_continuous_nondyadic_interior);
    ARIADNE_TESTING_ADD_TEST(Fixture, test_validated_continuous_orbit);
    return Ariadne::Testing::run_logging_suite(ariadne_test_suite, argc, argv);
}
