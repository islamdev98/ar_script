#include "register_types.h"

#include "ar_language.h"
#include "ar_resource_format.h"
#include "ar_script.h"
#include "ar_runtime.h"
#include "ar_bytecode.h"
#include <string>
#include <vector>

#include <gdextension_interface.h>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/resource_saver.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

using namespace godot;

static ArLanguage *ar_language = nullptr;
static Ref<ArResourceFormatLoader> ar_loader;
static Ref<ArResourceFormatSaver> ar_saver;

class ArNativeRuntime final : public ArRuntime {
public:
	const char *get_name() const override { return "ArNativeNumericVM"; }
	bool has_method(ArScript *script, const StringName &method) override {
		if (!script) return false;
		const CharString cs = String(method).utf8();
		const std::string name(cs.get_data(), (size_t)cs.length());
		return script->get_vm_program().functions.count(name) != 0;
	}
	bool call(ArScript *script, Object *, const StringName &method, const Variant **args, int argc,
			std::unordered_map<std::string, Variant> &state, Variant &ret, GDExtensionCallError &error) override {
		if (!script) return false;
		const CharString cs = String(method).utf8();
		const std::string name(cs.get_data(), (size_t)cs.length());
		std::vector<double> values; values.reserve((size_t)argc);
		for (int i = 0; i < argc; ++i) {
			if (!args[i] || (args[i]->get_type() != Variant::INT && args[i]->get_type() != Variant::FLOAT)) {
				error.error = GDEXTENSION_CALL_ERROR_INVALID_ARGUMENT; error.argument = i; error.expected = GDEXTENSION_VARIANT_TYPE_FLOAT; return true;
			}
			values.push_back((double)*args[i]);
		}
		std::unordered_map<std::string, double> globals;
		for (const auto &entry : state) {
			if (entry.second.get_type() == Variant::INT || entry.second.get_type() == Variant::FLOAT) globals[entry.first] = (double)entry.second;
		}
		const ar::VmResult result = ar::execute_function(script->get_vm_program(), name, values, globals);
		if (!result.ok) {
			error.error = GDEXTENSION_CALL_ERROR_INVALID_METHOD; error.argument = 0; error.expected = 0;
			UtilityFunctions::push_error(String::utf8(result.error.c_str()));
			return true;
		}
		for (const auto &entry : result.variables) {
			if (state.find(entry.first) != state.end()) state[entry.first] = Variant(entry.second);
		}
		ret = Variant(result.value);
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
