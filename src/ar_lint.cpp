#include "ar_lint.h"

#include "ar_keywords.gen.h"
#include "ar_normalize.h"

#include <cstring>
#include <unordered_map>
#include <unordered_set>

namespace ar {
namespace {

// جدول الكلمات المطبَّعة -> المعنى القياسي (مبني مرة واحدة من ar_keywords.gen.h).
const std::unordered_map<std::u32string, std::string> &keyword_table() {
	static const std::unordered_map<std::u32string, std::string> table = [] {
		std::unordered_map<std::u32string, std::string> t;
		for (int i = 0; i < AR_KEYWORD_COUNT; i++) {
			// نعيد التطبيع بدل ما نثق في عمود normalized، علشان لو الجدول اتولّد بنسخة قديمة.
			std::u32string key = normalize_word(utf8_to_u32(AR_KEYWORDS[i].word));
			t.emplace(key, AR_KEYWORDS[i].canonical);
		}
		return t;
	}();
	return table;
}

bool is_header_canonical(const std::string &c) {
	static const char *headers[] = { "if", "else", "while", "for", "def", "class", "try", "except", "finally", "with", "match", "case", "async" };
	for (const char *h : headers) {
		if (c == h) {
			return true;
		}
	}
	return false;
}

bool is_ident_char(char32_t c) {
	if (c < 0x80) {
		return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
	}
	// علامات ترقيم عربية مش جزء من الاسم
	return !(c == 0x060C || c == 0x061B || c == 0x061F || c == 0x00A0 || (c >= 0x066A && c <= 0x066D));
}

std::vector<std::u32string> split_lines(const std::u32string &src) {
	std::vector<std::u32string> lines;
	std::u32string cur;
	for (size_t i = 0; i < src.size(); i++) {
		char32_t c = src[i];
		if (c == U'\r') {
			if (i + 1 < src.size() && src[i + 1] == U'\n') {
				i++;
			}
			lines.push_back(cur);
			cur.clear();
		} else if (c == U'\n') {
			lines.push_back(cur);
			cur.clear();
		} else {
			cur.push_back(c);
		}
	}
	lines.push_back(cur);
	return lines;
}

// ثلاث علامات اقتباس متتالية تبدأ من الموضع j؟
bool has_triple(const std::u32string &L, size_t j, char32_t c) {
	return j + 2 < L.size() && L[j] == c && L[j + 1] == c && L[j + 2] == c;
}

struct Open {
	char32_t ch;
	int line;
	int col;
};

} // namespace

bool is_control_flow_normalized(const std::u32string &n) {
	static const std::unordered_set<std::u32string> flow = [] {
		static const char *names[] = { "if", "else", "while", "for", "return", "break", "continue", "try", "except", "finally", "match", "case" };
		std::unordered_set<std::u32string> s;
		for (const auto &kv : keyword_table()) {
			for (const char *f : names) {
				if (kv.second == f) {
					s.insert(kv.first);
				}
			}
		}
		return s;
	}();
	return flow.count(n) > 0;
}

LintResult lint(const std::u32string &source) {
	LintResult res;
	const auto lines = split_lines(source);
	auto err = [&](int line, int col, const char *code, const std::string &msg) {
		res.errors.push_back({ line, col, code, msg });
	};

	// حالة النصوص عبر الأسطر
	char32_t str_delim = 0; // ' أو " لو جوه نص
	bool str_triple = false;
	int str_line = 0, str_col = 0;

	std::vector<Open> brackets;
	std::vector<int> indents = { 0 };
	char32_t indent_char = 0; // ' ' أو '\t' — أول مسافة بادئة تحدد الوحدة
	int pending_block_line = 0; // سطر header اللي لسه منتظرين كتلته

	// المنطقي الحالي
	bool logical_active = false;
	bool cur_header = false;
	std::string cur_header_word;
	int cur_line = 0;
	bool cur_has_colon = false;
	char32_t last_sig = 0;

	for (size_t li = 0; li < lines.size(); li++) {
		const std::u32string &L = lines[li];
		const int lineno = (int)li + 1;
		size_t i = 0;

		// نكمل نص مفتوح من سطر سابق
		if (str_delim) {
			bool closed = false;
			while (i < L.size()) {
				if (L[i] == U'\\') {
					i += 2;
					continue;
				}
				if (L[i] == str_delim) {
					if (!str_triple) {
						closed = true;
						i++;
						break;
					}
					if (has_triple(L, i, str_delim)) {
						closed = true;
						i += 3;
						break;
					}
				}
				i++;
			}
			if (!closed) {
				// نص عادي (مش triple) مكمّل بـ \ في آخر السطر؟
				if (!str_triple && !(L.size() >= 1 && L.back() == U'\\')) {
					err(str_line, str_col, "AR001", "نص غير مقفول");
					str_delim = 0;
					logical_active = false;
				}
				continue;
			}
			str_delim = 0;
			last_sig = U's';
		} else if (!logical_active) {
			// بداية سطر منطقي جديد
			size_t p = 0;
			bool has_tab = false, has_space = false;
			while (p < L.size() && (L[p] == U' ' || L[p] == U'\t')) {
				(L[p] == U' ' ? has_space : has_tab) = true;
				p++;
			}
			if (p >= L.size() || L[p] == U'#') {
				continue; // فاضي أو تعليق
			}
			const int indent = (int)p;
			if (has_tab && has_space) {
				err(lineno, 1, "AR003", "المسافة البادئة تخلط بين Tab ومسافات");
			} else if (indent > 0) {
				char32_t used = has_tab ? U'\t' : U' ';
				if (!indent_char) {
					indent_char = used;
				} else if (indent_char != used) {
					err(lineno, 1, "AR003", "المسافة البادئة تستخدم Tab ومسافات في أجزاء مختلفة من الملف");
				}
			}

			if (pending_block_line) {
				if (indent > indents.back()) {
					indents.push_back(indent);
				} else {
					err(pending_block_line, 1, "AR006", "متوقّع كتلة مزاحة بعد ':'");
					while (indents.size() > 1 && indents.back() > indent) {
						indents.pop_back();
					}
				}
				pending_block_line = 0;
			} else if (indent > indents.back()) {
				err(lineno, 1, "AR004", "مسافة بادئة غير متوقعة");
				indents.push_back(indent);
			} else if (indent < indents.back()) {
				while (indents.size() > 1 && indents.back() > indent) {
					indents.pop_back();
				}
				if (indents.back() != indent) {
					err(lineno, 1, "AR005", "المسافة البادئة لا تطابق أي مستوى سابق");
					indents.push_back(indent);
				}
			}

			// أول كلمة في السطر
			size_t q = p;
			while (q < L.size() && is_ident_char(L[q])) {
				q++;
			}
			std::u32string raw = L.substr(p, q - p);
			std::u32string norm = normalize_word(raw);
			cur_header = false;
			cur_header_word.clear();
			std::string canon;
			if (auto it = keyword_table().find(norm); it != keyword_table().end()) {
				canon = it->second;
			}
			// "أو" (بهمزة) أول السطر = elif، أما "او" فـ or دايمًا
			bool is_elif = (raw == U"أو");
			size_t name_from = q;
			if (is_elif || is_header_canonical(canon)) {
				cur_header = true;
				cur_header_word = u32_to_utf8(raw);
			}
			if (canon == "async") {
				size_t r = q;
				while (r < L.size() && (L[r] == U' ' || L[r] == U'\t')) {
					r++;
				}
				size_t s = r;
				while (s < L.size() && is_ident_char(L[s])) {
					s++;
				}
				std::u32string n2 = normalize_word(L.substr(r, s - r));
				if (auto it = keyword_table().find(n2); it != keyword_table().end() && it->second == "def") {
					canon = "def";
					name_from = s;
				}
			}
			if (canon == "def") {
				size_t r = name_from;
				while (r < L.size() && (L[r] == U' ' || L[r] == U'\t')) {
					r++;
				}
				size_t s = r;
				while (s < L.size() && is_ident_char(L[s])) {
					s++;
				}
				if (s > r) {
					res.functions.push_back({ u32_to_utf8(L.substr(r, s - r)), lineno });
				}
			}
			logical_active = true;
			cur_line = lineno;
			cur_has_colon = false;
			last_sig = 0;
			i = p;
		}

		// مسح باقي السطر
		bool line_ended_with_backslash = false;
		while (i < L.size()) {
			char32_t c = L[i];
			if (c == U' ' || c == U'\t') {
				i++;
				continue;
			}
			if (c == U'#') {
				break;
			}
			if (c == U'\\' && i + 1 >= L.size()) {
				line_ended_with_backslash = true;
				i++;
				continue;
			}
			if (c == U'"' || c == U'\'') {
				str_line = lineno;
				str_col = (int)i + 1;
				bool triple = has_triple(L, i, c);
				size_t j = i + (triple ? 3 : 1);
				bool closed = false;
				while (j < L.size()) {
					if (L[j] == U'\\') {
						j += 2;
						continue;
					}
					if (L[j] == c) {
						if (!triple) {
							closed = true;
							j++;
							break;
						}
						if (has_triple(L, j, c)) {
							closed = true;
							j += 3;
							break;
						}
					}
					j++;
				}
				if (!closed) {
					const bool bs_cont = !triple && !L.empty() && L.back() == U'\\';
					if (triple || bs_cont) {
						str_delim = c;
						str_triple = triple;
						i = L.size();
						last_sig = U's';
						break;
					}
					err(lineno, (int)i + 1, "AR001", "نص غير مقفول");
					i = L.size();
					break;
				}
				last_sig = U's';
				i = j;
				continue;
			}
			if (c == U'(' || c == U'[' || c == U'{') {
				brackets.push_back({ c, lineno, (int)i + 1 });
				last_sig = c;
				i++;
				continue;
			}
			if (c == U')' || c == U']' || c == U'}') {
				const char32_t want = (c == U')') ? U'(' : (c == U']') ? U'[' : U'{';
				if (brackets.empty()) {
					err(lineno, (int)i + 1, "AR007", std::string("قوس إغلاق زائد '") + (char)c + "'");
				} else if (brackets.back().ch != want) {
					err(lineno, (int)i + 1, "AR007", std::string("قوس الإغلاق '") + (char)c + "' لا يطابق قوس الفتح '" + (char)brackets.back().ch + "'");
					brackets.pop_back();
				} else {
					brackets.pop_back();
				}
				last_sig = c;
				i++;
				continue;
			}
			if (c == U':' && brackets.empty()) {
				cur_has_colon = true;
			}
			last_sig = c;
			i++;
		}

		if (str_delim) {
			continue; // لسه جوه نص
		}
		if (line_ended_with_backslash) {
			continue; // السطر المنطقي مكمّل بشرطة مائلة عكسية
		}
		if (brackets.empty() && logical_active) {
			// نهاية السطر المنطقي
			if (cur_header && !cur_has_colon) {
				err(cur_line, 1, "AR002", "ناقص ':' بعد '" + cur_header_word + "'");
			}
			if (cur_header && last_sig == U':' && cur_has_colon) {
				pending_block_line = cur_line;
			}
			logical_active = false;
		}
	}

	if (str_delim) {
		err(str_line, str_col, "AR001", "نص غير مقفول");
	}
	for (const Open &o : brackets) {
		err(o.line, o.col, "AR008", std::string("قوس غير مقفول '") + (char)o.ch + "'");
	}
	if (pending_block_line) {
		err(pending_block_line, 1, "AR006", "متوقّع كتلة مزاحة بعد ':'");
	}
	return res;
}

} // namespace ar
