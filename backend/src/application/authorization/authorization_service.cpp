#include "nexcart/application/authorization/authorization_service.h"

#include <algorithm>
#include <iterator>
#include <string_view>
#include <vector>

#include "nexcart/core/error.h"
#include "nexcart/domain/authorization/permission_policy.h"

namespace nexcart::application::authorization {

bool AuthorizationService::is_allowed(std::string_view role_name,
                                      domain::authorization::Permission permission) const noexcept {
    const auto role = domain::authorization::parse_role(role_name);
    return role.has_value() && domain::authorization::role_has_permission(*role, permission);
}

void AuthorizationService::require_permission(std::string_view role_name,
                                              domain::authorization::Permission permission) const {
    if (!is_allowed(role_name, permission)) {
        throw core::AppError(core::ErrorCode::forbidden);
    }
}

void AuthorizationService::require_role(std::string_view role_name, domain::authorization::Role role) const {
    const auto parsed_role = domain::authorization::parse_role(role_name);
    if (!parsed_role.has_value() || *parsed_role != role) {
        throw core::AppError(core::ErrorCode::forbidden);
    }
}

std::vector<std::string_view> AuthorizationService::permission_names(std::string_view role_name) const {
    const auto role = domain::authorization::parse_role(role_name);
    if (!role.has_value()) {
        return {};
    }

    const std::vector<domain::authorization::Permission> permissions = domain::authorization::permissions_for(*role);
    std::vector<std::string_view> names;
    names.reserve(permissions.size());
    std::transform(
        permissions.begin(), permissions.end(), std::back_inserter(names),
        [](domain::authorization::Permission permission) { return domain::authorization::to_string(permission); });
    return names;
}

}
