#pragma once
// عقد محرك تنفيذ آر بين ScriptInstance والـ backend.
// لا يوجد backend مسجّل في هذه النسخة؛ وجود العقد وحده لا يعني أن .ar ينفّذ.
// انظر docs/GODOT47_BACKEND_DECISION.md قبل اختيار طريقة التنفيذ.

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/variant/string_name.hpp>
#include <godot_cpp/variant/variant.hpp>
#include <gdextension_interface.h>
#include <unordered_map>
#include <string>
#include <cstdint>

class ArScript;

namespace godot {

class ArRuntime {
public:
	virtual ~ArRuntime() = default;
	virtual const char *get_name() const = 0;
	virtual bool has_method(ArScript *p_script, const StringName &p_method) = 0;
	virtual bool call(ArScript *p_script, Object *p_owner, const StringName &p_method,
			const Variant **p_args, int p_argc, std::unordered_map<std::string, Variant> &r_state, Variant &r_ret, GDExtensionCallError &r_error) = 0;
	virtual void notification(ArScript *p_script, Object *p_owner, int32_t p_what, bool p_reversed) = 0;
};

ArRuntime *ar_get_runtime();
void ar_set_runtime(ArRuntime *p_runtime);

} // namespace godot
