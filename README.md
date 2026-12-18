# ar_script — لغة آر داخل Godot (GDExtension)

المرحلة الحالية: هيكل المشروع + تسجيل اللغة (ملفات `.ar` تظهر وتتحمل وتتحفظ). التنفيذ لسه.

## البناء
- GitHub Actions: ادفع الكود، نزّل artifact باسم `ar_script-windows`، وانسخ `addons/ar_script` لمشروعك.
- محليًا: `cmake -S . -B build -A x64 -DGODOTCPP_TARGET=template_debug && cmake --build build --config Release`

## بعد النسخ
أعد تشغيل Godot (لغات السكريبت مش بتتحمّل أثناء التشغيل). بعدها `New Script` أو افتح `examples/hello.ar`.

## الكلمات المحجوزة
المصدر الوحيد: `tools/keywords.py` (نسخة من keywords.py الأصلي). بعد تعديله شغّل `python tools/gen_keywords.py`.
