from pathlib import Path
import ast
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
plugin = (ROOT / "addons/ar_script/editor/plugin.gd").read_text(encoding="utf-8")

checks = {
    "Arabic editor bottom panel": 'add_control_to_bottom_panel(_ar_dock, "Ar Script")' in plugin,
    "CodeEdit syntax highlighter": "CodeHighlighter.new()" in plugin and "syntax_highlighter = _make_ar_highlighter()" in plugin,
    "Arabic keyword highlighting": "for word in AR_KEYWORDS:" in plugin and "add_keyword_color(word, keyword_color)" in plugin,
    "String and comment regions": 'add_color_region("#", "", Color("83a58a"), true)' in plugin and 'add_color_region("\\\"", "\\\"", Color("b7a0d8"))' in plugin,
    "Semantic completion signal": 'code_completion_requested.connect(_populate_semantic_completion)' in plugin,
    "ClassDB method completion": "ClassDB.class_get_method_list" in plugin,
    "ClassDB property completion": "ClassDB.class_get_property_list" in plugin,
    "ClassDB signal completion": "ClassDB.class_get_signal_list" in plugin,
    "Typed receiver inference": "_infer_receiver_class" in plugin and "typed_regex" in plugin,
    "Built-in Variant type members": all(f'"{name}": [' in plugin for name in ["Vector2", "Vector3", "Color", "String", "Array", "Dictionary"]),
    "Current-file function completion": "function_regex.search_all(source)" in plugin,
    "Current-file signal completion": "signal_regex.search_all(source)" in plugin,
    "Current-file variable completion": "variable_regex.search_all(source)" in plugin,
    "Save and regenerate": "func _save_ar_editor()" in plugin and "_generate_one(_current_ar_path)" in plugin,
}

# Verify the completion lists include all declared Arabic source keywords.
ns = {}
sys.path.insert(0, str(ROOT / "tools"))
exec((ROOT / "tools/keywords.py").read_text(encoding="utf-8"), ns)
kw_block = re.search(r"const AR_KEYWORDS := \[(.*?)\n\]", plugin, re.S)
assert kw_block, "AR_KEYWORDS array not found"
plugin_words = set(re.findall(r'"([^"\n]+)"', kw_block.group(1)))
source_words = set(ns["KEYWORDS"]) | set(ns["OR_WORDS"])
missing = sorted(source_words - plugin_words)
checks["All source Arabic keywords highlighted/completed"] = not missing

for name, ok in checks.items():
    print(("PASS" if ok else "FAIL") + ": " + name)
if missing:
    print("Missing Arabic keywords:", ", ".join(missing))
failed = [name for name, ok in checks.items() if not ok]
if failed:
    raise SystemExit(1)
