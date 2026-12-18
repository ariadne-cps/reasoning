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
