#include "register_types.h"

#include "ar_language.h"
#include "ar_resource_format.h"
#include "ar_script.h"

#include <gdextension_interface.h>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/resource_saver.hpp>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

using namespace godot;

static ArLanguage *ar_language = nullptr;
static Ref<ArResourceFormatLoader> ar_loader;
static Ref<ArResourceFormatSaver> ar_saver;

void initialize_ar_script_module(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}
	GDREGISTER_CLASS(ArScript);
	GDREGISTER_CLASS(ArLanguage);
	GDREGISTER_CLASS(ArResourceFormatLoader);
	GDREGISTER_CLASS(ArResourceFormatSaver);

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
