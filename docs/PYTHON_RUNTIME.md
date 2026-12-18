# Runtime backend decision

The earlier CPython embedding proposal is superseded. The project should not depend on Python for runtime conversion or execution.

The native translator now lives in `src/ar_transpiler.cpp`. It tokenizes source sufficiently to replace recognized Arabic keywords without modifying strings or comments, and caches translated GDScript text in `ArScript`.

This is not yet an execution backend. `ArRuntime` remains an interface, and no concrete runtime is registered. The next blocking task is a Godot 4.7-compatible bridge that compiles the translated GDScript and dispatches its methods/notifications while preserving the `.ar` script's owner, properties, signals, inheritance, and lifecycle.

See `IMPLEMENTATION_STATUS.md` for the exact supported subset and remaining work. Do not add CPython as a workaround.
