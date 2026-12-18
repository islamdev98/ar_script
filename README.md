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
- `src/ar_runtime.h`: عقد الـ Runtime المنتظر.
- `src/ar_language.*`: تكامل محرر Godot واللغة.

## AST/parser update

The native front-end now builds a declaration AST for `class_name`, `extends`, functions, typed parameters/returns, variables, constants and signals. It exposes declaration metadata and parser diagnostics to the editor, and offers basic keyword/current-file completion. This is still a declaration parser, not the full statement/expression parser or executable VM; see `docs/IMPLEMENTATION_STATUS.md` for the exact boundary.

### Latest native runtime work

The current development snapshot adds per-Node script property storage and a tested numeric-expression bytecode VM. See `docs/IMPLEMENTATION_STATUS.md` for exact scope and limitations. The VM is a foundation and is not yet wired to execute full `.ar` function bodies.


### Native VM progress

A first native numeric function VM is now included. It supports a constrained subset of translated function bodies (numeric parameters, assignments, arithmetic expressions and `return`) and is registered as the ScriptInstance method-call backend. It is not yet a complete general-purpose `.ar` runtime: control flow, strings/collections, Godot API calls, lifecycle dispatch, signals, inheritance and debugging are still pending. See `docs/IMPLEMENTATION_STATUS.md` before relying on the current subset.
