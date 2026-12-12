# Stage 1 ISA

CustomVM is a 16-register, 64-bit integer VM.

Registers are `r0` through `r15`. Memory contains 4096 signed 64-bit cells, indexed from 0.

| Instruction | Meaning |
|---|---|
| `NOP` | No operation |
| `MOV rd, value` | Copy a register or immediate value into `rd` |
| `ADD/SUB/MUL/DIV/MOD rd, rs, value` | Store the binary operation result in `rd` |
| `ADD/SUB/MUL/DIV/MOD rd, value` | Apply the operation to `rd` |
| `AND/OR/XOR rd, rs, value` | Integer bitwise operations |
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
| `HALT` | Stop execution |

Division and modulo require a nonzero divisor. Out-of-range registers and memory addresses, unknown labels, and invalid input are reported as VM errors.
