#include "ar_bytecode.h"
#include <cctype>
#include <cstdlib>
#include <sstream>

namespace ar {
namespace {
enum class TokenKind { Number, Identifier, Operator, Left, Right, Invalid };
struct Token { TokenKind kind; std::string text; double number = 0; };
std::vector<Token> tokenize(const std::string &s) {
    std::vector<Token> out; size_t i = 0;
    while (i < s.size()) {
        unsigned char c = (unsigned char)s[i];
        if (std::isspace(c)) { ++i; continue; }
        if (std::isdigit(c) || c == '.') {
            const char *start = s.c_str() + i; char *end = nullptr; double n = std::strtod(start, &end);
            if (end == start) { out.push_back({TokenKind::Invalid, std::string(1, s[i++])}); continue; }
            size_t len = (size_t)(end - start); out.push_back({TokenKind::Number, s.substr(i, len), n}); i += len; continue;
        }
        if (std::isalpha(c) || c == '_' || c >= 0x80) {
            size_t start = i++;
            while (i < s.size()) { unsigned char d = (unsigned char)s[i]; if (!(std::isalnum(d) || d == '_' || d >= 0x80)) break; ++i; }
            out.push_back({TokenKind::Identifier, s.substr(start, i - start)}); continue;
        }
        if (c == '(') out.push_back({TokenKind::Left, "("});
        else if (c == ')') out.push_back({TokenKind::Right, ")"});
        else if (c == '+' || c == '-' || c == '*' || c == '/') out.push_back({TokenKind::Operator, std::string(1, (char)c)});
        else out.push_back({TokenKind::Invalid, std::string(1, (char)c)});
        ++i;
    }
    return out;
}
int precedence(const std::string &op) { return (op == "u-") ? 3 : ((op == "*" || op == "/") ? 2 : 1); }
}

BytecodeProgram compile_expression(const std::string &expression, int source_line) {
    BytecodeProgram result; const auto tokens = tokenize(expression); std::vector<Token> output, ops;
    bool expect_value = true;
    for (const Token &t : tokens) {
        if (t.kind == TokenKind::Invalid) { result.errors.push_back("رمز غير مدعوم: " + t.text); return result; }
        if (t.kind == TokenKind::Number || t.kind == TokenKind::Identifier) {
            if (!expect_value) { result.errors.push_back("عامل مفقود بين القيم"); return result; }
            output.push_back(t); expect_value = false;
        } else if (t.kind == TokenKind::Left) {
            if (!expect_value) { result.errors.push_back("عامل مفقود قبل القوس"); return result; }
            ops.push_back(t);
        } else if (t.kind == TokenKind::Right) {
            while (!ops.empty() && ops.back().kind != TokenKind::Left) { output.push_back(ops.back()); ops.pop_back(); }
            if (ops.empty()) { result.errors.push_back("قوس إغلاق بدون قوس فتح"); return result; }
            ops.pop_back(); expect_value = false;
        } else {
            std::string op = t.text;
            if (expect_value) { if (op != "-") { result.errors.push_back("عامل غير متوقع: " + op); return result; } op = "u-"; }
            Token current{TokenKind::Operator, op};
            while (!ops.empty() && ops.back().kind == TokenKind::Operator && precedence(ops.back().text) >= precedence(op)) { output.push_back(ops.back()); ops.pop_back(); }
            ops.push_back(current); expect_value = true;
        }
    }
    if (tokens.empty() || expect_value) { result.errors.push_back("التعبير ناقص أو فارغ"); return result; }
    while (!ops.empty()) { if (ops.back().kind == TokenKind::Left) { result.errors.push_back("قوس فتح غير مغلق"); return result; } output.push_back(ops.back()); ops.pop_back(); }
    int depth = 0;
    for (const Token &t : output) {
        Instruction ins; ins.line = source_line;
        if (t.kind == TokenKind::Number) { ins.op = OpCode::PushNumber; ins.number = t.number; ++depth; }
        else if (t.kind == TokenKind::Identifier) { ins.op = OpCode::LoadVariable; ins.name = t.text; ++depth; }
        else if (t.text == "u-") { if (depth < 1) { result.errors.push_back("عامل سالب بدون قيمة"); return result; } ins.op = OpCode::Negate; }
        else {
            if (depth < 2) { result.errors.push_back("قيم غير كافية للعامل " + t.text); return result; }
            --depth;
            ins.op = t.text == "+" ? OpCode::Add : t.text == "-" ? OpCode::Subtract : t.text == "*" ? OpCode::Multiply : OpCode::Divide;
        }
        result.instructions.push_back(ins);
    }
    if (depth != 1) { result.errors.push_back("التعبير لا ينتج قيمة واحدة"); return result; }
    result.instructions.push_back({OpCode::Return, 0.0, {}, source_line});
    return result;
}

VmResult execute(const BytecodeProgram &program, const std::unordered_map<std::string, double> &variables, VmHost *host) {
    VmResult result; if (!program.ok()) { result.error = "Bytecode غير صالح"; return result; }
    std::vector<double> stack; stack.reserve(program.instructions.size());
    for (const Instruction &ins : program.instructions) {
        switch (ins.op) {
            case OpCode::PushNumber: stack.push_back(ins.number); break;
            case OpCode::LoadVariable: { auto local = result.variables.find(ins.name); auto global = variables.find(ins.name); if (local != result.variables.end()) stack.push_back(local->second); else if (global != variables.end()) stack.push_back(global->second); else { result.error = "متغير غير معرّف: " + ins.name; return result; } break; }
            case OpCode::Negate: if (stack.empty()) { result.error = "تجاوز المكدس"; return result; } stack.back() = -stack.back(); break;
            case OpCode::StoreVariable: if (stack.empty()) { result.error = "تجاوز المكدس"; return result; } result.variables[ins.name] = stack.back(); stack.pop_back(); break;
            case OpCode::CallGodotMethod: {
                if (!host) { result.error = "استدعاء Godot API بدون Host متصل: " + ins.name; return result; }
                if (ins.argument_count < 0 || stack.size() < (size_t)ins.argument_count) { result.error = "معاملات غير كافية لاستدعاء " + ins.name; return result; }
                std::vector<double> call_args((size_t)ins.argument_count);
                for (int i = ins.argument_count - 1; i >= 0; --i) { call_args[(size_t)i] = stack.back(); stack.pop_back(); }
                double call_ret = 0.0; std::string call_error;
                if (!host->call_method(ins.name, call_args, call_ret, call_error)) { result.error = call_error.empty() ? "فشل استدعاء Godot API: " + ins.name : call_error; return result; }
                stack.push_back(call_ret);
                break;
            }
            case OpCode::Return: if (stack.size() != 1) { result.error = "حالة مكدس غير صحيحة"; return result; } result.value = stack.back(); result.ok = true; return result;
            default: {
                if (stack.size() < 2) { result.error = "تجاوز المكدس"; return result; }
                double rhs = stack.back(); stack.pop_back(); double lhs = stack.back(); stack.pop_back();
                if (ins.op == OpCode::Add) stack.push_back(lhs + rhs);
                else if (ins.op == OpCode::Subtract) stack.push_back(lhs - rhs);
                else if (ins.op == OpCode::Multiply) stack.push_back(lhs * rhs);
                else { if (rhs == 0.0) { result.error = "قسمة على صفر"; return result; } stack.push_back(lhs / rhs); }
            }
        }
    }
    result.error = "تعليمة Return مفقودة"; return result;
}


namespace {
std::string trim_line(const std::string &v) {
    const size_t a = v.find_first_not_of(" \t\r");
    if (a == std::string::npos) return {};
    const size_t b = v.find_last_not_of(" \t\r");
    return v.substr(a, b - a + 1);
}
std::vector<std::string> split_parameters(const std::string &v) {
    std::vector<std::string> out; std::string item; int depth = 0; char quote = 0;
    for (char c : v) {
        if (quote) { item += c; if (c == quote) quote = 0; continue; }
        if (c == '\"' || c == '\'') { quote = c; item += c; continue; }
        if (c == '(' || c == '[' || c == '{') ++depth;
        if (c == ')' || c == ']' || c == '}') --depth;
        if (c == ',' && depth == 0) { out.push_back(trim_line(item)); item.clear(); }
        else item += c;
    }
    if (!trim_line(item).empty()) out.push_back(trim_line(item));
    return out;
}
}

namespace {
bool compile_godot_call_expression(const std::string &expression, int line,
        std::vector<Instruction> &out, std::string &error) {
    const std::string clean = trim_line(expression);
    const size_t open = clean.find('('), close = clean.rfind(')');
    if (open == std::string::npos || close != clean.size() - 1 || open == 0) return false;
    const std::string method = trim_line(clean.substr(0, open));
    for (unsigned char ch : method) if (!(std::isalnum(ch) || ch == '_' || ch >= 0x80)) return false;
    const auto args = split_parameters(clean.substr(open + 1, close - open - 1));
    int argc = 0;
    for (const std::string &arg : args) {
        BytecodeProgram part = compile_expression(arg, line);
        if (!part.ok()) { error = part.errors.empty() ? "تعبير معامل غير صالح" : part.errors.front(); return true; }
        part.instructions.pop_back();
        out.insert(out.end(), part.instructions.begin(), part.instructions.end());
        ++argc;
    }
    out.push_back({OpCode::CallGodotMethod, 0.0, method, line, argc});
    return true;
}
}

ScriptProgram compile_script_functions(const std::string &source) {
    ScriptProgram result;
    std::istringstream input(source);
    std::string line;
    FunctionProgram *current = nullptr;
    int line_no = 0;
    while (std::getline(input, line)) {
        ++line_no;
        const std::string clean = trim_line(line);
        if (clean.empty() || clean[0] == '#') continue;
        const size_t indent = line.find_first_not_of(" \t");
        const bool indented = indent != std::string::npos && indent > 0;
        if (clean.rfind("func ", 0) == 0) {
            const size_t open = clean.find('('), close = clean.find(')', open == std::string::npos ? 0 : open);
            if (open == std::string::npos || close == std::string::npos || clean.back() != ':') {
                result.errors.push_back("AR301 سطر " + std::to_string(line_no) + ": تعريف دالة غير صالح"); current = nullptr; continue;
            }
            FunctionProgram fn; fn.name = trim_line(clean.substr(5, open - 5)); fn.line = line_no;
            for (std::string p : split_parameters(clean.substr(open + 1, close - open - 1))) {
                const size_t colon = p.find(':'); const size_t eq = p.find('=');
                if (colon != std::string::npos) p = trim_line(p.substr(0, colon));
                else if (eq != std::string::npos) p = trim_line(p.substr(0, eq));
                fn.parameters.push_back(p);
            }
            if (fn.name.empty() || result.functions.count(fn.name)) { result.errors.push_back("AR302 سطر " + std::to_string(line_no) + ": اسم دالة فارغ أو مكرر"); current = nullptr; continue; }
            auto inserted = result.functions.emplace(fn.name, std::move(fn)); current = &inserted.first->second;
            continue;
        }
        if (!indented) { current = nullptr; continue; }
        if (!current) { result.errors.push_back("AR303 سطر " + std::to_string(line_no) + ": تعليمة خارج دالة غير مدعومة في VM الحالي"); continue; }
        std::string statement = clean;
        if (statement.rfind("return", 0) == 0 && (statement.size() == 6 || std::isspace((unsigned char)statement[6]))) {
            const std::string expr = trim_line(statement.substr(6));
            if (expr.empty()) { current->body.instructions.push_back({OpCode::PushNumber, 0.0, {}, line_no}); }
            else {
                std::string call_error;
                const bool is_call = compile_godot_call_expression(expr, line_no, current->body.instructions, call_error);
                if (is_call && !call_error.empty()) { current->body.errors.push_back("AR304 سطر " + std::to_string(line_no) + ": " + call_error); continue; }
                if (!is_call) {
                    BytecodeProgram part = compile_expression(expr, line_no);
                    if (!part.ok()) { current->body.errors.push_back("AR304 سطر " + std::to_string(line_no) + ": " + (part.errors.empty() ? "تعبير غير صالح" : part.errors.front())); continue; }
                    part.instructions.pop_back();
                    current->body.instructions.insert(current->body.instructions.end(), part.instructions.begin(), part.instructions.end());
                }
            }
            current->body.instructions.push_back({OpCode::Return, 0.0, {}, line_no});
            continue;
        }
        if (statement == "pass") continue;
        if (statement.rfind("var ", 0) == 0 || statement.rfind("const ", 0) == 0) {
            statement = trim_line(statement.substr(statement[0] == 'v' ? 4 : 6));
        }
        const size_t eq = statement.find('=');
        if (eq != std::string::npos && (eq + 1 == statement.size() || statement[eq + 1] != '=')) {
            std::string name = trim_line(statement.substr(0, eq));
            const size_t type_colon = name.find(':');
            if (type_colon != std::string::npos) name = trim_line(name.substr(0, type_colon));
            const std::string expr = trim_line(statement.substr(eq + 1));
            if (name.empty() || expr.empty()) { current->body.errors.push_back("AR305 سطر " + std::to_string(line_no) + ": إسناد غير مكتمل"); continue; }
            std::string call_error;
            const bool is_call = compile_godot_call_expression(expr, line_no, current->body.instructions, call_error);
            if (is_call && !call_error.empty()) { current->body.errors.push_back("AR306 سطر " + std::to_string(line_no) + ": " + call_error); continue; }
            if (!is_call) {
                BytecodeProgram part = compile_expression(expr, line_no);
                if (!part.ok()) { current->body.errors.push_back("AR306 سطر " + std::to_string(line_no) + ": " + (part.errors.empty() ? "تعبير غير صالح" : part.errors.front())); continue; }
                part.instructions.pop_back();
                current->body.instructions.insert(current->body.instructions.end(), part.instructions.begin(), part.instructions.end());
            }
            current->body.instructions.push_back({OpCode::StoreVariable, 0.0, name, line_no});
            continue;
        }
        // Godot Object method statement / expression.
        {
            std::string call_error;
            const bool is_call = compile_godot_call_expression(statement, line_no, current->body.instructions, call_error);
            if (is_call) {
                if (!call_error.empty()) current->body.errors.push_back("AR308 سطر " + std::to_string(line_no) + ": " + call_error);
                else current->body.instructions.push_back({OpCode::StoreVariable, 0.0, "__discard", line_no});
                continue;
            }
        }
        BytecodeProgram part = compile_expression(statement, line_no);
        if (!part.ok()) { current->body.errors.push_back("AR307 سطر " + std::to_string(line_no) + ": تعليمة غير مدعومة: " + statement); continue; }
        part.instructions.pop_back();
        current->body.instructions.insert(current->body.instructions.end(), part.instructions.begin(), part.instructions.end());
        current->body.instructions.push_back({OpCode::StoreVariable, 0.0, "__discard", line_no});
    }
    for (auto &entry : result.functions) {
        auto &body = entry.second.body.instructions;
        if (body.empty() || body.back().op != OpCode::Return) body.push_back({OpCode::PushNumber, 0.0, {}, entry.second.line}), body.push_back({OpCode::Return, 0.0, {}, entry.second.line});
    }
    return result;
}

VmResult execute_function(const ScriptProgram &program, const std::string &function_name,
        const std::vector<double> &arguments, const std::unordered_map<std::string, double> &globals, VmHost *host) {
    VmResult result;
    if (!program.ok()) { result.error = program.errors.front(); return result; }
    const auto found = program.functions.find(function_name);
    if (found == program.functions.end()) { result.error = "دالة غير معرّفة: " + function_name; return result; }
    const FunctionProgram &fn = found->second;
    if (!fn.body.ok()) { result.error = fn.body.errors.empty() ? "دالة غير قابلة للتنفيذ" : fn.body.errors.front(); return result; }
    if (arguments.size() != fn.parameters.size()) { result.error = "عدد معاملات غير صحيح للدالة: " + function_name; return result; }
    std::unordered_map<std::string, double> scope = globals;
    for (size_t i = 0; i < arguments.size(); ++i) scope[fn.parameters[i]] = arguments[i];
    result = execute(fn.body, scope, host);
    // Return local state separately; parameters and assigned locals are available for inspection.
    return result;
}
} // namespace ar
