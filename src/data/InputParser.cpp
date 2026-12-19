#include "data/InputParser.h"

#include <algorithm>
#include <cctype>
#include <limits>

namespace twosum {
namespace {

// Replaces Arabic-Indic (U+0660..0669) and Extended Arabic-Indic (U+06F0..06F9) digits with
// ASCII digits, the Arabic comma (U+060C) and semicolon (U+061B) with ASCII ones, and the
// Unicode minus sign (U+2212) with '-'. Everything else is copied unchanged.
std::string normalise(const std::string& in) {
    std::string out;
    out.reserve(in.size());
    for (std::size_t i = 0; i < in.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(in[i]);
        const unsigned char c1 = i + 1 < in.size() ? static_cast<unsigned char>(in[i + 1]) : 0;
        const unsigned char c2 = i + 2 < in.size() ? static_cast<unsigned char>(in[i + 2]) : 0;
        if (c == 0xD9 && c1 >= 0xA0 && c1 <= 0xA9) { out += static_cast<char>('0' + (c1 - 0xA0)); ++i; }
        else if (c == 0xDB && c1 >= 0xB0 && c1 <= 0xB9) { out += static_cast<char>('0' + (c1 - 0xB0)); ++i; }
        else if (c == 0xD8 && c1 == 0x8C) { out += ','; ++i; }
        else if (c == 0xD8 && c1 == 0x9B) { out += ';'; ++i; }
        else if (c == 0xE2 && c1 == 0x88 && c2 == 0x92) { out += '-'; i += 2; }
        else out += static_cast<char>(c);
    }
    return out;
}

bool isSpace(char c) { return std::isspace(static_cast<unsigned char>(c)) != 0; }
bool isSeparator(char c) { return isSpace(c) || c == ',' || c == ';'; }

std::string trim(const std::string& s) {
    std::size_t b = 0, e = s.size();
    while (b < e && isSpace(s[b])) ++b;
    while (e > b && isSpace(s[e - 1])) --e;
    return s.substr(b, e - b);
}

std::string shorten(const std::string& s) { return s.size() > 24 ? s.substr(0, 21) + "..." : s; }

enum class IntStatus { Ok, NotInteger, OutOfRange };

// Parses an optionally signed decimal integer into [lo, hi].
IntStatus parseInteger(const std::string& token, long long lo, long long hi, long long& out) {
    std::size_t pos = 0;
    bool negative = false;
    if (pos < token.size() && (token[pos] == '+' || token[pos] == '-')) negative = token[pos++] == '-';
    if (pos == token.size()) return IntStatus::NotInteger;
    // Accumulate as a negative number so that the most negative value is representable.
    long long acc = 0;
    bool overflow = false;
    for (; pos < token.size(); ++pos) {
        if (token[pos] < '0' || token[pos] > '9') return IntStatus::NotInteger;
        const int digit = token[pos] - '0';
        if (acc < (std::numeric_limits<long long>::min() + digit) / 10) overflow = true;
        else acc = acc * 10 - digit;
    }
    if (overflow) return IntStatus::OutOfRange;
    if (!negative) {
        if (acc == std::numeric_limits<long long>::min()) return IntStatus::OutOfRange;
        acc = -acc;
    }
    if (acc < lo || acc > hi) return IntStatus::OutOfRange;
    out = acc;
    return IntStatus::Ok;
}

}  // namespace

std::string formatWithSeparators(long long value) {
    const bool neg = value < 0;
    std::string digits = std::to_string(value);
    if (neg) digits.erase(0, 1);
    std::string out;
    for (std::size_t i = 0; i < digits.size(); ++i) {
        if (i && (digits.size() - i) % 3 == 0) out += ',';
        out += digits[i];
    }
    return neg ? "-" + out : out;
}

ArrayParseResult parseValueList(const std::string& rawText, std::size_t maxCount) {
    ArrayParseResult r;
    std::string text = trim(normalise(rawText));
    if (text.empty()) {
        r.error = "Enter at least one integer (or [] for an empty array).";
        return r;
    }
    const bool open = text.front() == '[';
    const bool close = text.back() == ']';
    if (open != close) {
        r.error = "Unbalanced brackets: use [ ... ] around the whole list, or no brackets at all.";
        return r;
    }
    if (open) text = text.substr(1, text.size() - 2);
    if (text.find('[') != std::string::npos || text.find(']') != std::string::npos) {
        r.error = "Brackets are only allowed once, around the whole list.";
        return r;
    }

    std::size_t position = 0;
    std::size_t i = 0;
    while (i < text.size()) {
        if (isSeparator(text[i])) { ++i; continue; }
        std::size_t j = i;
        while (j < text.size() && !isSeparator(text[j])) ++j;
        const std::string token = text.substr(i, j - i);
        ++position;
        long long v = 0;
        switch (parseInteger(token, kMinValue, kMaxValue, v)) {
            case IntStatus::Ok: break;
            case IntStatus::NotInteger:
                r.error = "Value #" + std::to_string(position) + " (\"" + shorten(token) +
                          "\") is not a valid integer. Use whole numbers separated by commas or spaces.";
                return r;
            case IntStatus::OutOfRange:
                r.error = "Value #" + std::to_string(position) + " (\"" + shorten(token) +
                          "\") is outside the supported 32-bit range (" + formatWithSeparators(kMinValue) + " to " +
                          formatWithSeparators(kMaxValue) + ").";
                return r;
        }
        if (position > maxCount) {
            r.error = "Too many values: this page accepts up to " + formatWithSeparators(static_cast<long long>(maxCount)) +
                      ". Use the Benchmark Lab for larger datasets.";
            return r;
        }
        r.values.push_back(static_cast<Value>(v));
        i = j;
    }
    r.ok = true;
    return r;
}

SizeListParseResult parseSizeList(const std::string& rawText, std::size_t maxSize) {
    SizeListParseResult r;
    const std::string text = normalise(rawText);
    std::size_t i = 0;
    while (i < text.size()) {
        if (isSeparator(text[i])) { ++i; continue; }
        std::size_t j = i;
        while (j < text.size() && !isSeparator(text[j])) ++j;
        std::string token = text.substr(i, j - i);
        // allow "1,000" style thousands separators typed as "1_000" or "1'000"
        token.erase(std::remove_if(token.begin(), token.end(), [](char c) { return c == '_' || c == '\''; }), token.end());
        long long v = 0;
        if (parseInteger(token, std::numeric_limits<long long>::min(), std::numeric_limits<long long>::max(), v) != IntStatus::Ok) {
            r.error = "\"" + shorten(token) + "\" is not a valid dataset size.";
            return r;
        }
        if (v < 2 || static_cast<unsigned long long>(v) > maxSize) {
            r.error = "Dataset size " + formatWithSeparators(v) + " is outside the supported range 2 to " +
                      formatWithSeparators(static_cast<long long>(maxSize)) + ".";
            return r;
        }
        r.sizes.push_back(static_cast<std::size_t>(v));
        i = j;
    }
    if (r.sizes.empty()) {
        r.error = "Enter at least one dataset size, for example 100, 1000, 10000.";
        return r;
    }
    std::sort(r.sizes.begin(), r.sizes.end());
    r.sizes.erase(std::unique(r.sizes.begin(), r.sizes.end()), r.sizes.end());
    r.ok = true;
    return r;
}

TargetParseResult parseTarget(const std::string& rawText) {
    TargetParseResult r;
    const std::string text = trim(normalise(rawText));
    if (text.empty()) {
        r.error = "Enter a target integer.";
        return r;
    }
    long long v = 0;
    switch (parseInteger(text, std::numeric_limits<long long>::min(), std::numeric_limits<long long>::max(), v)) {
        case IntStatus::Ok: r.ok = true; r.target = v; break;
        case IntStatus::NotInteger: r.error = "The target \"" + shorten(text) + "\" is not a valid integer."; break;
        case IntStatus::OutOfRange: r.error = "The target is outside the supported 64-bit range."; break;
    }
    return r;
}

}  // namespace twosum
