# Arabic Godot API Dictionary

## Architecture

`addons/ar_script/editor/api_dictionary.gd` is the editor-side API dictionary.
It contains human-reviewed Arabic aliases and queries Godot `ClassDB` at editor
startup to build `res://ar_generated/godot_api_catalog.json`.

The catalog records the installed engine's class list, inheritance, methods,
argument names, properties, signals, and a compact list of built-in Variant
container/math types. It is generated from the actual running Godot version,
so it follows the engine build and enabled native classes instead of relying on
an outdated hand-maintained snapshot.

## Translation

The dictionary performs a lexical identifier pass after keyword translation.
It replaces identifier tokens only; quoted strings, multiline strings, and
comments are preserved. This permits Arabic aliases in declarations, type
positions, member access, and API calls without changing user-facing text.

## Editor integration

The editor uses the same alias table for syntax highlighting and completion.
The canonical ClassDB inventory remains available for exact API discovery;
Arabic aliases are shown where a reviewed alias exists.

## Coverage boundary

The ClassDB catalog is exhaustive for the classes/methods/properties/signals
exposed by the running engine build. Arabic translations are not automatically
invented for every API member: the alias table is intentionally curated to
avoid misleading or ambiguous translations. Unaliased APIs remain usable by
their original Godot names. Built-in Variant members are handled by the editor's
typed completion tables and are not falsely represented as ClassDB classes.

This feature has static source checks, but must still be opened in Godot 4.7 to
validate GDScript parsing and runtime API behavior. The generated catalog is
created only when the editor plugin runs.
