# CustomVM Profiler

Exposed via `--profile` (sampling, default 1 ms) and `--profile=instrument` (deterministic counters). Use `--profile-out <file>` to write JSON, and `--profile-deterministic` to omit wall-clock timing fields for byte-identical JSON output.
Profiler correctness and deterministic output are covered by `test_profiler`. Wall-clock overhead is intentionally not gated by a unit-test threshold because timings vary by host; use `vm_bench` for performance measurements.

## Build-Time & Runtime Disable

- Compile with `-DWVM_NO_PROFILER` to strip profiler hooks from the interpreter loop.
- When `--profile` is not passed, `Interpreter` checks `if (profiler_)` (zero allocations, single predictable branch).

## JSON Schema

```json
{
  "mode": "instrument",
  "load_time_ns": 12345,
  "verify_time_ns": 6789,
  "alloc_count": 0,
  "gc_pause_ns": 0,
  "functions": [
    {"label": "fib", "calls": 177, "self_steps": 1200, "inclusive_steps": 5000, "samples": 0, "self_ns": 10000, "inclusive_ns": 50000}
  ]
}
```
