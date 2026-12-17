# Архитектура CustomVM

## Слои проекта

- **`runtime/` (`vm_runtime`)**: состояние VM, стек данных, кадры, heap,
  `HandleTable`, модель объектов и mark-sweep GC.
- **`core/` (`vm_core`)**: ISA, loader, assembler, disassembler, verifier,
  interpreter и интерфейсы hooks.
- **`tools/` (`vm_tools`)**: tracer, debugger и profiler, подключаемые к
  interpreter через интерфейсы.

Зависимости библиотек направлены от инструментов к ядру и runtime. Interpreter
не должен напрямую зависеть от конкретной реализации tracer-а: он общается с
`ITraceSink`. `vm_bench` — отдельная программа, которая запускает проверяемые
нагрузки и сохраняет CSV/SVG без библиотек построения графиков.

```text
vm_exec
 ├── vm_tools
 │    └── vm_core
 └── vm_core
      └── vm_runtime

vm_bench ── vm_core ── vm_runtime
```

Сборка: [CMakeLists.txt](../../CMakeLists.txt). Общее описание компонентов:
[architecture.md](../en/architecture.md).
