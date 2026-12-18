#pragma once

#include <string>
#include <vector>

namespace ar {

struct SourceSpan { int line = 1; int column = 1; int end_line = 1; int end_column = 1; };
struct ParameterDecl { std::string name; std::string type_name; std::string default_value; SourceSpan span; };
struct FunctionDecl { std::string name; std::vector<ParameterDecl> parameters; std::string return_type; SourceSpan span; };
struct PropertyDecl { std::string name; std::string type_name; std::string initializer; bool is_constant = false; SourceSpan span; };
struct SignalDecl { std::string name; std::vector<ParameterDecl> parameters; SourceSpan span; };
struct ClassDecl {
    std::string class_name;
    std::string base_type = "Node";
    std::vector<FunctionDecl> functions;
    std::vector<PropertyDecl> properties;
    std::vector<SignalDecl> signals;
};
struct ParseDiagnostic { std::string code; std::string message; SourceSpan span; };
struct ParseResult { ClassDecl ast; std::vector<ParseDiagnostic> diagnostics; bool ok() const { return diagnostics.empty(); } };

// Parses the translated GDScript-compatible surface while retaining original source line numbers.
ParseResult parse_declarations(const std::string &translated_source);

} // namespace ar
