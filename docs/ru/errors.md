# Коды ошибок CustomVM

Ошибки VM представлены `vm::VmError`, наследником `std::runtime_error`.
Доступный контекст может включать `file`, `line`, `column`, `pc`, `function`
и `callStack`.

## E1xxx — загрузчик и синтаксис

| Код | Имя | Описание |
|---|---|---|
| `E1001` | `FileOpenError` | Не удалось открыть файл программы |
| `E1002` | `UnknownInstruction` | Неизвестная инструкция |
| `E1003` | `InvalidDirective` | Некорректная или неизвестная директива |
| `E1004` | `InvalidNumber` | Неверный литерал или переполнение 64-битного числа |
| `E1005` | `InvalidOperand` | Неверный операнд, скобки или разделители |
| `E1006` | `InvalidLabel` | Неверная или повторная метка |
| `E1007` | `DuplicateSymbol` | Повторный символ или конфликт с регистром |
| `E1008` | `DuplicateEntry` | Несколько директив `.entry` |

## E2xxx — assembler и статические проверки

| Код | Имя | Описание |
|---|---|---|
| `E2001` | `InvalidOperandCount` | Неверное число операндов |
| `E2002` | `InvalidOperandType` | Неверный тип операнда |
| `E2003` | `RegisterOutOfRange` | Регистр вне `r0..r15` |
| `E2004` | `UnknownLabelOrSymbol` | Неизвестная метка или символ |
| `E2005` | `EmptyProgram` | Нет исполняемых инструкций |
| `E2006` | `InvalidFrameSize` | Недопустимый размер кадра |
| `E2007` | `UndefinedWord` | Константа `.word` не определена до использования |
| `E2008` | `CfgCallDepthError` | `RET` без соответствующего `CALL` на пути CFG |
| `E2009` | `CfgFrameDepthError` | Небалансные `ENTER`/`LEAVE` или кадр при HALT |

## E3xxx — исполнение

| Код | Имя | Описание |
|---|---|---|
| `E3001` | `PcOutOfRange` | PC вышел за инструкции без `HALT` |
| `E3002` | `MemoryOutOfRange` | Адрес вне `[0, 4096)` |
| `E3003` | `DivisionByZero` | Нулевой делитель для `DIV`/`MOD` |
| `E3004` | `IntegerOverflow` | Переполнение знакового 64-битного вычисления |
| `E3005` | `InputError` | Не удалось прочитать целое число |
| `E3006` | `StackUnderflow` | Чтение пустого стека данных |
| `E3007` | `StackOverflow` | Превышена глубина стека вызовов или данных |
| `E3008` | `ReturnWithoutCall` | `RET` без активного вызова |
| `E3009` | `InstructionLimitExceeded` | Превышен лимит выполнения в 10 000 000 шагов |
| `E3010` | `LeaveWithoutEnter` | `LEAVE` без активного кадра |

## E4xxx — heap, объекты и GC

| Код | Имя | Описание |
|---|---|---|
| `E4001` | `OutOfMemory` | Закончилась арена heap |
| `E4002` | `NullReference` | Нулевая или освобождённая ссылка |
| `E4003` | `IndexOutOfBounds` | Индекс поля/массива вне диапазона |
| `E4004` | `ClassCast` | Неверный `CHECKCAST` или неизвестный class ID |
| `E4005` | `MissingStackMap` | На safepoint отсутствует проверенная stack map |

## W1xxx — предупреждения verifier-а

| Код | Имя | Описание |
|---|---|---|
| `W1001` | `UnreachableAfterHalt` | Недостижимая инструкция после `HALT` |
| `W1002` | `UnreachableAfterJump` | Недостижимая инструкция после перехода/в мёртвом блоке |

Практические примеры — в [usage-examples.md](./usage-examples.md#6-ошибки-загрузки-и-исполнения).
