#include "nexcart/domain/authorization/role.h"

#include <optional>
#include <string_view>

namespace nexcart::domain::authorization {

std::optional<Role> parse_role(std::string_view value) noexcept {
    if (value == "customer") {
        return Role::customer;
    }
    if (value == "admin") {
        return Role::admin;
    }
    return std::nullopt;
}

std::string_view to_string(Role role) noexcept {
    switch (role) {
    case Role::customer:
        return "customer";
    case Role::admin:
        return "admin";
    }
    return "";
}

}
