#include "ar_transpiler.h"
#include "ar_keywords.gen.h"
#include "ar_normalize.h"

#include <unordered_map>

namespace ar {
namespace {
const std::unordered_map<std::u32string, std::string> &table() {
    static const std::unordered_map<std::u32string, std::string> value = [] {
        std::unordered_map<std::u32string, std::string> result;
        for (int i = 0; i < AR_KEYWORD_COUNT; ++i) {
            if (AR_KEYWORDS[i].canonical[0]) {
                result.emplace(normalize_word(utf8_to_u32(AR_KEYWORDS[i].word)), AR_KEYWORDS[i].canonical);
            }
        }
        return result;
    }();
    return value;
}

bool identifier_byte(unsigned char c) {
    return c >= 0x80 || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_';
}
bool is_space(char c) { return c == ' ' || c == '\t' || c == '\r'; }

void append_mapping(std::string &out, const std::string &token, bool line_prefix, char previous_significant) {
    const auto found = table().find(normalize_word(utf8_to_u32(token)));
    if (previous_significant == '@' && found != table().end() && !found->second.empty() && found->second[0] == '@') {
        out += found->second.substr(1);
        return;
    }
    if (token == "أو" && line_prefix) { out += "elif"; return; }
    if (token == "اطبع") { out += "print"; return; }
    if (found == table().end() || found->second.empty()) { out += token; return; }
    const std::string &mapped = found->second;
    if (mapped == "def") out += "func";
    else if (mapped == "None") out += "null";
    else if (mapped == "True") out += "true";
    else if (mapped == "False") out += "false";
    else out += mapped;
}
} // namespace

TranslationResult translate_to_gdscript(const std::string &source) {
    TranslationResult result;
    result.source.reserve(source.size() + 64);
    size_t i = 0;
    int line = 1, column = 1;
    bool line_prefix = true;
    char quote = 0;
    bool triple = false;
    char previous_significant = 0;

    while (i < source.size()) {
        const char c = source[i];
        if (quote != 0) {
            if (c == '\\' && i + 1 < source.size()) {
                result.source.push_back(c); result.source.push_back(source[i + 1]); i += 2; column += 2; continue;
            }
            if (c == quote && (!triple || (i + 2 < source.size() && source[i + 1] == quote && source[i + 2] == quote))) {
                result.source.push_back(c); ++i; ++column;
                if (triple) { result.source.append(2, quote); i += 2; column += 2; }
                quote = 0; triple = false; previous_significant = '"'; continue;
            }
            result.source.push_back(c); ++i;
            if (c == '\n') { ++line; column = 1; line_prefix = true; previous_significant = 0; }
            else ++column;
            continue;
        }
        if (c == '#') {
            while (i < source.size() && source[i] != '\n') { result.source.push_back(source[i++]); ++column; }
            continue;
        }
        if (c == '\'' || c == '"') {
            quote = c; triple = i + 2 < source.size() && source[i + 1] == c && source[i + 2] == c;
            const int count = triple ? 3 : 1;
            result.source.append(static_cast<size_t>(count), c); i += static_cast<size_t>(count); column += count;
            line_prefix = false; previous_significant = c; continue;
        }
        if (c == '\n') {
            result.source.push_back(c); ++i; ++line; column = 1; line_prefix = true; previous_significant = 0; continue;
        }
        if (is_space(c)) { result.source.push_back(c); ++i; ++column; continue; }
        if (!identifier_byte(static_cast<unsigned char>(c))) {
            result.source.push_back(c); ++i; ++column; line_prefix = false; previous_significant = c; continue;
        }
        const size_t start = i;
        while (i < source.size() && identifier_byte(static_cast<unsigned char>(source[i]))) { ++i; ++column; }
        append_mapping(result.source, source.substr(start, i - start), line_prefix, previous_significant);
        line_prefix = false; previous_significant = 'w';
    }
    if (quote != 0) result.diagnostics.push_back({line, column, "AR101", "نص غير مكتمل أثناء التحويل"});
    return result;
}
} // namespace ar
