#include "ar_resource_format.h"
#include "ar_script.h"

#include <godot_cpp/classes/file_access.hpp>

PackedStringArray ArResourceFormatLoader::_get_recognized_extensions() const {
	PackedStringArray out;
	out.push_back("ar");
	return out;
}

bool ArResourceFormatLoader::_handles_type(const StringName &p_type) const {
	return p_type == StringName("Script") || p_type == StringName("ArScript");
}

String ArResourceFormatLoader::_get_resource_type(const String &p_path) const {
	return p_path.get_extension().to_lower() == "ar" ? "ArScript" : "";
}

Variant ArResourceFormatLoader::_load(const String &p_path, const String &p_original_path, bool p_use_sub_threads, int32_t p_cache_mode) const {
	Ref<FileAccess> f = FileAccess::open(p_path, FileAccess::READ);
	if (f.is_null()) {
		return Variant(int(FileAccess::get_open_error()));
	}
	Ref<ArScript> script;
	script.instantiate();
	script->_set_source_code(f->get_as_text());
	script->_reload(false);
	return script;
}

Error ArResourceFormatSaver::_save(const Ref<Resource> &p_resource, const String &p_path, uint32_t p_flags) {
	Ref<ArScript> script = p_resource;
	if (script.is_null()) {
		return ERR_INVALID_PARAMETER;
	}
	Ref<FileAccess> f = FileAccess::open(p_path, FileAccess::WRITE);
	if (f.is_null()) {
		return FileAccess::get_open_error();
	}
	f->store_string(script->_get_source_code());
	return OK;
}

bool ArResourceFormatSaver::_recognize(const Ref<Resource> &p_resource) const {
	return Object::cast_to<ArScript>(p_resource.ptr()) != nullptr;
}

PackedStringArray ArResourceFormatSaver::_get_recognized_extensions(const Ref<Resource> &p_resource) const {
	PackedStringArray out;
	if (Object::cast_to<ArScript>(p_resource.ptr()) != nullptr) {
		out.push_back("ar");
	}
	return out;
}
