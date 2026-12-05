# Ariadne Reasoning benchmarks

## Infinite-time reachability benchmark

The development-only `benchmark_infinite_time_reachability` executable runs
**both** infinite-time reachability workloads from
`tests/test_infinite_time_reachability.cpp` by default. Select either
`--operation lower_reach`, `--operation outer_chain_reach`, or a comma-separated
list of both. `maximum_grid_fineness` and concurrency remain configurable.

```bash
cmake --build build --target benchmark_infinite_time_reachability
./build/benchmarks/benchmark_infinite_time_reachability --maximum-grid-fineness 2,3 --operation lower_reach,outer_chain_reach --backend tree,robdd --samples 3 --concurrency 0
```

Each sample measures only the complete selected analyser call. For
`lower_reach`, `transient_time=4.0`. For `outer_chain_reach`,
`transient_time=12.0` and `lock_to_grid_time=6.0`, matching the respective
test cases. The system, initial set and bounding domain also match those tests.
Construction, validation and progress reporting happen outside timed regions.

The summary statistics are displayed **in seconds** (variance in seconds
squared). Benchmarking's stored samples retain their native nanosecond
representation. Two nested Ariadne Logging progress indicators are displayed when
`--verbosity 2` is enabled. The level-1 indicator tracks completed
warm-ups and measured executions globally across all configurations.
The level-2 held indicator tracks the warm-ups and samples of the currently
running operation/backend/fineness; it is released before the next case.
The analyser call is executed with `LOGGING_RUN_AT(2,...)`, so its
internal diagnostics begin at level 3 (or deeper) rather than mixing with
the level-2 benchmark messages. Both indicators update outside the
timed operation callback.

With default parameters there are four configurations, each with three
measured rounds (12 executions total). Progress advances when a round
finishes, not continuously *within* a long-running analyser call.
The final report is printed at level 1 after releasing the global
progress line.

`--backend tree,robdd` executes the same analyser with BinaryTree or a
shared-manager ROBDD backend for every intermediate `Paving`. Tree and ROBDD
results are compared geometrically outside timing for each fineness/operation.

`CachedBinaryTreePaving` is still a query-cache wrapper, not a mutable
`PavingInterface` backend. It cannot yet be included in genuine end-to-end
reachability measurements and is not silently replaced by BinaryTree.

Release CI **compiles** benchmarks between the library build and installation;
benchmarks are not CTest cases and are not automatically executed. The
Benchmarking submodule is a development-only dependency.
