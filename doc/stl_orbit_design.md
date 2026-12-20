# Quantified STL orbit design

## Common parameter witness search for ordinary discrete LOWER

Reasoning consumes the native discrete trajectory evidence from Evolution.
The monitor, not the numerical evolver, performs a bounded breadth-first
search over terminal parameter boxes of uninterrupted LOWER candidates.
Each attempted box must first pass Evolution's common-prefix feasibility
audit. Then a private discrete signal evaluates every state/auxiliary
observation on the corresponding prefix of that same box. Reuse the
existing validated STL formula monitor, including its nested temporal
operators; do not combine independently selected states or witnesses.
The signal retains references to the run and stores only prefix boxes.

The query uses absolute integer clocks and a full relative run horizon.
Require the whole conservative formula horizon to be available, and
verify the native clock and observed space of each candidate. The
result identifies its original candidate and one nonempty terminal box
for which the formula is definitely true, conditional on the physical
source and numerical image contracts. Negating the formula can search
for a counterexample. A lack of a witness, including an exhausted budget,
never proves universal satisfaction or existential falsity.

The search starts from each terminal reduced domain and refines along
the widest coordinate without changing the genealogy. It permits
refinement even when feasibility is unproved, skips definitely false
feasible boxes and handles singleton domains without further splitting.
The maximum number of inspected boxes and maximum depth are explicit.
The initial candidate audit is repeated by the existing feasibility
query at each attempt; caching or an incremental audit can be considered
if profiling warrants it. This is intentionally a sufficient,
incomplete box-based search, not a general satisfiability solver.

The existing Orbit adapters and their legacy semantics are unchanged.
Full quantifier aggregation, UPPER branch-sensitive monitoring, and
continuous/hybrid evidence remain separate tasks.

Regressions cover a sign-flipping equation, nested temporal
observations, work limits, incomplete horizons, unsupported UPPER
sources, singleton boxes, and a current-input auxiliary correlated
with the next state of an inclusion.

## Delegation to the STL family monitor

The ordinary discrete LOWER adapter now implements STL's native witness
candidate and signal-family interfaces privately. Certification and splitting
remain numerical operations in Reasoning/Evolution; breadth-first scheduling,
formula satisfaction and shared work limits are provided solely by STL's
find_signal_witness. The returned provider handle recovers the original
candidate identity and exact terminal parameter box. The adapter borrows the
run only for the synchronous search and does not expose a dangling oracle.
The existing public function, full-horizon requirement and work-limit field
order are preserved. No outer coverage or universal conclusion is added.

## Native discrete path quantifiers

The public all/exists (and A/E) overloads accept one native discrete run,
its full relative horizon and an absolute integer query time. They retain
the full-formula-horizon restriction of the native witness query. They
reuse the STL family monitor for both quantifiers. A LOWER run contributes
only feasible witness candidates; a UPPER run contributes only outer cover
pieces, after the Evolution horizon audit and absolute-clock and label
checks. A run is not an existence proof merely because it is UPPER.
An absent terminal or NONE semantics gives no coverage. Evolution assigns
NONE to arbitrary callback runs, irrespective of their scheduling policy.

The UPPER adapter enumerates terminal-to-seed paths lazily. Initial
subdivision ancestors do not introduce extra samples. At an accepted
recombination it follows each recorded source independently and uses that
source's observation at the common tick, followed by the shared outer
suffix. Thus a physical path has a covering sequence without claiming that
all combinations of its enclosed states are realizable. Definitely empty
paths may be discarded. A complete traversal covers the target family
under the source and native numerical contracts; an interrupted traversal
or an exhausted STL cover budget proves no absence. The adapter borrows
checkpoint enclosures, not the flattened Orbit, and never modifies them.
The number of possible paths can grow with recombination; the STL budget
limits visited nonempty cover pieces, not the preliminary history audit.

The regression distinguishes a split sign-flipping map from an unsplit
pointwise hull, exercises a shared recombination suffix, both directions
of the quantifiers, exact cover budget boundaries, incomplete horizons,
and opaque callbacks with NONE semantics. Independent
UPPER and LOWER runs are not automatically treated as one physical family;
that requires an explicit common-source contract. Continuous and hybrid
adapters remain separate work.

## Native continuous UPPER path coverage

The continuous A/E overloads rely on the numerical guarantees of the
validated continuous evolver. Evolution owns the coverage guarantees of
its initial admission, flow and endpoint enclosures, reconditioning and
recombination; Reasoning checks whether the retained native history
provides sufficient temporal coverage for the requested formula. No
additional caller-supplied numerical contract is required. UPPER
coverage does not itself establish physical nonemptiness.

The native history is audited for compatibility of absolute clock ranges
with native relative ticks, positive accepted flow durations, reach-clock coverage of each step,
same-clock reconditioning and recombination, and terminal horizons at
least as long as requested (UPPER can round the duration outward). The
query uses an exact rational absolute clock and a relative horizon. The
adapter follows terminal provenance back to each admitted initial chart,
keeping only the reach pieces of that path. Each recombined suffix is
shared logically with every source prefix. The established continuous
observation adapter is reused on a temporary per-path Orbit, not on the
flattened full run. The STL monitor controls the lazy enumeration budget
and the continuous temporal evaluation. The preliminary audit is not
bounded by the cover budget. A full cover certifies universal truth or
existential falsity, not physical existence.

## Rounded ordinary continuous clocks

An endpoint clock enclosure need not be a singleton. The ordinary native
UPPER audit uses Evolution's clock-compatibility and step-coverage checks,
also used for LOWER candidates. For an initial clock range [l,u] and a
certified relative duration d, the common physical domain is [u,l+d],
when nonempty. This uses the native duration, not a rounded endpoint
chosen from a numerical enclosure. Without native duration evidence the
standalone orbit oracle conservatively uses the initial upper bound and
the earliest final lower bound. Original state-time maps are retained
and each observation uses all intersecting reach and endpoint charts.
A scalar observation without nonempty sections returns unbounded
evidence; no arbitrary time or state is chosen. Discrete clocks and
hybrid native horizon certification are unchanged.

The root's possible domain [l,u+d] is only a necessary query bound.
It must not be used as the STL oracle's certified domain, nor must the
root's common domain be imposed on every individual path. At each
admitted source, intersect its clock range with the root range. UPPER
must certify the complete formula window on every cover path; LOWER
needs only one complete feasible path. For LOWER the clock evaluation
may also use the certified source parameter box, without restricting
any reached chart. Path endpoint clocks, including recombined suffixes,
must be compatible with the path-local initial range. If a cover path
cannot certify the requested window, the cover is incomplete; if a
witness cannot certify it, the witness is unavailable. Neither implies
falsity. Source refinement is driven by both feasibility and temporal precision.
For a query window [q0,q1] and a certified relative duration d, a
candidate's initial clock must lie in [q1-d,q0]. Even a feasible source
can be subdivided when its clock bound overlaps but is not contained in
that window. Test parameter directions for a strict reduction of
temporal excess or, with equal excess, clock width. Retain promising
children, prefer the direction with the best child bound, and stop if
no immediate progress is certified. Disjoint initial clock bounds are
pruned. This is an incomplete witness-search heuristic, not a proof of
nonexistence; it avoids endlessly bisecting an uncertain constant clock.
Only the initial clock is restricted. No numerical flow chart is
restricted or recomputed. STL's candidate and depth budgets remain
authoritative.

The observation oracle exposes observation_domain() as the outer hull
of the retained numerical clock ranges, separately from domain(),
which remains the common physical domain for STL evaluation. The hull
does not assert coverage, feasibility or existence at any particular
time. Regression cases widen the root clock independently of the
admitted paths and then widen one path's clock, checking both
quantifiers and paired evidence. A further regression uses a genuinely
state-dependent clock and a wider clock-independent parameter: source
feasibility alone cannot certify the query, whereas one clock-directed
bisection yields a witness. Zero refinement depth or an exhausted
candidate budget must remain inconclusive.

Regression cases cover unsplit versus split sources, shared suffixes,
cover budgets, out-of-horizon queries, zero duration
and the initial absence of continuous LOWER witnesses in that checkpoint.
No LOWER feasibility or trajectory correlation is inferred from individual
reach or endpoint enclosures.

## Single producer semantics

Native discrete and continuous monitoring consume the producer's Semantics.
Reasoning does not classify numerical producers by equation or inclusion,
and requires no additional image-contract selector. Discrete common-prefix
feasibility remains an Evolution operation; the adapter consumes its
result without inspecting the numerical producer category. Tests verify
that generic callbacks scheduled as either UPPER or LOWER cannot produce
certified quantified evidence when the actual result semantics is NONE.

## Continuous LOWER whole-path witnesses

Evolution now supplies complete native LOWER path candidates and a
constructive feasibility query on their admitted source boxes. Reasoning
adapts each candidate to the continuous STL witness interface. A successful
source-box certificate establishes existence of a physical continuation
within the whole native path. The observation oracle retains all reach
pieces and the terminal enclosure of that path. No independent selection
of reached states and no unproved common parameter restriction is used.
STL controls witness search, formula evaluation and all budgets.

Refinement is limited to source feasibility: subdividing a source box does
not narrow already computed continuous flow tubes. Once feasibility is
certified, an inconclusive formula on the whole path remains inconclusive
unless separate tighter evolution evidence is available. The public A/E
interfaces are unchanged; LOWER may now establish E true or A false,
not universal truth or existential absence. The regression covers a
complete split path, a path-specific temporal property, exhausted budgets,
short horizons, early termination, zero duration and constrained sources.

## Discrete hybrid Orbit quantifiers

The discrete hybrid overloads accept an Orbit retaining the native
HybridDiscreteEvolutionRun, its relative integer horizon and an absolute
query index. Evolution supplies canonical horizon paths and source witness
feasibility; Reasoning adapts them to the unchanged STL discrete signal
family interfaces. Initial admission is not an extra sample, and each
progression or reset contributes one tick. Alternative paths are not
flattened into independent time-section hulls. UPPER blocked branches
conservatively prevent complete coverage; LOWER paths with certified
whole-source transitions can establish existence independently.

This first hybrid observation adapter requires a common ordered real
state/auxiliary space on the observed path. A path with incompatible
labels prevents UPPER coverage or is skipped in LOWER witness search.
Location/event predicates and heterogeneous observation spaces are not
implemented here. Refinement of a seed establishes feasibility but does
not restrict already computed reset or progression images. No additional
semantics or producer contract is required. Tests cover competing resets
and progressions, initial admission, cover/witness budgets, stopped
paths and missing native genealogy.

## Continuous hybrid UPPER Orbit quantifiers

The physical-time overloads accept Rational horizon and query time on
an Orbit retaining its HybridContinuousEvolutionRun. Evolution streams
native horizon paths, including recombination provenance. Reasoning
converts each path's checkpoints, local reach contributions and chosen
final to labelled enclosure observations, reusing the existing continuous
clock-section oracle. At a jump both pre- and post-reset observations are
retained conservatively at the same physical time. No interpolation across
resets or existential inference from an outer chart is used. Contributions
shared by multiple outgoing branches can widen the path oracle, never
narrow it. Incompatible state/auxiliary spaces or incomplete observations
prevent a complete cover. The same STL cover budget applies to paths.

This increment implements UPPER only. Native LOWER crossing evidence can
lack the preceding flow tube, so a separate Evolution change is required
before certifying continuous hybrid witnesses. Tests exercise split versus
unsplit coverage, the cover budget, an urgent reset at the initial clock,
physical-time horizon queries, premature stops and zero duration.

## Continuous hybrid LOWER Orbit quantifiers

Use the same physical-time observation oracle for native continuous hybrid
UPPER covers and certified LOWER paths. Evolution supplies the complete
path visitor and constructive source feasibility; Reasoning performs no
numerical event admission. The LOWER adapter implements STL witness
candidates, with source-box refinement only for feasibility. It does not
restrict later charts or infer existence from a union of outer sections.
Incompatible observation spaces and incomplete clock coverage cannot
certify a witness. Both sides of a reset remain conservative observations
at its physical time; no left/right point convention is selected.

The existing public overloads now accept both producer semantics; LOWER
can prove existential truth and refute universal truth, not prove a
complete outer cover. Tests preserve the UPPER regressions and cover
split LOWER paths, duality, witness budgets, reset and stopped paths,
zero duration and the independently certified no-jump and optional-reset
continuations of a bounded-input inclusion. Tighter flow evidence,
heterogeneous observation spaces and combined UPPER/LOWER results remain
separate work.

## Paired UPPER and LOWER evidence

All four native path adapters now have paired A/E and all/exists overloads.
The two supplied results retain their producer semantics and are explicitly
paired as evidence about the same physical target family. A complete UPPER
cover can prove A true or E false; a certified LOWER witness can prove A
false or E true. Each query delegates to the existing single-result monitor
on each input. A definite result dominates indeterminate evidence, while
opposite definite results are inconsistent and raise logic_error. No
intersection of enclosures or logical AND/OR of truth values is used.

The API expects UPPER first and LOWER second; inconsistent roles and
observable initial metadata are rejected. A caller must use the same
physical model, initial family and intended termination; equal initial
clocks and spaces alone do not prove this. Independent numerical settings
(e.g. subdivision and proof budgets) are allowed. There is no additional
semantics selector and no change to Evolution or STL. Tests use the same
physical model for each pair, cover both proof directions and exhausted
budgets, and intentionally pair contradictory maps to exercise the error
path. This is aggregation of independent evidence, not a new numerical
certificate for a path.

### Correction: combine providers, not truth values

The preceding implementation combined two independently evaluated truth
values. This duplicated STL's existing proof logic and introduced a
contradiction diagnostic outside the common-family precondition. Replace
it with one internal SignalFamilyInterface adapter that forwards only
visit_cover to the UPPER provider and visit_witness_candidates to the
LOWER provider. Single-result and paired queries now share the same
provider construction and validation. Discrete horizon evidence is owned
by its provider. Each paired query invokes STL once; proof ordering,
short-circuiting, budgets, negation and three-valued conclusions remain
entirely in STL. A missing provider gives no evidence, not an empty family.
The caller still must pair results of the same physical family; metadata
checks cannot establish model equivalence. Remove the deliberate
cross-model contradiction test (outside that contract), preserve all
valid-family regressions, and add independent cover/witness budget tests.

## Python native-orbit quantification

The Python bindings use the formatted STL dependency and matching shared
holders for the two Reasoning signal adapters. The A/E and all/exists
functions accept either an individual validated Orbit or an UPPER/LOWER
pair, the relative horizon, the absolute query time and the existing STL
options. Python dispatches on the Orbit time domain: integer arguments
for discrete clocks, exact rational or integer arguments for physical
time. For ordinary orbits the binding retrieves the retained native run;
no new Evolution binding or reconstructed history is required. Hybrid
orbits use the existing native Orbit overloads. Missing native history
cannot certify a result; paired roles and domains must match. The paired
C++ common-physical-family precondition is unchanged. No logical proof
algorithm is added to Python or Reasoning. The discrete provenance search
also exposes its options and witness seed/terminal identifiers (tree node
and entry index) and common parameter box, returning None on failure.
A composed-module integration test covers the four paradigms, both proof
directions, paired evidence, exhausted budgets and the discrete witness.

## Named observation spaces across hybrid modes

For symbolic STL formulas, use their named variables as a common ordered
observation space, rather than requiring identical full state/auxiliary
spaces across modes. In each numerical chart, compose the scalar margin
with a coordinate projection by variable identity before evaluating its
validated range. The original numerical maps, constraints and clock
sections remain intact. Extra local coordinates and changes in ordering
are therefore harmless, without replacing the state by independent
coordinate intervals for scalar evaluation.

The continuous oracle also supports an explicit ordered projection in
C++ and Python; its original one-argument constructor still checks
identical spaces. A formula containing any positional atom instead keeps
the full initial ordered space and requires each chart to match it exactly.
A missing named variable prevents that path from supplying a certificate,
even if the variable would only be queried at a time when it is present;
no convention for undefined variables or event/location predicates is
introduced. For UPPER an incompatible path prevents complete coverage;
LOWER can still use other compatible witnesses. Constant formulas have
no named observation requirements. Tests exercise additional target-mode
auxiliary variables on urgent resets in both hybrid paradigms, both
quantifiers, missing names and positional atoms. Existing paired and
single-result Python entry points automatically use the same adapters.

## Default witness-search budgets

Reasoning's discrete provenance-search options inherit the witness count
and refinement depth from STLSignalFamilyMonitorOptions. The Python
constructor uses the same C++ defaults. No separate arbitrary cap is
introduced by the adapter. Explicit finite bounds still limit the search;
without them, unresolved refinements can be expensive or fail to terminate
in practice. STL's continuous evaluation budget is likewise unrestricted
by default; the numerical time partition remains unchanged.


## History-facing quantification

Application-level quantifiers accept an Orbit, or UPPER and LOWER
orbits of the same physical family, with optional monitor budgets only.
The original producer termination and native path are used internally.
OrbitHistory is retrieved internally. Explicit-clock native quantifier
overloads and their internal header have been removed. Python uses the
same orbit-facing overloads, including discrete provenance search.

Continuous history monitoring starts at elapsed time zero. An uncertain
admitted source clock [a,b] maps a relative query [l,u] to the enclosing
absolute interval [a+l,b+u]. This deliberately forgets clock correlation
and may widen observations, but cannot select independent physical witnesses.
The ordinary certified duration is the lower bound of the requested Real;
for hybrid paths it is the lower bound of the absolute termination minus the
latest admitted source time. An unsupported, incomplete or too-short path
cannot prove a full-horizon formula. Effective non-dyadic termination may
leave a conservative gap at the exact requested endpoint. This is separate
from the native proof that a rounded hybrid final represents the target.

Paired histories reject provably different termination times, discrete
indices, and hybrid jump limits or terminating-event sets. Overlap of
bounds for effective Real targets is not proof of equality; the caller
must still supply the same physical family and termination criterion.
The uncertain-start regression exercises the history-facing API across
the full relative ordinary duration, including both evidence channels.

## Orbit-facing public interface

The sole validated orbit quantification entry points are A, E, all and
exists on ordinary or hybrid Orbit objects. Explicit-clock diagnostic
overloads no longer exist. Temporal offsets are expressed in the formula.
Native run regression fixtures transfer ownership into an Orbit before
quantification; flattened projections do not constitute evidence. The
ordinary discrete witness search accepts the same Orbit and infers the
origin and duration internally. The tests retain proof budgets,
recombination, resets, missing variables, source feasibility, incompatible
termination, and malformed clock cases. Absolute-time regression scenarios
are replaced with relative-origin scenarios where the old contract no
longer applies. Standalone signal observation and robustness interfaces
remain distinct and retain their explicit evaluation times.

## Relative-clock observation corrections

An admitted origin is bounded by the intersection of the root/source
clock and every native checkpoint or endpoint clock translated back by
its exact elapsed tick. This retains the true starts of each certified
path while eliminating fictitious starts introduced by coarse outer
clock bounds. Disjoint translated bounds are inconsistent evidence, not
an arbitrary choice of a start. The existing path and duration checks
remain mandatory.

A physical-time section may retain correlations that cannot be captured
by a contracted Cartesian parameter box. For elapsed-time observation,
intersect the direct scalar range with certified affine clock-residual
bounds: for any exact coefficient c, evaluate f-c*t on the original
constrained chart and add c times the absolute query interval. Unit
coefficients and an optional scale estimated from interval widths are
precision heuristics only. Neither the residual bounds nor source-clock
refinement restrict the physical continuation or supply an independent
LOWER existence certificate. The standalone absolute-time adapters are
unchanged. Existing regression expectations are retained.

## Effective targets between DP ticks

A rational formula endpoint can lie strictly inside the requested Real
horizon while exceeding its DP lower bound. If the quick DP comparison
cannot decide, use a bounded higher-precision comparison to certify the
required time. Never accept mere overlap or a rounded upper bound as
proof that the requested target contains the formula horizon.

Ordinary UPPER paths are integrated through the DP upper endpoint, so
this additional comparison can admit a certified interior query. Hybrid
paths already certify the original effective target (including LOWER
continuation where required), and may use the same comparison. Ordinary
LOWER integration still ends at the DP lower endpoint and cannot certify
queries in the intervening gap. Equality at a genuinely non-dyadic target
is not established by finite interval refinement; it remains unresolved
without exact representation evidence. The regression distinguishes a
rational query immediately below 1/3 from one immediately above it, both
inside the same DP rounding interval, and checks the independent LOWER
restriction. No public quantifier signature changes.

## Hybrid elapsed-time witness refinement

The native hybrid termination is an absolute effective time, so admitted
sources with different initial clocks need not have the same elapsed
duration. A feasible LOWER source whose entire clock bound does not fit
the formula horizon may still contain an early-start witness. Evaluate
the initial clock on its candidate source box and intersect with the
root and admitted clock bounds. If the duration is not yet certified,
refine a source parameter direction that strictly narrows the clock
bound. Each resulting candidate must independently pass the native
feasibility and continuation audit. Later numerical charts are not
restricted and their clock/state correlations are not assumed to share
the source parameterization. Pruning a source candidate never proves
absence of a witness.

The hybrid regressions distinguish two queries within the DP rounding
interval of the 1/3 target, and check a LOWER witness with an uncertain
source clock and absolute 1/12 termination. A finite refinement budget
must select the clock-dependent coordinate rather than the wider
clock-independent coordinate. Overlong formulas remain unresolved.

## Paired effective termination checks

When distinct effective termination handles have overlapping DP bounds,
check separation at bounded higher precision before combining the UPPER
and LOWER evidence channels. A certified difference invalidates the pair,
even when both Real targets round to the same DP interval. Shared handles
and equal singleton DP bounds need no further comparison. If separation
cannot be established, the original same-physical-family and same-target
precondition remains the caller's responsibility. The new ordinary and
hybrid regressions test mismatches within one DP rounding interval.
