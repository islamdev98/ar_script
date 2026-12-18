# ar_script — لغة آر داخل Godot 4.7

## الحالة الحالية

- `.ar` Resource + تسجيل `ScriptLanguageExtension` / `ScriptExtension`.
- تحميل وحفظ ملفات `.ar` وربط ScriptInstance shell مع الـ Node.
- تطبيع الكلمات العربية وفحص بنية أساسي برسائل عربية `AR001`–`AR008`.
- محوّل كلمات أصلي C++ يحافظ على النصوص والتعليقات، ولا يحتاج Python وقت التشغيل.
- تخزين النص المترجم داخل `ArScript` والتحقق من أخطاء التحويل.
- اختبارات C++ تشمل المحوّل الأصلي، مع مقارنة التطبيع على آلاف عينات Unicode.
- قوالب عربية، اكتشاف الدوال، الانتقال لسطر الدالة، وتوليد stub لدالة جديدة، مع تحويل `اطبع` إلى `print`.

**تنبيه مهم:** يوجد الآن Backend تنفيذي أصلي محدود للأوامر الحسابية والدوال البسيطة، لكنه ليس Runtime كاملًا. لا تزال الشروط والحلقات واستدعاءات Godot والإشارات والوراثة والـ debugger غير مكتملة. كما أن بناء GDExtension ضد Godot 4.7 لم يتم التحقق منه بعد. راجع `docs/IMPLEMENTATION_STATUS.md` لمعرفة الحدود الدقيقة.

## البناء

المشروع يستهدف Godot 4.7 و`godot-cpp` المطابق له:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target ar_script
```

اختبارات النواة الأصلية بدون Godot أو Python:

```sh
cmake -S . -B build-tests -DAR_BUILD_TESTS=ON
cmake --build build-tests --config Release --target ar_core_test
ctest --test-dir build-tests -C Release --output-on-failure
```

الـ GDExtension binaries لا تُضمّن في حزمة المصدر؛ يجب بناؤها لكل منصة/معمارية قبل تشغيل الإضافة. راجع `addons/ar_script/ar_script.gdextension`.

## مثال

```text
دالة عند_البدء():
    اطبع("أهلاً من آر")

دالة عند_التحديث(دلتا):
    تجاوز
```

## الملفات الأساسية

- `src/ar_transpiler.*`: المحوّل الأصلي.
- `src/ar_lint.*`: الفحص البنيوي.
- `src/ar_script.*`: Resource وScriptInstance shell.
- `src/ar_runtime.h`: عقد الـ Runtime المستخدم بواسطة الـ VM والـ ScriptInstance.
- `src/ar_language.*`: تكامل محرر Godot واللغة.

## AST/parser update

The native front-end now builds a declaration AST for `class_name`, `extends`, functions, typed parameters/returns, variables, constants and signals. It exposes declaration metadata and parser diagnostics to the editor, and offers basic keyword/current-file completion. This is still a declaration parser, not the full statement/expression parser or executable VM; see `docs/IMPLEMENTATION_STATUS.md` for the exact boundary.

### Latest native runtime work

The current snapshot adds per-Node script property storage, a numeric function VM, and a separate typed primitive API VM. See `docs/IMPLEMENTATION_STATUS.md` for exact scope and limitations.


### Native VM progress

The native runtime currently executes a documented subset of function bodies. The typed API VM handles primitive values and direct calls to the owning Node; this is not a complete general-purpose `.ar` runtime. Control flow, collections, arbitrary Object values, lifecycle dispatch, inheritance and debugging remain incomplete.


## Godot API calls (typed primitive phase)

The native API VM can call methods on the Node that owns the `.ar` script. It supports `int`/`float`, `bool`, `String`, and `null` arguments/returns, primitive owner property reads/writes, `print()` (also Arabic `اطبع()`), and `emit_signal()` through the owner. Examples are in `examples/godot_api_calls.ar`.

This is not yet unrestricted Godot `Variant` support: Object/Node values, `get_node()` chaining, Vector/Color/Transform values, arrays/dictionaries, static ClassDB calls, and Callable are not supported. The C++ core tests use a fake host; the GDExtension adapter still needs a real Godot 4.7 build/runtime verification.

## Recommended workflow: `.ar` → native GDScript (Godot 4.7)

The recommended product path is now **transpile to real GDScript**, not the experimental standalone VM. This lets Godot's own GDScript compiler/runtime provide execution, inherited Node behavior, Inspector integration, signals, debugger support, and export behavior.

1. Build and install the `ar_script` GDExtension as described above (the extension provides the `.ar` resource loader and native translator).
2. Enable **Project → Project Settings → Plugins → Ar Script**.
3. Use **Project → Tools → Ar Script: Attach .ar to Selected Node...** after selecting a Node in the Scene tree.
4. The plugin writes generated scripts under `res://ar_generated/` and attaches the generated `.gd` Script to the selected Node. The `.ar` file remains the editable source of truth.
5. The plugin regenerates generated files when the project filesystem changes. Generated `.gd` files are ordinary project scripts, so Godot's normal parser, debugger and exporter operate on them.

Each generated script has a companion `.gd.map.json` file containing the original `.ar` path and a generated-line-to-source-line table. Keyword translation currently preserves line positions; an automatically inserted default `extends Node` line is marked as synthetic (`0`) in the map. Godot's built-in debugger will initially show generated `.gd` paths/lines; the map is the basis for source-aware navigation and diagnostics, not a debugger UI integration yet.

The previous `ScriptExtension` + native VM route remains in the source as an experimental backend, but it is no longer the recommended execution path for the user-facing language. The generated GDScript path is the priority.

## Arabic editor: syntax highlighting and semantic completion

The editor plugin now exposes a dedicated **Ar Script** bottom-panel editor from
`Project > Tools > Ar Script: Open Arabic Editor...`. It edits `.ar` files directly,
keeps the Arabic source as the source of truth, and offers **Save and Translate**.

Editor features:

- `CodeHighlighter` colors every keyword/alias declared by `tools/keywords.py`,
  GDScript keywords, common built-ins and common Godot types. Strings and `#`
  comments have separate regions.
- `CodeEdit` provides line numbers, folding, automatic indentation, matching
  brackets and string/comment-aware editing.
- `Ctrl+Space` opens semantic completion. Typing `.` requests member completion.
- Completion includes current-file functions/signals/variables, Arabic and native
  keywords, built-in functions, Godot classes, and inherited methods/properties/
  signals discovered through `ClassDB`.
- Typed receivers such as `متغير اللاعب: CharacterBody2D` are resolved for member
  completion. Common built-in Variant types (`Vector2`, `Vector3`, `Color`,
  `String`, `Array`, `Dictionary`) have curated member lists.

The completion engine is semantic within the available declaration/type hints, not
an LSP or full GDScript type checker. It does not yet infer arbitrary expression
return types, generic collection element types, project-script inheritance chains,
or plugin-provided custom classes that are not registered in `ClassDB`. The custom
editor is opened from the Tools menu; double-click integration with Godot's native
Script Editor is not claimed. Godot 4.7 runtime validation is still required.

Static editor integration checks:

```sh
python tests/check_ar_editor_features.py
```


## GDScript grammar compatibility (translator contract)

Ar Script does not implement a second GDScript parser or runtime. It uses a
source-preserving lexical translation layer: Arabic spellings of GDScript
keywords/operators/annotations are replaced with their native GDScript tokens,
while the rest of GDScript syntax is passed through unchanged. This makes native
GDScript constructs available without reimplementing their grammar: annotations,
class declarations, enums, typed variables/collections, accessors, static and
regular functions, lambdas/Callable, match patterns and guards, loops, await,
casts, operators, and native API expressions.

See `examples/gdscript_full_grammar.ar` for a compatibility sample and
`docs/GDSCRIPT_GRAMMAR_COMPATIBILITY.md` for the exact support boundary. The
translator tests assert token-preserving conversion; only Godot's own GDScript
parser can certify semantic/type validity for a given project and engine version.
Python-only syntax aliases (try/except/finally, async, lambda, raise, del,
global/nonlocal, and Python yield) are deliberately not translated into
nonexistent GDScript constructs. Use GDScript's native `await` and `func(...)`
lambda syntax instead.


## Arabic Godot API names

The editor plugin includes a shared Arabic alias dictionary for common Godot APIs. On startup it queries the active engine's `ClassDB` and writes a full canonical API inventory to `res://ar_generated/godot_api_catalog.json`. Arabic identifiers are translated lexically while preserving strings and comments. See `docs/ARABIC_GODOT_API_DICTIONARY.md` for coverage boundaries and details.

## Arabic Godot API aliases

The native translator now consumes the same reviewed alias dictionary used by the Arabic editor:

```gdscript
يمتد عقدة_ثنائية_الأبعاد
متغير السرعة: عدد_عشري = 220.0

دالة _عند_الجاهزية():
    اطبع("مرحباً")

دالة _معالجة(دلتا: عدد_عشري):
    اذا إدخال.هل_ضغط_على("ui_right"):
        الموضع.س += السرعة * دلتا
```

The translator emits ordinary GDScript (`extends Node2D`, `float`, `_ready`, `Input.is_action_pressed`, `position.x`, etc.). Strings and comments are preserved. Declared variable/constant/signal/class names and function parameters are protected from API-alias rewriting. The protection is lexical and conservative; it is not yet a complete scope-aware semantic resolver.

The generated native alias header is maintained with:

```sh
python tools/gen_api_aliases.py
```

Run the core/static suite with `python tests/run_tests.py`. Godot 4.7 editor/headless runtime validation is still required before treating the editor integration as production-verified.
