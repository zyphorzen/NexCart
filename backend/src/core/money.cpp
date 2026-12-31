#include "nexcart/core/money.h"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>

namespace nexcart::core {
namespace {

constexpr std::uint64_t maximum_cents = std::numeric_limits<std::uint64_t>::max();

}

std::optional<std::uint64_t> parse_money_cents(std::string_view value) noexcept {
    if (value.empty()) {
        return std::nullopt;
    }
    const std::size_t dot = value.find('.');
    const std::string_view integer_part = dot == std::string_view::npos ? value : value.substr(0, dot);
    const std::string_view fractional_part =
        dot == std::string_view::npos ? std::string_view{} : value.substr(dot + 1U);
    if (integer_part.empty() || fractional_part.size() > 2U) {
        return std::nullopt;
    }
    std::uint64_t cents = 0;
    for (const char character : integer_part) {
        if (character < '0' || character > '9') {
            return std::nullopt;
        }
        const std::uint64_t digit = static_cast<std::uint64_t>(character - '0');
        if (cents > (maximum_cents - digit) / 10U) {
            return std::nullopt;
        }
        cents = cents * 10U + digit;
    }
    if (cents > maximum_cents / 100U) {
        return std::nullopt;
    }
    cents *= 100U;
    std::uint32_t fraction = 0;
    for (std::size_t index = 0; index < fractional_part.size(); ++index) {
        const char character = fractional_part[index];
        if (character < '0' || character > '9') {
            return std::nullopt;
        }
        const std::uint32_t digit = static_cast<std::uint32_t>(character - '0');
        fraction += digit * (index == 0U ? 10U : 1U);
    }
    if (cents > maximum_cents - static_cast<std::uint64_t>(fraction)) {
        return std::nullopt;
    }
    return cents + static_cast<std::uint64_t>(fraction);
}

std::string format_money_cents(std::uint64_t cents) {
    std::string digits = std::to_string(cents);
    if (digits.size() < 3U) {
        digits.insert(0U, 3U - digits.size(), '0');
    }
    const std::size_t point = digits.size() - 2U;
    return digits.substr(0U, point) + "." + digits.substr(point);
}

}
