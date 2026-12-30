#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace nexcart::core {

[[nodiscard]] std::string trim(std::string_view value);
[[nodiscard]] std::string to_lower_ascii(std::string value);
[[nodiscard]] std::string to_upper_ascii(std::string value);
[[nodiscard]] bool is_all_whitespace(std::string_view value) noexcept;
[[nodiscard]] bool is_valid_email(std::string_view email) noexcept;
[[nodiscard]] bool is_valid_phone(std::string_view phone) noexcept;
[[nodiscard]] std::optional<std::string> normalize_optional_text(const std::optional<std::string>& value);

}
