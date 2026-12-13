# CustomVM Assignment Scoring Status

| Assignment Item | Implementation Files | Tests | Demo | Status |
|---|---|---|---|---|
| Mandatory: ISA, Loader, Interpreter, Constants, Arithmetic, Branches/Loops, I/O, Diagnostics (40 pts) | `include/core/*.hpp`, `src/core/*.cpp`, `include/runtime/*.hpp`, `src/runtime/*.cpp`, `src/main.cpp` | `tests/vm_tests.cpp` | `examples/loop.vm`, `examples/input.vm`, `examples/functions.vm` | working (host verified; device PENDING) |
| Stage 2: Functions & Call Stack (`ENTER`, `LEAVE`, `CALLI`, `FrameStack`) (+15 pts) | `include/runtime/frame.hpp`, `src/runtime/frame.cpp`, `src/core/interpreter.cpp` | `tests/unit/test_functions.cpp` | `tests/programs/fib.vm`, `tests/programs/call_chain.vm`, `tests/programs/enter_leave.vm` | working (host verified; device PENDING) |
| Stage 2: Assembler (`--strict`, `.func`/`.endfunc`/`.local`) (+6 pts) | `include/core/assembler.hpp`, `src/core/assembler.cpp`, `src/core/loader.cpp` | `tests/unit/test_assembler.cpp` | `examples/functions.vm` | working (host verified; device PENDING) |
| Stage 2: Disassembler (round-trip) (+2 pts) | `include/core/disassembler.hpp`, `src/core/disassembler.cpp` | `tests/unit/test_disassembler.cpp` | `examples/*.vm`, `tests/programs/*.vm` | working (host verified; device PENDING) |
| Stage 2: Tracing (ring buffer, `WVM_TRACE=1`, dump on HALT/error) (+2 pts) | `include/tools/tracer.hpp`, `src/tools/tracer.cpp` | `tests/unit/test_tracer.cpp` | `vm_exec --trace examples/functions.vm` | working (host verified; device PENDING) |
| Stage 3: Verifier, Debugger, Profiler (+40 pts) | — | — | — | not implemented |
| Stage 4: Heap, GC, Object Model (+50 pts) | — | — | — | not implemented |
