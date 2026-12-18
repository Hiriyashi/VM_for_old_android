# CustomVM Structured Error Codes

All VM errors throw `vm::VmError` (derived from `std::runtime_error`) carrying `ErrorCode`, `message`, and context (`file`, `line`, `column`, `pc`, `function`, `callStack`) when available.

## E1xxx — Loader, Lexical, and Syntax Errors

| Code | Name | Description |
|---|---|---|
| `E1001` | `FileOpenError` | Unable to open source program file |
| `E1002` | `UnknownInstruction` | Unrecognized instruction mnemonic |
| `E1003` | `InvalidDirective` | Malformed directive or unknown `.directive` |
| `E1004` | `InvalidNumber` | Invalid integer literal or 64-bit signed literal overflow |
| `E1005` | `InvalidOperand` | Malformed operand, empty `[]`, unmatched brackets, or invalid commas |
| `E1006` | `InvalidLabel` | Invalid label syntax or duplicate label definition |
| `E1007` | `DuplicateSymbol` | Duplicate `.word`/`.constant` or name conflicting with register |
| `E1008` | `DuplicateEntry` | Multiple `.entry` directives in a single program |

## E2xxx — Assembler and Static Validation Errors

| Code | Name | Description |
|---|---|---|
| `E2001` | `InvalidOperandCount` | Instruction has wrong number of operands |
| `E2002` | `InvalidOperandType` | Operand kind does not match instruction requirement |
| `E2003` | `RegisterOutOfRange` | Register index outside `r0..r15` |
| `E2004` | `UnknownLabelOrSymbol` | Reference to undefined label, `.word` symbol, or invalid `.entry` |
| `E2005` | `EmptyProgram` | Program contains no executable instructions |
| `E2006` | `InvalidFrameSize` | Negative or out-of-range frame local count |
| `E2007` | `UndefinedWord` | `.word` constant used before its declaration |
| `E2008` | `CfgCallDepthError` | `RET` without matching `CALL` on reachable CFG path |
| `E2009` | `CfgFrameDepthError` | `LEAVE` without matching `ENTER` or unclosed frame at `HALT` |

## E3xxx — Runtime and Interpreter Errors

| Code | Name | Description |
|---|---|---|
| `E3001` | `PcOutOfRange` | Program counter left instruction bounds without `HALT` |
| `E3002` | `MemoryOutOfRange` | Memory access outside `[0, 4096)` |
| `E3003` | `DivisionByZero` | `DIV` or `MOD` with zero divisor |
| `E3004` | `IntegerOverflow` | Signed 64-bit overflow in `ADD`, `SUB`, `MUL`, `DIV`, or `MOD` |
| `E3005` | `InputError` | Failed to read signed 64-bit integer for `INPUT` |
| `E3006` | `StackUnderflow` | `POP` or stack read on an empty data stack |
| `E3007` | `StackOverflow` | Call stack (`> 4096`) or data stack (`> 65536`) depth exceeded |
| `E3008` | `ReturnWithoutCall` | `RET` executed with an empty call stack |
| `E3009` | `InstructionLimitExceeded` | Execution exceeded maximum step limit (`10,000,000`) |
| `E3010` | `LeaveWithoutEnter` | `LEAVE` executed with no active frame |

## E4xxx — Heap, Object Model, and GC Errors

| Code | Name | Description |
|---|---|---|
| `E4001` | `OutOfMemory` | Heap arena exhausted |
| `E4002` | `NullReference` | Null or freed object reference dereference |
| `E4003` | `IndexOutOfBounds` | Array or field index outside valid bounds |
| `E4004` | `ClassCast` | Invalid `CHECKCAST` or unknown class id |
| `E4005` | `MissingStackMap` | GC triggered at a PC without a verified `StackMapEntry` |

## W1xxx — Verifier Warnings

| Code | Name | Description |
|---|---|---|
| `W1001` | `UnreachableAfterHalt` | Unreachable instruction following `HALT` |
| `W1002` | `UnreachableAfterJump` | Unreachable instruction following `JMP` or dead block |
