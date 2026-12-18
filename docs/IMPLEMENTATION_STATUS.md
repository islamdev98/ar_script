# AR Script — implementation status (Godot 4.7 target)

Updated: 2026-12-18

## Primary architecture decision

The recommended and now prioritized execution path is **`.ar` source → native C++ translator → generated `.gd` → Godot GDScript runtime**. The editor plugin in `addons/ar_script/editor/` provides automatic regeneration and an Attach command. Generated scripts are normal GDScript resources under `res://ar_generated/`; therefore Godot, not a custom VM, owns script execution, Inspector integration, signal semantics, inheritance, debugging, and export compilation.

The generated `.gd.map.json` companion stores the source `.ar` path and a generated-line-to-source-line array. Keyword translation is line-preserving. If the plugin inserts a default `extends Node`, the generated first line maps to `0` (synthetic); remaining lines map directly to `.ar` source lines. This is source-map data only: the debugger currently displays generated `.gd` locations and no source-aware debugger UI has been implemented.

### Editor workflow

- Enable `Ar Script` in Project Settings → Plugins.
- Select a Node and run **Project → Tools → Ar Script: Attach .ar to Selected Node...**.
- Generated GDScript is written to `res://ar_generated/` and attached as an ordinary `GDScript` resource.
- The plugin scans `.ar` files and regenerates outputs after filesystem changes. Generated files are ordinary project resources and are included by Godot's normal export pipeline.

## Implemented in the current source snapshot

- Native C++ GDExtension registration and `.ar` resource loading/saving.
- Native token-aware Arabic keyword translation to GDScript, preserving strings, comments, and line positions.
- `ArScript.get_translated_source()` is exposed to the editor plugin.
- Editor plugin with `.ar` source discovery, generated `.gd` output, automatic regeneration, selected-Node attach command, and `.gd.map.json` line mapping.
- The generated script uses `extends Node` when the source has no explicit `extends` declaration.
- Existing experimental native `ScriptExtension`/`ScriptInstance`, declaration AST, and limited native VM/API bridge remain in the repository but are not the recommended execution backend.

## Important limits of the new primary path

- The translator is still a keyword/token translator, not a full Arabic grammar. It translates supported Arabic keywords and leaves GDScript syntax/expressions otherwise intact; source must be valid GDScript after translation.
- Generated scripts are attached as normal `.gd` scripts. Editing `.ar` regenerates `.gd`, but the debugger currently points at generated files. The JSON map is groundwork for remapping diagnostics and navigation; no debugger integration exists yet.
- The editor plugin and generated scripts have not been executed in a real Godot 4.7 editor in this environment. GDExtension binaries are not included and must be built for the editor platform before the plugin can load the native `.ar` resource loader.
- A separate export-time regeneration hook/CI command has not been implemented. The plugin regenerates during editor filesystem scans; verify generated files are current before command-line exports.
- Godot's Inspector, signals, inheritance, and debugger are inherited from GDScript only for constructs the translator correctly converts into valid GDScript. The language does not yet provide a distinct semantic layer for all Arabic syntax.

## Experimental native VM status

The following older implementation remains available as experimental code:
- Declaration AST for class name, base type, functions, typed parameters/returns, variables/constants, and signals.
- Per-Node property storage in `ScriptInstance` and metadata callbacks.
- Numeric expression/function VM and a typed primitive Godot API bridge using `Object::callp`, `Object::get`, and `Object::set`.
- Fake-host C++ tests for primitive API values and calls.

It is not feature-complete and is not the primary route. It still lacks full Variant support, complete statement/control-flow parsing, general user-function dispatch, full Godot API values, lifecycle callbacks, complete signals/inheritance, and source-aware debugger integration.

## Verification status

- Pure C++ core tests cover the native translator, parser/AST subset, arithmetic/function VM, typed primitive API VM, and Unicode normalization.
- The Godot editor plugin cannot be runtime-verified here because no Godot 4.7 executable/editor or built GDExtension binaries are available in the environment.
- Do not claim editor attach, debugger remapping, or exported builds are verified until tested in Godot 4.7.

## Arabic editor tooling (0.3.0)

Implemented a dedicated bottom-panel `.ar` editor in the editor plugin. It uses
Godot `CodeEdit` + `CodeHighlighter` for Arabic keyword/operator highlighting,
GDScript keyword highlighting, common Godot types, comments and string regions.
It enables line numbers, folding, automatic indentation, bracket completion and
matching-brace highlighting.

Semantic completion is driven by `CodeEdit` completion requests. It offers:

- All Arabic source keywords and aliases from `tools/keywords.py`.
- Native GDScript keywords and common built-in functions.
- Current-file function signatures, signals and declared variables/constants.
- Godot class names in type contexts.
- Methods, properties and signals queried from `ClassDB` for the active base type.
- Receiver inference for typed variables and common built-in value types.

Known limits: this is not a full semantic analyzer/LSP. It does not resolve
arbitrary expression return types, custom project-script class inheritance,
all generic element types, or plugin classes not registered with `ClassDB`.
The editor opens through `Project > Tools > Ar Script: Open Arabic Editor...`;
Godot native Script Editor double-click integration is not implemented. These
features have static integration tests, but the plugin has not yet been loaded
inside a Godot 4.7 editor in this environment.


## GDScript grammar compatibility pass (2026-12-18)

The translator contract is now explicit: Ar Script is an Arabic lexical layer
over native GDScript, not a replacement grammar. The scanner preserves native
GDScript tokens and syntax byte-for-byte outside recognized Arabic tokens, while
translating Arabic spellings for GDScript declarations, control flow, operators,
annotations, literals, and selected built-ins. It is quote/comment/triple-string
aware and preserves source line count.

Added/expanded aliases include enum/static/when/elif/as/preload/load, export and
editor annotations, rpc, onready, warning controls, abstract/icon/static-unload,
and the existing declaration/control-flow/operator aliases. Annotation aliases
are recognized only after `@`, so ordinary identifiers are not rewritten.
`أو` maps to `elif` only at the start of a logical line and to `or` elsewhere.

Native GDScript grammar is passed through, including typed declarations, typed
arrays/dictionaries, accessors, inner classes, static functions, lambdas,
Callable, match/when patterns, loops, await, casts, and API expressions. A
representative C++ translation test and `examples/gdscript_full_grammar.ar`
cover these constructs. Python-only syntax words are no longer translated to
invalid GDScript tokens.

This is broad GDScript 4.x syntax compatibility by pass-through, not a full
independent grammar validator. The actual parser/type checker is Godot's GDScript
parser after generation. Exact acceptance of version-specific grammar and
project semantics must be verified by running the generated `.gd` through the
target Godot 4.7 editor/headless executable; that engine-level validation was
not available in this environment.


## Arabic Godot API Dictionary (2026-12-18)

- Added `addons/ar_script/editor/api_dictionary.gd` with reviewed Arabic aliases for common Godot classes, built-in types, lifecycle callbacks, Node/CharacterBody methods, properties, Input APIs, and utility functions.
- Added lexical identifier translation after keyword translation; quoted strings and comments are preserved.
- The editor now builds `res://ar_generated/godot_api_catalog.json` from the running engine's ClassDB, including class inheritance, methods, argument names, properties, and signals.
- Semantic completion and syntax highlighting consume the shared Arabic alias table; member aliases are filtered against the inferred ClassDB receiver.
- Static tests pass. Runtime validation inside Godot 4.7 is still required. ClassDB inventory is exhaustive for the running build, but Arabic aliases are curated rather than falsely auto-translated for every API symbol.


## Native API alias integration pass (2026-12-18)

- Added `tools/gen_api_aliases.py` and generated `src/ar_api_aliases.gen.h` from the reviewed editor alias dictionary. The native C++ translator and editor completion now share the same curated alias source.
- The native translator maps reviewed Arabic class/type/singleton/member/property/lifecycle/function aliases to canonical Godot identifiers while preserving string literals and comments.
- Added a declaration-name protection pass for declared variables/constants/signals/classes/loop variables and function parameters, so a user symbol whose spelling matches an API alias is not blindly rewritten.
- Removed the editor's former second lexical identifier pass. That pass ran after native translation and could rewrite user-defined identifiers without access to the native declaration set.
- Added `examples/arabic_movement.ar` and C++ regression coverage for Arabic base class, type, lifecycle, singleton, method and property aliases plus local-symbol preservation.
- CI now regenerates and checks both generated translation tables.
- Pure C++ and static editor tests pass in the current container. This is not a Godot 4.7 runtime verification: no Godot executable or built GDExtension binaries are present here. The declaration protection is lexical and intentionally not described as a full scope-aware semantic resolver yet.
