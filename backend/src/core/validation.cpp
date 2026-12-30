#include "nexcart/core/validation.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace nexcart::core {
namespace {

constexpr std::size_t maximum_email_length = 254;
constexpr std::size_t maximum_local_part_length = 64;
constexpr std::size_t maximum_phone_length = 30;

bool is_ascii_letter(char character) {
    return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z');
}

bool is_ascii_digit(char character) {
    return character >= '0' && character <= '9';
}

bool is_valid_local_character(char character) {
    return is_ascii_letter(character) || is_ascii_digit(character) ||
           std::string_view{".!#$%&'*+/=?^_`{|}~-"}.find(character) != std::string_view::npos;
}

bool is_valid_domain_character(char character) {
    return is_ascii_letter(character) || is_ascii_digit(character) || character == '-';
}

bool is_valid_domain_label(std::string_view label, bool is_final_label) {
    if (label.empty() || label.size() > 63U || label.front() == '-' || label.back() == '-') {
        return false;
    }
    if (!std::all_of(label.begin(), label.end(), is_valid_domain_character)) {
        return false;
    }
    if (is_final_label) {
        return label.size() >= 2U && std::all_of(label.begin(), label.end(), is_ascii_letter);
    }
    return true;
}

}

std::string trim(std::string_view value) {
    const auto is_space = [](char character) { return std::isspace(static_cast<unsigned char>(character)) != 0; };
    std::size_t start = 0;
    while (start < value.size() && is_space(value[start])) {
        ++start;
    }
    std::size_t end = value.size();
    while (end > start && is_space(value[end - 1U])) {
        --end;
    }
    return std::string{value.substr(start, end - start)};
}

std::string to_lower_ascii(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](char character) {
        return static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
    });
    return value;
}

std::string to_upper_ascii(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](char character) {
        return static_cast<char>(std::toupper(static_cast<unsigned char>(character)));
    });
    return value;
}

bool is_all_whitespace(std::string_view value) noexcept {
    return std::all_of(value.begin(), value.end(),
                       [](char character) { return std::isspace(static_cast<unsigned char>(character)) != 0; });
}

bool is_valid_email(std::string_view email) noexcept {
    if (email.empty() || email.size() > maximum_email_length) {
        return false;
    }
    const auto at = email.find('@');
    if (at == std::string_view::npos || at == 0 || at + 1U >= email.size() ||
        email.find('@', at + 1U) != std::string_view::npos) {
        return false;
    }
    const std::string_view local = email.substr(0, at);
    const std::string_view domain = email.substr(at + 1U);
    if (local.size() > maximum_local_part_length || local.front() == '.' || local.back() == '.' ||
        local.find("..") != std::string_view::npos ||
        !std::all_of(local.begin(), local.end(), is_valid_local_character)) {
        return false;
    }
    if (domain.empty() || domain.front() == '.' || domain.back() == '.') {
        return false;
    }

    std::size_t start = 0;
    while (start <= domain.size()) {
        const auto dot = domain.find('.', start);
        const bool is_final = dot == std::string_view::npos;
        const std::string_view label = is_final ? domain.substr(start) : domain.substr(start, dot - start);
        if (!is_valid_domain_label(label, is_final)) {
            return false;
        }
        if (is_final) {
            break;
        }
        start = dot + 1U;
    }
    return true;
}

bool is_valid_phone(std::string_view phone) noexcept {
    if (phone.empty() || phone.size() > maximum_phone_length) {
        return false;
    }
    bool has_digit = false;
    for (const char character : phone) {
        if (is_ascii_digit(character)) {
            has_digit = true;
            continue;
        }
        if (character != '+' && character != '-' && character != ' ' && character != '(' && character != ')') {
            return false;
        }
    }
    return has_digit;
}

std::optional<std::string> normalize_optional_text(const std::optional<std::string>& value) {
    if (!value.has_value()) {
        return std::nullopt;
    }
    std::string trimmed = trim(*value);
    if (trimmed.empty()) {
        return std::nullopt;
    }
    return trimmed;
}

}
