# -*- coding: utf-8 -*-
"""جداول الكلمات المحجوزة والخرائط المستخدمة في لغة ar (ltc).

كل الجداول هنا مستخرجة من دليل الصياغة + الكلمات الموجودة داخل النسخة
المترجمة القديمة (AR_Editor.exe) لضمان التوافق مع المشاريع الموجودة.
"""

# ملاحظة لمشروع ar_script (Godot): اللي بتستخدمه الإضافة من الملف ده هو KEYWORDS و OR_WORDS بس
# (انظر tools/gen_keywords.py). جداول MODULE_MAP / ATTR_MAP / COLORS / TK_KWARGS ... خاصة بترجمة
# tkinter/turtle في ar_lang، وسايبينها عشان الملف يفضل نسخة طبق الأصل تتقارن بـ
# tools/check_keywords_sync.py. (وفي KEYWORDS مفتاح "وإلا" مكرر في الأصل — بدون تأثير.)

# ---------------------------------------------------------------------------
# كلمات يتم استبدالها مباشرة بمعادلها في Python (على مستوى الـ tokens)
# ---------------------------------------------------------------------------
KEYWORDS = {
    # الشروط
    "اذا": "if",
    "إذا": "if",
    "وإلا": "else",
    "وإلا": "else",
    "والا": "else",
    "بينما": "while",
    "لكل": "for",
    "في": "in",
    "أو": "or",
    "او": "or",
    # الدوال والأصناف
    "دالة": "def",
    "داله": "def",
    "فئة": "class",
    "تعداد": "enum",
    "ساكن": "static",
    "عندما": "when",
    "إلا_إذا": "elif",
    "وإلا_إذا": "elif",
    "كـ": "as",
    "تحميل_مسبق": "preload",
    "تحميل": "load",
    "تصدير": "@export",
    "تصدير_متعدد": "@export_multiline",
    "تصدير_متعدد_الأسطر": "@export_multiline",
    "تصدير_مخزن": "@export_storage",
    "تصدير_تجاوز": "@export_override",
    "تصدير_مجموعة": "@export_group",
    "تصدير_قسم": "@export_subgroup",
    "تصدير_علامة": "@export_category",
    "تصدير_أعلام": "@export_flags",
    "تصدير_أعلام_عامة": "@export_flags_2d_physics",
    "تحرير_المجموعة": "@tool",
    "أداة": "@tool",
    "محرر_فقط": "@export_editor_only",
    "تلميح": "@export_placeholder",
    "تصدير_مدى": "@export_range",
    "تصدير_قائمة": "@export_enum",
    "تصدير_ملف": "@export_file",
    "تصدير_مجلد": "@export_dir",
    "تصدير_ملف_عام": "@export_global_file",
    "تصدير_مجلد_عام": "@export_global_dir",
    "تصدير_لون_بلا_شفافية": "@export_color_no_alpha",
    "تصدير_مسار_عقدة": "@export_node_path",
    "تصدير_أعلام_ثنائية": "@export_flags_2d_render",
    "تصدير_أعلام_فيزيائية_ثنائية": "@export_flags_2d_physics",
    "تصدير_أعلام_ثلاثية": "@export_flags_3d_render",
    "تصدير_أعلام_فيزيائية_ثلاثية": "@export_flags_3d_physics",
    "تصدير_مخصص": "@export_custom",
    "تصدير_زر_محرر": "@export_tool_button",
    "جاهز_عند_البدء": "@onready",
    "استدعاء_شبكي": "@rpc",
    "أيقونة": "@icon",
    "تفريغ_ساكن": "@static_unload",
    "مجرد": "@abstract",
    "تحذير_تجاهل": "@warning_ignore",
    "تعطيل_التحذيرات": "@warning_ignore_start",
    "تفعيل_التحذيرات": "@warning_ignore_restore",
    # تعريفات Godot الأصلية
    "متغير": "var",
    "متغيّر": "var",
    "ثابت": "const",
    "إشارة": "signal",
    "اشارة": "signal",
    "يمتد": "extends",
    "اسم_الصنف": "class_name",
    "صنف": "class",
    "ارجع": "return",
    "أرجع": "return",
    # التحكم في الحلقات
    "كسر": "break",
    "استمرار": "continue",
    "تجاوز": "pass",
    # القيم المنطقية والمنطق
    "لاشيء": "None",
    "لا_شيء": "None",
    "صحيح": "True",
    "خطأ": "False",
    "هو": "is",
    "ليس": "not",
    "و": "and",
    # معالجة الأخطاء والملفات
    "حاول": "",  # غير مدعوم في قواعد GDScript؛ يُترك للمحلل لإظهار خطأ Godot
    "امسك": "",  # غير مدعوم في قواعد GDScript؛ يُترك للمحلل لإظهار خطأ Godot
    "أخيراً": "",  # غير مدعوم في قواعد GDScript؛ يُترك للمحلل لإظهار خطأ Godot
    "أخيرا": "",  # غير مدعوم في قواعد GDScript؛ يُترك للمحلل لإظهار خطأ Godot
    "مع": "",  # غير مدعوم في قواعد GDScript؛ يُترك للمحلل لإظهار خطأ Godot
    "كال": "as",
    "انبعث": "",  # غير مدعوم في قواعد GDScript؛ يُترك للمحلل لإظهار خطأ Godot
    "تأكد": "assert",
    "تاكد": "assert",
    "احذف": "",  # غير مدعوم في قواعد GDScript؛ يُترك للمحلل لإظهار خطأ Godot
    # استثناءات ونطاقات ودوال مجهولة وغير متزامنة
    "ارفع": "",  # غير مدعوم في قواعد GDScript؛ يُترك للمحلل لإظهار خطأ Godot
    "بسبب": "",  # غير مدعوم في قواعد GDScript؛ يُترك للمحلل لإظهار خطأ Godot
    "لامبدا": "",  # غير مدعوم في قواعد GDScript؛ يُترك للمحلل لإظهار خطأ Godot
    "لامدا": "",  # غير مدعوم في قواعد GDScript؛ يُترك للمحلل لإظهار خطأ Godot
    "عالمي": "",  # غير مدعوم في قواعد GDScript؛ يُترك للمحلل لإظهار خطأ Godot
    "غير_محلي": "",  # غير مدعوم في قواعد GDScript؛ يُترك للمحلل لإظهار خطأ Godot
    "غير_متزامن": "",  # غير مدعوم في قواعد GDScript؛ يُترك للمحلل لإظهار خطأ Godot
    "انتظر": "await",
    # مطابقة الأنماط
    "طابق": "match",
    "حالة": "case",
    # البرمجة الكائنية
    "ذاتية": "self",
    "كائن_أساسي": "super",
    # المعاملات الحسابية والمقارنات
    "يساوي": "==",
    "لا_يساوي": "!=",
    "أكبر": ">",
    "أصغر": "<",
    "أكبر_أو_يساوي": ">=",
    "أصغر_أو_يساوي": "<=",
    "زائد": "+",
    "ناقص": "-",
    "ضرب": "*",
    "قسمة": "/",
    "باقي": "%",
    "أس": "**",
}

# "أو" و "او": "او" دائمًا or، أما "أو" فأول السطر تعني elif وغير ذلك or
OR_WORDS = ("او", "أو")

# أسماء kwargs محجوزة في Python تحتاج تحويل عند تمريرها كوسيط
KWARG_NAMES = {
    "مفتاح_العنصر": "key",
    "ميتا_صنف": "metaclass",
    "ميتاكلاس": "metaclass",
    "ميتا_كلاس": "metaclass",
}

# ---------------------------------------------------------------------------
# استيراد المكتبات: الاسم العربي -> اسم موديول Python
# ---------------------------------------------------------------------------
MODULE_MAP = {
    "مكتبة_التطبيقات": "tkinter",
    "مكتبة_التحريك": "turtle",
    "مكتبة_النظام": "sys",
    "نظام": "os",
    "مكتبة_عشوائية": "random",
    "مكتبة_الرياضيات": "math",
    "مكتبة_الوقت": "time",
}

# ---------------------------------------------------------------------------
# أسماء الدوال/الطرق التي تُستبدل بعد النقطة مباشرة (اسم.الدالة(...))
# ---------------------------------------------------------------------------
ATTR_MAP = {
    # tkinter / واجهات
    "احصل": "get",
    "ضع": "place",
    "عنوان": "title",
    "حجم_الشاشة": "geometry",
    "لانهائي": "mainloop",
    "تحديث": "update",
    "عند_الضغط": "bind",
    "إخفاء_النافذة": "withdraw",
    "إظهار_النافذة": "deiconify",
    "إغلاق_النافذة": "destroy",
    "رسم_خط": "create_line",
    "رسم_مستطيل": "create_rectangle",
    "رسم_دائرة": "create_oval",
    "رسم_نص": "create_text",
    "رسم_صورة": "create_image",
    # الملفات
    "اكتب": "write",
    "اقرأ": "read",
    "أغلق": "close",
    # القوائم
    "أضف": "append",
    "أزل": "remove",
    "أدرج": "insert",
    "عدد": "count",
    "نسخ": "copy",
    "فرغ": "clear",
    "امتد": "extend",
    "عكس_العناصر": "reverse",
    "فرز": "sort",
    "فهرس": "index",
    # القواميس
    "تحديث_القاموس": "update",
    "احصل_بشكل_آمن": "get",
    "عناصر": "items",
    "عناصر_القاموس": "items",
    "نسخ_القاموس": "copy",
    "قيم": "values",
    "مفاتيح": "keys",
    "أزل_بالمفتاح": "pop",
    "أزل_الأخير": "popitem",
    "اضبط": "setdefault",
    "من_مفاتيح": "fromkeys",
    # المجموعات
    "أضف_للمجموعة": "add",
    "أزل_من_المجموعة": "remove",
    # السلحفاة
    "دائرة": "circle",
}

# ---------------------------------------------------------------------------
# أسماء الألوان العربية -> أكواد HEX
# ---------------------------------------------------------------------------
COLORS = {
    "أحمر": "#FF0000",
    "أخضر": "#00FF00",
    "أزرق": "#0000FF",
    "أصفر": "#FFFF00",
    "أبيض": "#FFFFFF",
    "أسود": "#000000",
    "ذهبي": "#FFD700",
    "فضي": "#C0C0C0",
    "رمادي": "#808080",
    "برتقالي": "#FFA500",
    "وردي": "#FFC0CB",
    "بني": "#A52A2A",
    "أرجواني": "#800080",
    "زيتي": "#808000",
    "تركواز": "#40E0D0",
    "نيلي": "#4B0082",
    "زهري": "#FF69B4",
}

# ---------------------------------------------------------------------------
# وسائط الواجهات الرسومية: الاسم العربي -> الاسم في tkinter
# ---------------------------------------------------------------------------
TK_KWARGS = {
    "نص": "text",
    "لون_النص": "fg",
    "لون_الخلفية": "bg",
    "لون_الحدود": "highlightbackground",
    "لون_التعبئة": "fill",
    "حجم_النص": "font",
    "عرض": "width",
    "ارتفاع": "height",
    "قيمة": "value",
    "متغير": "variable",
    "أمر": "command",
    "صفوف": "row",
    "اعمدة": "column",
    "محاذاة": "anchor",
    "محاذاة_نص": "justify",
    "مسافة_خارجية": "padx",
    "مسافة_عمودية": "pady",
    "نص_الافتراضي": "default",
    "عرض_النص": "wraplength",
    "اتجاه": "orient",
    "وضع": "mode",
    "خيارات": "values",
    "من": "from_",
    "إلي": "to",
    "طول": "length",
    "ملف": "file",
}

COLOR_KEYS = {
    "fg", "bg", "fill", "outline", "highlightbackground", "highlightcolor",
    "activebackground", "activeforeground", "disabledforeground",
    "selectbackground", "selectforeground", "insertbackground",
    "troughcolor", "background", "foreground",
}

# ---------------------------------------------------------------------------
# مساعدات البحث بعد التطبيع (الهمزات/التاء المربوطة/التشكيل)
# ---------------------------------------------------------------------------
from normalize import normalize_word as _normalize

_OPERATOR_KEYWORDS = {
    "==", "!=", ">", "<", ">=", "<=", "+", "-", "*", "/", "%", "**",
}


def normalized_keywords() -> dict[str, str]:
    """خريطة الكلمة المطبَّعة -> المعنى القياسي (كلمة Python/رمز)."""
    table: dict[str, str] = {}
    for ar, py in KEYWORDS.items():
        table[_normalize(ar)] = py
    for ar in OR_WORDS:
        table[_normalize(ar)] = "or"
    return table


def is_operator_canonical(canonical: str) -> bool:
    return canonical in _OPERATOR_KEYWORDS


_MODULE_MAP_NORM = {_normalize(k): v for k, v in MODULE_MAP.items()}
_ATTR_MAP_NORM = {_normalize(k): v for k, v in ATTR_MAP.items()}
_KWARG_NAMES_NORM = {_normalize(k): v for k, v in KWARG_NAMES.items()}
_TK_KWARGS_NORM = {_normalize(k): v for k, v in TK_KWARGS.items()}


def map_module(name: str) -> str:
    return _MODULE_MAP_NORM.get(_normalize(name), name)


def map_attr(name: str) -> str:
    """يرجع اسم الخاصية/الطريقة في Python إن وُجدت في ATTR_MAP."""
    return _ATTR_MAP_NORM.get(_normalize(name), name)


def map_kwarg(name: str) -> str:
    return _KWARG_NAMES_NORM.get(_normalize(name), name)


def map_tk_kwarg(name: str) -> str:
    return _TK_KWARGS_NORM.get(_normalize(name), TK_KWARGS.get(name, name))
