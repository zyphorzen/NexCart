#pragma once

#include <string_view>
#include <vector>

#include "nexcart/domain/authorization/permission.h"
#include "nexcart/domain/authorization/role.h"

namespace nexcart::application::authorization {

class AuthorizationService {
public:
    [[nodiscard]] bool is_allowed(std::string_view role_name,
                                  domain::authorization::Permission permission) const noexcept;
    void require_permission(std::string_view role_name, domain::authorization::Permission permission) const;
    void require_role(std::string_view role_name, domain::authorization::Role role) const;
    [[nodiscard]] std::vector<std::string_view> permission_names(std::string_view role_name) const;
};

}
