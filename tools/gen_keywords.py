# -*- coding: utf-8 -*-
"""يولّد src/ar_keywords.gen.h من keywords.py (المصدر الوحيد للكلمات المحجوزة).

الاستخدام:  python tools/gen_keywords.py
"""
import os, sys

# The generated-file path can contain Arabic text on Windows checkouts.
for stream in (sys.stdout, sys.stderr):
    if hasattr(stream, "reconfigure"):
        stream.reconfigure(encoding="utf-8", errors="replace")

sys.path.insert(0, os.path.dirname(__file__))
from keywords import KEYWORDS, OR_WORDS  # noqa: E402
from normalize import normalize_word  # noqa: E402

# كلمات يعاملها الـ parser كأسماء سياقية (استيراد/نطاقات) وليست في KEYWORDS
EXTRA = ["استورد", "استخرج", "من", "إلي", "كرر"]

words = list(KEYWORDS) + list(OR_WORDS) + EXTRA
seen, uniq = set(), []
for w in words:
    if w not in seen:
        seen.add(w); uniq.append(w)

out = ["// مولَّد تلقائيًا من tools/gen_keywords.py — لا تعدّله يدويًا.",
       "#pragma once", "",
       "struct ArKeywordEntry { const char *word; const char *normalized; const char *canonical; };", "",
       "static const ArKeywordEntry AR_KEYWORDS[] = {"]
for w in uniq:
    canon = KEYWORDS.get(w, "or" if w in OR_WORDS else "")
    out.append(f'\t{{ u8"{w}", u8"{normalize_word(w)}", "{canon}" }},')
out += ["};", f"static const int AR_KEYWORD_COUNT = {len(uniq)};", ""]
path = os.path.join(os.path.dirname(__file__), "..", "src", "ar_keywords.gen.h")
open(path, "w", encoding="utf-8").write("\n".join(out))
print("wrote", os.path.normpath(path), len(uniq), "keywords")
