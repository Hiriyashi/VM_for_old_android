# Stage 1 Program Format

A program is a UTF-8 text file with the `.vm` extension.

```text
.entry start
.text
start:
    MOV r0, 1
    MOV r1, 10
loop:
    ADD r0, r0, r0
    SUB r1, 1
    CMP r1, 0
    JG loop
    PRINT r0
    HALT
```

Rules:

- `#` and `;` start comments.
- Labels end with `:`.
- Instructions and operands are whitespace or comma separated.
- Integer literals accept decimal and C++ integer prefixes (`0x10`, `0o10`, `0b10`).
- `.text` and `.data` mark sections and are optional.
- `.word name value` (or `.constant name value`) declares a named 64-bit constant.
- `.entry label` selects the first instruction to execute (at most once).
- Without `.entry`, execution starts at the first instruction.

The loader parses the source and reports unknown instruction names. The
assembler pass used by the executable validates operand counts, register and
memory operands, constants, entry points, and control-flow labels before
execution; runtime checks remain in place for dynamic conditions such as
computed memory addresses and division by zero.

## Functions and tooling

Functions are labels called with `CALL` and exited with `RET`. The return
address stack is independent of the data stack used by `PUSH` and `POP`.
Arguments and return values are passed in registers by convention.

For example:

```text
.entry start
start:
    MOV r0, 21
    CALL double
    PRINT r0
    HALT
double:
    MUL r0, 2
    RET
```

`vm_exec --assemble source.asm [output.asm]` parses and validates assembly,
then emits a normalized textual listing. `vm_exec --disassemble program.vm`
prints that listing from the parsed instruction representation. These tools
currently work with textual assembly; the VM does not yet have a binary
bytecode file format.
