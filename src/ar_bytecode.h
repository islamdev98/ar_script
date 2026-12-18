#pragma once

#include <string>
#include <unordered_map>
#include <vector>

namespace ar {

enum class OpCode { PushNumber, LoadVariable, StoreVariable, CallGodotMethod, Add, Subtract, Multiply, Divide, Negate, Return };
struct Instruction { OpCode op = OpCode::Return; double number = 0.0; std::string name; int line = 1; int argument_count = 0; };

// Host bridge keeps the VM independent from Godot headers and ABI.
class VmHost {
public:
    virtual ~VmHost() = default;
    virtual bool call_method(const std::string &method, const std::vector<double> &arguments,
            double &return_value, std::string &error) = 0;
};
struct BytecodeProgram { std::vector<Instruction> instructions; std::vector<std::string> errors; bool ok() const { return errors.empty() && !instructions.empty(); } };
struct VmResult { double value = 0.0; bool ok = false; std::string error; std::unordered_map<std::string, double> variables; };
struct FunctionProgram { std::string name; std::vector<std::string> parameters; BytecodeProgram body; int line = 1; };
struct ScriptProgram { std::unordered_map<std::string, FunctionProgram> functions; std::vector<std::string> errors; bool ok() const { return errors.empty(); } };

// Numeric expression compiler: + - * /, parentheses and identifiers.
BytecodeProgram compile_expression(const std::string &expression, int source_line = 1);
VmResult execute(const BytecodeProgram &program, const std::unordered_map<std::string, double> &variables = {}, VmHost *host = nullptr);

// Compile a deliberately documented executable subset of translated GDScript syntax:
// function declarations, local/global numeric assignments, expression statements, return.
// Unsupported statements are diagnosed rather than silently ignored.
ScriptProgram compile_script_functions(const std::string &translated_source);
VmResult execute_function(const ScriptProgram &program, const std::string &function_name,
        const std::vector<double> &arguments = {},
        const std::unordered_map<std::string, double> &globals = {}, VmHost *host = nullptr);

} // namespace ar
