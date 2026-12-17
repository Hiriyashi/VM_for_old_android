# CustomVM

CustomVM is an extensible, register-based C++20 virtual machine.

## Build & Test

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

Release and ASan+UBSan:

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release && cmake --build build-release && ctest --test-dir build-release --output-on-failure
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -g" && cmake --build build-asan && ctest --test-dir build-asan --output-on-failure
```

## Run

```bash
./build/vm_exec examples/loop.vm
./build/vm_exec examples/calculator.vm
./build/vm_exec --verify tests/programs/fib.vm
./build/vm_exec --dump-stack-maps tests/programs/fib.vm
./build/vm_exec --debug-script tests/debug-scripts/fib_break.txt tests/programs/fib.vm
./build/vm_exec --profile=instrument --profile-deterministic --profile-out fib_profile.json tests/programs/fib.vm
./build/vm_exec --heap-stats --no-auto-gc tests/programs/objects.vm
./build/vm_exec --no-auto-gc --gc-after 5 tests/programs/gc_loop.vm
./build/vm_exec --trace examples/functions.vm
WVM_TRACE=1 ./build/vm_exec tests/programs/fib.vm
./build/vm_exec --assemble [--strict] examples/functions.vm [output.vm]
./build/vm_exec --disassemble examples/functions.vm
./build/vm_bench 5 bench/results
```

Documentation is organized by language:
[English](docs/en/index.md) | [Русский](docs/ru/index.md).

## Branch Workflow

`main` (released tags) <- `develop` (integration) <- `develop_hiri` (active work). See [branch workflow](docs/en/branches.md) and [architecture](docs/en/architecture.md).

The interactive integer calculator is in `examples/calculator.vm`; enter `0`
to exit and `1`-`4` for addition, subtraction, multiplication, and integer
division.

## Benchmarks

`vm_bench` first checks each workload's output and verifier result, then
measures its average execution time and writes `runtime.csv` and `runtime.svg`:

| Workload | What it exercises |
| --- | --- |
| `loop_10000` | Arithmetic, comparisons, and conditional branches |
| `recursive_fib_18` | Recursive calls, returns, and stack operations |
| `heap_gc_25000` | Object allocation and explicit garbage collection |

For a reproducible local run, use a Release build and save results outside the
tracked sample directory:

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
./build-release/vm_bench 20 /tmp/customvm-bench
```

The current benchmark is a small workload smoke test, not a general VM
performance comparison. Its timer includes VM/interpreter construction for
each run but excludes assembly, verification, and output validation; it reports
an average only, without warm-up or variance statistics. Results depend on the
host, compiler, build type, and system load. The checked-in sample in
[`bench/results/`](bench/results/) was collected in Debug mode and should be
treated as an example of the output format, not a performance baseline.

## Project scope

CustomVM is a register-based C++20 educational VM for its own textual
instruction format. It includes an interpreter, assembler/disassembler,
verifier, debugger, tracing/profiling tools, and a runtime heap with objects
and garbage collection. It does **not** load APK/DEX or run Dalvik/ART
applications; Android app compatibility is outside the current project scope.
See the [architecture overview](docs/en/architecture.md) and
[usage examples](docs/en/usage-examples.md) for details and runnable demos.
