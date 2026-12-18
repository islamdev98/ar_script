#pragma once
#include <string>
#include <vector>
namespace ar {
struct TranslationDiagnostic { int line = 0; int column = 0; std::string code; std::string message; };
struct TranslationResult { std::string source; std::vector<TranslationDiagnostic> diagnostics; bool ok() const { return diagnostics.empty(); } };
TranslationResult translate_to_gdscript(const std::string &utf8_source);
}
