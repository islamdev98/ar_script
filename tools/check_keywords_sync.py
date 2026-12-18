# -*- coding: utf-8 -*-
"""يقارن الجداول اللي بتستخدمها الإضافة (KEYWORDS و OR_WORDS) بنسخة ar_lang/keywords.py الأصلية.

tools/keywords.py نسخة من الأصل وفيها جداول تانية (tkinter / turtle / ألوان ...) مش بتتستخدم في Godot.
اللي يهمنا بس KEYWORDS و OR_WORDS؛ باقي الجداول بيتبلّغ عنها كمعلومة ومش بتفشّل الفحص.

الاستخدام:
    python tools/check_keywords_sync.py path/to/ar_lang/keywords.py
    (أو AR_LANG_KEYWORDS=path/to/keywords.py)

exit 0 = متطابقين، 1 = اختلاف في الجداول المستخدمة، 2 = خطأ في الاستخدام.
"""
import importlib.util, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
USED = ("KEYWORDS", "OR_WORDS")


def load(path: str, name: str):
    sys.path.insert(0, os.path.dirname(os.path.abspath(path)))
    sys.path.insert(0, HERE)  # normalize.py
    try:
        spec = importlib.util.spec_from_file_location(name, path)
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        return mod
    finally:
        sys.path.pop(0)
        sys.path.pop(0)


def main() -> int:
    path = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("AR_LANG_KEYWORDS", "")
    if not path or not os.path.isfile(path):
        print(__doc__)
        return 2
    mine = load(os.path.join(HERE, "keywords.py"), "ar_script_keywords")
    theirs = load(path, "ar_lang_keywords")

    status = 0
    for name in USED:
        a, b = getattr(mine, name), getattr(theirs, name, None)
        if b is None:
            print(f"✗ {name}: مش موجود في ar_lang")
            status = 1
        elif a == b:
            print(f"✓ {name}: متطابق ({len(a)})")
        else:
            status = 1
            print(f"✗ {name}: مختلف")
            if isinstance(a, dict):
                for k in sorted(set(a) | set(b)):
                    if a.get(k) != b.get(k):
                        print(f"    {k!r}: ar_script={a.get(k)!r}  ar_lang={b.get(k)!r}")
            else:
                print(f"    ar_script={sorted(a)}  ar_lang={sorted(b)}")
    others = [n for n in dir(mine) if n.isupper() and n not in USED and isinstance(getattr(mine, n), (dict, set, tuple))]
    diff = [n for n in others if getattr(mine, n) != getattr(theirs, n, None)]
    if diff:
        print("ℹ جداول تانية مختلفة (مش مستخدمة في Godot، للعلم بس):", ", ".join(diff))
    if status:
        print("→ حدّث tools/keywords.py من ar_lang ثم شغّل: python tools/gen_keywords.py")
    return status


if __name__ == "__main__":
    sys.exit(main())
