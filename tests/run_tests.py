# -*- coding: utf-8 -*-
"""يبني ويشغّل اختبارات النواة النقية، ويقارن normalize_word في C++ بنسخة Python.

الاستخدام:  python tests/run_tests.py
"""
import os, random, subprocess, sys, tempfile

# Project paths and diagnostics may contain Arabic text; cp1252 consoles would
# otherwise fail before the core test is compiled.
for stream in (sys.stdout, sys.stderr):
    if hasattr(stream, "reconfigure"):
        stream.reconfigure(encoding="utf-8", errors="replace")

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(ROOT, "tools"))
from normalize import normalize_word  # noqa: E402

CXX = os.environ.get("CXX", "g++")
exe = os.path.join(tempfile.mkdtemp(), "ar_core_test")
cmd = [CXX, "-std=c++17", "-O1", "-Wall", "-Wextra", "-o", exe,
       os.path.join(HERE, "ar_core_test.cpp"), os.path.join(ROOT, "src", "ar_lint.cpp"),
       os.path.join(ROOT, "src", "ar_transpiler.cpp"), os.path.join(ROOT, "src", "ar_ast.cpp"), os.path.join(ROOT, "src", "ar_bytecode.cpp"), os.path.join(ROOT, "src", "ar_api_vm.cpp")]
print(" ".join(cmd))
subprocess.run(cmd, check=True)

# 1) اختبارات الـ lint وكلمات التحكم
subprocess.run([exe], check=True)

# 2) مقارنة التطبيع C++ مقابل Python على نطاق العربية كله + تركيبات عشوائية
rng = random.Random(1234)
pool = [chr(c) for c in range(0x0600, 0x0700)] + [chr(c) for c in range(0x0750, 0x0780)] + [chr(c) for c in range(0xFB50, 0xFB70)] + list("abc _1")
samples = [c for c in pool]
samples += [a + b for a in pool[:256] for b in pool[:256] if rng.random() < 0.08]
samples += ["".join(rng.choice(pool) for _ in range(rng.randint(2, 8))) for _ in range(4000)]
samples = [s for s in samples if "\n" not in s and "\r" not in s]

out = subprocess.run([exe, "norm"], input="\n".join(samples) + "\n", capture_output=True, text=True, encoding="utf-8", check=True).stdout.split("\n")[:-1]
bad = [(s, normalize_word(s), o) for s, o in zip(samples, out) if normalize_word(s) != o]
if len(out) != len(samples) or bad:
    for s, py, cpp in bad[:15]:
        print("MISMATCH", [hex(ord(c)) for c in s], "py=", [hex(ord(c)) for c in py], "cpp=", [hex(ord(c)) for c in cpp])
    sys.exit(f"normalize mismatch: {len(bad)} / {len(samples)}")
print(f"normalize: C++ == Python على {len(samples)} عيّنة")

# 3) تحقق ثابت من Syntax Highlighting وSemantic Autocomplete في إضافة المحرر
subprocess.run([sys.executable, os.path.join(HERE, "check_ar_editor_features.py")], check=True)

subprocess.run([sys.executable, os.path.join(HERE, "check_arabic_api_dictionary.py")], check=True)
