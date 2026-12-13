# CustomVM Assignment Scoring Status

| Assignment Item | Implementation Files | Tests | Demo | Status |
|---|---|---|---|---|
| Mandatory: ISA, Loader, Interpreter, Constants, Arithmetic, Branches/Loops, I/O, Diagnostics (40 pts) | `include/core/*.hpp`, `src/core/*.cpp`, `include/runtime/*.hpp`, `src/runtime/*.cpp`, `src/main.cpp` | `tests/vm_tests.cpp` | `examples/loop.vm`, `examples/input.vm`, `examples/functions.vm` | working (host verified; device pending ADB connection) |
| Stage 2: Functions, Assembler, Disassembler, Tracing (+25 pts) | `src/core/assembler.cpp`, `src/core/disassembler.cpp`, `src/tools/tracer.cpp` | baseline in `tests/vm_tests.cpp` | `examples/functions.vm` | partial (Stage 1 baseline present; Stage 2 full features not yet started) |
| Stage 3: Verifier, Debugger, Profiler (+40 pts) | — | — | — | not implemented |
| Stage 4: Heap, GC, Object Model (+50 pts) | — | — | — | not implemented |
