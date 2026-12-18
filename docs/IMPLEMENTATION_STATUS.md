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
