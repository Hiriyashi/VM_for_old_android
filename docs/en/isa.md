# CustomVM ISA

CustomVM is a 16-register, 64-bit integer VM.

Registers are `r0` through `r15`. Memory contains 4096 signed 64-bit cells, indexed from 0.

| Instruction | Meaning |
|---|---|
| `NOP` | No operation |
| `MOV rd, value` | Copy a register or immediate value into `rd` |
| `ADD/SUB/MUL/DIV/MOD rd, rs, value` | Store the binary operation result in `rd` |
| `ADD/SUB/MUL/DIV/MOD rd, value` | Apply the operation to `rd` |
| `AND/OR/XOR rd, rs, value` | Integer bitwise operations |
| `AND/OR/XOR rd, value` | Apply bitwise operation to `rd` |
| `NOT rd` | Integer bitwise negation |
| `CMP a, b` | Set zero and negative comparison flags |
| `JMP label` | Unconditional jump |
| `JZ/JE label`, `JNZ/JNE label` | Jump according to the result of `CMP` |
| `JL/JLE/JG/JGE label` | Signed comparison jumps |
| `LOAD rd, [address]` | Load from memory |
| `STORE rs, [address]` | Store into memory |
| `INPUT rd` | Read one signed integer |
| `PRINT value` | Print a signed integer |
| `PUSH value`, `POP rd` | Runtime stack operations |
| `CALL label` | Push the next instruction address on the call stack and jump |
| `CALLI rs` | Indirect call to instruction PC held in register `rs` |
| `RET` | Return to the address saved by the most recent `CALL`/`CALLI` |
| `ENTER n` | Allocate an activation frame with `n` local slots (`n >= 0`) |
| `LEAVE` | Destroy the active frame; error if no frame is active |
| `NEW rd, class_id` | Allocate a class instance on the object heap |
| `NEWARR rd, length` | Allocate an array of `length` slots on the object heap |
| `GETF rd, obj, field_id` | Read object field `field_id` into `rd` |
| `PUTF obj, field_id, value` | Write `value` into object field `field_id` |
| `AGET rd, arr, index` | Read bounds-checked array element into `rd` |
| `ASET arr, index, value` | Write `value` to bounds-checked array element |
| `LEN rd, arr` | Store array or string length into `rd` |
| `INSTANCEOF rd, obj, class_id` | Store `1` if `obj` is an instance of `class_id` (or subclass), else `0` |
| `CHECKCAST obj, class_id` | Assert `obj` is null or an instance of `class_id` (or subclass) |
| `GC` | Trigger mark-sweep garbage collection at the current safepoint |
| `HALT` | Stop execution |

Division and modulo require a nonzero divisor. Out-of-range registers and memory addresses, unknown labels, and invalid input are reported as VM errors.

`CALL`/`CALLI`/`RET` use a call stack separate from the data stack used by
`PUSH`/`POP`. `ENTER`/`LEAVE` manage a third structure: activation frames with
zero-initialized local slots, inspectable by the debugger. A `RET` without a
matching call is an error. Arguments and results are conventionally passed in
registers (return value in `r0`); the convention is documented in [abi.md](abi.md).

`vm_exec --trace program.vm` prints each instruction before execution, with its
program counter, source line, all register values, and comparison flags.
`vm_exec --assemble input.asm [output.asm]` validates and emits canonical
assembly. `vm_exec --disassemble program.vm` emits the same canonical listing.
The loader's source assembly is the current program representation; binary
bytecode encoding is not implemented. Strings can be interned by the runtime
object registry, but no string literal or string-construction instruction is
currently exposed in the ISA.
