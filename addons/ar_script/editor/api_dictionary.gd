@tool
class_name ArGodotArabicDictionary
extends RefCounted

# Stable, curated Arabic aliases. ClassDB supplies the complete canonical inventory;
# this table supplies human-reviewed Arabic names where a useful translation exists.
const ALIASES := {
	# Classes
	"عقدة": "Node", "عقدة_ثنائية_الأبعاد": "Node2D", "عقدة_ثلاثية_الأبعاد": "Node3D",
	"عنصر_تحكم": "Control", "جسم_شخصية_ثنائي_الأبعاد": "CharacterBody2D",
	"جسم_شخصية_ثلاثي_الأبعاد": "CharacterBody3D", "جسم_صلب_ثنائي_الأبعاد": "RigidBody2D",
	"جسم_صلب_ثلاثي_الأبعاد": "RigidBody3D", "منطقة_ثنائية_الأبعاد": "Area2D",
	"منطقة_ثلاثية_الأبعاد": "Area3D", "كاميرا_ثنائية_الأبعاد": "Camera2D",
	"كاميرا_ثلاثية_الأبعاد": "Camera3D", "مشهد": "PackedScene", "مورد": "Resource",
	# Built-in types
	"عدد_صحيح": "int", "عدد_عشري": "float", "منطقي": "bool", "نص": "String",
	"متجه2": "Vector2", "متجه2_صحيح": "Vector2i", "متجه3": "Vector3",
	"متجه3_صحيح": "Vector3i", "لون": "Color", "مصفوفة": "Array",
	"قاموس": "Dictionary", "متغير_عام": "Variant", "مسار_عقدة": "NodePath",
	"إشارة_قابلة": "Signal", "دالة_قابلة": "Callable",
	# Global singletons / classes
	"ادخال": "Input", "وقت": "Time", "عرض": "DisplayServer", "مشروع": "ProjectSettings",
	"محرك": "Engine", "ترميز": "JSON", "موارد": "ResourceLoader",
	# Node lifecycle and common methods
	"_عند_الجاهزية": "_ready", "_معالجة": "_process",
	"_معالجة_فيزيائية": "_physics_process", "_عند_الدخول_للشجرة": "_enter_tree",
	"_عند_الخروج_من_الشجرة": "_exit_tree", "_إشعار": "_notification",
	"احصل_على_عقدة": "get_node", "احصل_على_عقدة_أو_أنشئها": "get_node_or_null",
	"أضف_طفلاً": "add_child", "أزل_طفلاً": "remove_child", "عدد_الأبناء": "get_child_count",
	"الأب": "get_parent", "الأطفال": "get_children", "المالك": "owner",
	"احذف_لاحقاً": "queue_free", "حرر": "free", "أرسل_إشارة": "emit_signal",
	"اتصل": "call", "اتصل_لاحقاً": "call_deferred", "هل_داخل_الشجرة": "is_inside_tree",
	"ابحث_عن_طفل": "find_child", "ابحث_عن_أطفال": "find_children",
	# Common properties and vector components
	"الموضع": "position", "الموضع_العالمي": "global_position", "الدوران": "rotation",
	"س": "x", "ص": "y", "ع": "z",
	"الدوران_العالمي": "global_rotation", "المقياس": "scale", "مرئي": "visible",
	"نشط": "process_mode", "الاسم": "name", "المسار": "scene_file_path",
	"السرعة_الحالية": "velocity", "التصادم": "collision_layer",
	# Input methods
	"هل_ضغط_على": "is_action_pressed", "هل_ضغط_مرة": "is_action_just_pressed",
	"هل_حرر": "is_action_just_released", "احصل_على_متجه_الإدخال": "get_vector",
	# CharacterBody2D
	"تحرك_وانزلق": "move_and_slide", "تحرك_واصطدم": "move_and_collide",
	"هل_على_الأرض": "is_on_floor", "هل_على_الجدار": "is_on_wall",
	"هل_على_السقف": "is_on_ceiling", "اتجاه_الأعلى": "up_direction",
	# Object / Resource
	"احصل_على": "get", "اضبط": "set", "له_خاصية": "has_method",
	"له_إشارة": "has_signal", "احصل_على_الميتا": "get_meta", "اضبط_ميتا": "set_meta",
	# Built-in functions
	"اطبع": "print", "اطبع_خطأ": "push_error", "اطبع_تحذير": "push_warning",
	"طول": "len", "نوع": "typeof", "حول_إلى_نص": "str", "مدى": "range",
	"أصغر_قيمة": "min", "أكبر_قيمة": "max", "قيد": "clamp", "استيفاء": "lerp"
}

static func canonical_name(arabic_name: String) -> String:
	return str(ALIASES.get(arabic_name, arabic_name))

static func arabic_name(canonical_name: String) -> String:
	for alias in ALIASES:
		if ALIASES[alias] == canonical_name:
			return alias
	return canonical_name

static func build_classdb_catalog() -> Dictionary:
	var catalog := {"classes": {}, "builtins": {}, "aliases": ALIASES, "godot_version": Engine.get_version_info()}
	var classes := ClassDB.get_class_list()
	classes.sort()
	for class_name in classes:
		var entry := {"parent": ClassDB.get_parent_class(class_name), "methods": [], "properties": [], "signals": []}
		for method_info in ClassDB.class_get_method_list(class_name, true):
			var arg_names: Array[String] = []
			for arg_info in method_info.get("args", []):
				arg_names.append(str(arg_info.get("name", "arg")))
			entry.methods.append({"name": str(method_info.get("name", "")), "args": arg_names})
		for property_info in ClassDB.class_get_property_list(class_name, true):
			entry.properties.append({"name": str(property_info.get("name", "")), "type": int(property_info.get("type", TYPE_NIL)), "hint": int(property_info.get("hint", 0)), "hint_string": str(property_info.get("hint_string", ""))})
		for signal_info in ClassDB.class_get_signal_list(class_name, true):
			var signal_args: Array[String] = []
			for arg_info in signal_info.get("args", []):
				signal_args.append(str(arg_info.get("name", "arg")))
			entry.signals.append({"name": str(signal_info.get("name", "")), "args": signal_args})
		catalog.classes[class_name] = entry
	for builtin_name in ["Vector2", "Vector2i", "Rect2", "Rect2i", "Vector3", "Vector3i", "Transform2D", "Vector4", "Vector4i", "Plane", "Quaternion", "AABB", "Basis", "Transform3D", "Projection", "Color", "String", "StringName", "NodePath", "RID", "Object", "Callable", "Signal", "Dictionary", "Array", "PackedByteArray", "PackedInt32Array", "PackedInt64Array", "PackedFloat32Array", "PackedFloat64Array", "PackedStringArray", "PackedVector2Array", "PackedVector3Array", "PackedColorArray"]:
		catalog.builtins[builtin_name] = {"methods": _builtin_methods(builtin_name)}
	return catalog

static func _builtin_methods(_type_name: String) -> Array:
	# Built-in Variant types are catalogued by name; their member completion is
	# provided by the editor's dedicated typed-member tables.
	return []

static func translate_identifiers(source: String) -> String:
	# Legacy helper only. Do not use this on .ar source: it has no declaration table
	# and can rewrite user-defined names. The native C++ translator owns this pass.
	var output := ""
	var i := 0
	var quote := ""
	var triple := false
	var line_comment := false
	while i < source.length():
		var ch := source.substr(i, 1)
		if line_comment:
			output += ch
			i += 1
			if ch == "\n": line_comment = false
			continue
		if not quote.is_empty():
			output += ch
			if ch == "\\" and i + 1 < source.length():
				output += source.substr(i + 1, 1)
				i += 2
				continue
			if ch == quote:
				if triple and source.substr(i, 3) == quote.repeat(3):
					output += source.substr(i + 1, 2)
					i += 3
					quote = ""
					triple = false
					continue
				elif not triple:
					quote = ""
			i += 1
			continue
		if ch == "#":
			line_comment = true
			output += ch
			i += 1
			continue
		if ch == "\"" or ch == "'":
			quote = ch
			triple = source.substr(i, 3) == ch.repeat(3)
			var count := 3 if triple else 1
			output += source.substr(i, count)
			i += count
			continue
		var cp := ch.unicode_at(0)
		if _is_identifier_start(cp):
			var start := i
			i += 1
			while i < source.length() and _is_identifier_continue(source.substr(i, 1).unicode_at(0)):
				i += 1
			var token := source.substr(start, i - start)
			output += canonical_name(token)
			continue
		output += ch
		i += 1
	return output

static func _is_identifier_start(cp: int) -> bool:
	if cp == 95 or (cp >= 65 and cp <= 90) or (cp >= 97 and cp <= 122):
		return true
	# Arabic and Arabic Supplement/Extended letter ranges; punctuation is excluded.
	return (cp >= 0x0620 and cp <= 0x063F) or (cp >= 0x0641 and cp <= 0x064A) or (cp >= 0x066E and cp <= 0x06D3) or (cp >= 0x06FA and cp <= 0x06FC) or (cp >= 0x0750 and cp <= 0x077F) or (cp >= 0x08A0 and cp <= 0x08C9) or (cp >= 0xFB50 and cp <= 0xFDFF) or (cp >= 0xFE70 and cp <= 0xFEFC)

static func _is_identifier_continue(cp: int) -> bool:
	return _is_identifier_start(cp) or (cp >= 48 and cp <= 57) or (cp >= 0x064B and cp <= 0x065F) or cp == 0x0670 or (cp >= 0x0660 and cp <= 0x0669)
