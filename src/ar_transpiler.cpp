#include "ar_transpiler.h"
#include "ar_keywords.gen.h"
#include "ar_api_aliases.gen.h"
#include "ar_normalize.h"

#include <unordered_map>
#include <unordered_set>
#include <regex>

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

const std::unordered_map<std::u32string, std::string> &api_table() {
    static const std::unordered_map<std::u32string, std::string> value = [] {
        std::unordered_map<std::u32string, std::string> result;
        for (int i = 0; i < AR_API_ALIAS_COUNT; ++i) {
            result.emplace(normalize_word(utf8_to_u32(AR_API_ALIASES[i].alias)), AR_API_ALIASES[i].canonical);
        }
        return result;
    }();
    return value;
}

// Replace comments and string contents with spaces before collecting declarations,
// preserving newlines so a word in documentation cannot accidentally shadow an API alias.
std::string mask_non_code(const std::string &source) {
    std::string masked = source;
    char quote = 0;
    bool triple = false;
    bool comment = false;
    for (size_t i = 0; i < source.size(); ++i) {
        const char c = source[i];
        if (comment) {
            if (c == '\n') comment = false;
            else masked[i] = ' ';
            continue;
        }
        if (quote) {
            masked[i] = (c == '\n') ? '\n' : ' ';
            if (c == '\\' && i + 1 < source.size()) {
                masked[i + 1] = source[i + 1] == '\n' ? '\n' : ' ';
                ++i;
                continue;
            }
            if (c == quote && (!triple || (i + 2 < source.size() && source[i + 1] == quote && source[i + 2] == quote))) {
                if (triple) {
                    masked[i + 1] = ' '; masked[i + 2] = ' '; i += 2;
                }
                quote = 0; triple = false;
            }
            continue;
        }
        if (c == '#') { comment = true; masked[i] = ' '; continue; }
        if (c == '\'' || c == '"') {
            quote = c;
            triple = i + 2 < source.size() && source[i + 1] == c && source[i + 2] == c;
            masked[i] = ' ';
            if (triple) { masked[i + 1] = ' '; masked[i + 2] = ' '; i += 2; }
        }
    }
    return masked;
}

// Names declared by the author are never rewritten as API aliases. This is a
// lexical safeguard, not a full scope resolver; it covers declarations and parameters.
std::unordered_set<std::u32string> collect_user_symbols(const std::string &source) {
    std::unordered_set<std::u32string> symbols;
    const std::string code = mask_non_code(source);
    const std::string id = "([A-Za-z_\\x80-\\xFF][A-Za-z0-9_\\x80-\\xFF]*)";
    const std::regex declarations("(?:^|\\n)\\s*(?:متغير|متغيّر|ثابت|إشارة|اشارة|اسم_الصنف|صنف|لكل|for)\\s+" + id);
    for (std::sregex_iterator it(code.begin(), code.end(), declarations), end; it != end; ++it)
        symbols.insert(normalize_word(utf8_to_u32((*it)[1].str())));

    const std::regex functions("(?:دالة|داله|func)\\s+" + id + "\\s*\\(([^)]*)\\)");
    const std::regex first_id("^\\s*" + id);
    for (std::sregex_iterator it(code.begin(), code.end(), functions), end; it != end; ++it) {
        std::string args = (*it)[2].str();
        size_t start = 0;
        while (start < args.size()) {
            size_t comma = args.find(',', start);
            std::string part = args.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
            std::smatch match;
            if (std::regex_search(part, match, first_id)) symbols.insert(normalize_word(utf8_to_u32(match[1].str())));
            if (comma == std::string::npos) break;
            start = comma + 1;
        }
    }
    return symbols;
}

void append_mapping(std::string &out, const std::string &token, bool line_prefix, char previous_significant,
                    const std::unordered_set<std::u32string> &user_symbols) {
    const auto found = table().find(normalize_word(utf8_to_u32(token)));
    if (previous_significant == '@' && found != table().end() && !found->second.empty() && found->second[0] == '@') {
        out += found->second.substr(1);
        return;
    }
    if (token == "أو" && line_prefix) { out += "elif"; return; }
    const std::u32string normalized = normalize_word(utf8_to_u32(token));
    if (user_symbols.find(normalized) != user_symbols.end()) { out += token; return; }
    if (token == "اطبع") { out += "print"; return; }
    if (found != table().end() && !found->second.empty()) {
        const std::string &mapped = found->second;
        if (mapped == "def") out += "func";
        else if (mapped == "None") out += "null";
        else if (mapped == "True") out += "true";
        else if (mapped == "False") out += "false";
        else out += mapped;
        return;
    }
    const auto api = api_table().find(normalized);
    if (api != api_table().end()) { out += api->second; return; }
    out += token;
}
} // namespace

TranslationResult translate_to_gdscript(const std::string &source) {
    TranslationResult result;
    result.source.reserve(source.size() + 64);
    const auto user_symbols = collect_user_symbols(source);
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
        append_mapping(result.source, source.substr(start, i - start), line_prefix, previous_significant, user_symbols);
        line_prefix = false; previous_significant = 'w';
    }
    if (quote != 0) result.diagnostics.push_back({line, column, "AR101", "نص غير مكتمل أثناء التحويل"});
    return result;
}
} // namespace ar
