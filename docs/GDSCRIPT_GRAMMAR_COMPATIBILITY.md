# GDScript grammar compatibility

## Architecture

Ar Script is a lexical Arabic layer over the target Godot GDScript grammar.
It does not attempt to parse or reimplement GDScript statements, expressions,
types, control-flow semantics, or runtime behavior. After Arabic tokens are
translated, the generated file is parsed and executed by Godot's own GDScript
compiler/runtime.

This is the compatibility mechanism that gives the language the full native
GDScript grammar surface: every GDScript construct that is valid in the target
Godot version can be written in its native spelling and is preserved by the
translator. Arabic aliases are conveniences for selected grammar terminals;
they do not create new semantics.

## Translated grammar terminals

| GDScript token / feature | Arabic spellings |
|---|---|
| `func` | `دالة`, `داله` |
| `var`, `const` | `متغير`, `متغيّر`; `ثابت` |
| `class`, `class_name`, `extends` | `صنف`, `فئة`; `اسم_الصنف`; `يمتد` |
| `enum`, `signal`, `static` | `تعداد`; `إشارة`, `اشارة`; `ساكن` |
| `if`, `elif`, `else` | `اذا`, `إذا`; `أو` at logical-line start / `إلا_إذا` / `وإلا_إذا`; `وإلا`, `والا` |
| `for`, `while`, `in` | `لكل`; `بينما`; `في` |
| `match`, `when` | `طابق`; `عندما` |
| `return`, `break`, `continue`, `pass` | `ارجع`, `أرجع`; `كسر`; `استمرار`; `تجاوز` |
| `await`, `assert` | `انتظر`; `تأكد`, `تاكد` |
| `self`, `super` | `ذاتية`; `كائن_أساسي` |
| `true`, `false`, `null` | `صحيح`; `خطأ`; `لاشيء`, `لا_شيء` |
| `and`, `or`, `not`, `is`, `as` | `و`; `أو`, `او`; `ليس`; `هو`; `كال`, `كـ` |
| arithmetic/comparison operators | `زائد`, `ناقص`, `ضرب`, `قسمة`, `باقي`, `أس`, `يساوي`, `لا_يساوي`, `أكبر`, `أصغر`, `أكبر_أو_يساوي`, `أصغر_أو_يساوي` |
| built-ins | `اطبع` → `print`; `تحميل` → `load`; `تحميل_مسبق` → `preload` |

## Annotation aliases

Annotation aliases are only substituted when they immediately follow `@`.
The supported aliases cover `@tool`, `@export`, `@export_range`, `@export_enum`,
`@export_file`, `@export_dir`, `@export_global_file`, `@export_global_dir`,
`@export_multiline`, `@export_storage`, `@export_override`, `@export_group`,
`@export_subgroup`, `@export_category`, `@export_flags` and its common 2D/3D
variants, `@export_color_no_alpha`, `@export_node_path`, `@export_custom`,
`@export_tool_button`, `@onready`, `@rpc`, `@icon`, `@static_unload`,
`@abstract`, and warning-control annotations.

## Native syntax passed through unchanged

The translator leaves native GDScript syntax untouched, including (subject to
the target Godot version):

- annotations and annotation arguments;
- `class_name`, `extends`, inner classes, enums and signals;
- typed declarations, nullable types, typed arrays/dictionaries and generics;
- property `get` / `set` accessors;
- static functions and constants;
- lambdas (`func(...)`) and `Callable` expressions;
- `match` patterns and `when` guards;
- `for`, `while`, `break`, `continue`, `pass`, `return`;
- `await`, casts (`as`), type checks (`is`), ternary expressions;
- operators, indexing, dictionary/array literals, node paths, and ordinary API calls.

## Lexical guarantees and limits

- String literals, triple-quoted strings, escaped characters, and comments are
  not keyword-translated.
- Newlines are preserved, so generated line numbers remain aligned with source
  lines (except any synthetic `extends Node` inserted by the editor plugin).
- Native GDScript identifiers and expressions are preserved unless they exactly
  match an Arabic alias token.
- `أو` is `elif` only as the first non-whitespace token on a line; elsewhere it
  is `or`. Use `او` for an unambiguous `or` spelling.
- Python-only forms (`try/except/finally`, `async`, `lambda`, `raise`, `del`,
  `global`, `nonlocal`, and Python `yield`) are deliberately not translated to
  invalid GDScript syntax. Use GDScript's native `await` and `func(...)` forms.

## Validation boundary

The C++ tests validate lexical conversion across representative GDScript
constructs and verify line/string/comment preservation. They do not prove that
all generated scripts type-check. Only the Godot 4.7 parser/type checker can
validate a complete project, including version-specific grammar, imported
classes, plugins, resource paths, and semantic types. The current execution
container does not include a Godot executable or built GDExtension binaries, so
engine-level validation remains an explicit outstanding verification step.
