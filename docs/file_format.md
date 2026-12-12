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
- `.word name value` declares a named 64-bit constant.
- `.entry label` selects the first instruction to execute.
- Without `.entry`, execution starts at the first instruction.

The loader validates instruction names and operands. It resolves labels before execution.
