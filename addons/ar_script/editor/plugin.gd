@tool
extends EditorPlugin

const ArabicAPI = preload("res://addons/ar_script/editor/api_dictionary.gd")
const API_CATALOG_PATH := "res://ar_generated/godot_api_catalog.json"

const GENERATED_DIR := "res://ar_generated"
const MENU_ATTACH := "Ar Script: Attach .ar to Selected Node..."
const MENU_REGENERATE := "Ar Script: Regenerate All .ar Scripts"
const MENU_OPEN_EDITOR := "Ar Script: Open Arabic Editor..."

const AR_KEYWORDS := [
	"اذا", "إذا", "وإلا", "والا", "بينما", "لكل",
	"في", "أو", "او", "دالة", "داله", "فئة",
	"تعداد", "ساكن", "عندما", "إلا_إذا", "وإلا_إذا", "كـ",
	"تحميل_مسبق", "تحميل", "تصدير", "تصدير_متعدد", "تصدير_متعدد_الأسطر", "تصدير_مخزن",
	"تصدير_تجاوز", "تصدير_مجموعة", "تصدير_قسم", "تصدير_علامة", "تصدير_أعلام", "تصدير_أعلام_عامة",
	"تحرير_المجموعة", "أداة", "محرر_فقط", "تلميح", "تصدير_مدى", "تصدير_قائمة",
	"تصدير_ملف", "تصدير_مجلد", "تصدير_ملف_عام", "تصدير_مجلد_عام", "تصدير_لون_بلا_شفافية", "تصدير_مسار_عقدة",
	"تصدير_أعلام_ثنائية", "تصدير_أعلام_فيزيائية_ثنائية", "تصدير_أعلام_ثلاثية", "تصدير_أعلام_فيزيائية_ثلاثية", "تصدير_مخصص", "تصدير_زر_محرر",
	"جاهز_عند_البدء", "استدعاء_شبكي", "أيقونة", "تفريغ_ساكن", "مجرد", "تحذير_تجاهل",
	"تعطيل_التحذيرات", "تفعيل_التحذيرات", "متغير", "متغيّر", "ثابت", "إشارة",
	"اشارة", "يمتد", "اسم_الصنف", "صنف", "ارجع", "أرجع",
	"كسر", "استمرار", "تجاوز", "لاشيء", "لا_شيء", "صحيح",
	"خطأ", "هو", "ليس", "و", "حاول", "امسك",
	"أخيراً", "أخيرا", "مع", "كال", "انبعث", "تأكد",
	"تاكد", "احذف", "ارفع", "بسبب", "لامبدا", "لامدا",
	"عالمي", "غير_محلي", "غير_متزامن", "انتظر", "طابق", "حالة",
	"ذاتية", "كائن_أساسي", "يساوي", "لا_يساوي", "أكبر", "أصغر",
	"أكبر_أو_يساوي", "أصغر_أو_يساوي", "زائد", "ناقص", "ضرب", "قسمة",
	"باقي", "أس"
]

const BUILTIN_KEYWORDS := [
	"func", "var", "const", "signal", "enum", "class_name", "extends",
	"static", "if", "elif", "else", "for", "while", "match", "when", "enum", "class",
	"return", "break", "continue", "pass", "await", "assert", "as", "in",
	"self", "super", "true", "false", "null", "and", "or", "not", "is", "get", "set"
]

const BUILTIN_FUNCTIONS := [
	"print", "preload", "load", "is_instance_valid", "typeof", "str", "int",
	"float", "bool", "len", "range", "min", "max", "abs", "clamp", "lerp",
	"snapped", "wrapf", "wrapi", "assert", "push_error", "push_warning"
]

var _file_dialog: FileDialog
var _is_scanning := false
var _ar_dialog: FileDialog
var _ar_dock: VBoxContainer
var _ar_editor: CodeEdit
var _ar_status: Label
var _current_ar_path := ""
var _current_ar_resource: Resource
var _completion_class := "Node"

func _enter_tree() -> void:
	_file_dialog = FileDialog.new()
	_file_dialog.file_mode = FileDialog.FILE_MODE_OPEN_FILE
	_file_dialog.access = FileDialog.ACCESS_RESOURCES
	_file_dialog.add_filter("*.ar ; Ar Script source")
	_file_dialog.file_selected.connect(_attach_source_to_selection)
	get_editor_interface().get_base_control().add_child(_file_dialog)
	add_tool_menu_item(MENU_ATTACH, _open_attach_dialog)
	add_tool_menu_item(MENU_REGENERATE, _regenerate_all)
	add_tool_menu_item(MENU_OPEN_EDITOR, _open_ar_editor_dialog)
	_build_ar_editor()
	call_deferred("_refresh_api_catalog")
	get_editor_interface().get_resource_filesystem().filesystem_changed.connect(_on_filesystem_changed)
	call_deferred("_regenerate_all")

func _exit_tree() -> void:
	remove_tool_menu_item(MENU_ATTACH)
	remove_tool_menu_item(MENU_REGENERATE)
	remove_tool_menu_item(MENU_OPEN_EDITOR)
	if is_instance_valid(_ar_dock):
		remove_control_from_bottom_panel(_ar_dock)
		_ar_dock.queue_free()
	if is_instance_valid(_ar_dialog):
		_ar_dialog.queue_free()
	if get_editor_interface().get_resource_filesystem().filesystem_changed.is_connected(_on_filesystem_changed):
		get_editor_interface().get_resource_filesystem().filesystem_changed.disconnect(_on_filesystem_changed)
	if is_instance_valid(_file_dialog):
		_file_dialog.queue_free()

func _build_ar_editor() -> void:
	_ar_dock = VBoxContainer.new()
	_ar_dock.name = "ArScriptEditor"
	_ar_dock.size_flags_vertical = Control.SIZE_EXPAND_FILL
	var toolbar := HBoxContainer.new()
	_ar_dock.add_child(toolbar)
	var open_button := Button.new()
	open_button.text = "فتح ملف .ar"
	open_button.pressed.connect(_open_ar_editor_dialog)
	toolbar.add_child(open_button)
	var save_button := Button.new()
	save_button.text = "حفظ وترجمة"
	save_button.pressed.connect(_save_ar_editor)
	toolbar.add_child(save_button)
	var complete_button := Button.new()
	complete_button.text = "إكمال ذكي  Ctrl+Space"
	complete_button.pressed.connect(_request_completion)
	toolbar.add_child(complete_button)
	_ar_status = Label.new()
	_ar_status.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_ar_status.horizontal_alignment = HORIZONTAL_ALIGNMENT_LEFT
	toolbar.add_child(_ar_status)
	_ar_editor = CodeEdit.new()
	_ar_editor.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_ar_editor.size_flags_vertical = Control.SIZE_EXPAND_FILL
	_ar_editor.gutters_draw_line_numbers = true
	_ar_editor.gutters_draw_fold_gutter = true
	_ar_editor.line_folding = true
	_ar_editor.indent_automatic = true
	_ar_editor.code_completion_enabled = true
	_ar_editor.code_completion_prefixes = ["."]
	_ar_editor.auto_brace_completion_enabled = true
	_ar_editor.auto_brace_completion_highlight_matching = true
	_ar_editor.indent_size = 4
	_ar_editor.indent_use_spaces = true
	_ar_editor.add_auto_brace_completion_pair("(", ")")
	_ar_editor.add_auto_brace_completion_pair("[", "]")
	_ar_editor.add_auto_brace_completion_pair("{", "}")
	_ar_editor.add_auto_brace_completion_pair("\"", "\"")
	_ar_editor.add_auto_brace_completion_pair(", ")
	_ar_editor.code_completion_requested.connect(_populate_semantic_completion)
	_ar_editor.text_changed.connect(_on_ar_editor_text_changed)
	_ar_editor.syntax_highlighter = _make_ar_highlighter()
	_ar_dock.add_child(_ar_editor)
	add_control_to_bottom_panel(_ar_dock, "Ar Script")
	_ar_dock.visible = false
	_ar_dialog = FileDialog.new()
	_ar_dialog.file_mode = FileDialog.FILE_MODE_OPEN_FILE
	_ar_dialog.access = FileDialog.ACCESS_RESOURCES
	_ar_dialog.add_filter("*.ar ; Ar Script source")
	_ar_dialog.file_selected.connect(_open_ar_source)
	get_editor_interface().get_base_control().add_child(_ar_dialog)

func _make_ar_highlighter() -> CodeHighlighter:
	var highlighter := CodeHighlighter.new()
	var keyword_color := Color("e6a15a")
	var builtin_color := Color("77b7e8")
	var type_color := Color("65c9b0")
	highlighter.number_color = Color("a9c98a")
	highlighter.function_color = Color("d8bd75")
	highlighter.symbol_color = Color("d0d0d0")
	for word in AR_KEYWORDS:
		highlighter.add_keyword_color(word, keyword_color)
	for alias in ArabicAPI.ALIASES:
		if alias not in AR_KEYWORDS:
			highlighter.add_keyword_color(alias, builtin_color if str(ArabicAPI.ALIASES[alias]).to_lower() in ["node", "input", "print"] else type_color)
	for word in BUILTIN_KEYWORDS:
		highlighter.add_keyword_color(word, keyword_color)
	for word in BUILTIN_FUNCTIONS:
		highlighter.add_keyword_color(word, builtin_color)
	for word in ["Node", "Node2D", "Node3D", "Control", "CharacterBody2D", "CharacterBody3D", "RigidBody2D", "RigidBody3D", "Area2D", "Area3D", "Vector2", "Vector3", "Color", "String", "Array", "Dictionary", "Callable", "Signal", "Variant", "bool", "int", "float"]:
		highlighter.add_keyword_color(word, type_color)
	highlighter.add_color_region("#", "", Color("83a58a"), true)
	highlighter.add_color_region("\"\"\"", "\"\"\"", Color("b7a0d8"))
	highlighter.add_color_region("'''", "'''", Color("b7a0d8"))
	highlighter.add_color_region("\"", "\"", Color("b7a0d8"))
	highlighter.add_color_region("'", "'", Color("b7a0d8"))
	return highlighter

func _open_ar_editor_dialog() -> void:
	_ar_dialog.popup_centered_ratio(0.7)

func _open_ar_source(path: String) -> void:
	var file := FileAccess.open(path, FileAccess.READ)
	if file == null:
		_ar_status.text = "تعذر فتح الملف: " + path
		return
	_current_ar_path = path
	_ar_editor.text = file.get_as_text()
	file.close()
	_current_ar_resource = ResourceLoader.load(path, "ArScript", ResourceLoader.CACHE_MODE_REPLACE)
	_ar_status.text = path
	_ar_dock.visible = true
	make_bottom_panel_item_visible(_ar_dock)
	_ar_editor.grab_focus()
	_refresh_completion_context()

func _save_ar_editor() -> void:
	if _current_ar_path.is_empty():
		_ar_status.text = "افتح ملف .ar أولاً"
		return
	var file := FileAccess.open(_current_ar_path, FileAccess.WRITE)
	if file == null:
		_ar_status.text = "فشل حفظ الملف"
		return
	file.store_string(_ar_editor.text)
	file.close()
	if _current_ar_resource != null:
		_current_ar_resource.call("set_source_code", _ar_editor.text)
		ResourceSaver.save(_current_ar_resource, _current_ar_path)
	var generated := _generate_one(_current_ar_path)
	_ar_status.text = "تم الحفظ والترجمة" if not generated.is_empty() else "تم الحفظ، لكن الترجمة فشلت"
	_refresh_completion_context()

func _on_ar_editor_text_changed() -> void:
	_refresh_completion_context()

func _refresh_completion_context() -> void:
	if not is_instance_valid(_ar_editor):
		return
	_completion_class = "Node"
	var source := _ar_editor.text
	var extends_match := RegEx.new()
	extends_match.compile("(?m)^\\s*(?:يمتد|extends)\\s+([\\p{L}_][\\p{L}\\p{N}_]*)")
	var found := extends_match.search(source)
	if found != null:
		var canonical_parent := ArabicAPI.canonical_name(found.get_string(1))
		if ClassDB.class_exists(canonical_parent):
			_completion_class = canonical_parent

func _request_completion() -> void:
	if not is_instance_valid(_ar_editor):
		return
	_ar_editor.request_code_completion(true)

func _populate_semantic_completion() -> void:
	if not is_instance_valid(_ar_editor):
		return
	var line_index := _ar_editor.get_caret_line()
	var column := _ar_editor.get_caret_column()
	var line_text := _ar_editor.get_line(line_index).substr(0, column)
	var after_dot := line_text.ends_with(".")
	var options := {}
	if after_dot:
		_completion_class = _infer_receiver_class(line_text)
		_add_type_members(options, _completion_class)
		_add_arabic_api_aliases(options, true)
	else:
		if _is_type_completion_context(line_text):
			for class_id in ClassDB.get_class_list():
				options[class_id] = [CodeEdit.KIND_CLASS, class_id]
		for word in AR_KEYWORDS:
			options[word] = [CodeEdit.KIND_PLAIN_TEXT, word]
		for word in BUILTIN_KEYWORDS:
			options[word] = [CodeEdit.KIND_PLAIN_TEXT, word]
		for word in BUILTIN_FUNCTIONS:
			options[word] = [CodeEdit.KIND_FUNCTION, word + "()"]
		_add_current_file_symbols(options)
		_add_class_members(options, _completion_class)
		_add_arabic_api_aliases(options, after_dot)
	for label in options:
		var item: Array = options[label]
		_ar_editor.add_code_completion_option(item[0], label, item[1])
	_ar_editor.update_code_completion_options(true)

func _is_type_completion_context(line_text: String) -> bool:
	var type_context := RegEx.new()
	type_context.compile("(?:يمتد|extends|:)\\s*[A-Za-z_\\p{L}]*$")
	return type_context.search(line_text) != null

func _infer_receiver_class(line_text: String) -> String:
	if line_text.ends_with(")."):
		return "Node"
		return "Node"
	var receiver_regex := RegEx.new()
	receiver_regex.compile("([\\p{L}_][\\p{L}\\p{N}_]*)\\s*\\.$")
	var receiver_match := receiver_regex.search(line_text)
	if receiver_match == null:
		return _completion_class
	var receiver := receiver_match.get_string(1)
	if receiver in ["self", "ذاتية", "owner"]:
		return _completion_class
	var source := _ar_editor.text
	var typed_regex := RegEx.new()
	typed_regex.compile("(?m)(?:var|متغير|متغيّر|const|ثابت)\\s+" + receiver + "\\s*:\\s*([\\p{L}_][\\p{L}\\p{N}_]*)(?:\\[[^\\]]+\\])?")
	var typed_match := typed_regex.search(source)
	if typed_match != null:
		return ArabicAPI.canonical_name(typed_match.get_string(1))
	var inferred_regex := RegEx.new()
	inferred_regex.compile("(?m)(?:var|متغير|متغيّر)\\s+" + receiver + "\\s*:=\\s*\\$")
	if inferred_regex.search(source) != null:
		return "Node"
	return _completion_class

func _add_type_members(options: Dictionary, type_name: String) -> void:
	var builtin_members := {
		"Vector2": ["x", "y", "length", "length_squared", "normalized", "angle", "rotated", "distance_to", "direction_to", "dot", "lerp", "move_toward"],
		"Vector2i": ["x", "y", "length", "length_squared", "distance_to", "dot"],
		"Vector3": ["x", "y", "z", "length", "length_squared", "normalized", "distance_to", "direction_to", "dot", "cross", "lerp", "move_toward", "rotated"],
		"Vector3i": ["x", "y", "z", "length", "length_squared", "distance_to", "dot", "cross"],
		"Color": ["r", "g", "b", "a", "hex", "to_html", "lerp", "darkened", "lightened", "inverted"],
		"String": ["length", "is_empty", "contains", "begins_with", "ends_with", "find", "replace", "split", "substr", "to_int", "to_float", "to_upper", "to_lower", "strip_edges"],
		"Array": ["size", "is_empty", "append", "push_back", "push_front", "pop_back", "pop_front", "clear", "has", "find", "erase", "sort", "reverse", "duplicate"],
		"Dictionary": ["size", "is_empty", "has", "get", "keys", "values", "clear", "erase", "merge", "duplicate"]
	}
	if builtin_members.has(type_name):
		for member in builtin_members[type_name]:
			var kind := CodeEdit.KIND_MEMBER
			var insert_text := member
			if member in ["length", "length_squared", "normalized", "angle", "is_empty", "size", "append", "push_back", "push_front", "pop_back", "pop_front", "clear", "has", "find", "replace", "split", "substr", "to_int", "to_float", "to_upper", "to_lower", "strip_edges", "contains", "begins_with", "ends_with", "distance_to", "direction_to", "dot", "cross", "lerp", "move_toward", "rotated", "darkened", "lightened", "inverted", "to_html", "get", "keys", "values", "erase", "merge", "duplicate", "sort", "reverse"]:
				kind = CodeEdit.KIND_FUNCTION
				insert_text += "()"
			options[member] = [kind, insert_text]
		return
	_add_class_members(options, type_name)

func _add_class_members(options: Dictionary, p_class_name: String) -> void:
	if not ClassDB.class_exists(p_class_name):
		return
	for method_info in ClassDB.class_get_method_list(p_class_name, true):
		var method_name := str(method_info.get("name", ""))
		if method_name.is_empty() or method_name.begins_with("_"):
			continue
		var args: Array = method_info.get("args", [])
		var placeholders := PackedStringArray()
		for index in range(args.size()):
			var argument: Dictionary = args[index]
			placeholders.append(str(argument.get("name", "arg" + str(index + 1))))
		options[method_name] = [CodeEdit.KIND_FUNCTION, method_name + "(" + ", ".join(placeholders) + ")"]
	for property_info in ClassDB.class_get_property_list(p_class_name, true):
		var property_name := str(property_info.get("name", ""))
		if not property_name.is_empty() and not property_name.begins_with("_"):
			options[property_name] = [CodeEdit.KIND_MEMBER, property_name]
	for signal_info in ClassDB.class_get_signal_list(p_class_name, true):
		var signal_name := str(signal_info.get("name", ""))
		if not signal_name.is_empty():
			options[signal_name] = [CodeEdit.KIND_SIGNAL, signal_name]

func _add_current_file_symbols(options: Dictionary) -> void:
	var source := _ar_editor.text
	var function_regex := RegEx.new()
	function_regex.compile("(?m)^\\s*(?:دالة|داله|func)\\s+([\\p{L}_][\\p{L}\\p{N}_]*)\\s*\\(")
	for match in function_regex.search_all(source):
		var symbol := match.get_string(1)
		var line_end := source.find("\n", match.get_start())
		var declaration := source.substr(match.get_start(), (line_end - match.get_start()) if line_end >= 0 else source.length() - match.get_start())
		var open_paren := declaration.find("(")
		var close_paren := declaration.find(")", open_paren)
		var arguments := ""
		if open_paren >= 0 and close_paren > open_paren:
			arguments = declaration.substr(open_paren + 1, close_paren - open_paren - 1)
		options[symbol] = [CodeEdit.KIND_FUNCTION, symbol + "(" + arguments + ")"]
	var signal_regex := RegEx.new()
	signal_regex.compile("(?m)^\\s*(?:إشارة|اشارة|signal)\\s+([\\p{L}_][\\p{L}\\p{N}_]*)")
	for match in signal_regex.search_all(source):
		var symbol := match.get_string(1)
		options[symbol] = [CodeEdit.KIND_SIGNAL, symbol]
	var variable_regex := RegEx.new()
	variable_regex.compile("(?m)^\\s*(?:متغير|متغيّر|ثابت|var|const)\\s+([\\p{L}_][\\p{L}\\p{N}_]*)")
	for match in variable_regex.search_all(source):
		var symbol := match.get_string(1)
		options[symbol] = [CodeEdit.KIND_VARIABLE, symbol]

func _on_filesystem_changed() -> void:
	if not _is_scanning:
		call_deferred("_regenerate_all")

func _open_attach_dialog() -> void:
	_file_dialog.popup_centered_ratio(0.65)

func _attach_source_to_selection(path: String) -> void:
	var selected := get_editor_interface().get_selection().get_selected_nodes()
	if selected.is_empty():
		push_error("Ar Script: Select a Node in the Scene tree first.")
		return
	var generated_path := _generate_one(path)
	if generated_path.is_empty():
		return
	var generated_script := ResourceLoader.load(generated_path, "Script", ResourceLoader.CACHE_MODE_REPLACE)
	if generated_script == null:
		push_error("Ar Script: Generated GDScript could not be loaded: " + generated_path)
		return
	for node in selected:
		if node is Node:
			node.set_script(generated_script)
	print("Ar Script: Attached generated script from ", path, " -> ", generated_path)

func _regenerate_all() -> void:
	if _is_scanning:
		return
	_is_scanning = true
	var sources: Array[String] = []
	_collect_ar_files("res://", sources)
	for source_path in sources:
		_generate_one(source_path)
	_is_scanning = false

func _collect_ar_files(directory_path: String, output: Array[String]) -> void:
	var directory := DirAccess.open(directory_path)
	if directory == null:
		return
	directory.list_dir_begin()
	var entry := directory.get_next()
	while not entry.is_empty():
		if entry != "." and entry != "..":
			if directory.current_is_dir():
				if not entry.begins_with(".") and entry != "ar_generated":
					_collect_ar_files(directory_path.path_join(entry), output)
			elif entry.get_extension().to_lower() == "ar":
				output.append(directory_path.path_join(entry))
		entry = directory.get_next()
	directory.list_dir_end()

func _generate_one(source_path: String) -> String:
	var source_resource := ResourceLoader.load(source_path, "ArScript", ResourceLoader.CACHE_MODE_REPLACE)
	if source_resource == null or not source_resource.has_method("get_translated_source"):
		push_error("Ar Script: Could not load/translate source: " + source_path)
		return ""
	var translated: String = source_resource.call("get_translated_source")
	translated = ArabicAPI.translate_identifiers(translated)
	if translated.is_empty() and not str(source_resource.call("get_source_code")).is_empty():
		push_error("Ar Script: Translation produced empty output: " + source_path)
		return ""
	var normalized := _ensure_default_extends(translated)
	var generated: String = normalized.source
	var output_path := _generated_path_for(source_path)
	var absolute_dir := ProjectSettings.globalize_path(GENERATED_DIR)
	var mkdir_error := DirAccess.make_dir_recursive_absolute(absolute_dir)
	if mkdir_error != OK and mkdir_error != ERR_ALREADY_EXISTS:
		push_error("Ar Script: Cannot create generated directory: " + str(mkdir_error))
		return ""
	if _read_text(output_path) != generated:
		var output_file := FileAccess.open(output_path, FileAccess.WRITE)
		if output_file == null:
			push_error("Ar Script: Cannot write generated GDScript: " + output_path)
			return ""
		output_file.store_string(generated)
		output_file.close()
	_write_source_map(source_path, output_path, translated, normalized.synthetic_line)
	return output_path

func _generated_path_for(source_path: String) -> String:
	var base_name := source_path.get_file().get_basename()
	var stable_id := str(source_path.hash())
	return GENERATED_DIR.path_join(base_name + "_" + stable_id + ".gd")

func _ensure_default_extends(source: String) -> Dictionary:
	var lines := source.split("\n", true)
	for line in lines:
		if line.strip_edges().begins_with("extends "):
			return {"source": source, "synthetic_line": 0}
	var insertion_index := 0
	for index in range(lines.size()):
		var trimmed: String = lines[index].strip_edges()
		if trimmed.is_empty() or trimmed.begins_with("#") or trimmed.begins_with("@") or trimmed.begins_with("class_name "):
			insertion_index = index + 1
			continue
		break
	lines.insert(insertion_index, "extends Node")
	return {
		"source": "\n".join(lines),
		"synthetic_line": insertion_index + 1
	}

func _read_text(path: String) -> String:
	if not FileAccess.file_exists(path):
		return ""
	var file := FileAccess.open(path, FileAccess.READ)
	return file.get_as_text() if file != null else ""

func _write_source_map(source_path: String, generated_path: String, translated: String, synthetic_line: int) -> void:
	var source_lines := translated.split("\n", true).size()
	var generated_to_source: Array[int] = []
	for generated_line in range(1, source_lines + (1 if synthetic_line > 0 else 0) + 1):
		if generated_line == synthetic_line:
			generated_to_source.append(0)
		elif synthetic_line > 0 and generated_line > synthetic_line:
			generated_to_source.append(generated_line - 1)
		else:
			generated_to_source.append(generated_line)
	var map_data := {
		"version": 1,
		"source": source_path,
		"generated": generated_path,
		"generated_line_to_source_line": generated_to_source,
		"note": "Line-preserving keyword translation; 0 marks a synthetic generated line."
	}
	var map_path := generated_path + ".map.json"
	var map_text := JSON.stringify(map_data, "\t")
	if _read_text(map_path) == map_text:
		return
	var file := FileAccess.open(map_path, FileAccess.WRITE)
	if file != null:
		file.store_string(map_text)
		file.close()

func _refresh_api_catalog() -> void:
	var directory_error := DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path("res://ar_generated"))
	if directory_error != OK and directory_error != ERR_ALREADY_EXISTS:
		push_warning("Ar Script: Could not create API catalog directory.")
		return
	var catalog := ArabicAPI.build_classdb_catalog()
	var file := FileAccess.open(API_CATALOG_PATH, FileAccess.WRITE)
	if file == null:
		push_warning("Ar Script: Could not write generated Godot API catalog.")
		return
	file.store_string(JSON.stringify(catalog, "\t"))
	file.close()

func _add_arabic_api_aliases(options: Dictionary, members_only: bool) -> void:
	var member_names := {}
	if members_only and ClassDB.class_exists(_completion_class):
		for method_info in ClassDB.class_get_method_list(_completion_class, true):
			member_names[str(method_info.get("name", ""))] = true
		for property_info in ClassDB.class_get_property_list(_completion_class, true):
			member_names[str(property_info.get("name", ""))] = true
		for signal_info in ClassDB.class_get_signal_list(_completion_class, true):
			member_names[str(signal_info.get("name", ""))] = true
	for alias in ArabicAPI.ALIASES:
		var canonical := str(ArabicAPI.ALIASES[alias])
		if members_only and not member_names.has(canonical):
			continue
		var kind := CodeEdit.KIND_MEMBER
		var insert_text := alias
		if canonical in ["Node", "Node2D", "Node3D", "Control", "CharacterBody2D", "CharacterBody3D", "RigidBody2D", "Area2D", "Area3D", "Vector2", "Vector3", "Color", "String", "Array", "Dictionary", "int", "float", "bool"]:
			kind = CodeEdit.KIND_CLASS
		elif canonical in ["_ready", "_process", "_physics_process"]:
			kind = CodeEdit.KIND_FUNCTION
			insert_text += "()"
		elif canonical in ["print", "push_error", "push_warning", "get_node", "add_child", "queue_free", "emit_signal", "is_action_pressed", "is_action_just_pressed", "move_and_slide", "move_and_collide", "get_child_count", "call_deferred"]:
			kind = CodeEdit.KIND_FUNCTION
			insert_text += "()"
		options[alias] = [kind, insert_text]
