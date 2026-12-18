#pragma once

#include "ar_lint.h"
#include "ar_transpiler.h"
#include "ar_ast.h"
#include "ar_bytecode.h"
#include "ar_api_vm.h"

#include <godot_cpp/classes/script_extension.hpp>
#include <godot_cpp/classes/script_language.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include <mutex>
#include <set>
#include <vector>

using namespace godot;

// سكريبت .ar: بيخزّن المصدر، بيفحصه (ar_lint)، وبيربط نفسه بالـ Node عن طريق
// ScriptInstance (ar_script.cpp). التنفيذ الفعلي بيجي من ArRuntime (المرحلة 3).
class ArScript : public ScriptExtension {
	GDCLASS(ArScript, ScriptExtension)

	String source;
	String translated_source;
	String base_type = "Node";
	bool valid = true;
	std::vector<ar::FunctionInfo> functions;
	ar::ClassDecl ast;
	ar::ScriptProgram vm_program;
	ar::ApiProgram api_program;

	mutable std::mutex instances_mutex;
	mutable std::set<const void *> instance_owners; // GodotObject* لكل instance
	mutable std::set<void *> placeholders;

	void revalidate();

protected:
	static void _bind_methods();

public:
	void set_base_type(const String &p_base) { base_type = p_base; }
	void instance_freed(const void *p_owner) const;

	bool _editor_can_reload_from_file() override { return true; }
	void _placeholder_erased(void *p_placeholder) override;
	bool _can_instantiate() const override;
	Ref<Script> _get_base_script() const override { return Ref<Script>(); }
	StringName _get_global_name() const override { return StringName(); }
	bool _inherits_script(const Ref<Script> &p_script) const override { return false; }
	StringName _get_instance_base_type() const override { return StringName(base_type); }
	void *_instance_create(Object *p_for_object) const override;
	void *_placeholder_instance_create(Object *p_for_object) const override;
	bool _instance_has(Object *p_object) const override;
	bool _has_source_code() const override { return true; }
	String _get_source_code() const override { return source; }
	void _set_source_code(const String &p_code) override;
	Error _reload(bool p_keep_state) override;
	TypedArray<Dictionary> _get_documentation() const override { return TypedArray<Dictionary>(); }
	String _get_class_icon_path() const override { return String(); }
	bool _has_method(const StringName &p_method) const override;
	bool _has_static_method(const StringName &p_method) const override { return false; }
	Dictionary _get_method_info(const StringName &p_method) const override;
	bool _is_tool() const override { return false; }
	bool _is_valid() const override { return valid; }
	bool _is_abstract() const override { return false; }
	ScriptLanguage *_get_language() const override;
	bool _has_script_signal(const StringName &p_signal) const override;
	TypedArray<Dictionary> _get_script_signal_list() const override;
	bool _has_property_default_value(const StringName &p_property) const override;
	Variant _get_property_default_value(const StringName &p_property) const override;
	void _update_exports() override {}
	TypedArray<Dictionary> _get_script_method_list() const override;
	TypedArray<Dictionary> _get_script_property_list() const override;
	int32_t _get_member_line(const StringName &p_member) const override;
	Dictionary _get_constants() const override;
	TypedArray<StringName> _get_members() const override;
	bool _is_placeholder_fallback_enabled() const override { return false; }
	Variant _get_rpc_config() const override { return Variant(); }

	const std::vector<ar::FunctionInfo> &get_functions() const { return functions; }
	const ar::ClassDecl &get_ast() const { return ast; }
	const ar::ScriptProgram &get_vm_program() const { return vm_program; }
	const ar::ApiProgram &get_api_program() const { return api_program; }
	String get_translated_source() const { return translated_source; }
};
