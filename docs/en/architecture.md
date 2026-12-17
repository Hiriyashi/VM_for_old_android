# CustomVM Architecture

## Layers

- **`runtime/`** (`vm_runtime`): passive VM state (`VmState`), data stack (`Stack`), explicit activation frames (`FrameStack`), object heap (`Heap`, `HandleTable`), object model (`ObjectRegistry`), and mark-sweep GC (`GarbageCollector`). Depends on `core/error.hpp`.
- **`core/`** (`vm_core`): active execution and translation (`isa`, `loader`, `assembler`, `disassembler`, `verifier`, `interpreter`, `error`, `trace_sink`, `debug_hook`, `profile_hook`). Depends on `vm_runtime`.
- **`tools/`** (`vm_tools`): developer/inspection tools (`Tracer`, `Debugger`, `Profiler` implementing `ITraceSink`, `IDebugHook`, `IProfileHook`). Depends on `vm_core` and `vm_runtime`.

## Dependency Edges

```
  vm_exec (src/main.cpp)
     ├──> vm_tools (Tracer)
     │       └──> vm_core (ITraceSink, Disassembler)
     └──> vm_core (Loader, Assembler, Interpreter)
             └──> vm_runtime (VmState, Stack, FrameStack)
```

`Interpreter` communicates with `Tracer` solely through `vm::ITraceSink` (`include/core/trace_sink.hpp`), keeping `vm_core` decoupled from `vm_tools`.

`vm_bench` is a separate executable in `bench/`; it links `vm_core`, validates
its workloads, and writes CSV/SVG output without adding plotting dependencies.
