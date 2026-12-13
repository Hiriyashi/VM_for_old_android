# CustomVM Object Model

- **Classes** (`.class Name [extends Parent]`, `.field name [ref]`, `.method name label`, `.endclass`): inherit parent fields sequentially; `totalFields` determines instance size.
- **Instances**: `ObjectHeader` (`ObjKind::Instance`, `classId`, `size`, `marked`, `identityHash`, `length` slots).
- **Arrays**: `ObjKind::Array`, bounds-checked `AGET`/`ASET`, length via `LEN`.
- **Strings**: `ObjKind::String`, UTF-8, interned via `ObjectRegistry::internString`.
- **Checks**:
  - Null dereference (`0` or freed ref) -> `E4002 NullReference`.
  - Array/field index out of bounds -> `E4003 IndexOutOfBounds`.
  - Invalid `CHECKCAST` -> `E4004 ClassCast`.
