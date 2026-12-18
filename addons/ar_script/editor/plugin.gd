@tool
extends EditorPlugin

const GENERATED_DIR := "res://ar_generated"
const MENU_ATTACH := "Ar Script: Attach .ar to Selected Node..."
const MENU_REGENERATE := "Ar Script: Regenerate All .ar Scripts"

var _file_dialog: FileDialog
var _is_scanning := false

func _enter_tree() -> void:
	_file_dialog = FileDialog.new()
	_file_dialog.file_mode = FileDialog.FILE_MODE_OPEN_FILE
	_file_dialog.access = FileDialog.ACCESS_RESOURCES
	_file_dialog.add_filter("*.ar ; Ar Script source")
	_file_dialog.file_selected.connect(_attach_source_to_selection)
	get_editor_interface().get_base_control().add_child(_file_dialog)
	add_tool_menu_item(MENU_ATTACH, _open_attach_dialog)
	add_tool_menu_item(MENU_REGENERATE, _regenerate_all)
	get_editor_interface().get_resource_filesystem().filesystem_changed.connect(_on_filesystem_changed)
	call_deferred("_regenerate_all")

func _exit_tree() -> void:
	remove_tool_menu_item(MENU_ATTACH)
	remove_tool_menu_item(MENU_REGENERATE)
	if get_editor_interface().get_resource_filesystem().filesystem_changed.is_connected(_on_filesystem_changed):
		get_editor_interface().get_resource_filesystem().filesystem_changed.disconnect(_on_filesystem_changed)
	if is_instance_valid(_file_dialog):
		_file_dialog.queue_free()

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
