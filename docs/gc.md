# CustomVM Garbage Collector

## Mark-Sweep Collector

- **Roots**: registers marked in `StackMapEntry::refMask`, `HandleTable` slots, frame locals, and interned strings.
- **Safepoints**: `CALL`, `CALLI`, `GC`, `NEW`, `NEWARR`, backward branches, `--gc-at-pc <pc>`, `--gc-after <n>`. `vm_exec` runs `Verifier::verifyOrThrow` automatically when a program uses `GC`/`NEW`/`NEWARR` or explicit GC flags.
- **Missing Stack Map**: if no `StackMapEntry` exists for the current safepoint PC, GC throws `E4005 MissingStackMap` and refuses to fall back to conservative scanning.
- **Reference Tracking (`refMask`)**: conservative reference tracking (`no precision guarantee`): `NEW`, `NEWARR`, `GETF`, `AGET`, `LOAD`, and `POP` mark destination registers as potential references; arithmetic/bitwise/`LEN`/`INSTANCEOF` mark destination registers as integers. `refMask` is always a subset of `liveRegisterMask`.
- **Write Barrier**: `GarbageCollector::writeBarrier(obj, val)` is hooked in `PUTF` and `ASET` as a no-op for mark-sweep, ready for future generational/moving GC.
- **Profiler Integration**: GC pause duration is reported via `IProfileHook::onGcPause`.
- **Determinism**: automatic threshold GC can be disabled via `--no-auto-gc` or `WVM_NO_AUTO_GC=1`.
