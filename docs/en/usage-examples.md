# CustomVM Practical Examples

Run commands from the repository root after building:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

## 1. Run a program and provide input

```bash
./build/vm_exec examples/functions.vm
```

Expected output: `42`.

The calculator reads an integer operation and (unless exiting) two operands.
For example, add 7 and 5, then exit:

```bash
printf '1\n7\n5\n0\n' | ./build/vm_exec examples/calculator.vm
```

The menu uses `0` to exit, `1` for addition, `2` for subtraction, `3` for
multiplication, and `4` for integer division. Input is integer-only.

## 2. Assembler, disassembler, and functions

```bash
./build/vm_exec --assemble examples/functions.vm /tmp/functions.normalized.vm
./build/vm_exec /tmp/functions.normalized.vm
./build/vm_exec --disassemble examples/functions.vm
```

The normalized program prints `42`. The disassembler formats the parsed
CustomVM program as canonical text. It can remove comments and blank lines; it
does not reconstruct a source file from machine code because binary bytecode
is not implemented.

## 3. Trace instruction execution

```bash
./build/vm_exec --trace examples/functions.vm
WVM_TRACE=1 ./build/vm_exec examples/functions.vm
```

The trace shows PC, source line, instruction, registers and comparison flags
before execution.

## 4. Verify a program

```bash
./build/vm_exec --verify tests/programs/fib.vm
./build/vm_exec --verify tests/programs/bad/wrong_operand_count.vm
./build/vm_exec --dump-stack-maps tests/programs/gc_loop.vm
```

The valid Fibonacci program prints `55`. The malformed program exits with
`E2001 InvalidOperandCount` and source context. Stack maps currently use a
conservative `0xffff` register mask; the verifier is not a full type or
liveness analysis and does not replace runtime checks.

## 5. Debug step-by-step

Interactive mode:

```bash
./build/vm_exec --debug tests/programs/call_chain.vm
```

Example debugger commands:

```text
break func_b
continue
info regs
info frames
step
next
info locals
finish
continue
```

For deterministic execution, use the script:

```bash
./build/vm_exec --debug-script tests/debug-scripts/fib_break.txt tests/programs/fib.vm
```

It stops at `fib`, inspects registers, frames and heap statistics, then
continues and prints `55`. Available inspection commands include
`info stack`, `info locals`, `info heap` and `print r0`.

## 6. Errors

Static/assembly error:

```bash
./build/vm_exec --verify tests/programs/bad/wrong_operand_count.vm
```

Runtime error:

```bash
./build/vm_exec examples/errors/division_by_zero.vm
```

The second command exits nonzero with `E3003 DivisionByZero` and reports the
file, PC, line and function. Other invalid programs are in
[`tests/programs/bad/`](../../tests/programs/bad/). See [error codes](errors.md).

## 7. Data stack, calls, and frames

```bash
./build/vm_exec tests/programs/enter_leave.vm
```

Expected output:

```text
15
777
```

`PUSH`/`POP`, `CALL`/`RET`, and `ENTER`/`LEAVE` use separate runtime
structures. The ABI and calling convention are described in [abi.md](abi.md).
Frame local slots exist in the runtime, but the ISA does not yet include
dedicated instructions to read and write them.

## 8. Arrays, objects, and inheritance

```bash
./build/vm_exec tests/programs/arrays.vm
```

Expected output: `3`, then `200`. The program creates an array, stores values,
reads its length and retrieves an element.

```bash
./build/vm_exec tests/programs/objects.vm
./build/vm_exec tests/programs/inheritance.vm
```

The object example prints `10`; the inheritance example prints `1` and `5`.
Field and array indexes are checked. Null or freed references produce VM
errors instead of unchecked dereferences.

## 9. Heap and garbage collection

```bash
./build/vm_exec --heap-stats --no-auto-gc tests/programs/objects.vm
```

The program explicitly runs `GC`; the final heap statistics should show no
live objects. `--no-auto-gc` disables threshold-triggered collection, not an
explicit `GC` instruction.

```bash
./build/vm_exec --no-auto-gc --gc-after 5 --heap-stats tests/programs/gc_loop.vm
```

Expected program output is `42`: a reachable object survives while temporary
objects are reclaimed. `--gc-after 5` requests collection after at least five
completed instructions, deferring it to the next verified safepoint. If the
program halts first, the pending collection does not run.

The arena allocator, free list and GC limitations are described in
[heap.md](heap.md) and [gc.md](gc.md).

## 10. Current implementation status

| Area | Status |
|---|---|
| ISA and interpreter | 16 64-bit registers, 4096 memory cells, arithmetic, branches, I/O, calls and stacks |
| Program tools | Text loader, assembler and canonical text formatter; no binary bytecode |
| Validation | Structured runtime errors and a partial static verifier |
| Developer tools | Trace, interactive/scripted debugger, sampling/instrumentation profiler |
| Runtime memory | Arena heap, first-fit reuse, classes, inheritance and arrays |
| Garbage collection | Conservative non-moving mark-sweep |

Precise stack maps, moving GC, module linking, VM-level exceptions,
multitasking, JIT/AOT, and an Android APK runtime are not implemented. Strings
and handles are runtime C++ APIs, not VM instructions.

## 11. Profiling and benchmarks

```bash
./build/vm_exec --profile=instrument --profile-deterministic \
  --profile-out /tmp/fib-profile.json tests/programs/fib.vm
./build/vm_bench 5 /tmp/customvm-bench
```

The first command writes deterministic instruction/call counters to JSON.
The benchmark validates workloads before timing them and writes CSV/SVG.
Timing depends on the CPU, compiler, build type and system load; it is not a
standalone comparison against another VM.

## 12. C++ runtime API and Android

Heap handles and interned strings are currently exposed through the C++ runtime
API. Unit tests show their use in
[`test_heap.cpp`](../../tests/unit/test_heap.cpp),
[`test_objects.cpp`](../../tests/unit/test_objects.cpp) and
[`test_gc.cpp`](../../tests/unit/test_gc.cpp); `.vm` programs cannot create
handles or string literals.

CustomVM does not load APK/DEX, run Dalvik/ART bytecode or implement the
Android Framework. Running a custom `.vm` program on Android would require a
target build and an application interface (for example JNI); it would still
not make the VM compatible with existing Android apps.
