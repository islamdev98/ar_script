// اختبارات للنواة النقية (بدون godot): التطبيع + الـ lint + كلمات التحكم.
//   ar_core_test norm   : يقرأ أسطر UTF-8 من stdin ويطبع المطبَّع (للمقارنة مع normalize.py)
//   ar_core_test        : يشغّل اختبارات الـ lint
#include "../src/ar_lint.h"
#include "../src/ar_transpiler.h"
#include "../src/ar_ast.h"
#include "../src/ar_normalize.h"
#include "../src/ar_bytecode.h"
#include "../src/ar_api_vm.h"

#include <iostream>
#include <string>

using namespace ar;

struct TestGodotHost final : VmHost {
    std::vector<std::string> calls;
    bool call_method(const std::string &method, const std::vector<double> &args, double &ret, std::string &error) override {
        calls.push_back(method);
        if (method == "set_health") { if (args.size() != 1) { error = "expected one arg"; return false; } ret = args[0]; return true; }
        if (method == "get_score") { if (!args.empty()) { error = "expected no args"; return false; } ret = 77.0; return true; }
        error = "unknown method: " + method; return false;
    }
};


struct TestApiHost final : ApiHost {
    std::vector<std::string> calls;
    std::unordered_map<std::string, ApiValue> properties{{"title", std::string("old")}, {"visible", true}};
    std::vector<ApiValue> printed;
    bool call_method(const std::string &name, const std::vector<ApiValue> &args, ApiValue &ret, std::string &error) override {
        calls.push_back(name);
        if (name == "set_title" && args.size() == 1 && std::holds_alternative<std::string>(args[0])) { properties["title"] = args[0]; ret = std::monostate{}; return true; }
        if (name == "is_visible" && args.empty()) { ret = true; return true; }
        if (name == "get_count" && args.empty()) { ret = int64_t(7); return true; }
        if (name == "emit_signal" && !args.empty() && std::holds_alternative<std::string>(args[0])) { ret = std::monostate{}; return true; }
        error = "unknown method or invalid argument: " + name; return false;
    }
    bool get_property(const std::string &name, ApiValue &value, std::string &error) override { auto it=properties.find(name);if(it==properties.end()){error="missing property: "+name;return false;}value=it->second;return true; }
    bool set_property(const std::string &name, const ApiValue &value, std::string &error) override { if(!has_property(name)){error="missing property: "+name;return false;}properties[name]=value;return true; }
    bool has_property(const std::string &name) override { return properties.count(name)!=0; }
    void print_value(const ApiValue &value) override { printed.push_back(value); }
};

static int failures = 0;
#define CHECK(cond)                                                              \
	do {                                                                         \
		if (!(cond)) {                                                           \
			std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; \
			failures++;                                                          \
		}                                                                        \
	} while (0)

static LintResult L(const std::string &utf8) { return lint(utf8_to_u32(utf8)); }
static bool has_code(const LintResult &r, const char *code, int line = 0) {
	for (auto &e : r.errors) {
		if (e.code == code && (line == 0 || e.line == line)) return true;
	}
	return false;
}
static bool cf(const std::string &w) { return is_control_flow_normalized(normalize_word(utf8_to_u32(w))); }

int main(int argc, char **argv) {
	if (argc > 1 && std::string(argv[1]) == "norm") {
		std::string line;
		while (std::getline(std::cin, line)) {
			std::cout << u32_to_utf8(normalize_word(utf8_to_u32(line))) << "\n";
		}
		return 0;
	}

	// ---- كلمات التحكم (البند 1) ----
	CHECK(cf("اذا"));
	CHECK(cf("إذا"));
	CHECK(cf("إِذَا")); // بتشكيل
	CHECK(cf("اِذا"));
	CHECK(cf("أَرْجِع"));
	CHECK(cf("ارجع"));
	CHECK(!cf("أخيراً"));
	CHECK(!cf("أخيراَ")); // صيغة Python-only ليست من GDScript
	CHECK(cf("وإِلا"));
	CHECK(cf("بينـــما")); // تطويل
	CHECK(cf("لكل"));
	CHECK(!cf("حاول"));
	CHECK(!cf("امسك"));
	CHECK(cf("كسر"));
	CHECK(cf("استمرار"));
	CHECK(cf("طابق"));
	CHECK(cf("حالة"));
	CHECK(cf("حالـة"));
	CHECK(!cf("دالة"));
	CHECK(!cf("تجاوز"));
	CHECK(!cf("اطبع"));
	CHECK(!cf(""));

	// ---- lint: كود سليم ----
	{
		auto r = L("# تعليق\nدالة عند_البدء():\n    اطبع(\"أهلاً من آر\")\n\nدالة عند_التحديث(دلتا):\n    تجاوز\n");
		CHECK(r.ok());
		CHECK(r.functions.size() == 2);
		if (r.functions.size() == 2) {
			CHECK(r.functions[0].name == "عند_البدء" && r.functions[0].line == 2);
			CHECK(r.functions[1].name == "عند_التحديث" && r.functions[1].line == 5);
		}
	}
	CHECK(L("").ok());
	CHECK(L("\n\n# بس تعليق\n").ok());
	CHECK(L("اذا س: اطبع(1)\nاطبع(2)\n").ok()); // سطر واحد
	CHECK(L("اذا س:\n    ا = 1\nوإلا:\n    ا = 2\n").ok());
	CHECK(L("اذا س:\n    ا = 1\nأو ص:\n    ا = 2\n").ok()); // elif
	CHECK(L("ق = [\n    1,\n    2,\n]\n").ok());
	CHECK(L("ن = \"\"\"سطر\nسطرين\"\"\"\n").ok());
	CHECK(L("ن = 'a\\\nb'\n").ok()); // نص مكمّل بشرطة مائلة عكسية
	CHECK(L("س = 1 + \\\n    2\n").ok());
	CHECK(L("دالة ف():\r\n    ارجع 1\r\n").ok()); // CRLF
	CHECK(L("دالة ف():\n    تجاوز\n").ok());
	CHECK(L("اذا س:  # تعليق\n    تجاوز\n").ok());
	CHECK(L("ز = {\"a\": 1}\n").ok()); // ':' جوه أقواس مش header
	CHECK(L("ن = \"قوس ( مش مقفول جوه نص\"\n").ok());
	CHECK(L("# ( تعليق فيه قوس\nس = 1\n").ok());
	{
		auto r = L("دالة تحميل():\n    تجاوز\n");
		CHECK(r.functions.size() == 1 && r.functions[0].name == "تحميل");
	}

	// ---- lint: أخطاء ----
	CHECK(has_code(L("اطبع(\"ناقص\n"), "AR001", 1));
	CHECK(has_code(L("ن = \"\"\"مفتوح\nلسه\n"), "AR001", 1));
	CHECK(has_code(L("اطبع(1\n"), "AR008", 1));
	CHECK(has_code(L("اطبع(1))\n"), "AR007", 1));
	CHECK(has_code(L("ق = [1, 2)\n"), "AR007", 1));
	CHECK(has_code(L("اذا س\n    تجاوز\n"), "AR002", 1));
	CHECK(has_code(L("دالة ف()\n    تجاوز\n"), "AR002", 1));
	CHECK(has_code(L("دالة ف():\nتجاوز\n"), "AR006", 1));
	CHECK(has_code(L("دالة ف():\n"), "AR006", 1)); // كتلة ناقصة في آخر الملف
	CHECK(has_code(L("س = 1\n    ص = 2\n"), "AR004", 2));
	CHECK(has_code(L("اذا س:\n        ا = 1\n    ب = 2\n"), "AR005", 3));
	CHECK(has_code(L("اذا س:\n \t ا = 1\n"), "AR003", 2));
	CHECK(has_code(L("اذا س:\n    ا = 1\nاذا ص:\n\tب = 2\n"), "AR003", 4));
	{
		auto r = L("اذا س\n    اطبع(\"x\n");
		CHECK(has_code(r, "AR002", 1));
		CHECK(has_code(r, "AR001", 2));
	}

	// ---- Native translator: strings/comments remain untouched ----
	{
		auto tr = translate_to_gdscript(R"AR(دالة ابدأ():
    اذا صحيح: # اذا لا تتحول
        اطبع("دالة اذا")
    أو خطأ:
        ارجع لاشيء
)AR");
		CHECK(tr.ok());
		CHECK(tr.source.find("func ابدأ():") != std::string::npos);
		CHECK(tr.source.find("if true: # اذا لا تتحول") != std::string::npos);
		CHECK(tr.source.find("\"دالة اذا\"") != std::string::npos);
		CHECK(tr.source.find("elif false:") != std::string::npos);
		CHECK(tr.source.find("return null") != std::string::npos);
	}
	{
		auto tr = translate_to_gdscript(R"AR(س = "نص مفتوح)AR");
		CHECK(!tr.ok() && tr.diagnostics[0].code == "AR101");
	}

	// ---- Arabic Godot API aliases are translated, but declared user symbols stay Arabic ----
	{
		auto tr = translate_to_gdscript(R"AR(يمتد عقدة_ثنائية_الأبعاد
متغير السرعة: عدد_عشري = 200.0
متغير الموضع = 12
دالة _عند_الجاهزية():
    اطبع("جاهز")
    إدخال.هل_ضغط_على("يمين")
    الموضع = الموضع + السرعة
)AR");
		CHECK(tr.ok());
		CHECK(tr.source.find("extends Node2D") != std::string::npos);
		CHECK(tr.source.find("var السرعة: float = 200.0") != std::string::npos);
		CHECK(tr.source.find("var الموضع = 12") != std::string::npos);
		CHECK(tr.source.find("func _ready():") != std::string::npos);
		CHECK(tr.source.find("print(\"جاهز\")") != std::string::npos);
		CHECK(tr.source.find("Input.is_action_pressed(\"يمين\")") != std::string::npos);
		CHECK(tr.source.find("الموضع = الموضع + السرعة") != std::string::npos);
		auto api_property = translate_to_gdscript("دالة تحريك():\n    الموضع.س = الموضع.س + 1\n");
		CHECK(api_property.source.find("position.x = position.x + 1") != std::string::npos);
	}

	// ---- GDScript grammar surface: native syntax passes through, Arabic aliases translate ----
	{
		auto tr = translate_to_gdscript(R"AR(@أداة
@تصدير_مدى(0, 100, 1)
@جاهز_عند_البدء
متغير السرعة: float = 4.0
ثابت الحالات = {"واقف": 0, "يجري": 1}
تعداد الحالة {واقف, يجري, يقفز}

اسم_الصنف لاعب
يمتد CharacterBody2D

إشارة الصحة_تغيرت(القيمة_القديمة: int, القيمة_الجديدة: int)

دالة _physics_process(دلتا: float) -> void:
    اذا is_on_floor():
        velocity.x = move_toward(velocity.x, 0.0, السرعة * دلتا)
    وإلا_إذا velocity.x > 0.0:
        velocity.x -= السرعة * دلتا
    وإلا:
        velocity.x += السرعة * دلتا
    move_and_slide()

ساكن دالة احسب(قيمة: int) -> int:
    ارجع قيمة * 2

@استدعاء_شبكي("authority", "call_local")
دالة انتظر_الحدث() -> void:
    انتظر get_tree().create_timer(1.0).timeout

دالة طابق_الحالة(قيمة: int) -> String:
    طابق قيمة:
        0:
            ارجع "واقف"
        _ عندما قيمة > 0:
            ارجع "متحرك"
        _:
            ارجع "مجهول"

دالة اصنع_قائمة() -> Array[Node]:
    متغير العناصر: Array[Node] = []
    العناصر.append(self)
    ارجع العناصر

دالة اصنع_دالة() -> Callable:
    متغير مضاعف = func(قيمة: int) -> int: ارجع قيمة * 2
    ارجع مضاعف

class داخلي:
    متغير قيمة: int = 1
    دالة اقرأ() -> int:
        ارجع قيمة
)AR");
		CHECK(tr.ok());
		CHECK(tr.source.find("@export_range(0, 100, 1)") != std::string::npos);
		CHECK(tr.source.find("@onready") != std::string::npos);
		CHECK(tr.source.find("@tool") != std::string::npos);
		CHECK(tr.source.find("@rpc(\"authority\", \"call_local\")") != std::string::npos);
		CHECK(tr.source.find("enum الحالة") != std::string::npos);
		CHECK(tr.source.find("class_name لاعب") != std::string::npos);
		CHECK(tr.source.find("extends CharacterBody2D") != std::string::npos);
		CHECK(tr.source.find("signal الصحة_تغيرت") != std::string::npos);
		CHECK(tr.source.find("static func احسب") != std::string::npos);
		CHECK(tr.source.find("await get_tree()") != std::string::npos);
		CHECK(tr.source.find("match قيمة") != std::string::npos);
		CHECK(tr.source.find("_ when قيمة > 0") != std::string::npos);
		CHECK(tr.source.find("Array[Node]") != std::string::npos);
		CHECK(tr.source.find("func(قيمة: int) -> int") != std::string::npos);
		CHECK(tr.source.find("class داخلي:") != std::string::npos);
	}
	{
		// Python-only words are intentionally not rewritten into invalid GDScript.
		auto tr = translate_to_gdscript("حاول:\n    امسك استثناء:\n        تجاوز\n");
		CHECK(tr.source.find("حاول:") != std::string::npos);
		CHECK(tr.source.find("امسك استثناء:") != std::string::npos);
	}

	// ---- AST declaration parser ----
	{
		auto tr = translate_to_gdscript(R"AR(اسم_الصنف لاعب
يمتد CharacterBody2D
إشارة مات(السبب: String)
متغير الصحة: int = 100
ثابت السرعة = 240
دالة عند_البدء():
    تجاوز
دالة اضرب(هدف: Node, قوة: float = 1.0) -> bool:
    ارجع صحيح
)AR");
		auto parsed = parse_declarations(tr.source);
		CHECK(tr.ok()); CHECK(parsed.ok());
		CHECK(parsed.ast.class_name == "لاعب"); CHECK(parsed.ast.base_type == "CharacterBody2D");
		CHECK(parsed.ast.functions.size() == 2); CHECK(parsed.ast.properties.size() == 2); CHECK(parsed.ast.signals.size() == 1);
		if (parsed.ast.functions.size() == 2) { CHECK(parsed.ast.functions[1].parameters.size() == 2); CHECK(parsed.ast.functions[1].return_type == "bool"); }
		if (parsed.ast.properties.size() == 2) { CHECK(parsed.ast.properties[0].type_name == "int"); CHECK(parsed.ast.properties[1].is_constant); }
	}

	// ---- Function compiler + VM execution ----
	{
		auto tr = translate_to_gdscript(R"AR(دالة احسب(الصحة, المكافأة):
    متغير الناتج = الصحة + المكافأة * 2
    ارجع الناتج - 1

دالة ثابتة():
    ارجع 42
)AR");
		auto script = compile_script_functions(tr.source);
		CHECK(tr.ok()); CHECK(script.ok()); CHECK(script.functions.count("احسب") == 1);
		auto call = execute_function(script, "احسب", {10.0, 5.0});
		CHECK(call.ok); CHECK(call.value == 19.0);
		auto constant = execute_function(script, "ثابتة");
		CHECK(constant.ok); CHECK(constant.value == 42.0);
		CHECK(!execute_function(script, "غير_موجودة").ok);
		auto bad = compile_script_functions("func bad():\n    this_is_not_supported()\n");
		CHECK(bad.ok()); CHECK(!execute_function(bad, "bad").ok);
	}

	// ---- Godot Object API bridge (host-independent contract) ----
	{
		auto translated = translate_to_gdscript(R"AR(دالة اضبط_الصحة(قيمة):
    set_health(قيمة)
    ارجع get_score()
)AR");
		auto program = compile_script_functions(translated.source);
		TestGodotHost host;
		auto result = execute_function(program, "اضبط_الصحة", {125.0}, {}, &host);
		CHECK(translated.ok()); CHECK(program.ok()); CHECK(result.ok); CHECK(result.value == 77.0);
		CHECK(host.calls.size() == 2 && host.calls[0] == "set_health" && host.calls[1] == "get_score");
		auto no_host = execute_function(program, "اضبط_الصحة", {125.0});
		CHECK(!no_host.ok && no_host.error.find("Host") != std::string::npos);
	}

	// ---- Variant-aware Godot API VM: strings, bools, properties, print, signals ----
	{
		auto translated = translate_to_gdscript(R"AR(دالة حدّث_الواجهة(عنوان):
    self.title = عنوان
    set_title(عنوان)
    visible = false
    اطبع("تم التحديث")
    emit_signal("updated", عنوان)
    ارجع is_visible()
)AR");
		auto program = compile_api_script(translated.source);
		TestApiHost host;
		auto result = execute_api_function(program, "حدّث_الواجهة", {std::string("الرئيسية")}, {}, &host);
		CHECK(translated.ok()); CHECK(program.ok()); CHECK(result.ok); CHECK(std::holds_alternative<bool>(result.value));
		CHECK(std::get<std::string>(host.properties["title"]) == "الرئيسية");
		CHECK(std::get<bool>(host.properties["visible"]) == false);
		CHECK(host.printed.size() == 1 && std::get<std::string>(host.printed[0]) == "تم التحديث");
		CHECK(host.calls.size() == 3 && host.calls[0] == "set_title" && host.calls[1] == "emit_signal" && host.calls[2] == "is_visible");
		auto missing = execute_api_function(program, "حدّث_الواجهة", {std::string("x")}, {}, nullptr);
		CHECK(!missing.ok);
		auto int_source = translate_to_gdscript("دالة عدد():\n    ارجع get_count()\n");
		auto int_program = compile_api_script(int_source.source);
		auto int_result = execute_api_function(int_program, "عدد", {}, {}, &host);
		CHECK(int_result.ok && std::holds_alternative<int64_t>(int_result.value) && std::get<int64_t>(int_result.value) == 7);
	}

	// ---- Bytecode compiler + VM ----
	{
		auto program = compile_expression("(health + 5) * 2 - -3", 17);
		CHECK(program.ok());
		auto vm = execute(program, {{"health", 10.0}});
		CHECK(vm.ok); CHECK(vm.value == 33.0);
		auto missing = execute(compile_expression("unknown + 1"));
		CHECK(!missing.ok && missing.error.find("غير معرّف") != std::string::npos);
		auto divzero = execute(compile_expression("10 / (3 - 3)"));
		CHECK(!divzero.ok && divzero.error.find("صفر") != std::string::npos);
		CHECK(!compile_expression("(1 + 2").ok());
		CHECK(!compile_expression("1 +").ok());
	}

	if (failures) {
		std::cerr << failures << " اختبار فشل\n";
		return 1;
	}
	std::cout << "كل اختبارات النواة نجحت\n";
	return 0;
}
