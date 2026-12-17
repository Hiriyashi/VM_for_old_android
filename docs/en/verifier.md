# CustomVM Static Verifier

Exposed via `--verify` and `vm::Verifier::verify(const Program&)`.

## Checks (V1–V11)

- **V1**: Program is non-empty; `.entry` (if present) resolves to a label in `.text`.
- **V2**: Every branch (`JMP`, `JZ`, `JNZ`, `JL`, `JLE`, `JG`, `JGE`) and `CALL` target exists.
- **V3**: Every instruction has the correct operand count and operand kinds.
- **V4**: Every register index is in `r0..r15`.
- **V5**: Every statically known memory operand (`[addr]` or `[const]`) is in `[0, 4096)`; register-indirect operands must name a valid register.
- **V6**: Every `.word` constant is defined on an earlier line than its use.
- **V7**: CFG analysis ensures no `RET` without a matching `CALL` on any reachable path.
- **V8**: CFG analysis ensures no `LEAVE` without a matching `ENTER` on any reachable path, and no unclosed frame at `HALT`.
- **V9**: Stack maps (`StackMapTable`) are emitted at calls, allocation/GC safepoints, and backward branches. For safety, both current register masks conservatively include all 16 registers; they are not precise dataflow liveness or type maps.
- **V10**: Unreachable instructions (after `HALT` -> `W1001`, after `JMP` / dead block -> `W1002`) emit `warning: [W100x] ...` to `stderr` without failing verification (exit 0).
- **V11**: Module imports and linking are not implemented. An `ImportResolver` API slot exists but is currently not called; it is not a functional module resolver.

## Stack Map Dump

Run `./build/vm_exec --dump-stack-maps <program.vm>` to print verified safepoints:

```text
pc=<pc> liveMask=0xffff isBackEdge=<true|false> refMask=0xffff
```
