"""Check Reasoning bindings in the composed Python module."""
import pyariadne_reasoning as a

def test_reasoning_bindings():
    for name in ("make_expression", "NeuroSymbolicEvaluator", "make_function", "load_neural_function",
                 "SatSolver", "SmtSolver", "AugmentedPaving", "LabelledAugmentedPaving",
                 "LabelledAugmentedPaving",
                 "ContinuousReachabilityAnalyser", "SafetyCertificate", "HybridContinuousTimeValidatedEvolver",
                 "HybridBoundedConstraintSet", "HybridSafetyCertificate",
                 "HybridReachabilityAnalyser", "HybridReachabilityAnalyserConfiguration",
                 "ReachabilityAnalyserConfiguration"):
        assert hasattr(a, name), name
    # Binding-level coverage only: C++ regression exercises the snapshots'
    # geometry and ownership; the Release workflows already run the tutorial.
    for attr in ("chain_reach_set", "safe_set"):
        assert hasattr(a.SafetyCertificate, attr)
    assert callable(a.SafetyCertificate.chain_reach_size)
    # The C++ regressions verify actual set, backend and snapshot semantics;
    # this import test verifies the public Python entry points, not the tutorial.
    for method in ("lower_evolve_value", "lower_reach_evolve_values",
                   "lower_reach_value", "upper_evolve_value",
                   "upper_reach_evolve_values", "upper_reach_value",
                   "outer_chain_reach_value"):
        assert callable(getattr(a.ContinuousReachabilityAnalyser, method))

def test_generic_labelled_paving_values():
    """Use generic labelled values from Python without legacy subclass APIs."""
    x = a.RealVariable("x")
    y = a.RealVariable("y")
    space = a.RealSpace([y, x])
    grid = a.Grid(2)

    labelled_grid = a.make_labelled_grid(grid, space)
    assert isinstance(labelled_grid, a.LabelledGrid)
    assert labelled_grid.space().dimension() == 2
    assert labelled_grid.value().dimension() == 2
    assert a.LabelledGrid(grid, space).value().dimension() == 2

    cell = a.GridCell(grid, 0, a.BinaryWord(""))
    original_tree = a.Paving.tree(grid)
    labelled_tree = a.make_labelled_paving(original_tree, space)
    assert isinstance(labelled_tree, a.LabelledPaving)
    assert labelled_tree.value().is_empty()
    labelled_tree.value().adjoin(cell)
    assert labelled_tree.value().superset(cell)
    assert original_tree.is_empty()  # The labelled wrapper owns its backend.
    assert labelled_tree.space().dimension() == 2

    manager = a.RobddManager()
    original_robdd = a.Paving.robdd(grid, manager)
    labelled_robdd = a.LabelledPaving(original_robdd, space)
    assert labelled_robdd.value().is_empty()
    labelled_robdd.value().adjoin(cell)
    assert labelled_robdd.value().superset(cell)
    assert original_robdd.is_empty()

    # Both constructors enforce the ordered space dimension as in C++.
    wrong_space = a.RealSpace([x])
    for create in (lambda: a.make_labelled_grid(grid, wrong_space),
                   lambda: a.make_labelled_paving(original_tree, wrong_space)):
        try:
            create()
        except RuntimeError as error:
            assert "Precondition" in str(error) and "dimension" in str(error)
        else:
            raise AssertionError("Mismatched labelled space dimension was accepted")


def test_hybrid_reachability_analyser():
    """Compute a hybrid reachability result and an infinite-time certificate."""
    x = a.RealVariable("x")
    q = a.DiscreteLocation(0)
    system = a.ContinuousTimeHybridAutomaton()
    system.new_mode(q, [a.dot(x) << (a.Real(a.Rational(3, 8)) - x)])

    evolver = a.HybridContinuousTimeEvolver[a.ValidatedTag](system)
    evolver.set_integrator(a.GradedTaylorSeriesIntegrator(1e-2))
    evolver.configuration().set_maximum_step_size(0.1)
    evolver.configuration().set_maximum_enclosure_radius(1.0)

    analyser = a.HybridReachabilityAnalyser(evolver)
    analyser.configuration().set_maximum_grid_fineness(2)
    analyser.configuration().set_lock_to_grid_time(1.0)
    analyser.configuration().set_lock_to_grid_steps(1)

    def bounded(lower, upper):
        interval = a.RealVariableInterval(
            a.Real(a.Rational(lower[0], lower[1])),
            x,
            a.Real(a.Rational(upper[0], upper[1])),
        )
        return a.HybridBoundedConstraintSet(
            q, a.RealExpressionBoundedConstraintSet([interval], []))

    initial = bounded((5, 16), (11, 32))
    safe = bounded((-2, 1), (2, 1))

    # A finite horizon first checks the evolver/analyser/storage connection.
    reach = analyser.upper_reach(initial, a.HybridTime(a.Real(a.Rational(1, 10)), a.Integer(1)))
    assert reach.size() > 0

    # The certificate checks infinite-time safety, not just bounded reach.
    certificate = analyser.verify_safety(initial, safe)
    assert certificate.proved_safe(), "Hybrid safety could not be proven"
    assert certificate.chain_reach_size() > 0


def test_stl_approximate_orbit():
    x = a.RealVariable("x")
    equation = a.DifferenceAlgebraicEquation([a.next(x) << x / 2])
    evolver = a.DiscreteTimeEvolver[a.ApproximateTag](equation)
    box = a.FloatDPExactBox([(a.FloatDP(1, a.dp), a.FloatDP(1, a.dp))])
    orbit = evolver.orbit(box, a.Integer(2))
    assert len(orbit) == 1
    signal = a.make_sampled_stl_signal(orbit, 0)
    assert signal.size() == 3
    assert signal.time(2) == a.Rational(2)
    formula = a.G(a.predicate(a.RealExpression(x) > a.Real(0)), (0, 2))
    assert a.satisfies(formula, orbit, 0, 0)
    assert a.robustness(formula, orbit, 0, 0).raw().get_d() == 0.25
    smooth = a.STLSmoothSemantics(2)
    assert abs(a.robustness(formula, orbit, 0, 0, smooth).raw().get_d() -
               a.robustness(formula, signal, 0, smooth).raw().get_d()) < 1e-12
    missing = a.F(a.predicate(a.RealExpression(x) > a.Real(0)),
                  (a.Rational(1, 2), a.Rational(1, 2)))
    assert not a.satisfies(missing, orbit, 0, 0)
    interpolated = a.make_continuous_stl_signal(orbit, 0)
    assert a.satisfies(missing, interpolated, 0)
    import unittest
    with unittest.TestCase().assertRaises(IndexError):
        a.make_sampled_stl_signal(orbit, 1)


def test_stl_validated_discrete_orbit():
    x = a.RealVariable("x")
    equation = a.DifferenceAlgebraicEquation([a.next(x) << x / 2])
    evolver = a.DiscreteTimeEvolver[a.ValidatedTag](equation)
    box = a.FloatDPExactBox([(a.FloatDP(1, a.dp), a.FloatDP(2, a.dp))])
    orbit = evolver.orbit(evolver.enclosure(box), a.Integer(2), a.Semantics.UPPER)
    signal = a.make_discrete_stl_signal(orbit)
    assert signal.size() == 3
    assert signal.time(2) == a.Rational(2)
    formula = a.G(a.predicate(a.RealExpression(x) > a.Real(0)), (0, 2))
    assert a.definitely(a.satisfies(formula, orbit, 0))
    result = a.robustness(formula, orbit, 0)
    assert 0.24 < result.lower().raw().get_d() <= 0.25
    assert 0.5 <= result.upper().raw().get_d() < 0.51
    smooth = a.STLSmoothSemantics(2)
    direct = a.robustness(formula, orbit, 0, smooth)
    adapted = a.robustness(formula, signal, 0, smooth)
    assert direct.lower().raw().get_d() == adapted.lower().raw().get_d()
    assert direct.upper().raw().get_d() == adapted.upper().raw().get_d()


def test_stl_validated_continuous_orbit():
    x = a.RealVariable("x")
    equation = a.OrdinaryDifferentialAlgebraicEquation([a.dot(x) << 1])
    evolver = a.ContinuousTimeEvolver[a.ValidatedTag](equation, a.TaylorPicardIntegrator(1e-6))
    evolver.configuration().set_maximum_step_size(0.25)
    box = a.FloatDPExactBox([(a.FloatDP(0, a.dp), a.FloatDP("0.125", a.dp))])
    orbit = evolver.orbit(evolver.enclosure(box), a.Real(1)/2, a.Semantics.UPPER)
    signal = a.make_continuous_stl_signal(orbit)
    assert signal.domain() == (a.Rational(0), a.Rational(1, 2))
    projected = a.STLContinuousOrbitSignal(orbit, a.RealSpace([x]))
    assert projected.domain() == signal.domain()
    assert projected.space().dimension() == 1
    options = a.STLContinuousMonitorOptions(a.Rational(1, 8))
    safe = a.G(a.predicate(a.RealExpression(x) > a.Real(-1)), (0, a.Rational(1, 2)))
    assert a.definitely(a.satisfies(safe, orbit, 0, options))
    margin = a.robustness(safe, orbit, 0, options)
    assert 0.984375 < margin.lower().raw().get_d() <= 1
    assert 1.125 <= margin.upper().raw().get_d() < 1.140625
    atom = a.predicate(a.RealExpression(x) > a.Real(0))
    window = (a.Rational(1, 8), a.Rational(3, 8))
    assert a.definitely(a.satisfies(atom, orbit, window, options))
    result = a.robustness(atom, orbit, window, a.STLStandardSemantics(), options)
    assert 0.109375 < result.lower().raw().get_d() <= 0.125
    assert 0.5 <= result.upper().raw().get_d() < 0.515625
    smooth = a.STLSmoothSemantics(2)
    direct = a.robustness(safe, orbit, 0, smooth, options)
    adapted = a.robustness(safe, signal, 0, smooth, options)
    assert direct.lower().raw().get_d() == adapted.lower().raw().get_d()
    assert direct.upper().raw().get_d() == adapted.upper().raw().get_d()


def test_quantified_stl_orbits():
    x = a.RealVariable("x")
    box = a.FloatDPExactBox([(a.FloatDP(1, a.dp), a.FloatDP(1, a.dp))])
    location = a.DiscreteLocation(1)
    space = a.RealSpace([x])
    mapping = a.DifferenceAlgebraicEquation([a.next(x) << x])
    flow = a.OrdinaryDifferentialAlgebraicEquation([a.dot(x) << 0])
    discrete = a.DiscreteTimeEvolver[a.ValidatedTag](mapping)
    continuous = a.ContinuousTimeEvolver[a.ValidatedTag](flow, a.TaylorPicardIntegrator(1e-6))
    continuous.configuration().set_maximum_step_size(0.125)
    discrete_system = a.DiscreteTimeHybridAutomaton()
    discrete_system.new_mode(location, mapping)
    hybrid_discrete = a.HybridDiscreteTimeEvolver[a.ValidatedTag](discrete_system)
    hybrid_continuous_system = a.ContinuousTimeHybridAutomaton()
    hybrid_continuous_system.new_mode(location, [a.dot(x) << 0])
    hybrid_continuous = a.HybridContinuousTimeEvolver[a.ValidatedTag](hybrid_continuous_system)
    hybrid_continuous.configuration().set_maximum_step_size(0.125)

    seed = discrete.enclosure(box)
    hybrid_seed = a.HybridEnclosure(location, seed)
    hybrid_box = a.HybridExactBox(location, space, box)
    duration = a.Rational(1, 4)
    discrete_end = a.HybridDiscreteTimeTerminationCriterion(a.Integer(0), a.Integer(1))
    continuous_end = a.HybridTerminationCriterion(a.HybridTime(a.Real(duration), a.Integer(2)))
    cases = (
        (lambda semantics: discrete.orbit(seed, a.Integer(1), semantics), 1),
        (lambda semantics: continuous.orbit(continuous.enclosure(box), a.Real(duration), semantics), duration),
        (lambda semantics: hybrid_discrete.orbit(hybrid_seed, discrete_end, semantics), 1),
        (lambda semantics: hybrid_continuous.orbit(hybrid_box, continuous_end, semantics), duration),
    )
    for evolve, horizon in cases:
        upper, lower = evolve(a.Semantics.UPPER), evolve(a.Semantics.LOWER)
        safe = a.G(a.predicate(a.RealExpression(x) > a.Real(0)), (0, horizon))
        assert a.definitely(a.A(safe, upper.history()))
        assert a.definitely(a.E(safe, lower.history()))
        assert a.definitely(a.all(safe, upper.history(), lower.history()))
        assert a.definitely(a.exists(safe, upper.history(), lower.history()))
        assert not a.possibly(a.E(~safe, upper.history(), lower.history()))
        assert not a.possibly(a.A(~safe, upper.history(), lower.history()))
        options = a.STLSignalFamilyMonitorOptions(0, 0, 0)
        unresolved = a.E(safe, upper.history(), lower.history(), options)
        assert not a.definitely(unresolved) and a.possibly(unresolved)

    witness_defaults = a.STLDiscreteWitnessSearchOptions()
    family_defaults = a.STLSignalFamilyMonitorOptions()
    assert witness_defaults.maximum_depth == family_defaults.maximum_refinement_depth
    assert witness_defaults.maximum_boxes == family_defaults.maximum_witness_candidates

    lower = discrete.orbit(seed, a.Integer(1), a.Semantics.LOWER)
    witness = a.find_discrete_stl_witness(a.truth(), lower, 1, 0)
    assert witness is not None
    assert len(witness.seed) == 2 and len(witness.terminal) == 2
    assert witness.terminal_parameters.dimension() == 1
    assert a.find_discrete_stl_witness(a.truth(), lower, 1, 0,
                                      a.STLDiscreteWitnessSearchOptions(0, 0)) is None


if __name__ == "__main__":
    test_reasoning_bindings()
    test_generic_labelled_paving_values()
    test_hybrid_reachability_analyser()
    test_stl_approximate_orbit()
    test_stl_validated_discrete_orbit()
    test_stl_validated_continuous_orbit()
    test_quantified_stl_orbits()
