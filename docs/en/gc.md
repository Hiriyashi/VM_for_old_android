# CustomVM Garbage Collector

## Mark-Sweep Collector

- **Roots**: all VM registers, data-stack values, activation-frame locals, `HandleTable` slots, and interned strings. Candidate values are matched against the heap's live-object registry before marking.
- **Safepoints**: `CALL`, `CALLI`, `GC`, `NEW`, `NEWARR`, and backward branches. `--gc-at-pc <pc>` requests collection at exactly that PC, which must have a verified stack map. `--gc-after <n>` requests collection after at least `n` completed instructions and defers it to the next verified safepoint. If that point is an explicit `GC`, that instruction performs the requested collection; if execution halts first, the pending request is not run.
- **Missing Stack Map**: if no `StackMapEntry` exists for the current safepoint PC, GC throws `E4005 MissingStackMap` and refuses to fall back to conservative scanning.
- **Reference Tracking (`refMask`)**: the verifier currently emits an all-register conservative mask at safepoints; it is a safe over-approximation, not precise liveness or type analysis. The collector also scans stack and frame values, because these may hold references too.
- **Write Barrier**: `GarbageCollector::writeBarrier(obj, val)` is hooked in `PUTF` and `ASET` as a no-op for mark-sweep, ready for future generational/moving GC.
- **Profiler Integration**: GC pause duration is reported via `IProfileHook::onGcPause`.
- **Determinism**: automatic threshold GC can be disabled via `--no-auto-gc` or `WVM_NO_AUTO_GC=1`.
