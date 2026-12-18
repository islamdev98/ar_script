# -*- coding: utf-8 -*-
"""يتأكد إن المكتبات المذكورة في ar_script.gdextension اتولّدت فعلًا وسليمة.

الاستخدام:
    python tools/verify_artifacts.py                 # كل المنصات (قبل التجميع النهائي)
    python tools/verify_artifacts.py --prefix linux. # منصة واحدة

بيفحص لكل مكتبة: الملف موجود، حجمه معقول، الـ magic bytes مطابقة للمنصة، وفيه
رمز الدخول ar_script_library_init (بدونه Godot مش هيحمّل الإضافة).
"""
import argparse, configparser, os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GDEXT = os.path.join(ROOT, "addons", "ar_script", "ar_script.gdextension")
ENTRY = b"ar_script_library_init"
MIN_SIZE = 20_000

MAGIC = {
    ".dll": [b"MZ"],
    ".so": [b"\x7fELF"],
    ".dylib": [b"\xcf\xfa\xed\xfe", b"\xca\xfe\xba\xbe", b"\xfe\xed\xfa\xcf"],
    ".wasm": [b"\x00asm"],
}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--prefix", default="", help="فلتر على مفاتيح [libraries]، مثلًا windows. أو android.")
    args = ap.parse_args()

    cp = configparser.ConfigParser(interpolation=None, comment_prefixes=(";", "#"))
    cp.optionxform = str
    cp.read(GDEXT, encoding="utf-8")
    libs = {k: v.strip().strip('"') for k, v in cp["libraries"].items() if k.startswith(args.prefix)}
    if not libs:
        print(f"::error::مفيش مكتبات في .gdextension بالبادئة '{args.prefix}'")
        return 1

    bad = 0
    for key, res_path in sorted(libs.items()):
        rel = res_path.replace("res://", "", 1)
        path = os.path.join(ROOT, rel)
        ext = os.path.splitext(path)[1]
        if not os.path.isfile(path):
            print(f"::error::[{key}] الملف مش موجود: {rel}")
            bad += 1
            continue
        size = os.path.getsize(path)
        with open(path, "rb") as f:
            data = f.read()
        problems = []
        if size < MIN_SIZE:
            problems.append(f"حجمه صغير ({size} bytes)")
        if not any(data.startswith(m) for m in MAGIC.get(ext, [b""])):
            problems.append("نوع الملف (magic) مش مطابق للامتداد")
        if ENTRY not in data:
            problems.append("رمز الدخول ar_script_library_init مش موجود")
        if problems:
            print(f"::error::[{key}] {rel}: " + "؛ ".join(problems))
            bad += 1
        else:
            print(f"ok  [{key}] {rel} ({size:,} bytes)")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
