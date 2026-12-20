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

All destination publication is serialised by one analyser-local mutex
covering the complete adjoin operation, not just backend node mutation.
SubdivisionPaver reads the target grid before the backend acquires its
mutation lock; BinaryTreePaving can concurrently replace its root cell
and Grid handle when growing the primary extent. Hybrid storage has the
additional unprotected location lookup/insertion. A common lock also
covers potentially shared destination storage and preserves incremental
covered-region pruning. Cell orbit evolution remains parallel; numerical
paving and publication are serialised. This is a correctness-first choice,
not a globally thread-safe paving API. Each lane uses an evolver clone;
its shared internals must not be reconfigured during an analysis.
Continuous Tree/ROBDD geometry and repeated primary-cell expansion under
parallel scheduling are checked by `test_parallel_reachability`;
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

## Signal Temporal Logic on validated discrete orbits

`make_discrete_stl_signal(orbit)` snapshots the initial, reach and final
enclosures of an ordinary discrete orbit and groups all pieces by their
absolute integer clocks, rather than by their storage order. The domain
must be consecutive, starting at the initial clock and ending at a common
final clock; missing steps, non-singleton or non-integral clocks, and
inconsistent spaces are rejected. Resumed orbits retain their absolute
clock. The direct overloads `satisfies(formula, orbit, time)` and
`robustness(formula, orbit, time[, semantics])` use this discrete adapter.

The observed variables are the ordered state and auxiliary space.
The state-set query encloses the union of pieces at a step by a box;
the scalar observation oracle instead evaluates the composed function
on each original enclosure using `Enclosure::range_of` and takes the
hull of the resulting scalar intervals. This preserves intra-enclosure
dependencies (including auxiliary outputs) and avoids hulling independent
pieces before nonlinear predicate evaluation. No cross-time correlation
is asserted. Satisfaction is three-valued; the robustness interval
encloses the objective for every represented trajectory.

The caller must supply a complete enclosure family for the intended
trajectory set. In particular, proving a property for all initial
conditions requires an UPPER orbit covering the whole requested horizon.
Orbit stores the generating semantics, but it does not certify coverage; checking clock
contiguity is not a certificate of coverage of all initial conditions.
LOWER or manually assembled orbits cannot be interpreted automatically
as a proof for the complete initial set. ## Signal Temporal Logic on validated continuous orbits

`make_continuous_stl_signal(orbit)` snapshots a complete ordinary
continuous orbit and provides a rigorous point and interval observation
oracle in absolute physical time. Its finite domain is determined by the
certified singleton initial and common final clocks; uncertain endpoints
are rejected rather than rounded to arbitrary instants. The union of
outer clock ranges must have no temporal gaps. This structural test does
not certify coverage of all trajectories: as for the discrete adapter,
the caller must supply a complete enclosure family over the entire
domain (UPPER evolution for all initial conditions).

Each query selects all pieces whose certified clock ranges intersect
the requested time window. A copy of each selected enclosure is
restricted by a constraint on its absolute clock, with non-dyadic
rational endpoints rounded outwards. The parameter-domain contractor
preserves the original state, time, auxiliary and existing constraint
maps. Only proven-empty sections are discarded. Scalar observations
are evaluated on the resulting enclosure maps before their ranges are
hulled. This avoids replacing a time section by the entire reach tube.
If contraction cannot narrow a section, a wider valid enclosure is
returned; no witness is inferred from an intersection alone.

Both ordinary validated evolution paradigms return the same
`Orbit<LabelledEnclosure>` type. Direct `satisfies(formula, orbit, time)`
and `robustness(formula, orbit, time[, semantics])` select the monitor from
`orbit.time_domain_type()`, not from the presence of numerical options. An
optional `STLContinuousMonitorOptions` affects continuous monitoring only;
discrete monitoring is unchanged. An interval of start times (a pair in
Python) is supported only for continuous validated orbits. Direct validated
monitoring rejects an unspecified domain; explicitly selected adapters may
still be used for unannotated manual orbits, subject to their structural
checks. They reject contradictory declared domains even at zero horizon.
The selected approximate trajectory of a continuous orbit is interpreted
as a piecewise-linear interpolant, not as a certified solution; discrete
and unannotated approximate collections use recorded samples. Explicit
interpolation of recorded samples remains available as a separate adapter.
### Computational paradigm versus generating semantics

The computational paradigm and the generating set semantics are independent.
An approximate orbit has `Semantics::NONE` by design: it represents numerical
trajectories, not validated upper or lower enclosures. Direct STL monitoring
of a selected approximate trajectory remains meaningful and returns `Bool`
for satisfaction and `FloatDPApproximation` for standard or smooth
robustness. These are estimates on the numerical trajectory (or its
specified interpolant), not certificates for the original system. In
particular, approximate robustness can be used as an objective for
controller optimisation. Approximate queries retain the complete-horizon
requirement of their monitor.

Only the validated orbit overloads interpret UPPER, LOWER and NONE as
generating set semantics. A validated orbit with NONE has no declared
generating guarantee: direct satisfaction is indeterminate and direct
robustness is the entire extended-real interval. Explicit signal adapters
can still inspect its enclosure envelope, without certifying the target
system. NONE must not be used as a paradigm-independent reason to suppress
STL results. No separate APPROXIMATE semantics is needed.

This distinction also applies to the planned hybrid orbit monitoring;
it does not itself define hybrid clock or jump semantics.

### Conservative interpretation of validated orbit evidence

The direct validated `satisfies` overloads report conservative evidence for
universal satisfaction of the target family on the requested finite horizon.
They do not introduce general quantified STL operators.

* UPPER: the caller must supply coverage of a nonempty family over the
  observed domain. The validated STL monitor treats missing temporal
  observations as unknown and retains decisive evidence from the known
  prefix. A uniformly true or uniformly false aggregate verdict is
  sufficient for the corresponding verdict, even if the requested
  horizon extends beyond the orbit. A single wholly violating UPPER piece is not
  a counterexample: its reachable witness may be spurious. Mixed or
  inconclusive aggregate evidence remains indeterminate.
* LOWER: a bounded terminal enclosure retains a reachable witness at its
  certified singleton final clock. At a single start time the monitor may
  refute a state formula at that clock, or an Always of a state formula
  whose closed delay interval contains that clock, if the entire terminal
  enclosure violates the state formula. Each terminal is inspected
  individually. This refutation requires the query start and complete
  requested horizon to lie within the witnessed orbit: a final enclosure
  does not certify continuation beyond that clock. It never certifies
  universal truth from LOWER.
  Other formulae and nonsingleton start-time windows are indeterminate.
  A violating reach enclosure before the terminal could refute prefix
  safety, but without an extension certificate it does not establish a
  counterexample among complete trajectories. No such prefix-specific
  verification API or general cross-time witness composition is provided yet.
* NONE (validated orbits only): no generating semantics is known, so
  direct satisfaction is indeterminate even if the envelope is uniformly
  true or false.

Direct standard and smooth robustness enclose the per-trajectory objective
under the same UPPER coverage premise; LOWER and NONE return the entire
extended-real interval, not a purported bound on the target family inferred
from selected witnesses. Explicit `make_discrete_stl_signal` and
`make_continuous_stl_signal` adapters remain envelope-level operations for
all three origins; their numerical values do not automatically certify
the underlying system. Invalid queries, structural defects in an orbit
and numerical errors remain errors. A valid query with an insufficient
observation horizon is handled by the STL monitor: standard robustness
retains one-sided bounds, while validated smooth robustness is entire.
The direct overloads first perform envelope monitoring and then interpret
the result according to the generating metadata. The tests for ordinary
discrete and continuous UPPER orbits cover decisive and inconclusive
partial-horizon results; LOWER retains its conservative terminal-witness
restriction.
Smooth robustness remains the finite relative-delay grid objective, not a
certified smooth extremum over all physical times. Standard validated
monitoring uses time cells and point witnesses as in STL. Hybrid clocks and
discontinuities require a separate semantics and are not accepted by these
ordinary adapters.


### Validated path quantification

For an evolution result with retained native evidence, use
```cpp
A(specification, orbit);
E(specification, orbit);
A(specification, upper, lower);
E(specification, upper, lower);
```
The quantifiers evaluate at the evolution origin. Temporal shifts and
required horizons are expressed in the specification; no separate clock
or duration argument is supplied. Reasoning reads the native history
internally. The two-orbit form requires the same physical family and
termination, with UPPER first and LOWER second. Missing evidence yields
indeterminacy. Python uses the same signatures. Ordinary discrete LOWER
provenance search is available as `find_discrete_stl_witness(specification, orbit)`.
