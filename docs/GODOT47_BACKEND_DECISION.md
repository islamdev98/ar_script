# قرار Backend التنفيذ — Godot 4.7

## النتيجة

لا يصح إعلان اكتمال تنفيذ `.ar` حاليًا. النسخة الحالية تسجل `ScriptLanguageExtension` و`ScriptExtension` وتنشئ غلاف `GDExtensionScriptInstanceInfo3`، لكن callbacks الخاصة بالخصائص والتنفيذ لا تزال فارغة أو تعتمد على `ArRuntime` غير المسجل.

## لماذا لا نضع GDScript داخل GDExtension وننتهي؟

`GDScript` في محرك Godot يملك `instance_create(Object *p_this)` ويعيد `ScriptInstance*` داخليًا. هذه نقطة داخلية في واجهة C++ للمحرك وليست جزءًا من واجهة GDExtension العامة التي يستهلكها godot-cpp. واجهة GDExtension تسمح بإنشاء ScriptInstance خاص باللغة عبر جدول callbacks، لكنها لا تقدم API عامة لتحويل `GDScript` إلى ScriptInstance مربوط بنفس الـ Object الذي يحمل `ArScript`.

بناء proxy Node كابن للـ Node الأصلي ليس بديلاً مكافئًا: `self` والخصائص والـ notifications وعمليات الشبكة والـ NodePath ستشير إلى كائن مختلف. لذلك لا نعتمده كحل إنتاجي ولا ندّعي أنه يجعل لغة آر متوافقة بالكامل مع GDScript.

مراجع Godot 4.7:
- `Script` يعرّف دورة السكريبت العامة: https://docs.godotengine.org/en/4.7/classes/class_script.html
- `ScriptExtension` يحدد نقاط الامتداد للغات الخارجية: https://docs.godotengine.org/en/4.7/classes/class_scriptextension.html
- GDExtension هي واجهة امتداد أصلية، وليست بحد ذاتها لغة سكريبت: https://docs.godotengine.org/en/4.7/engine_details/engine_api/gdextension/index.html
- تنفيذ GDScript الداخلي يبيّن أن `instance_create(Object*)` يعيد `ScriptInstance*`: https://github.com/godotengine/godot/blob/master/modules/gdscript/gdscript.h

## مساران صالحان

### A — محرك Godot مخصص (الأقرب لتطابق GDScript)

إضافة لغة آر كموديول داخل مصدر Godot، بحيث يمكن للـ backend استخدام واجهات `ScriptInstance` و`GDScript` الداخلية بشكل صحيح. المقابل: يجب بناء نسخة Godot مخصصة، ولا تكفي GDExtension مستقلة.

### B — GDExtension مستقلة (توزيع أسهل)

تنفيذ parser + bytecode/VM أصليين في C++، مع ربط العمليات بـ `Variant`, `Object`, `ClassDB`, `Callable`, `Signal` و`Node`. هذا يحافظ على استقلالية الإضافة، لكنه يعني أن آر لغة مستقلة ذات توافق API مع Godot، وليست مجرد syntax عربية لـ GDScript. يلزم تعريف subset واضح أولاً ثم توسيعه.

## قرار النسخة الحالية

لا يتم إضافة proxy Node ولا تضمين Python. يبقى `ArRuntime` عقدًا غير موصول حتى يُختار أحد المسارين ويُنفذ فعليًا. الاختبارات الحالية تتحقق من النواة والتحويل فقط، ولا تثبت تشغيل السكريبتات على Nodes.

## بوابة القبول قبل إعلان Runtime

1. ربط `.ar` بـ Node موجود من المحرر ومن `set_script()`.
2. استدعاء دوال المستخدم من `Object::call()` وإرجاع القيم والأخطاء الصحيحة.
3. دعم `_init`, `_enter_tree`, `_ready`, `_process`, `_physics_process`, `_exit_tree` بالترتيب الصحيح.
4. خصائص قابلة للقراءة والكتابة وتظهر في Inspector مع القيم الافتراضية والأنواع.
5. إشارات معرفة في السكريبت قابلة للاتصال والإرسال.
6. وراثة من Native Godot class ومن `.ar` أخرى، مع منع الدورات.
7. إعادة تحميل آمنة وتحرير instances من غير dangling pointers.
8. اختبارات تشغيل فعلية على Godot 4.7 editor وexport، وليس اختبارات C++ النقية فقط.
