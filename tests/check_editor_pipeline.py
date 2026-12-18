from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
plugin = (ROOT / "addons/ar_script/editor/plugin.gd").read_text(encoding="utf-8")
plugin_cfg = (ROOT / "addons/ar_script/plugin.cfg").read_text(encoding="utf-8")
script_cpp = (ROOT / "src/ar_script.cpp").read_text(encoding="utf-8")
script_h = (ROOT / "src/ar_script.h").read_text(encoding="utf-8")

checks = {
    "plugin registered": 'script="res://addons/ar_script/editor/plugin.gd"' in plugin_cfg,
    "attach command": "Attach .ar to Selected Node" in plugin,
    "native translator bridge": 'get_translated_source' in plugin and '"get_translated_source"' in script_cpp,
    "generated GDScript output": '"res://ar_generated"' in plugin and '.gd' in plugin,
    "source map output": '.map.json' in plugin and 'generated_line_to_source_line' in plugin,
    "default Node base": 'extends Node' in plugin,
    "C++ method binding declared": "static void _bind_methods();" in script_h,
}
failed = [name for name, ok in checks.items() if not ok]
for name, ok in checks.items():
    print(("PASS" if ok else "FAIL") + ": " + name)
if failed:
    raise SystemExit(1)
