# CustomVM

CustomVM is an extensible, register-based C++20 virtual machine for stage 1.

## Build

```bash
cmake -S . -B build
cmake --build build
```

Or generate with the provided Premake binary:

```bash
./premake/premake5 gmake2
make -C build
```

## Run

```bash
./build/vm_exec examples/loop.vm
```

Architecture documentation is in `docs/`. The implementation follows MVC-alike layers:
runtime/model, core/controller, and tools/view.
