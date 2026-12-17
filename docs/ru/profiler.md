# Профайлер CustomVM

Профайлер запускается через `--profile` (sampling, период по умолчанию —
1 мс) или `--profile=instrument` (счётчики исполнения). `--profile-out <file>`
записывает JSON, а `--profile-deterministic` исключает wall-clock поля для
воспроизводимого результата.

Корректность счётчиков и детерминированного вывода проверяет `test_profiler`.
Временные пороги намеренно не входят в unit-тесты, поскольку зависят от
машины; измеряйте производительность через `vm_bench`.

## Отключение

- `-DWVM_NO_PROFILER` отключает hooks на этапе компиляции.
- Без флага профилирования interpreter не создаёт profiler; остаётся проверка
  подключённого hook-а.

## Схема JSON

```json
{
  "mode": "instrument",
  "load_time_ns": 12345,
  "verify_time_ns": 6789,
  "alloc_count": 0,
  "gc_pause_ns": 0,
  "functions": [
    {"label": "fib", "calls": 177, "self_steps": 1200, "inclusive_steps": 5000,
     "samples": 0, "self_ns": 10000, "inclusive_ns": 50000}
  ]
}
```
