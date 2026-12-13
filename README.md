# CustomVM

CustomVM is an extensible, register-based C++20 virtual machine.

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
./build/vm_exec --trace examples/functions.vm
./build/vm_exec --assemble examples/functions.vm
./build/vm_exec --disassemble examples/functions.vm
```

`--assemble` parses and validates an assembly source file, then emits its canonical
assembly listing (to stdout or an optional output file). The assembler produces
the VM's in-memory instruction representation; this project does not define a
binary bytecode file format yet. `--disassemble` prints the canonical listing.

Architecture documentation is in `docs/`.
