#include "register_types.h"

#include "ar_language.h"
#include "ar_resource_format.h"
#include "ar_script.h"
#include "ar_runtime.h"
#include "ar_bytecode.h"
#include "ar_api_vm.h"
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <string>
#include <vector>

#include <gdextension_interface.h>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/resource_saver.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

using namespace godot;

static ArLanguage *ar_language = nullptr;
static Ref<ArResourceFormatLoader> ar_loader;
static Ref<ArResourceFormatSaver> ar_saver;

static Variant api_value_to_variant(const ar::ApiValue &value) {
    if (std::holds_alternative<std::monostate>(value)) return Variant();
    if (std::holds_alternative<bool>(value)) return Variant(std::get<bool>(value));
    if (std::holds_alternative<int64_t>(value)) return Variant((int64_t)std::get<int64_t>(value));
    if (std::holds_alternative<double>(value)) return Variant(std::get<double>(value));
    const std::string &text = std::get<std::string>(value);
    return Variant(String::utf8(text.c_str(), (int)text.size()));
}
static bool variant_to_api_value(const Variant &value, ar::ApiValue &out) {
    switch (value.get_type()) {
        case Variant::NIL: out = std::monostate{}; return true;
        case Variant::BOOL: out = (bool)value; return true;
        case Variant::INT: out = (int64_t)value; return true;
        case Variant::FLOAT: out = (double)value; return true;
        case Variant::STRING: { String s = value; CharString cs = s.utf8(); out = std::string(cs.get_data(), (size_t)cs.length()); return true; }
        case Variant::STRING_NAME: { String s = String((StringName)value); CharString cs = s.utf8(); out = std::string(cs.get_data(), (size_t)cs.length()); return true; }
        default: return false;
    }
}
class ArGodotObjectHost final : public ar::ApiHost {
    Object *owner = nullptr;
    ArScript *script = nullptr;
    std::unordered_map<std::string, Variant> *script_state = nullptr;
public:
    ArGodotObjectHost(Object *p_owner, ArScript *p_script, std::unordered_map<std::string, Variant> &p_state) : owner(p_owner), script(p_script), script_state(&p_state) {}
    bool call_method(const std::string &method, const std::vector<ar::ApiValue> &arguments, ar::ApiValue &return_value, std::string &error) override {
        if (!owner) { error = "Script owner is no longer valid"; return false; }
        std::vector<Variant> values; values.reserve(arguments.size());
        std::vector<const Variant *> pointers; pointers.reserve(arguments.size());
        for (const auto &arg : arguments) values.push_back(api_value_to_variant(arg));
        for (const Variant &value : values) pointers.push_back(&value);
        Callable::CallError call_error;
        Variant result = owner->callp(StringName(String::utf8(method.c_str(), (int)method.size())), pointers.data(), (int)pointers.size(), call_error);
        if (call_error.error != Callable::CallError::CALL_OK) {
            error = "Godot method '" + method + "' failed (CallError=" + std::to_string((int)call_error.error) + ")";
            return false;
        }
        if (!variant_to_api_value(result, return_value)) {
            error = "Godot method returned a Variant type not supported by Ar Script yet: " + method;
            return false;
        }
        return true;
    }
    bool has_property(const std::string &name) override {
        if (script_state && script_state->count(name)) return true;
        if (!owner) return false;
        Array properties = owner->get_property_list();
        for (int64_t i = 0; i < properties.size(); ++i) {
            Dictionary item = properties[i];
            if (String(item.get("name", String())) == String::utf8(name.c_str(), (int)name.size())) return true;
        }
        return false;
    }
    bool get_property(const std::string &name, ar::ApiValue &value, std::string &error) override {
        if (script_state) { auto it = script_state->find(name); if (it != script_state->end()) { if (!variant_to_api_value(it->second, value)) { error = "Script property type is not supported: " + name; return false; } return true; } }
        if (!has_property(name)) { error = "Godot property not found: " + name; return false; }
        Variant result = owner->get(StringName(String::utf8(name.c_str(), (int)name.size())));
        if (!variant_to_api_value(result, value)) { error = "Godot property type is not supported by Ar Script yet: " + name; return false; }
        return true;
    }
    bool set_property(const std::string &name, const ar::ApiValue &value, std::string &error) override {
        if (script_state) { auto it = script_state->find(name); if (it != script_state->end()) { if (script) { for (const auto &decl : script->get_ast().properties) if (decl.name == name && decl.is_constant) { error = "Cannot assign to constant: " + name; return false; } } it->second = api_value_to_variant(value); return true; } }
        if (!has_property(name)) { error = "Godot property not found: " + name; return false; }
        owner->set(StringName(String::utf8(name.c_str(), (int)name.size())), api_value_to_variant(value));
        return true;
    }
    void print_value(const ar::ApiValue &value) override {
        Variant v = api_value_to_variant(value);
        UtilityFunctions::print(v);
    }
};

class ArNativeRuntime final : public ArRuntime {
public:
	const char *get_name() const override { return "ArNativeGodotApiVM"; }
	bool has_method(ArScript *script, const StringName &method) override {
		if (!script) return false;
		const CharString cs = String(method).utf8();
		const std::string name(cs.get_data(), (size_t)cs.length());
		return script->get_api_program().functions.count(name) != 0;
	}
	bool call(ArScript *script, Object *owner, const StringName &method, const Variant **args, int argc,
			std::unordered_map<std::string, Variant> &state, Variant &ret, GDExtensionCallError &error) override {
		if (!script) return false;
		const CharString cs = String(method).utf8();
		const std::string name(cs.get_data(), (size_t)cs.length());
		std::vector<ar::ApiValue> values; values.reserve((size_t)argc);
		for (int i = 0; i < argc; ++i) {
			ar::ApiValue value;
			if (!args[i] || !variant_to_api_value(*args[i], value)) {
				error.error = GDEXTENSION_CALL_ERROR_INVALID_ARGUMENT; error.argument = i; error.expected = GDEXTENSION_VARIANT_TYPE_NIL; return true;
			}
			values.push_back(std::move(value));
		}
		std::unordered_map<std::string, ar::ApiValue> globals;
		for (const auto &entry : state) { ar::ApiValue value; if (variant_to_api_value(entry.second, value)) globals[entry.first] = std::move(value); }
		ArGodotObjectHost host(owner, script, state);
		const ar::ApiResult result = ar::execute_api_function(script->get_api_program(), name, values, globals, &host);
		if (!result.ok) {
			error.error = GDEXTENSION_CALL_ERROR_INVALID_METHOD; error.argument = 0; error.expected = 0;
			UtilityFunctions::push_error(String::utf8(result.error.c_str()));
			return true;
		}
		for (const auto &entry : result.variables) {
			if (state.find(entry.first) != state.end()) state[entry.first] = api_value_to_variant(entry.second);
		}
		ret = api_value_to_variant(result.value);
		error.error = GDEXTENSION_CALL_OK; error.argument = 0; error.expected = 0;
		return true;
	}
	void notification(ArScript *, Object *, int32_t, bool) override {}
};
static ArNativeRuntime ar_runtime;

void initialize_ar_script_module(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}
	GDREGISTER_CLASS(ArScript);
	GDREGISTER_CLASS(ArLanguage);
	GDREGISTER_CLASS(ArResourceFormatLoader);
	GDREGISTER_CLASS(ArResourceFormatSaver);

	ar_set_runtime(&ar_runtime);
	ar_language = memnew(ArLanguage);
	Engine::get_singleton()->register_script_language(ar_language);

	ar_loader.instantiate();
	ResourceLoader::get_singleton()->add_resource_format_loader(ar_loader);
	ar_saver.instantiate();
	ResourceSaver::get_singleton()->add_resource_format_saver(ar_saver);
}

void uninitialize_ar_script_module(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}
	ResourceSaver::get_singleton()->remove_resource_format_saver(ar_saver);
	ar_saver.unref();
	ResourceLoader::get_singleton()->remove_resource_format_loader(ar_loader);
	ar_loader.unref();

	Engine::get_singleton()->unregister_script_language(ar_language);
	memdelete(ar_language);
	ar_language = nullptr;
	ar_set_runtime(nullptr);
}

extern "C" {
GDExtensionBool GDE_EXPORT ar_script_library_init(GDExtensionInterfaceGetProcAddress p_get_proc_address, GDExtensionClassLibraryPtr p_library, GDExtensionInitialization *r_initialization) {
	GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);
	init_obj.register_initializer(initialize_ar_script_module);
	init_obj.register_terminator(uninitialize_ar_script_module);
	init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);
	return init_obj.init();
}
}
