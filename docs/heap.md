# CustomVM Heap

The object heap (`include/runtime/heap.hpp`, `src/runtime/heap.cpp`) is a fifth, separate runtime structure — distinct from the call stack, data stack, activation frames, and the 4096-cell VM memory (`[0, 4096)`).

- **Arena**: `mmap` on Android (`__ANDROID__`), `malloc`/`free` on host.
- **Allocation**: bump-pointer allocation with configurable alignment; OOM throws `E4001 OutOfMemory`.
- **Accounting**: `capacityBytes`, `usedBytes`, `freeBytes`, `peakBytes`, `objectCount`. Printed via `--heap-stats` after `HALT`.
- **HandleTable**: holds temporary object roots across safepoints (`createHandle`, `releaseHandle`, `get`, `set`, `roots`). Handles remain live roots until `releaseHandle` or `clear`.
