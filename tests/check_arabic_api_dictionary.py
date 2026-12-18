from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
API = ROOT / "addons/ar_script/editor/api_dictionary.gd"
PLUGIN = ROOT / "addons/ar_script/editor/plugin.gd"
source = API.read_text(encoding="utf-8")
plugin = PLUGIN.read_text(encoding="utf-8")
required_aliases = [
    '"عقدة": "Node"', '"جسم_شخصية_ثنائي_الأبعاد": "CharacterBody2D"',
    '"عدد_عشري": "float"', '"متجه2": "Vector2"', '"ادخال": "Input"',
    '"_معالجة_فيزيائية": "_physics_process"', '"تحرك_وانزلق": "move_and_slide"',
    '"هل_ضغط_على": "is_action_pressed"', '"الموضع": "position"',
    '"أرسل_إشارة": "emit_signal"',
]
for item in required_aliases:
    assert item in source, f"Missing Arabic API alias: {item}"
for item in ["ClassDB.get_class_list()", "class_get_method_list", "class_get_property_list", "class_get_signal_list", "get_parent_class"]:
    assert item in source, f"Missing ClassDB inventory: {item}"
for item in ["_refresh_api_catalog", "_add_arabic_api_aliases"]:
    assert item in plugin, f"Plugin is not wired to {item}"
assert 'if line_comment' in source and 'if not quote.is_empty()' in source
native_aliases = (ROOT / "src/ar_api_aliases.gen.h").read_text(encoding="utf-8")
assert '{ u8"عقدة_ثنائية_الأبعاد", "Node2D" }' in native_aliases
assert '{ u8"الموضع", "position" }' in native_aliases
assert '{ u8"س", "x" }' in native_aliases
assert 'translate_identifiers(translated)' not in plugin, "Unsafe second-pass rewriting bypasses native symbol protection"
print("PASS: Arabic Godot API dictionary, native alias table, ClassDB catalog, and editor wiring")
