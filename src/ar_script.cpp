#include "ar_script.h"

#include "ar_language.h"
#include "ar_normalize.h"
#include "ar_ast.h"
#include "ar_runtime.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/godot.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <atomic>
#include <unordered_map>
#include <string>
#include <cstdlib>

namespace godot {

static ArRuntime *g_runtime = nullptr;
ArRuntime *ar_get_runtime() { return g_runtime; }
void ar_set_runtime(ArRuntime *p_runtime) { g_runtime = p_runtime; }

} // namespace godot

// ---------------------------------------------------------------------------
// ScriptInstance: الغلاف اللي Godot بيكلمه لما سكريبت .ar يتربط بـ Node.
// كل الـ callbacks آمنة وفاضية؛ الاستدعاء والإشعارات بتتحوّل لـ ArRuntime لو متسجّل.
// ---------------------------------------------------------------------------
namespace {

std::string to_utf8(const String &s);

struct ArScriptInstance {
	Ref<ArScript> script;
	Object *owner = nullptr;
	// Each attached Node owns an independent property store.
	std::unordered_map<std::string, Variant> properties;
};

Variant parse_property_initializer(const std::string &raw) {
	if (raw.empty()) return Variant();
	if (raw == "true") return Variant(true);
	if (raw == "false") return Variant(false);
	if (raw == "null" || raw == "null()") return Variant();
	if (raw.size() >= 2 && ((raw.front() == '\"' && raw.back() == '\"') || (raw.front() == '\'' && raw.back() == '\'')))
		return Variant(String::utf8(raw.substr(1, raw.size() - 2).c_str()));
	char *end = nullptr;
	const double number = std::strtod(raw.c_str(), &end);
	if (end != raw.c_str() && end && *end == '\0') {
		if (raw.find_first_of(".eE") == std::string::npos) return Variant((int64_t)number);
		return Variant(number);
	}
	return Variant();
}

bool has_script_property(const ArScriptInstance *instance, const std::string &name, bool *is_const = nullptr) {
	if (!instance || !instance->script.is_valid()) return false;
	for (const ar::PropertyDecl &property : instance->script->get_ast().properties) {
		if (property.name == name) { if (is_const) *is_const = property.is_constant; return true; }
	}
	return false;
}

inline ArScriptInstance *self(GDExtensionScriptInstanceDataPtr p) { return static_cast<ArScriptInstance *>(p); }

GDExtensionBool inst_set(GDExtensionScriptInstanceDataPtr p, GDExtensionConstStringNamePtr p_name, GDExtensionConstVariantPtr p_value) {
	ArScriptInstance *instance = self(p);
	const std::string name = to_utf8(String(*reinterpret_cast<const StringName *>(p_name)));
	bool is_const = false;
	if (!has_script_property(instance, name, &is_const) || is_const) return false;
	instance->properties[name] = *reinterpret_cast<const Variant *>(p_value);
	return true;
}
GDExtensionBool inst_get(GDExtensionScriptInstanceDataPtr p, GDExtensionConstStringNamePtr p_name, GDExtensionVariantPtr r_value) {
	ArScriptInstance *instance = self(p);
	const std::string name = to_utf8(String(*reinterpret_cast<const StringName *>(p_name)));
	if (!has_script_property(instance, name)) return false;
	auto it = instance->properties.find(name);
	if (it == instance->properties.end()) return false;
	*reinterpret_cast<Variant *>(r_value) = it->second;
	return true;
}
const GDExtensionPropertyInfo *inst_get_property_list(GDExtensionScriptInstanceDataPtr, uint32_t *r_count) {
	*r_count = 0;
	return nullptr;
}
void inst_free_property_list(GDExtensionScriptInstanceDataPtr, const GDExtensionPropertyInfo *, uint32_t) {}
GDExtensionBool inst_property_can_revert(GDExtensionScriptInstanceDataPtr, GDExtensionConstStringNamePtr) { return false; }
GDExtensionBool inst_property_get_revert(GDExtensionScriptInstanceDataPtr, GDExtensionConstStringNamePtr, GDExtensionVariantPtr) { return false; }
GDExtensionObjectPtr inst_get_owner(GDExtensionScriptInstanceDataPtr p) { return self(p)->owner->_owner; }
void inst_get_property_state(GDExtensionScriptInstanceDataPtr, GDExtensionScriptInstancePropertyStateAdd, void *) {}
const GDExtensionMethodInfo *inst_get_method_list(GDExtensionScriptInstanceDataPtr, uint32_t *r_count) {
	*r_count = 0;
	return nullptr;
}
void inst_free_method_list(GDExtensionScriptInstanceDataPtr, const GDExtensionMethodInfo *, uint32_t) {}
GDExtensionVariantType inst_get_property_type(GDExtensionScriptInstanceDataPtr, GDExtensionConstStringNamePtr, GDExtensionBool *r_is_valid) {
	*r_is_valid = false;
	return GDEXTENSION_VARIANT_TYPE_NIL;
}
GDExtensionBool inst_validate_property(GDExtensionScriptInstanceDataPtr, GDExtensionPropertyInfo *) { return false; }

GDExtensionBool inst_has_method(GDExtensionScriptInstanceDataPtr p, GDExtensionConstStringNamePtr p_name) {
	if (ArRuntime *rt = ar_get_runtime()) {
		return rt->has_method(self(p)->script.ptr(), *reinterpret_cast<const StringName *>(p_name));
	}
	return false;
}

GDExtensionInt inst_get_method_argument_count(GDExtensionScriptInstanceDataPtr, GDExtensionConstStringNamePtr, GDExtensionBool *r_is_valid) {
	*r_is_valid = false;
	return 0;
}

void inst_call(GDExtensionScriptInstanceDataPtr p, GDExtensionConstStringNamePtr p_method, const GDExtensionConstVariantPtr *p_args, GDExtensionInt p_argc, GDExtensionVariantPtr r_ret, GDExtensionCallError *r_error) {
	if (ArRuntime *rt = ar_get_runtime()) {
		std::vector<const Variant *> args;
		args.reserve((size_t)p_argc);
		for (GDExtensionInt i = 0; i < p_argc; i++) {
			args.push_back(reinterpret_cast<const Variant *>(p_args[i]));
		}
		Variant ret;
		GDExtensionCallError err;
		err.error = GDEXTENSION_CALL_OK;
		err.argument = 0;
		err.expected = 0;
		if (rt->call(self(p)->script.ptr(), self(p)->owner, *reinterpret_cast<const StringName *>(p_method), args.data(), (int)p_argc, self(p)->properties, ret, err)) {
			*reinterpret_cast<Variant *>(r_ret) = ret;
			*r_error = err;
			return;
		}
	}
	r_error->error = GDEXTENSION_CALL_ERROR_INVALID_METHOD;
	r_error->argument = 0;
	r_error->expected = 0;
}

void inst_notification(GDExtensionScriptInstanceDataPtr p, int32_t p_what, GDExtensionBool p_reversed) {
	if (ArRuntime *rt = ar_get_runtime()) {
		rt->notification(self(p)->script.ptr(), self(p)->owner, p_what, p_reversed);
	}
}
void inst_to_string(GDExtensionScriptInstanceDataPtr, GDExtensionBool *r_is_valid, GDExtensionStringPtr) { *r_is_valid = false; }
void inst_refcount_incremented(GDExtensionScriptInstanceDataPtr) {}
GDExtensionBool inst_refcount_decremented(GDExtensionScriptInstanceDataPtr) { return true; }
GDExtensionObjectPtr inst_get_script(GDExtensionScriptInstanceDataPtr p) { return self(p)->script->_owner; }
GDExtensionBool inst_is_placeholder(GDExtensionScriptInstanceDataPtr) { return false; }
GDExtensionScriptLanguagePtr inst_get_language(GDExtensionScriptInstanceDataPtr) { return ArLanguage::get_singleton()->_owner; }

void inst_free(GDExtensionScriptInstanceDataPtr p) {
	ArScriptInstance *d = self(p);
	if (d->script.is_valid() && d->owner) {
		d->script->instance_freed(d->owner->_owner);
	}
	delete d;
}

const GDExtensionScriptInstanceInfo3 AR_INSTANCE_INFO = {
	inst_set,
	inst_get,
	inst_get_property_list,
	inst_free_property_list,
	nullptr, // get_class_category (اختياري)
	inst_property_can_revert,
	inst_property_get_revert,
	inst_get_owner,
	inst_get_property_state,
	inst_get_method_list,
	inst_free_method_list,
	inst_get_property_type,
	inst_validate_property,
	inst_has_method,
	inst_get_method_argument_count,
	inst_call,
	inst_notification,
	inst_to_string,
	inst_refcount_incremented,
	inst_refcount_decremented,
	inst_get_script,
	inst_is_placeholder,
	inst_set, // set_fallback
	inst_get, // get_fallback
	inst_get_language,
	inst_free,
};

std::string to_utf8(const String &s) {
	const CharString cs = s.utf8();
	return std::string(cs.get_data(), (size_t)cs.length());
}

} // namespace

// ---------------------------------------------------------------------------
// ArScript
// ---------------------------------------------------------------------------
void ArScript::_bind_methods() {
	ClassDB::bind_method(D_METHOD("get_translated_source"), &ArScript::get_translated_source);
}
ScriptLanguage *ArScript::_get_language() const {
	return ArLanguage::get_singleton();
}

void ArScript::revalidate() {
	const std::string utf8 = to_utf8(source);
	const ar::LintResult r = ar::lint(ar::utf8_to_u32(utf8));
	const ar::TranslationResult translated = ar::translate_to_gdscript(utf8);
	const ar::ParseResult parsed = ar::parse_declarations(translated.source);
	valid = r.ok() && translated.ok() && parsed.ok();
	functions = r.functions;
	ast = parsed.ast;
	vm_program = ar::compile_script_functions(translated.source);
	api_program = ar::compile_api_script(translated.source);
	translated_source = String::utf8(translated.source.c_str(), (int)translated.source.size());
}

void ArScript::_set_source_code(const String &p_code) {
	source = p_code;
	revalidate();
}

Error ArScript::_reload(bool p_keep_state) {
	revalidate();
	return valid ? OK : ERR_PARSE_ERROR;
}

// نفس منطق GDScript: في المحرر السكريبت العادي (مش tool) بياخد placeholder بس،
// وفي اللعبة الفعلية بياخد instance حقيقي. سكريبت فيه أخطاء صياغة مش بيتنفّذ.
bool ArScript::_can_instantiate() const {
	if (!valid) {
		return false;
	}
	Engine *engine = Engine::get_singleton();
	return _is_tool() || engine == nullptr || !engine->is_editor_hint();
}

void *ArScript::_instance_create(Object *p_for_object) const {
	if (p_for_object == nullptr) {
		return nullptr;
	}
	static std::atomic<bool> warned{ false };
	if (ar_get_runtime() == nullptr && !warned.exchange(true)) {
		UtilityFunctions::push_warning("Ar: الـ Runtime غير مسجّل؛ خصائص السكريبت تعمل، لكن استدعاء الدوال يتطلب Backend تنفيذ.");
	}
	ArScriptInstance *data = new ArScriptInstance();
	data->script = Ref<ArScript>(const_cast<ArScript *>(this));
	data->owner = p_for_object;
	for (const ar::PropertyDecl &property : ast.properties) {
		data->properties[property.name] = parse_property_initializer(property.initializer);
	}
	{
		std::lock_guard<std::mutex> lock(instances_mutex);
		instance_owners.insert(p_for_object->_owner);
	}
	return internal::gdextension_interface_script_instance_create3(&AR_INSTANCE_INFO, data);
}

void *ArScript::_placeholder_instance_create(Object *p_for_object) const {
	if (p_for_object == nullptr) {
		return nullptr;
	}
	void *ph = internal::gdextension_interface_placeholder_script_instance_create(ArLanguage::get_singleton()->_owner, _owner, p_for_object->_owner);
	std::lock_guard<std::mutex> lock(instances_mutex);
	placeholders.insert(ph);
	return ph;
}

void ArScript::_placeholder_erased(void *p_placeholder) {
	std::lock_guard<std::mutex> lock(instances_mutex);
	placeholders.erase(p_placeholder);
}

bool ArScript::_instance_has(Object *p_object) const {
	if (p_object == nullptr) {
		return false;
	}
	std::lock_guard<std::mutex> lock(instances_mutex);
	return instance_owners.count(p_object->_owner) > 0;
}

void ArScript::instance_freed(const void *p_owner) const {
	std::lock_guard<std::mutex> lock(instances_mutex);
	instance_owners.erase(p_owner);
}

bool ArScript::_has_method(const StringName &p_method) const {
	const std::string name = to_utf8(String(p_method));
	for (const ar::FunctionInfo &f : functions) {
		if (f.name == name) {
			return true;
		}
	}
	return false;
}

static Dictionary make_method_dict(const ar::FunctionInfo &f) {
	Dictionary ret;
	ret["name"] = String::utf8(f.name.c_str(), (int)f.name.size());
	ret["class_name"] = String();
	ret["type"] = 0;
	ret["hint"] = 0;
	ret["hint_string"] = String();
	ret["usage"] = 6;

	Dictionary d;
	d["name"] = String::utf8(f.name.c_str(), (int)f.name.size());
	d["args"] = Array();
	d["default_args"] = Array();
	d["flags"] = 1; // METHOD_FLAGS_NORMAL
	d["id"] = 0;
	d["return"] = ret;
	return d;
}

Dictionary ArScript::_get_method_info(const StringName &p_method) const {
	const std::string name = to_utf8(String(p_method));
	for (const ar::FunctionInfo &f : functions) {
		if (f.name == name) {
			return make_method_dict(f);
		}
	}
	return Dictionary();
}

TypedArray<Dictionary> ArScript::_get_script_method_list() const {
	TypedArray<Dictionary> out;
	for (const ar::FunctionInfo &f : functions) {
		out.push_back(make_method_dict(f));
	}
	return out;
}


// Expose declared signals to Godot's editor/API reflection.
namespace godot {
TypedArray<Dictionary> ArScript::_get_script_signal_list() const {
	TypedArray<Dictionary> out;
	for (const ar::SignalDecl &signal : ast.signals) {
		Dictionary item;
		item["name"] = String::utf8(signal.name.c_str(), (int)signal.name.size());
		Array args;
		for (const ar::ParameterDecl &parameter : signal.parameters) {
			Dictionary arg;
			arg["name"] = String::utf8(parameter.name.c_str(), (int)parameter.name.size());
			arg["class_name"] = StringName();
			arg["type"] = Variant::NIL;
			arg["hint"] = PROPERTY_HINT_NONE;
			arg["hint_string"] = String();
			arg["usage"] = PROPERTY_USAGE_DEFAULT;
			args.push_back(arg);
		}
		item["args"] = args;
		item["default_args"] = Array();
		out.push_back(item);
	}
	return out;
}


bool ArScript::_has_script_signal(const StringName &p_signal) const {
	const std::string name = to_utf8(String(p_signal));
	for (const ar::SignalDecl &signal : ast.signals) if (signal.name == name) return true;
	return false;
}

bool ArScript::_has_property_default_value(const StringName &p_property) const {
	const std::string name = to_utf8(String(p_property));
	for (const ar::PropertyDecl &property : ast.properties) if (property.name == name) return true;
	return false;
}

Variant ArScript::_get_property_default_value(const StringName &p_property) const {
	const std::string name = to_utf8(String(p_property));
	for (const ar::PropertyDecl &property : ast.properties) {
		if (property.name == name) {
			// Match the per-instance initializer parser used by ScriptInstance.
			if (property.initializer == "true") return true;
			if (property.initializer == "false") return false;
			if (property.initializer == "null") return Variant();
			if (property.initializer.size() >= 2 && ((property.initializer.front() == '\"' && property.initializer.back() == '\"') || (property.initializer.front() == '\'' && property.initializer.back() == '\'')))
				return String::utf8(property.initializer.substr(1, property.initializer.size() - 2).c_str());
			char *end = nullptr; double value = std::strtod(property.initializer.c_str(), &end);
			if (end != property.initializer.c_str() && end && *end == '\0') {
				if (property.initializer.find_first_of(".eE") == std::string::npos) return (int64_t)value;
				return value;
			}
		}
	}
	return Variant();
}

int32_t ArScript::_get_member_line(const StringName &p_member) const {
	const std::string name = to_utf8(String(p_member));
	for (const ar::FunctionInfo &function : functions) if (function.name == name) return function.line;
	for (const ar::PropertyDecl &property : ast.properties) if (property.name == name) return property.span.line;
	for (const ar::SignalDecl &signal : ast.signals) if (signal.name == name) return signal.span.line;
	return -1;
}

Dictionary ArScript::_get_constants() const {
	Dictionary constants;
	for (const ar::PropertyDecl &property : ast.properties) {
		if (property.is_constant) constants[String::utf8(property.name.c_str())] = _get_property_default_value(StringName(String::utf8(property.name.c_str())));
	}
	return constants;
}

TypedArray<StringName> ArScript::_get_members() const {
	TypedArray<StringName> members;
	for (const ar::PropertyDecl &property : ast.properties) members.push_back(StringName(String::utf8(property.name.c_str())));
	for (const ar::SignalDecl &signal : ast.signals) members.push_back(StringName(String::utf8(signal.name.c_str())));
	for (const ar::FunctionInfo &function : functions) members.push_back(StringName(String::utf8(function.name.c_str())));
	return members;
}

TypedArray<Dictionary> ArScript::_get_script_property_list() const {
	TypedArray<Dictionary> out;
	for (const ar::PropertyDecl &property : ast.properties) {
		Dictionary item;
		item["name"] = String::utf8(property.name.c_str(), (int)property.name.size());
		item["class_name"] = StringName();
		item["type"] = Variant::NIL;
		item["hint"] = PROPERTY_HINT_NONE;
		item["hint_string"] = String();
		item["usage"] = PROPERTY_USAGE_DEFAULT;
		out.push_back(item);
	}
	return out;
}
} // namespace godot
