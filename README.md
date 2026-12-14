# Ariadne Reasoning

[![Format](https://github.com/ariadne-cps/reasoning/actions/workflows/format.yml/badge.svg)](https://github.com/ariadne-cps/reasoning/actions/workflows/format.yml)
[![macOS Status](https://github.com/ariadne-cps/reasoning/actions/workflows/macos.yml/badge.svg)](https://github.com/ariadne-cps/reasoning/actions/workflows/macos.yml)
[![Ubuntu Status](https://github.com/ariadne-cps/reasoning/actions/workflows/ubuntu.yml/badge.svg)](https://github.com/ariadne-cps/reasoning/actions/workflows/ubuntu.yml)
[![Windows Status](https://github.com/ariadne-cps/reasoning/actions/workflows/win.yml/badge.svg)](https://github.com/ariadne-cps/reasoning/actions/workflows/win.yml)
[![Sanitizers Status](https://github.com/ariadne-cps/reasoning/actions/workflows/sanitizers.yml/badge.svg)](https://github.com/ariadne-cps/reasoning/actions/workflows/sanitizers.yml)
[![Coverage Status](https://github.com/ariadne-cps/reasoning/actions/workflows/coverage.yml/badge.svg)](https://github.com/ariadne-cps/reasoning/actions/workflows/coverage.yml)
[![codecov](https://codecov.io/gh/ariadne-cps/reasoning/branch/main/graph/badge.svg)](https://codecov.io/gh/ariadne-cps/reasoning)


Ariadne Reasoning is a standalone C++20 library for reachability analysis and safety verification of continuous and hybrid dynamical systems.
Although independently maintained and usable, this repository is also part of the [Ariadne repository structure](https://github.com/ariadne-cps/ariadne/blob/main/doc/structure.md).

## Features

- `ContinuousReachabilityAnalyser` and `HybridReachabilityAnalyser` for finite-time and infinite-time reachability and safety verification.
- Grid-based reachability using tree and ROBDD paving backends.
- Bounded Signal Temporal Logic formulas, quantitative monitoring, and sampled and explicitly interpolated approximate-orbit adapters, and validated discrete and continuous orbit monitoring through [STL](https://github.com/ariadne-cps/stl).
- Neural-network symbolic expansion and specialist set adapters through [Neuro-Symbolic](https://github.com/ariadne-cps/neuro-symbolic).

## Layout

Public headers live under `include/reasoning`, implementations in `src`, C++ tests in `tests`, Python bindings and tests in `python`, and standalone examples in `tutorial`. The umbrella header is `include/ariadne-reasoning.hpp`.

See the [C++ and Python tutorial](tutorial/README.md) [benchmarks](benchmarks/README.md) and [implementation notes](doc/reachability.md).

## Dependencies

Reasoning uses [Evolution](https://github.com/ariadne-cps/evolution), [Paving](https://github.com/ariadne-cps/paving), [SMT](https://github.com/ariadne-cps/smt), [Neuro-Symbolic](https://github.com/ariadne-cps/neuro-symbolic) [SAT](https://github.com/ariadne-cps/sat) and [STL](https://github.com/ariadne-cps/stl) as Git submodules.
[Build](https://github.com/ariadne-cps/build) provides shared build configuration, [Testing](https://github.com/ariadne-cps/testing) supports tests, and [Benchmarking](https://github.com/ariadne-cps/benchmarking) supports standalone benchmarks.

## Build and test

```bash
git clone --recurse-submodules https://github.com/ariadne-cps/reasoning.git
cd reasoning
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel --target everything
ctest --test-dir build --output-on-failure
```

## Python bindings

The standalone build provides the `pyariadne_reasoning` Python extension. See the [tutorial](tutorial/README.md) for usage.
