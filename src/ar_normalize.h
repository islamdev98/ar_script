#pragma once
// تطبيع الكلمات العربية — نسخة C++ مطابقة لـ tools/normalize.py (normalize_word).
// نقية (بدون godot) علشان تتختبر لوحدها في tests/.
//
// المبدأ: نفس النتيجة اللي بيطلّعها Python بعد NFC + حذف التشكيل/التطويل
// + توحيد الألف (أ إ آ ٱ → ا) و(ى → ي) و(ة → ه).

#include <string>

namespace ar {

// Mn في نطاقات العربية (نفس تصنيف unicodedata.category؛ U+06DE رمز So مش علامة).
inline bool is_arabic_mark(char32_t c) {
	return (c >= 0x0610 && c <= 0x061A) || (c >= 0x064B && c <= 0x065F) || c == 0x0670 ||
			(c >= 0x06D6 && c <= 0x06DC) || (c >= 0x06DF && c <= 0x06E4) ||
			(c >= 0x06E7 && c <= 0x06E8) || (c >= 0x06EA && c <= 0x06ED);
}

// ما يقابل NFC لمّا تجي همزة فوق (U+0654) بعد حرف علّة: و+ٔ → ؤ ، ي+ٔ → ئ ... إلخ.
// الألف + همزة/مدّة بتتحوّل لـ ا في النهاية، فمش محتاجين نركّبها.
inline char32_t compose_hamza_above(char32_t base) {
	switch (base) {
		case 0x0648: return 0x0624; // و → ؤ
		case 0x064A: return 0x0626; // ي → ئ
		case 0x06D5: return 0x06C0; // ە → ۀ
		case 0x06C1: return 0x06C2; // ہ → ۂ
		case 0x06D2: return 0x06D3; // ے → ۓ
		default: return 0;
	}
}

inline char32_t fold_letter(char32_t c) {
	switch (c) {
		case 0x0623: case 0x0625: case 0x0622: // أ إ آ
		case 0x0671: case 0x0672: case 0x0673: // ٱ ٲ ٳ
			return 0x0627; // ا
		case 0x0649: return 0x064A; // ى → ي
		case 0x0629: return 0x0647; // ة → ه
		default: return c;
	}
}

inline std::u32string normalize_word(const std::u32string &in) {
	std::u32string out;
	out.reserve(in.size());
	for (char32_t c : in) {
		if (c == 0x0640) { // تطويل
			continue;
		}
		if (c == 0x0654 && !out.empty()) { // همزة فوق: ركّبها لو الحرف قبلها بيقبل
			if (char32_t comp = compose_hamza_above(out.back())) {
				out.back() = comp;
				continue;
			}
		}
		if (is_arabic_mark(c)) {
			continue;
		}
		out.push_back(fold_letter(c));
	}
	return out;
}

// ---- مساعدات UTF-8 <-> UTF-32 (للاختبارات والـ lint) ----
inline std::u32string utf8_to_u32(const std::string &s) {
	std::u32string out;
	size_t i = 0;
	while (i < s.size()) {
		unsigned char b = (unsigned char)s[i];
		char32_t cp;
		int n;
		if (b < 0x80) { cp = b; n = 1; }
		else if ((b >> 5) == 0x6) { cp = b & 0x1F; n = 2; }
		else if ((b >> 4) == 0xE) { cp = b & 0x0F; n = 3; }
		else if ((b >> 3) == 0x1E) { cp = b & 0x07; n = 4; }
		else { out.push_back(0xFFFD); i++; continue; }
		if (i + n > s.size()) { out.push_back(0xFFFD); break; }
		for (int k = 1; k < n; k++) {
			cp = (cp << 6) | ((unsigned char)s[i + k] & 0x3F);
		}
		out.push_back(cp);
		i += n;
	}
	return out;
}

inline std::string u32_to_utf8(const std::u32string &s) {
	std::string out;
	for (char32_t c : s) {
		if (c < 0x80) out.push_back((char)c);
		else if (c < 0x800) { out.push_back((char)(0xC0 | (c >> 6))); out.push_back((char)(0x80 | (c & 0x3F))); }
		else if (c < 0x10000) { out.push_back((char)(0xE0 | (c >> 12))); out.push_back((char)(0x80 | ((c >> 6) & 0x3F))); out.push_back((char)(0x80 | (c & 0x3F))); }
		else { out.push_back((char)(0xF0 | (c >> 18))); out.push_back((char)(0x80 | ((c >> 12) & 0x3F))); out.push_back((char)(0x80 | ((c >> 6) & 0x3F))); out.push_back((char)(0x80 | (c & 0x3F))); }
	}
	return out;
}

} // namespace ar
