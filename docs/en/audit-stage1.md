# Stage 1 Audit Report (Step A)

Date: 2026-12-13  
Baseline commit audited: `f187651` (`stage 2: asm, disasm, trace`)

## 1. What Works in Stage 1

- **CMake build (Debug, Release, ASan+UBSan)** and **Android NDK cross-compile (`armeabi-v7a`, API 26)** build cleanly and pass all 9 baseline assertions in `tests/vm_tests.cpp`.
- **Mandatory VM requirements**:
  - External UTF-8 `.vm` text program loading without recompiling the VM (`Loader::loadFromFile`).
  - Named 64-bit integer constants (`.word`, `.constant`), 16 signed 64-bit registers (`r0..r15`), 4096 memory cells (`[addr]`, `[rN]`, `[const]`).
  - Arithmetic (`ADD`, `SUB`, `MUL`, `DIV`, `MOD`) with signed overflow and divide-by-zero checks, bitwise (`AND`, `OR`, `XOR`, `NOT`), comparisons (`CMP`), conditional/unconditional jumps (`JMP`, `JZ/JE`, `JNZ/JNE`, `JL`, `JLE`, `JG`, `JGE`), I/O (`INPUT`, `PRINT`).
  - Data stack (`PUSH`, `POP`) separate from call stack (`CALL`, `RET`).
  - Baseline CLI tools: `--trace`, `--assemble`, `--disassemble`.
- **Existing examples verified**:
  - `examples/loop.vm` -> `32`
  - `examples/functions.vm` -> `42`
  - `examples/input.vm` (with stdin `35`) -> `5` then `42`
  - `--trace`, `--assemble`, `--disassemble` on `examples/functions.vm` succeed.

## 2. What Was Broken or Missing (with Concrete Reproductions)

1. **[P0] Identifiers starting with `r`/`R` crashed parser (`stoll`)**:
   - *Reproduction*: `CALL recurse` or `.word result 100; STORE r0, [result]`
   - *Baseline output*: `VM error: stoll` (for `CALL recurse`), `VM error: invalid register memory address at line 3` (for `[result]`).
   - *Root cause*: `src/core/loader.cpp`, `src/core/assembler.cpp`, and `src/core/interpreter.cpp` checked `text[0] == 'r' || text[0] == 'R'` instead of checking `r<digits>`.
   - *Fix*: Added `isRegisterToken` / `isRegisterName` requiring at least one digit and all trailing characters to be ASCII digits.

2. **[P0] No structured error reporting (Rule R5)**:
   - *Baseline behavior*: Errors threw plain `std::runtime_error` / `std::invalid_argument` / `std::out_of_range` without error code, column, PC, function/label, or call stack; parse errors in `Loader` lacked line numbers (`unknown instruction: FOO`).
   - *Fix*: Added `include/core/error.hpp` and `src/core/error.cpp` (`vm::ErrorCode`, `vm::ErrorInfo`, `vm::VmError : public std::runtime_error`) and populated `file`, `line`, `column`, `pc`, `function`, and `callStack` across `Loader`, `Assembler`, `Stack`, `VmState`, and `Interpreter`.

3. **[P1] Memory brackets with internal whitespace / empty brackets / trailing commas**:
   - *Reproduction*: `STORE r0, [ 10 ]` failed with `invalid operand count for STORE at line 2`; `LOAD r0, []` silently accessed `[0]`; `MOV r0, 1,` silently succeeded.
   - *Fix*: Rewrote `splitOperands` and `parseOperand` in `src/core/loader.cpp` to be bracket-aware, reject empty `[]`, and reject leading/consecutive/trailing commas.

4. **[P1] Oversized integer literals fell back to label lookup**:
   - *Reproduction*: `MOV r0, 99999999999999999999999`
   - *Baseline output*: `VM error: unknown label or constant '99999999999999999999999' at line 1`
   - *Fix*: Disjoint `looksNumeric` vs `isValidIdentifier` classification; numeric parse/overflow errors throw `ErrorCode::InvalidNumber`.

5. **[P1] Circular library dependency `vm_core` <-> `vm_tools` & header placement (Rule R4)**:
   - *Baseline state*: Public headers lived under `src/`; `src/core/interpreter.cpp` directly included `tools/tracer.hpp` and called `Tracer::trace`, while `vm_tools` linked `vm_core`.
   - *Fix*: Moved public headers to `include/` (`include/core/`, `include/runtime/`, `include/tools/`), added `include/core/trace_sink.hpp` (`ITraceSink`), and decoupled `Interpreter` from `vm_tools`.

6. **[P2] Interpreter state hygiene & stack overflow protection**:
   - *Baseline state*: `Interpreter::run` did not clear `stack_` between runs, did not sync `state_.symbols`, did not reject empty programs cleanly (`PC out of program range: 0` on `.text`), and had no call depth limit (`kMaxCallDepth`).
   - *Fix*: Added `Stack::clear()`, `Stack::kMaxDepth`, `Interpreter::kMaxCallDepth`, empty program check (`ErrorCode::EmptyProgram`), duplicate `.entry` check (`ErrorCode::DuplicateEntry`), and register-name collision check for `.word`/labels.

7. **[P0] Environment / Build Blockers (External)**:
   - **Premake5 binary missing**: `./premake/premake5` does not exist (`premake/` is in `.gitignore`) and `premake5` is not installed on the host. The root `Makefile` fails with `make[1]: vm_runtime.make: No such file or directory`. (`premake5.lua` was updated to match `include/` and add `vm_tests`.)
   - **Device verification**: No TicWatch Pro 3 Ultra GPS is attached (`adb devices -l` lists no devices), and `android/push.sh` / `tests/integration/run_device.sh` are not yet created.

## 3. Prioritized Fix List Status

1. Fix `r`-prefix symbol/label bug — **Fixed & tested**
2. Add structured `VmError` with code/PC/line/col/function/callStack — **Fixed & tested**
3. Fix bracketed memory operands, commas, numeric overflow vs label fallback, empty program, duplicate `.entry` — **Fixed & tested**
4. Move public headers to `include/` and break `vm_core` <-> `vm_tools` cycle via `ITraceSink` — **Fixed & tested**
5. Clear `Stack` between `Interpreter::run` calls and enforce call/data stack depth limits — **Fixed & tested**
6. Premake5 build & TicWatch ADB device execution — **Blocked externally (missing `premake5` binary and no attached ADB device)**
