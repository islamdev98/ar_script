#include "ar_ast.h"

#include <algorithm>
#include <cctype>
#include <regex>
#include <sstream>

namespace ar {
namespace {
std::string trim(std::string s) {
    const auto a = s.find_first_not_of(" \t\r");
    if (a == std::string::npos) return {};
    const auto b = s.find_last_not_of(" \t\r");
    return s.substr(a, b - a + 1);
}
std::vector<std::string> split_args(const std::string &s) {
    std::vector<std::string> out; std::string cur; int depth = 0; char quote = 0; bool escape = false;
    for (char c : s) {
        if (quote) { cur += c; if (escape) escape = false; else if (c == '\\') escape = true; else if (c == quote) quote = 0; continue; }
        if (c == '\'' || c == '"') { quote = c; cur += c; continue; }
        if (c == '(' || c == '[' || c == '{') ++depth;
        if (c == ')' || c == ']' || c == '}') --depth;
        if (c == ',' && depth == 0) { out.push_back(trim(cur)); cur.clear(); } else cur += c;
    }
    if (!trim(cur).empty()) out.push_back(trim(cur));
    return out;
}
ParameterDecl parse_parameter(const std::string &raw, int line) {
    ParameterDecl p; p.span.line = line;
    std::string s = trim(raw); const auto eq = s.find('=');
    if (eq != std::string::npos) { p.default_value = trim(s.substr(eq + 1)); s = trim(s.substr(0, eq)); }
    const auto colon = s.find(':');
    if (colon != std::string::npos) { p.name = trim(s.substr(0, colon)); p.type_name = trim(s.substr(colon + 1)); }
    else p.name = s;
    return p;
}
}

ParseResult parse_declarations(const std::string &source) {
    ParseResult result; std::istringstream input(source); std::string line; int line_no = 0;
    const std::regex fn_re(R"(^func\s+([^ (]+)\s*\((.*)\)\s*(?:->\s*([^:]+))?\s*:\s*(?:#.*)?$)");
    const std::regex prop_re(R"(^(var|const)\s+([^\s:=]+)\s*(?::\s*([^=]+))?\s*(?:=\s*(.*))?$)");
    const std::regex sig_re(R"(^signal\s+([^ (]+)\s*(?:\((.*)\))?\s*(?:#.*)?$)");
    const std::regex ext_re(R"(^extends\s+([^\s,]+).*$)");
    const std::regex class_re(R"(^class_name\s+([^\s]+).*$)");
    while (std::getline(input, line)) {
        ++line_no; std::string s = trim(line); if (s.empty() || s[0] == '#') continue;
        std::smatch m; SourceSpan span{line_no, 1, line_no, (int)line.size() + 1};
        if (std::regex_match(s, m, fn_re)) {
            FunctionDecl f; f.name = m[1].str(); f.return_type = trim(m[3].str()); f.span = span;
            for (const auto &a : split_args(m[2].str())) f.parameters.push_back(parse_parameter(a, line_no));
            result.ast.functions.push_back(std::move(f));
        } else if (std::regex_match(s, m, prop_re)) {
            PropertyDecl p; p.is_constant = m[1].str() == "const"; p.name = m[2].str(); p.type_name = trim(m[3].str()); p.initializer = trim(m[4].str()); p.span = span;
            if (p.name.empty()) result.diagnostics.push_back({"AR201", "اسم الخاصية غير صالح", span});
            else result.ast.properties.push_back(std::move(p));
        } else if (std::regex_match(s, m, sig_re)) {
            SignalDecl sig; sig.name = m[1].str(); sig.span = span;
            for (const auto &a : split_args(m[2].str())) sig.parameters.push_back(parse_parameter(a, line_no));
            result.ast.signals.push_back(std::move(sig));
        } else if (std::regex_match(s, m, ext_re)) {
            result.ast.base_type = m[1].str();
        } else if (std::regex_match(s, m, class_re)) {
            result.ast.class_name = m[1].str();
        } else if (s.rfind("func ", 0) == 0) {
            result.diagnostics.push_back({"AR202", "تعريف الدالة غير مكتمل أو صياغته غير صحيحة", span});
        }
    }
    auto unique_names = [&](const auto &items, const char *kind) {
        for (size_t i = 0; i < items.size(); ++i) for (size_t j = i + 1; j < items.size(); ++j) if (items[i].name == items[j].name) {
            result.diagnostics.push_back({"AR203", std::string("تعريف مكرر: ") + kind + " " + items[j].name, items[j].span});
        }
    };
    unique_names(result.ast.functions, "دالة"); unique_names(result.ast.properties, "خاصية"); unique_names(result.ast.signals, "إشارة");
    return result;
}
} // namespace ar
