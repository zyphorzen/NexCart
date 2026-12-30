#pragma once

#include <optional>
#include <string_view>

namespace nexcart::domain::authorization {

enum class Role {
    customer,
    admin,
};

[[nodiscard]] std::optional<Role> parse_role(std::string_view value) noexcept;
[[nodiscard]] std::string_view to_string(Role role) noexcept;

}
