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
```

## Branch Workflow

`main` (released tags) <- `develop` (integration) <- `develop_hiri` (active work). See `docs/branches.md` and `docs/architecture.md`.
