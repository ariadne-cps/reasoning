# Reachability implementation notes

## Neural symbolic expansion

Reasoning exposes the Neuro-Symbolic API through its umbrella header and
composed Python module. Use `make_expression(snapshot, space)` from
`neuro-symbolic/expression.hpp` for explicit expansion into native
expressions, including when preparing formulas for SMT. For ordinary
system evolution and reachability, a retained neural Function can instead
be constructed with `make_function(snapshot)` or
`load_neural_function(directory)` and applied to symbolic arguments.
See [Neuro-Symbolic](https://github.com/ariadne-cps/neuro-symbolic)
and [Neural Function](https://github.com/ariadne-cps/neural-function)
for their respective numerical and symbolic contracts.

## Augmented paving migration

The canonical `AugmentedPaving` is defined in `paving` and its rendering adapter
in `drawing`. `LabelledGrid`, `LabelledMapping`, `LabelledAugmentedPaving`
and the labelled rendering adapter are defined in `labelled`. The hybrid
paving, lazy auxiliary mapping, and hybrid drawing adapter live in `hybrid`.
Enclosure-to-augmented-paving conversions are implemented in `evolution`.

Reasoning now contains only analysis-related components: analyser traits,
reachability analysers, system-to-auxiliary-mapping adapters, and orbit
specializations. Callers should directly include the appropriate module
header. No legacy forwarding headers or `Storage` aliases are provided.

## Experimental parallel cell evolution in reachability

The continuous and hybrid reachability analyser template instantiations can
evaluate distinct input cells concurrently inside
`_adjoin_upper_reach_evolve`. It is opt-in through the shared
`ThreadManager` concurrency setting (zero retains the serial path); the
analyser uses at most eight lanes, with the calling thread participating.
Reach and evolved enclosures are adjoined **incrementally** to the shared
destination pavings. This preserves covered-region pruning and avoids
intermediate per-worker pavings. Input cells are snapshotted before scheduling,
so the set can alias an output. Tasks join before the next time step;
the caller's floating-point rounding is installed per lane, and exceptions
propagate after join.

Continuous storage delegates concurrent mutation to the backend's paving
locks. Hybrid storage additionally owns a location-indexed map whose lazy
insertion is not protected by the per-location paving locks. A shared mutex
therefore serialises complete hybrid adjoin operations (including location
lookup and insertion) while separate cell orbits can still evolve in parallel.
This is a correctness-first choice; hybrid paving itself is not made globally
thread-safe by the analyser's private mutex. Each lane uses an evolver clone;
its shared internals must not be reconfigured during an analysis.
Continuous Tree/ROBDD geometry is checked by `test_parallel_reachability`;
hybrid serial/parallel geometry is checked by
`test_hybrid_reachability`. For whole-analysis continuous timing,
`benchmark_infinite_time_reachability` already accepts `--concurrency`.
Lock contention can differ by backend, and no speedup is claimed without
measurement.

## Signal Temporal Logic on finite approximate orbits

The STL module is a direct dependency of Reasoning, independent of
Evolution. The adapters in `reasoning/stl_orbit.hpp` snapshot the recorded
points of an orbit, preserve their exact dyadic timestamps as rationals,
and retain the ordered variable space. A collection of approximate
trajectories requires an explicit trajectory index, including for
`satisfies(formula, orbit, time, trajectory)` and
`robustness(formula, orbit, time, trajectory)`. These overloads implement
sampled semantics and make no claim between samples. Smooth robustness
uses the same sampled objective as STL.

Use `make_continuous_stl_signal(orbit, trajectory)` to select explicitly
the piecewise-linear interpolant and the continuous monitoring interface.
This interpolation describes a numerical curve, not a rigorous enclosure
of the solution of the original differential equation. It must not be used
as a proof of continuous-time safety. The snapshot owns its observations;
subsequent orbit mutations do not alter it. The finite domain and complete
formula horizon are enforced by the STL monitor. An unlabelled single
orbit requires an explicit coordinate space.

Validated orbits require a different adapter: the temporal queries must
enclose the entire intended family at each requested instant or time
interval. Neither an unlabelled union of reachable states nor a sampled
interpolant certifies this contract.
