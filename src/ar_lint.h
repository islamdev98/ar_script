#pragma once
// فاحص صياغة خفيف (lexical/structural) — نقي بدون godot.
// مش بديل للـ parser الحقيقي (المرحلة 6)، بس بيمسك الأخطاء الواضحة
// علشان تظهر في المحرر: أقواس/نصوص مش مقفولة، ':' ناقصة، مسافات بادئة غلط.

#include <string>
#include <vector>

namespace ar {

struct Diagnostic {
	int line = 0; // 1-based
	int column = 0; // 1-based
	std::string code; // AR001...
	std::string message; // UTF-8
};

struct FunctionInfo {
	std::string name; // UTF-8
	int line = 0; // 1-based
};

struct LintResult {
	std::vector<Diagnostic> errors;
	std::vector<FunctionInfo> functions;
	bool ok() const { return errors.empty(); }
};

LintResult lint(const std::u32string &source);

// الكلمة (بعد التطبيع) كلمة تحكّم في التدفق؟ (if/else/while/for/return/...)
bool is_control_flow_normalized(const std::u32string &normalized);

} // namespace ar
