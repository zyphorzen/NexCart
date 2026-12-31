#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace nexcart::core {

[[nodiscard]] std::optional<std::uint64_t> parse_money_cents(std::string_view value) noexcept;
[[nodiscard]] std::string format_money_cents(std::uint64_t cents);

}
