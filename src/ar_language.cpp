#include "ar_language.h"

#include "ar_keywords.gen.h"
#include "ar_lint.h"
#include "ar_normalize.h"
#include "ar_script.h"
#include "ar_transpiler.h"
#include <set>

ArLanguage *ArLanguage::singleton = nullptr;

ArLanguage::ArLanguage() { singleton = this; }
ArLanguage::~ArLanguage() {
	if (singleton == this) {
		singleton = nullptr;
	}
}

String ArLanguage::_get_name() const { return "Ar"; }
String ArLanguage::_get_type() const { return "ArScript"; }
String ArLanguage::_get_extension() const { return "ar"; }

PackedStringArray ArLanguage::_get_recognized_extensions() const {
	PackedStringArray out;
	out.push_back("ar");
	return out;
}

PackedStringArray ArLanguage::_get_reserved_words() const {
	PackedStringArray out;
	for (int i = 0; i < AR_KEYWORD_COUNT; i++) {
		out.push_back(String::utf8(AR_KEYWORDS[i].word));
	}
	return out;
}

bool ArLanguage::_is_control_flow_keyword(const String &p_keyword) const {
	// نطبّع الكلمة (همزات/تاء مربوطة/تشكيل/تطويل) زي tools/normalize.py قبل المطابقة.
	const CharString cs = p_keyword.utf8();
	const std::u32string norm = ar::normalize_word(ar::utf8_to_u32(std::string(cs.get_data(), (size_t)cs.length())));
	return ar::is_control_flow_normalized(norm);
}

PackedStringArray ArLanguage::_get_comment_delimiters() const {
	PackedStringArray out;
	out.push_back("#");
	return out;
}

PackedStringArray ArLanguage::_get_doc_comment_delimiters() const { return PackedStringArray(); }

PackedStringArray ArLanguage::_get_string_delimiters() const {
	PackedStringArray out;
	out.push_back("\" \"");
	out.push_back("' '");
	return out;
}

Ref<Script> ArLanguage::_make_template(const String &p_template, const String &p_class_name, const String &p_base_class_name) const {
	Ref<ArScript> script;
	script.instantiate();
	String src = p_template;
	src = src.replace("_CLASS_", p_class_name).replace("_BASE_", p_base_class_name);
	script->set_base_type(p_base_class_name);
	script->_set_source_code(src);
	return script;
}

TypedArray<Dictionary> ArLanguage::_get_built_in_templates(const StringName &p_object) const {
	Dictionary t;
	t["inherit"] = p_object;
	t["name"] = String::utf8(u8"افتراضي");
	t["description"] = String::utf8(u8"سكريبت آر مع عند_البدء وعند_التحديث");
	t["content"] = String::utf8(u8"# سكريبت آر\nدالة عند_البدء():\n    اطبع(\"أهلاً\")\n\nدالة عند_التحديث(دلتا):\n    تجاوز\n");
	t["id"] = 0;
	t["origin"] = 0;
	TypedArray<Dictionary> out;
	out.push_back(t);
	return out;
}

Object *ArLanguage::_create_script() const {
	return memnew(ArScript);
}

ScriptLanguage::ScriptNameCasing ArLanguage::_preferred_file_name_casing() const {
	return ScriptLanguage::SCRIPT_NAME_CASING_AUTO;
}

Dictionary ArLanguage::_validate(const String &p_script, const String &p_path, bool p_validate_functions, bool p_validate_errors, bool p_validate_warnings, bool p_validate_safe_lines) const {
	// فحص صياغة خفيف (ar_lint). المرحلة 6: الـ parser الكامل يرجّع أخطاء برموز ARxxx.
	const CharString cs = p_script.utf8();
	const std::string utf8(cs.get_data(), (size_t)cs.length());
	const ar::LintResult res = ar::lint(ar::utf8_to_u32(utf8));
	const ar::TranslationResult translated = ar::translate_to_gdscript(utf8);

	Array errors;
	if (p_validate_errors) {
		for (const ar::Diagnostic &e : res.errors) {
			const std::string msg = "[" + e.code + "] " + e.message;
			Dictionary d;
			d["line"] = e.line;
			d["column"] = e.column;
			d["message"] = String::utf8(msg.c_str(), (int)msg.size());
			d["path"] = p_path;
			errors.push_back(d);
		}
		for (const ar::TranslationDiagnostic &e : translated.diagnostics) {
			const std::string msg = "[" + e.code + "] " + e.message;
			Dictionary d;
			d["line"] = e.line;
			d["column"] = e.column;
			d["message"] = String::utf8(msg.c_str(), (int)msg.size());
			d["path"] = p_path;
			errors.push_back(d);
		}
		const ar::ParseResult parsed = ar::parse_declarations(translated.source);
		for (const ar::ParseDiagnostic &e : parsed.diagnostics) {
			const std::string msg = "[" + e.code + "] " + e.message;
			Dictionary d;
			d["line"] = e.span.line; d["column"] = e.span.column;
			d["message"] = String::utf8(msg.c_str(), (int)msg.size()); d["path"] = p_path;
			errors.push_back(d);
		}
	}
	Array functions;
	if (p_validate_functions) {
		for (const ar::FunctionInfo &f : res.functions) {
			const std::string entry = f.name + ":" + std::to_string(f.line);
			functions.push_back(String::utf8(entry.c_str(), (int)entry.size()));
		}
	}

	Dictionary d;
	d["valid"] = res.ok() && translated.ok() && ar::parse_declarations(translated.source).ok();
	d["errors"] = errors;
	d["functions"] = functions;
	d["warnings"] = Array();
	d["safe_lines"] = Array();
	return d;
}


Dictionary ArLanguage::_complete_code(const String &p_code, const String &p_path, Object *p_owner) const {
	(void)p_path; (void)p_owner;
	const CharString cs = p_code.utf8();
	const std::string utf8(cs.get_data(), (size_t)cs.length());
	const ar::TranslationResult translated = ar::translate_to_gdscript(utf8);
	const ar::ParseResult parsed = ar::parse_declarations(translated.source);
	PackedStringArray options;
	std::set<std::string> seen;
	auto add = [&](const std::string &name) {
		if (!name.empty() && seen.insert(name).second) options.push_back(String::utf8(name.c_str(), (int)name.size()));
	};
	// الكلمات المحجوزة العربية أولاً؛ يحتفظ المحرر بترتيب ثابت.
	for (int i = 0; i < AR_KEYWORD_COUNT; ++i) add(AR_KEYWORDS[i].word);
	add("اطبع");
	for (const auto &f : parsed.ast.functions) add(f.name);
	for (const auto &p : parsed.ast.properties) add(p.name);
	for (const auto &sig : parsed.ast.signals) add(sig.name);
	Dictionary result;
	result["options"] = options;
	result["force"] = false;
	result["hint"] = "";
	return result;
}

int32_t ArLanguage::_find_function(const String &p_function, const String &p_code) const {
	const CharString cs = p_code.utf8();
	const ar::LintResult parsed = ar::lint(ar::utf8_to_u32(std::string(cs.get_data(), (size_t)cs.length())));
	const CharString wanted_cs = p_function.utf8();
	const std::string wanted(wanted_cs.get_data(), (size_t)wanted_cs.length());
	for (const ar::FunctionInfo &fn : parsed.functions) {
		if (fn.name == wanted) return fn.line;
	}
	return -1;
}

String ArLanguage::_make_function(const String &p_class_name, const String &p_function_name, const PackedStringArray &p_function_args) const {
	(void)p_class_name;
	String result = String::utf8("دالة ") + p_function_name + "(";
	for (int i = 0; i < p_function_args.size(); ++i) {
		if (i > 0) result += ", ";
		result += p_function_args[i];
	}
	result += String::utf8("):\n    تجاوز\n");
	return result;
}

TypedArray<Dictionary> ArLanguage::_get_public_functions() const {
	TypedArray<Dictionary> out;
	Dictionary print;
	print["name"] = String::utf8("اطبع");
	print["args"] = Array();
	print["default_args"] = Array();
	print["return"] = Dictionary();
	out.push_back(print);
	return out;
}
