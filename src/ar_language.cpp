#include "ar_language.h"

#include "ar_keywords.gen.h"
#include "ar_script.h"

#include <cstring>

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
	static const char *flow[] = { "if", "else", "while", "for", "return", "break", "continue", "try", "except", "finally", "match", "case" };
	const String norm = p_keyword;
	for (int i = 0; i < AR_KEYWORD_COUNT; i++) {
		if (norm == String::utf8(AR_KEYWORDS[i].word)) {
			for (const char *f : flow) {
				if (std::strcmp(AR_KEYWORDS[i].canonical, f) == 0) {
					return true;
				}
			}
		}
	}
	return false;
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
	// المرحلة 6: هنا ينادي الـ lexer/parser ويرجع الأخطاء برموز ARxxx.
	Dictionary d;
	d["valid"] = true;
	d["errors"] = Array();
	d["functions"] = Array();
	d["warnings"] = Array();
	d["safe_lines"] = Array();
	return d;
}
