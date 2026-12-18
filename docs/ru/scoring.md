# Состояние реализации по разбалловке

| Пункт | Реализация и тесты | Статус |
|---|---|---|
| Обязательное ядро: ISA, loader, interpreter, арифметика, переходы, ввод/вывод и ошибки — 40 | `include/core/`, `src/core/`, `include/runtime/`, `src/runtime/`, `tests/vm_tests.cpp` | Работает на host; проверяйте целевой сценарий тестами |
| Функции и call stack — до 15 | `FrameStack`, `CALL`/`RET`, `CALLI`; `test_functions` | Вызовы есть; у frame locals нет отдельных ISA команд чтения/записи |
| Assembler — до 6 | `assembler.cpp`, `loader.cpp`, `test_assembler` | Работает для текстового ISA, не генерирует native code |
| Disassembler — до 2 | `disassembler.cpp`, `test_disassembler` | Частично: канонический текстовый round-trip из `Program`, без декодера бинарного bytecode |
| Трассировка — до 2 | `tracer.cpp`, `test_tracer` | Работает |
| Статический verifier — до 20 | `verifier.cpp`, `test_verifier`, некорректные тестовые программы | Частично: нет точного dataflow/type анализа и реального module resolver |
| Debugger — до 10 | `debugger.cpp`, `test_debugger` | Интерактивный и скриптовый режимы |
| Profiler — до 10 | `profiler.cpp`, `test_profiler` | Есть sampling и instrumentation; время зависит от host |
| Heap и HandleTable — до 15 | `heap.cpp`, `test_heap` | Учебный allocator с bump allocation и повторным использованием first-fit блоков |
| Объектная модель — до 15 | `object_model.cpp`, `test_objects` | Классы, наследование, поля, массивы; строки не доступны из ISA |
| Mark-sweep GC — до 20 | `gc.cpp`, `test_gc`, `test_stackmaps` | Консервативный прототип |
| Moving/copying GC — до 15 дополнительно | — | Не реализовано |

Таблица отражает состояние кода, но не гарантирует число баллов: их назначает
преподаватель с учётом полноты и качества. Команды для демонстрации отдельных
возможностей приведены в [практических примерах](./usage-examples.md).
