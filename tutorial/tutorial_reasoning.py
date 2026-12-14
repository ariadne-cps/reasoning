#!/usr/bin/env python3
"""Verify an infinite-time safety property for a one-dimensional contraction.

The same example is exercised by the C++ tutorial and test_verify_safety.cpp.
"""

from pyariadne_reasoning import (
    ContinuousReachabilityAnalyser,
    GradedTaylorSeriesIntegrator,
    Rational,
    Real,
    RealExpressionBoundedConstraintSet,
    RealSpace,
    RealVariable,
    RealVariableInterval,
    OrdinaryDifferentialAlgebraicEquation,
    ContinuousTimeEvolver,
    ValidatedTag,
    dot,
    TaylorPicardIntegrator,
    FloatDPExactBox,
    FloatDP,
    dp,
    Semantics,
    RealExpression,
    G,
    predicate,
    satisfies,
    robustness,
)


def exact_real(numerator, denominator=1):
    """Use exact rational bounds instead of binary floating-point literals."""
    return Real(Rational(numerator, denominator))


def verify_contracting_system_safety():
    x = RealVariable("x")

    # Dynamics: x' = 3/8 - x; all trajectories converge to x = 3/8.
    field = OrdinaryDifferentialAlgebraicEquation([dot(x) << (exact_real(3, 8) - x)])
    integrator = GradedTaylorSeriesIntegrator(1e-2)
    evolver = ContinuousTimeEvolver[ValidatedTag](field, integrator)

    analyser = ContinuousReachabilityAnalyser(evolver)
    analyser.configuration().set_maximum_grid_fineness(2)

    # Initial: 5/16 <= x <= 11/32. Safe: -2 <= x <= 2.
    state_space = RealSpace([x])
    initial = RealExpressionBoundedConstraintSet(
        [RealVariableInterval(exact_real(5, 16), x, exact_real(11, 32))],
        [],
    ).euclidean_set(state_space)
    safe = RealExpressionBoundedConstraintSet(
        [RealVariableInterval(exact_real(-2), x, exact_real(2))],
        [],
    ).euclidean_set(state_space)

    # This is an infinite-time verification, not just finite-time reachability.
    certificate = analyser.verify_safety(initial, safe)
    if not certificate.proved_safe():
        raise RuntimeError("Safety could not be proved (possibly indeterminate)")

    # The owning generic snapshot exposes the same chain-reachable cells
    # without the legacy labelled-paving subclass, as in the C++ tutorial.
    cells = certificate.chain_reach_size()
    if cells == 0:
        raise RuntimeError("Safety certificate has an empty chain-reachable set")

    print("Infinite-time safety verified.")
    print(f"Chain-reachable grid cells: {cells}")
    return certificate


def monitor_bounded_safety():
    # Physical time is selected from the continuous orbit, not from options.
    x = RealVariable("x")
    flow = OrdinaryDifferentialAlgebraicEquation([dot(x) << 1])
    picard = TaylorPicardIntegrator(1e-6)
    evolver = ContinuousTimeEvolver[ValidatedTag](flow, picard)
    evolver.configuration().set_maximum_step_size(0.25)
    seed = evolver.enclosure(FloatDPExactBox([(FloatDP(0, dp), FloatDP("0.125", dp))]))
    orbit = evolver.orbit(seed, Real(1) / 2, Semantics.UPPER)
    property_formula = G(predicate(RealExpression(x) > Real(-1)), (0, Rational(1, 2)))
    print("Bounded STL satisfaction:", satisfies(property_formula, orbit, 0))
    print("Standard robustness:", robustness(property_formula, orbit, 0))


if __name__ == "__main__":
    verify_contracting_system_safety()
    monitor_bounded_safety()
