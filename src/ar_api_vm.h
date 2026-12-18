#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace ar {
using ApiValue = std::variant<std::monostate, bool, int64_t, double, std::string>;
enum class ApiOp { PushNil, PushBool, PushNumber, PushString, LoadName, StoreName, CallOwner, GetOwnerProperty, SetOwnerProperty, Add, Subtract, Multiply, Divide, Negate, Return };
struct ApiInstruction { ApiOp op = ApiOp::Return; ApiValue value; std::string name; int line = 1; int argc = 0; };
struct ApiFunction { std::string name; std::vector<std::string> parameters; std::vector<ApiInstruction> code; std::string error; int line = 1; };
struct ApiProgram { std::unordered_map<std::string, ApiFunction> functions; std::vector<std::string> errors; bool ok() const { return errors.empty(); } };
struct ApiResult { bool ok = false; ApiValue value; std::string error; std::unordered_map<std::string, ApiValue> variables; };
class ApiHost {
public:
 virtual ~ApiHost() = default;
 virtual bool call_method(const std::string &, const std::vector<ApiValue> &, ApiValue &, std::string &) = 0;
 virtual bool get_property(const std::string &, ApiValue &, std::string &) = 0;
 virtual bool set_property(const std::string &, const ApiValue &, std::string &) = 0;
 virtual bool has_property(const std::string &) = 0;
 virtual void print_value(const ApiValue &) = 0;
};
ApiProgram compile_api_script(const std::string &translated_source);
ApiResult execute_api_function(const ApiProgram &, const std::string &, const std::vector<ApiValue> &, const std::unordered_map<std::string, ApiValue> &, ApiHost *);
}
