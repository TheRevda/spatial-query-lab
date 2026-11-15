# Spatial Query Lab

[![checks](https://github.com/TheRevda/spatial-query-lab/actions/workflows/ci.yml/badge.svg)](https://github.com/TheRevda/spatial-query-lab/actions/workflows/ci.yml)

A C++17 experiment in finding nearby entities without scanning the whole world every time.

Queries like “which creatures are inside this hearing radius?” turn up in AI, proximity triggers and area attacks. This project implements a uniform spatial hash grid and keeps a linear scan as a reference. The benchmark verifies that both return the same sorted entity IDs before measuring either one.

It is an engine-independent ground-plane index, not an Unreal plugin or a finished AI system.

## Build and run

Use CMake 3.20+ and a C++17 compiler. Visual Studio's C++ tools work on Windows; GCC and Clang work on Linux.

```console
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

On Windows:

```console
build/Release/spatial-bench.exe 10000 300 42
```

On Linux, use `build/spatial-bench`. The arguments are entity count, query count and random seed. Omitting them uses the same defaults as the example above. Output is CSV.

## What the grid supports

```cpp
spatial::Grid grid(50.0);
grid.upsert({1, -20.0, 35.0});
grid.upsert({2, 100.0, 100.0});
auto nearby = grid.radius(0.0, 0.0, 50.0);
grid.upsert({1, 200.0, 200.0}); // move an existing ID
grid.erase(2);
```

Cell coordinates use `floor`, so negative world positions behave correctly. Radius boundaries are inclusive. Updating an entity moves its cell membership, and empty buckets are removed. Results are sorted to make behavior and comparisons predictable.

Very large radius requests fall back to a linear scan instead of spending time looking through a huge rectangle of empty cells. Finite coordinate, cell-size and radius bounds prevent invalid conversions and unbounded grid walks.

## One local result

The checked-in [sample run](benchmarks/windows-msvc.csv) used a Release build with MSVC 19.50 on Windows: 10,000 entities in a 2000-by-2000 area, 300 queries, 50-unit cells and a 50-unit query radius.

| Method | Candidates examined | Query time |
| --- | ---: | ---: |
| Linear scan | 3,000,000 | 18.069 ms |
| Grid | 16,301 | 0.834 ms |

Both produced checksum `30274567`, and every query's complete ID list was compared before timing. These numbers describe that run, not a promised speedup. Change the density, radius or cell size and the result can change substantially.

## What the tests cover

CTest runs boundary/update/removal contracts, 400 randomized comparisons against the reference scan (including after moves/removals), a benchmark smoke test and invalid CLI arguments. Tests also check negative coordinates, zero radius, non-finite input and huge-radius fallback. CI builds with warnings treated as errors on Windows and Linux.

## Where this stops

- Single-threaded, in-memory and two-dimensional.
- No line-of-sight tests, navigation, collision response or networking.
- The benchmark times query work, including result sorting. It does not measure insertion or moving every entity each frame.
- Both methods use the same entity store, an unordered map. A carefully optimized contiguous-array baseline could be faster than this reference scan.
- It uses one timing pass after warm-up/reference checks, not a statistical performance study.
- A fixed seed reproduces a run within the same standard-library implementation. C++ random distributions may differ across implementations.

The interesting part is not the particular speedup. It is keeping a simple reference implementation and checking that the optimization has not changed the answer.

The implementation, test workload and benchmark assumptions are all available here.
