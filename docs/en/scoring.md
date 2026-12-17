# CustomVM Assignment Scoring Status

| Assignment Item | Implementation Files | Tests | Demo | Status |
|---|---|---|---|---|
| Mandatory: ISA, Loader, Interpreter, Constants, Arithmetic, Branches/Loops, I/O, Diagnostics (40 pts) | `include/core/*.hpp`, `src/core/*.cpp`, `include/runtime/*.hpp`, `src/runtime/*.cpp`, `src/main.cpp` | `tests/vm_tests.cpp` | `examples/loop.vm`, `examples/input.vm`, `examples/functions.vm` | working (host verified; device PENDING) |
| Stage 2: Functions & Call Stack (`ENTER`, `LEAVE`, `CALLI`, `FrameStack`) (+15 pts) | `include/runtime/frame.hpp`, `src/runtime/frame.cpp`, `src/core/interpreter.cpp` | `tests/unit/test_functions.cpp` | `tests/programs/fib.vm`, `tests/programs/call_chain.vm`, `tests/programs/enter_leave.vm` | working (host verified; device PENDING) |
| Stage 2: Assembler (`--strict`, `.func`/`.endfunc`/`.local`) (+6 pts) | `include/core/assembler.hpp`, `src/core/assembler.cpp`, `src/core/loader.cpp` | `tests/unit/test_assembler.cpp` | `examples/functions.vm` | working (host verified; device PENDING) |
| Stage 2: Disassembler (+2 pts) | `include/core/disassembler.hpp`, `src/core/disassembler.cpp` | `tests/unit/test_disassembler.cpp` | `vm_exec --disassemble examples/functions.vm` | partial: canonical text round-trip from parsed `Program`; no binary bytecode decoder |
| Stage 2: Tracing (ring buffer, `WVM_TRACE=1`, dump on HALT/error) (+2 pts) | `include/tools/tracer.hpp`, `src/tools/tracer.cpp` | `tests/unit/test_tracer.cpp` | `vm_exec --trace examples/functions.vm` | working (host verified; device PENDING) |
| Stage 3: Static Verifier (operand checks, CFG balance, conservative Stack Maps) (+20 pts) | `include/core/verifier.hpp`, `src/core/verifier.cpp` | `tests/unit/test_verifier.cpp`, `tests/programs/bad/*.vm` | `vm_exec --verify tests/programs/fib.vm` | partial: no precise dataflow or module resolver |
| Stage 3: Debugger (TTY & scripted, breakpoints, step/next/finish, inspect) (+10 pts) | `include/tools/debugger.hpp`, `src/tools/debugger.cpp` | `tests/unit/test_debugger.cpp`, `tests/debug-scripts/*.txt` | `vm_exec --debug-script tests/debug-scripts/fib_break.txt tests/programs/fib.vm` | working on host; heap view included |
| Stage 3: Profiler (sampling & instrumentation, JSON) (+10 pts) | `include/tools/profiler.hpp`, `src/tools/profiler.cpp` | `tests/unit/test_profiler.cpp` | `vm_exec --profile=instrument tests/programs/fib.vm` | working on host; wall-time results are environment-dependent |
| Stage 4: Heap & HandleTable (+15 pts) | `include/runtime/heap.hpp`, `src/runtime/heap.cpp` | `tests/unit/test_heap.cpp` | `vm_exec --heap-stats --no-auto-gc tests/programs/objects.vm` | working prototype: bump allocator plus reusable first-fit free list |
| Stage 4: Object Model (classes, inheritance, arrays, strings, INSTANCEOF, CHECKCAST) (+15 pts) | `include/runtime/object_model.hpp`, `src/runtime/object_model.cpp` | `tests/unit/test_objects.cpp` | `tests/programs/inheritance.vm`, `tests/programs/arrays.vm` | working prototype; string API is not exposed as VM instructions |
| Stage 4: Mark-Sweep GC & `refMask` (+20 pts) | `include/runtime/gc.hpp`, `src/runtime/gc.cpp`, `src/core/verifier.cpp` | `tests/unit/test_gc.cpp`, `tests/unit/test_stackmaps.cpp` | `tests/programs/objects.vm`, `tests/programs/gc_loop.vm` | working conservative prototype; scans all registers, data stack, frames, handles |
| Stage 4: Moving / Copying GC (+15 pts) | — | — | — | not implemented |

This table tracks implementation status, not awarded points. Scores are decided
by the course staff. The team's cumulative stage totals are planning milestones,
not guaranteed grades. Practical examples are available in
[the Russian usage guide](../ru/usage-examples.md). Personal defense notes are
kept locally and are not part of the repository.
