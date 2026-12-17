# CustomVM Debugger

Exposed via `--debug` (interactive TTY) and `--debug-script <file>` (deterministic scripted mode).

## Commands

- `break <label|pc|line:N>` (`b`): set breakpoint.
- `delete <id>` (`d`): remove breakpoint.
- `continue` (`c`): run until next breakpoint, error, or halt.
- `step` (`s`): step into next instruction.
- `next` (`n`): step over `CALL`/`CALLI`.
- `finish` (`f`): step out of current call frame.
- `info regs|stack|frames|locals|heap|trace`: inspect VM state.
- `print <rN|[addr]>` (`p`): print register or memory cell.
- `help` (`h`), `quit` (`q`).

On VM error, the debugger prints `DEBUG ERROR: ...` and dumps the tracer ring buffer if tracing is enabled.
