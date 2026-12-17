# CustomVM ABI and Calling Convention

## 1. Three-Stack Architecture

CustomVM separates three runtime structures:
1. **Call Stack** (`callStack_` in `Interpreter`): stores return addresses (`returnPc`) and function names for `CALL`/`CALLI`/`RET`.
2. **Data Stack** (`Stack` in `include/runtime/stack.hpp`): general-purpose operand stack used by `PUSH` and `POP`.
3. **Frame Stack** (`FrameStack` in `include/runtime/frame.hpp`): explicit activation records allocated by `ENTER n` and destroyed by `LEAVE`.

`ENTER`/`LEAVE` never touch the data stack or the return-address stack.

## 2. Frame Layout

Each `vm::Frame` contains:
- `pc`: instruction address where `ENTER` executed.
- `functionLabel`: enclosing function/label name.
- `callerFrameIndex`: index of the caller frame (`Frame::kNoCaller` if top-level).
- `localBase`: base offset in `FrameStack` local storage.
- `localCount`: number of local slots allocated (`n >= 0`).
- `stackMapId`: reserved (`0`) for Stage 4 GC.
- `exceptionHandler`: reserved (`0`) for future exception handling.
- `taskId`: reserved (`0`) for future multitasking.

## 3. Register & Calling Convention

- **Arguments**: passed in `r0..rN` by convention.
- **Return value**: returned in `r0` by convention.
- **Caller-saved**: `r0..r7` (callers must save via `PUSH` or frame locals if needed across `CALL`/`CALLI`).
- **Callee-saved**: `r8..r15` by convention.
- **Interaction with `CALL`/`RET`**:
  1. Caller places arguments in `r0..rN` and executes `CALL label` (or `CALLI rs`).
  2. Callee optionally executes `ENTER n` to allocate a frame with `n` locals.
  3. Before returning, callee executes `LEAVE` (if it executed `ENTER`) and then `RET`.
  4. `RET` pops the return address from the call stack; `LEAVE` without `ENTER` is error `E3010`; `RET` without `CALL` is error `E3008`.
