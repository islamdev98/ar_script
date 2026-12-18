#include "ar_script.h"
#include "ar_language.h"

ScriptLanguage *ArScript::_get_language() const {
	return ArLanguage::get_singleton();
}
