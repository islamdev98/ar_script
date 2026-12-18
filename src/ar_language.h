#pragma once

#include <godot_cpp/classes/script.hpp>
#include <godot_cpp/classes/script_language_extension.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/typed_array.hpp>

using namespace godot;

class ArLanguage : public ScriptLanguageExtension {
	GDCLASS(ArLanguage, ScriptLanguageExtension)

	static ArLanguage *singleton;

protected:
	static void _bind_methods() {}

public:
	static ArLanguage *get_singleton() { return singleton; }
	ArLanguage();
	~ArLanguage();

	// هوية اللغة
	String _get_name() const override;
	String _get_type() const override;
	String _get_extension() const override;
	PackedStringArray _get_recognized_extensions() const override;
	void _init() override {}
	void _finish() override {}
	void _frame() override {}
	void _thread_enter() override {}
	void _thread_exit() override {}

	// الصياغة (تُستخدم لاحقًا في التلوين)
	PackedStringArray _get_reserved_words() const override;
	bool _is_control_flow_keyword(const String &p_keyword) const override;
	PackedStringArray _get_comment_delimiters() const override;
	PackedStringArray _get_doc_comment_delimiters() const override;
	PackedStringArray _get_string_delimiters() const override;

	// القوالب وإنشاء السكريبت
	Ref<Script> _make_template(const String &p_template, const String &p_class_name, const String &p_base_class_name) const override;
	TypedArray<Dictionary> _get_built_in_templates(const StringName &p_object) const override;
	bool _is_using_templates() override { return true; }
	Object *_create_script() const override;
	bool _has_named_classes() const override { return false; }
	bool _supports_builtin_mode() const override { return false; }
	bool _supports_documentation() const override { return false; }
	bool _can_inherit_from_file() const override { return false; }
	ScriptLanguage::ScriptNameCasing _preferred_file_name_casing() const override;

	// التحقق والإكمال
	Dictionary _validate(const String &p_script, const String &p_path, bool p_validate_functions, bool p_validate_errors, bool p_validate_warnings, bool p_validate_safe_lines) const override;
	String _validate_path(const String &p_path) const override { return String(); }
	int32_t _find_function(const String &p_function, const String &p_code) const override { return -1; }
	String _make_function(const String &p_class_name, const String &p_function_name, const PackedStringArray &p_function_args) const override { return String(); }
	bool _can_make_function() const override { return false; }
	Error _open_in_external_editor(const Ref<Script> &p_script, int32_t p_line, int32_t p_column) override { return ERR_UNAVAILABLE; }
	bool _overrides_external_editor() override { return false; }
	Dictionary _complete_code(const String &p_code, const String &p_path, Object *p_owner) const override { return Dictionary(); }
	Dictionary _lookup_code(const String &p_code, const String &p_symbol, const String &p_path, Object *p_owner) const override { return Dictionary(); }
	String _auto_indent_code(const String &p_code, int32_t p_from_line, int32_t p_to_line) const override { return p_code; }

	// ثوابت عامة
	void _add_global_constant(const StringName &p_name, const Variant &p_value) override {}
	void _add_named_global_constant(const StringName &p_name, const Variant &p_value) override {}
	void _remove_named_global_constant(const StringName &p_name) override {}

	// الـ debugger (فارغ حاليًا)
	String _debug_get_error() const override { return String(); }
	int32_t _debug_get_stack_level_count() const override { return 0; }
	int32_t _debug_get_stack_level_line(int32_t p_level) const override { return 0; }
	String _debug_get_stack_level_function(int32_t p_level) const override { return String(); }
	String _debug_get_stack_level_source(int32_t p_level) const override { return String(); }
	Dictionary _debug_get_stack_level_locals(int32_t p_level, int32_t p_max_subitems, int32_t p_max_depth) override { return Dictionary(); }
	Dictionary _debug_get_stack_level_members(int32_t p_level, int32_t p_max_subitems, int32_t p_max_depth) override { return Dictionary(); }
	Dictionary _debug_get_globals(int32_t p_max_subitems, int32_t p_max_depth) override { return Dictionary(); }
	String _debug_parse_stack_level_expression(int32_t p_level, const String &p_expression, int32_t p_max_subitems, int32_t p_max_depth) override { return String(); }
	TypedArray<Dictionary> _debug_get_current_stack_info() override { return TypedArray<Dictionary>(); }

	// إعادة التحميل
	void _reload_all_scripts() override {}
	void _reload_scripts(const Array &p_scripts, bool p_soft_reload) override {}
	void _reload_tool_script(const Ref<Script> &p_script, bool p_soft_reload) override {}

	// واجهة عامة
	TypedArray<Dictionary> _get_public_functions() const override { return TypedArray<Dictionary>(); }
	Dictionary _get_public_constants() const override { return Dictionary(); }
	TypedArray<Dictionary> _get_public_annotations() const override { return TypedArray<Dictionary>(); }
	bool _handles_global_class_type(const String &p_type) const override { return false; }
	Dictionary _get_global_class_name(const String &p_path) const override { return Dictionary(); }
};
