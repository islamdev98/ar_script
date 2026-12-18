# AR Script — implementation status (Godot 4.7 target)

Updated: 2026-12-18

## Implemented in the current source snapshot

- Native C++ GDExtension language registration and `.ar` resource loading/saving.
- `ScriptExtension` resource and native `ScriptInstance` shell attached to Godot Objects.
- Arabic keyword normalization, token-aware keyword translation, and structural lint diagnostics.
- Declaration AST for class name, base type, functions, typed parameters/returns, variables/constants, and signals.
- Duplicate declaration diagnostics and malformed function declaration diagnostics.
- Per-Node property storage in `ScriptInstance`; declared properties are initialized independently for each owner and have basic get/set behavior. Constants are read-only through the instance setter.
- Script metadata callbacks for method, property, signal, member, constant, and source-line reflection.
- Basic keyword/current-file symbol completion and language templates/function navigation.
- Pure C++ numeric expression compiler and stack VM.
- Limited function-body compiler/VM: numeric parameters, numeric local/instance assignments, arithmetic expressions, expression statements, and `return`.
- A registered native `ArRuntime` adapter routes supported ScriptInstance method calls to the numeric VM. Numeric declared instance fields are loaded into the call scope and assigned fields are copied back to the instance store.
- VM diagnostics are isolated per function where possible; unsupported code in one function does not prevent another supported function from running.
- No Python interpreter or Python package is needed at runtime.

## Executable language subset — important limits

This is a first executable subset, **not a complete general-purpose language runtime**.

- Values are numeric (`int`/`float`); strings, booleans, arrays, dictionaries, objects, resources, and typed Variant conversion are not implemented in the VM.
- No conditional or loop bytecode yet: `if`/`elif`/`else`, `while`, `for`, `match`, `break`, and `continue` are not executable.
- User-defined function calls, recursion, lambdas, coroutines/`await`, exceptions, and static typing enforcement are not implemented.
- Godot API calls such as `print()`, `get_node()`, `queue_free()`, `emit_signal()`, and property/method calls on Objects are not implemented.
- Lifecycle dispatch is not implemented; `عند_البدء`, `عند_التحديث`, and physics callbacks are not automatically called.
- Signal connection/emission, `.ar` inheritance/override dispatch, and base-class resolution are not implemented. Signal declarations are metadata only.
- Inspector property-list allocation/free callbacks and full property revert/state integration still need completion; metadata exposure alone is not equivalent to a fully integrated Inspector experience.
- No stack debugger, breakpoints, source maps, semantic/type-aware completion, or dedicated editor syntax highlighter yet.

## Build and verification status

- `python tests/run_tests.py` passes the pure C++ core suite, including parser, expression VM, function VM, state write-back, diagnostics, and Unicode normalization parity across 9,525 samples.
- The GDExtension C++ adapter has **not** been compiled against actual Godot 4.7 `godot-cpp` headers in this environment. Do not assume the Godot ABI adapter builds until compiled and tested in a real Godot 4.7 setup.
- No Godot editor/runtime or exported game test has been completed here.
- Android/Web/macOS/Windows/Linux binaries are not included; each target must be built separately.

## Architectural constraint

The public GDExtension API does not expose GDScript's internal same-owner `instance_create(Object*)`. A child-node proxy would change `self` semantics and is not an accepted substitute. This project is following a standalone native VM path for the distributable GDExtension; a Godot source module remains an alternative if exact engine-native language parity is required.

## Recommended remaining implementation sequence

1. Full expression/statement parser and richer AST with exact source spans.
2. Variant value model, boolean/comparison operators, branches, loops, arrays/dictionaries, and function-call frames.
3. Godot adapter for Object/Variant/Callable/ClassDB calls and lifecycle dispatch.
4. Complete ScriptInstance property-list/state/revert callbacks and typed properties.
5. Signals, inheritance, overrides, and type validation.
6. Editor syntax highlighter, semantic completion, debugger, breakpoints, and source maps.
7. Compile the GDExtension against Godot 4.7 and verify editor, runtime, and exports per platform.
