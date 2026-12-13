# CustomVM Assignment Scoring Status

| Assignment Item | Implementation Files | Tests | Demo | Status |
|---|---|---|---|---|
| Mandatory: ISA, Loader, Interpreter, Constants, Arithmetic, Branches/Loops, I/O, Diagnostics (40 pts) | `include/core/*.hpp`, `src/core/*.cpp`, `include/runtime/*.hpp`, `src/runtime/*.cpp`, `src/main.cpp` | `tests/vm_tests.cpp` | `examples/loop.vm`, `examples/input.vm`, `examples/functions.vm` | working (host verified; device PENDING) |
| Stage 2: Functions & Call Stack (`ENTER`, `LEAVE`, `CALLI`, `FrameStack`) (+15 pts) | `include/runtime/frame.hpp`, `src/runtime/frame.cpp`, `src/core/interpreter.cpp` | `tests/unit/test_functions.cpp` | `tests/programs/fib.vm`, `tests/programs/call_chain.vm`, `tests/programs/enter_leave.vm` | working (host verified; device PENDING) |
| Stage 2: Assembler (`--strict`, `.func`/`.endfunc`/`.local`) (+6 pts) | `include/core/assembler.hpp`, `src/core/assembler.cpp`, `src/core/loader.cpp` | `tests/unit/test_assembler.cpp` | `examples/functions.vm` | working (host verified; device PENDING) |
| Stage 2: Disassembler (round-trip) (+2 pts) | `include/core/disassembler.hpp`, `src/core/disassembler.cpp` | `tests/unit/test_disassembler.cpp` | `examples/*.vm`, `tests/programs/*.vm` | working (host verified; device PENDING) |
| Stage 2: Tracing (ring buffer, `WVM_TRACE=1`, dump on HALT/error) (+2 pts) | `include/tools/tracer.hpp`, `src/tools/tracer.cpp` | `tests/unit/test_tracer.cpp` | `vm_exec --trace examples/functions.vm` | working (host verified; device PENDING) |
| Stage 3: Static Verifier (V1–V11, CFG, Stack Maps) (+20 pts) | `include/core/verifier.hpp`, `src/core/verifier.cpp` | `tests/unit/test_verifier.cpp`, `tests/programs/bad/*.vm` | `vm_exec --verify tests/programs/fib.vm` | working (host verified; device PENDING) |
| Stage 3: Debugger (TTY & scripted, breakpoints, step/next/finish, inspect) (+10 pts) | `include/tools/debugger.hpp`, `src/tools/debugger.cpp` | `tests/unit/test_debugger.cpp`, `tests/debug-scripts/*.txt` | `vm_exec --debug-script tests/debug-scripts/fib_break.txt tests/programs/fib.vm` | working (host verified; device PENDING) |
| Stage 3: Profiler (sampling & instrumentation, JSON) (+10 pts) | `include/tools/profiler.hpp`, `src/tools/profiler.cpp` | `tests/unit/test_profiler.cpp` | `vm_exec --profile=instrument tests/programs/fib.vm` | working (host verified; device PENDING) |
| Stage 4: Heap, GC, Object Model (+50 pts) | — | — | — | not implemented |
